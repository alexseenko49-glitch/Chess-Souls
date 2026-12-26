in vec2 vUV; out vec4 o; uniform sampler2D uAlb,uNor,uOrm,uEmi,uDepth,uAO; uniform mat4 uIVP; uniform vec3 uCam,uFwd; uniform samplerCube uSpec,uIrr; uniform float uAmb; uniform int uNL; uniform vec4 uLP[24]; uniform vec3 uLC[24]; uniform vec3 uSunL,uRight;
float D(float a2,float nh){ float d=nh*nh*(a2-1.)+1.; return a2/(PI*d*d); }
float Vis(float a2,float nv,float nl){ return .5/(nl*sqrt(nv*nv*(1.-a2)+a2)+nv*sqrt(nl*nl*(1.-a2)+a2)+1e-5); }
vec3 envB(vec3 F0,float r,float nv){ const vec4 c0=vec4(-1,-.0275,-.572,.022),c1=vec4(1,.0425,1.04,-.04); vec4 q=r*c0+c1; float a=min(q.x*q.x,exp2(-9.28*nv))*q.x+q.y; vec2 ab=vec2(-1.04,1.04)*a+q.zw; return F0*ab.x+ab.y; }
vec3 brdf(vec3 N,vec3 V,vec3 L,vec3 dif,vec3 F0,float a2,float nv,float sss,vec3 alb,float bias){ float nl=dot(N,L); vec3 H=normalize(L+V); float nh=max(dot(N,H),0.),lh=max(dot(L,H),0.); float n=max(nl,0.); vec3 F=F0+(1.-F0)*pow(1.-lh,5.); vec3 c=(dif/PI*(1.-F)+F*D(a2,nh)*Vis(a2,nv,n))*n;
  float w=sss*.35; float wrap=max((nl+w)/((1.+w)*(1.+w)),0.)-n; return c+dif/PI*max(wrap,0.)*mix(vec3(1.),alb*vec3(1.1,.85,.7)+.1,.6); }
float sunShadow(vec3 wp,vec3 N,float vz,float nl){ if(uShadowQ==0) return 1.; if(vz>uSplit.z) return 1.; float dn=ign(gl_FragCoord.xy); int c=cascadeOf(vz*(1.+dn*.12)); 
  float tx=uSTexel[c]; vec3 p=wp+N*tx*(1.2+2.2*(1.-nl)); int n=uShadowQ>=2?12:6; float rad=(uShadowQ>=3?2.6:2.0)/float(textureSize(uShadow,0).x); vec4 q=uSVP[c]*vec4(p,1.); vec3 s=q.xyz*.5+.5; if(c==0) rad*=1.4; float r=0.; for(int i=0;i<n;i++){ float a=dn*2.*PI+float(i)*2.39996,l=sqrt((float(i)+.5)/float(n))*rad; r+=texture(uShadow,vec4(s.xy+vec2(cos(a),sin(a))*l,float(c),min(s.z,.99999)-.00004)); }
  return mix(r/float(n),1.,smoothstep(uSplit.z*.85,uSplit.z,vz)); }
void main(){ float z=textureLod(uDepth,vUV,0.).r; vec4 h=uIVP*vec4(vec3(vUV,z)*2.-1.,1.); vec3 wp=h.xyz/h.w; vec3 V=normalize(uCam-wp);
  if(z>=1.){ o=vec4(skyColor(-V,6,true)*uAmb*(uIndoor!=0?.35:1.),1.); return; }
  vec4 A=textureLod(uAlb,vUV,0.),NR=textureLod(uNor,vUV,0.),M=textureLod(uOrm,vUV,0.); vec3 alb=A.rgb*A.rgb,N=normalize(NR.xyz); float r=NR.w; int kind=int(A.a*255.+.5); float ao=min(M.r,1.)*textureLod(uAO,vUV,0.).r;
  float nv=max(dot(N,V),1e-3); vec3 F0=mix(vec3(.04),alb,M.g); if(kind==1||kind==9) F0=vec3(.055); vec3 dif=alb*(1.-M.g); float a2=max(sq(r*r),2e-6);
  float vz=dot(wp-uCam,uFwd); float nl=dot(N,uSunDir); float sh=nl>-.35&&uIndoor==0||nl>0.?sunShadow(wp,N,vz,max(nl,0.)):0.;
  vec3 c=brdf(N,V,uSunDir,dif,F0,max(a2,1e-5),nv,M.b,alb,0.)*uSunL*sh; if(kind==2) c+=dif/PI*uSunL*sh*pow(max(dot(-V,uSunDir),0.),3.)*max(-nl+.3,0.)*.9;
  vec3 R=reflect(-V,N); vec3 irr=textureLod(uIrr,N,0.).rgb; vec3 spec=textureLod(uSpec,R,r*5.).rgb; if(kind==9){ float l=dot(spec,vec3(.3333)),m=dot(irr,vec3(.3333))+1e-3; spec*=clamp(mix(.25,1.7,smoothstep(.35,1.5,l/m)),0.,2.); } float so=clamp(pow(nv+ao,exp2(-16.*r-1.))-1.+ao,0.,1.); so*=clamp(1.+1.1*R.y,.25,1.); 
  vec3 mb=1.-(1.-ao)*(1.-alb*.6);   // coloured multi-bounce AO
  c+=(irr*dif*mb+spec*envB(F0,r,nv)*so)*uAmb;
  if(kind==9){ // studio strips that follow the camera: polished pieces keep a readable silhouette in shadow
    vec3 U=cross(uRight,uFwd); vec3 kc=(uHorizon*.75+uZenith*.6+uSunCol*.05)*uAmb*(uIndoor!=0?.45:1.)*mix(.35,1.,ao); vec3 L1=normalize(-uRight*.95-uFwd*.30+U*.55),L2=normalize(uRight*.95+uFwd*.75+U*.35);
    c+=brdf(N,V,L1,dif*.35,F0*1.3,.020,nv,0.,alb,0.)*kc*.75+brdf(N,V,L2,dif*.3,F0*1.5,.012,nv,0.,alb,0.)*kc*1.1; }
  for(int i=0;i<uNL;i++){ vec3 d=uLP[i].xyz-wp; float l2=dot(d,d),R2=uLP[i].w*uLP[i].w; if(l2>R2) continue; float w=sq(clamp(1.-sq(l2/R2),0.,1.)); vec3 L=d*inversesqrt(l2+1e-6); c+=brdf(N,V,L,dif,F0,max(a2,6e-4),nv,M.b,alb,0.)*uLC[i]*(w/(l2+.25))*mix(1.,ao,.6); }
  c+=textureLod(uEmi,vUV,0.).rgb; o=vec4(min(c,vec3(200.)),1.); }
