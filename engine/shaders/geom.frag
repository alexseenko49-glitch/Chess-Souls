in vec3 vWP,vOP,vON,vN,vT; in float vSg; in vec2 vUV;
layout(location=0) out vec4 oAlb; layout(location=1) out vec4 oNor; layout(location=2) out vec4 oOrm; layout(location=3) out vec3 oEmi;
uniform sampler2D uAlb,uNrm,uOrm; uniform float uUV,uNStr,uFlash,uDissolve; uniform vec3 uTint,uEmi,uMatEmi,uCam; uniform int uTri,uKind; uniform mat3 uN;
// uKind: 0 plain 1 marble 2 foliage/cloth 3 water 4 (fire: separate pass) 5 glow 6 rough mineral 7 metal 9 marble of a moving piece
void main(){
  vec3 N=normalize(vN),V=normalize(uCam-vWP); if(!gl_FrontFacing) N=-N;
  float burn=0.; if(uDissolve>0.){ float n=fbm3(vOP*9.)*.75+vnoise3(vOP*37.)*.25; float e=n-uDissolve*1.05; if(e<0.) discard; burn=smoothstep(.07,.0,e)*smoothstep(0.,.04,uDissolve); }
  vec3 alb,orm,nm; vec2 uv=vUV*uUV; float k=uUV;
  if(uTri!=0){ vec3 bw=pow(abs(normalize(vON)),vec3(6.)); bw/=bw.x+bw.y+bw.z; vec2 a=vOP.zy*k,b=vOP.xz*k+.37,c=vOP.xy*k+.71; vec3 g=sign(vON);
    alb=vec3(0.); orm=vec3(0.); vec3 on=vec3(0.); vec3 n0=normalize(vON);
    vec2 ax=dFdx(a),ay=dFdy(a),bx=dFdx(b),by=dFdy(b),cx=dFdx(c),cy=dFdy(c);
    if(bw.x>.01){ alb+=bw.x*textureGrad(uAlb,a,ax,ay).rgb; orm+=bw.x*textureGrad(uOrm,a,ax,ay).rgb; vec3 t=textureGrad(uNrm,a,ax,ay).xyz*2.-1.; on+=bw.x*vec3(0.,t.y,t.x); }
    if(bw.y>.01){ alb+=bw.y*textureGrad(uAlb,b,bx,by).rgb; orm+=bw.y*textureGrad(uOrm,b,bx,by).rgb; vec3 t=textureGrad(uNrm,b,bx,by).xyz*2.-1.; on+=bw.y*vec3(t.x,0.,t.y); }
    if(bw.z>.01){ alb+=bw.z*textureGrad(uAlb,c,cx,cy).rgb; orm+=bw.z*textureGrad(uOrm,c,cx,cy).rgb; vec3 t=textureGrad(uNrm,c,cx,cy).xyz*2.-1.; on+=bw.z*vec3(t.x,t.y,0.); }
    N=normalize(uN*normalize(n0+on*uNStr)); if(!gl_FrontFacing) N=-N; }
  else { if(uKind==3){ vec2 w=vWP.xz; vec3 t1=texture(uNrm,w*.23+uTime*vec2(.021,.013)).xyz*2.-1.,t2=texture(uNrm,w.yx*.41-uTime*vec2(.017,.024)).xyz*2.-1.; nm=normalize(vec3((t1.xy+t2.xy)*uNStr*.6,1.)); alb=texture(uAlb,w*.15+t1.xy*.03).rgb; orm=vec3(1.,.06,0.); float fall=smoothstep(.75,.35,abs(N.y)); alb=mix(alb,vec3(.55,.62,.66)*(.6+.8*vnoise3(vWP*vec3(30.,6.,30.)+vec3(0.,uTime*9.,0.))),fall*.8); orm.g=mix(.06,.35,fall); vec3 T=normalize(vT-N*dot(N,vT)); N=normalize(T*nm.x+cross(N,T)*nm.y+N*nm.z); }
    else { alb=texture(uAlb,uv).rgb; orm=texture(uOrm,uv).rgb; nm=texture(uNrm,uv).xyz*2.-1.; nm.xy*=uNStr; vec3 T=normalize(vT-N*dot(N,vT)); vec3 B=cross(N,T)*vSg; N=normalize(T*nm.x+B*nm.y+N*max(nm.z,.05)); } }
  float emiMask=1.;
  if(uKind==6||uKind==0){ float m=vnoise2(vWP.xz*.09+vWP.y*.11+3.)*.45+vnoise2(vWP.xz*.27+vWP.y*.19)*.3+vnoise2(vWP.zy*.61+vWP.x*.37)*.25; m=smoothstep(.12,.88,m); alb*=mix(vec3(.60,.62,.62),vec3(1.26,1.22,1.16),m); float wall=1.-smoothstep(.2,.6,abs(vN.y)); float st=vnoise2(vec2((vWP.x+vWP.z)*1.1,vWP.y*.07+9.))*.65+vnoise2(vec2((vWP.x-vWP.z)*3.7,vWP.y*.16))*.35; alb*=1.-wall*.42*smoothstep(.55,.88,st); orm.g=clamp(orm.g+(m-.5)*.16,.05,1.); }   // rain streaks   // break up tiling
  if(uKind==5) emiMask=.88+.12*sin(uTime*1.7+vWP.x*.7+vWP.z)+.05*sin(uTime*9.1+vWP.y*3.);
  alb*=uTint; vec3 emi=uMatEmi*alb*emiMask+uEmi;
  float fr=pow(1.-max(dot(N,V),0.),2.); emi+=uFlash*(vec3(5.,.55,.12)*(.18+1.5*fr)); alb=mix(alb,vec3(.9,.12,.04),uFlash*.55);
  emi+=burn*vec3(9.,2.6,.45);
  float sss=(uKind==1||uKind==9)?clamp(dot(alb,vec3(.3333))*1.4,0.,1.):uKind==2?.6:0.;
  // specular anti-aliasing
  vec3 dx=dFdx(N),dy=dFdy(N); float kv=min(.5*(dot(dx,dx)+dot(dy,dy)),.12); float r=sqrt(sq(orm.g*orm.g)+kv); r=sqrt(clamp(r,0.,1.));
  oAlb=vec4(sqrt(clamp(alb,0.,1.)),float(uKind)/255.); oNor=vec4(N,clamp(r,.045,1.)); oOrm=vec4(orm.r,orm.b,sss,0.); oEmi=emi; }
