#version 330 core
// Chess Souls UI. Output is premultiplied alpha. All colours are display-referred (sRGB framebuffer conversion is off).
in vec2 vUV; in vec2 vLocal; in vec4 vColor;
flat in vec4 vP0; flat in vec4 vP1; flat in int vMode;
out vec4 oColor;
uniform sampler2D uImage;   // current image, premultiplied
uniform sampler2D uFont;    // R8 glyph atlas: coverage or distance field
uniform sampler2D uStoneA;  // rgb albedo, a chip noise
uniform sampler2D uStoneB;  // rg normal, b cracks, a height
uniform float uTime;
uniform float uScale;       // framebuffer pixels per virtual pixel
const vec3 L=normalize(vec3(-0.50,-0.66,0.60));   // screen space, y down: light from the upper left
const float STONE=820.0;    // virtual pixels per stone tile

float rbox(vec2 q,vec2 h,float r){ vec2 d=abs(q)-h+r; return length(max(d,0.0))+min(max(d.x,d.y),0.0)-r; }
vec3 ember(float t){ return mix(vec3(0.85,0.13,0.01),mix(vec3(1.0,0.45,0.08),vec3(1.0,0.86,0.52),smoothstep(0.55,1.1,t)),smoothstep(0.05,0.6,t))*t; }
float flick(vec2 p){ return 0.80+0.20*sin(uTime*2.3+p.x*0.011+sin(uTime*1.1+p.y*0.02)*1.7); }

// ---- stone slab -----------------------------------------------------------
// distance to the chipped outline, positive inside
float slabD(vec2 q,vec2 h,vec2 so,bool panel){
  float d=-rbox(q,h,panel?7.0:6.0);
  float n=textureLod(uStoneA,(q+so)/STONE*1.35,0.0).a;
  float n2=textureLod(uStoneA,(q+so)/STONE*0.37+0.31,0.0).a;
  vec2 c=h-abs(q); float corner=smoothstep(46.0,4.0,c.x+c.y);
  float k=panel?1.35:1.0;
  d-=k*(max(n-0.56,0.0)*10.0+max(n2-0.62,0.0)*30.0+corner*max(n2-0.42,0.0)*28.0);
  return d;
}
float grooveD(vec2 q,vec2 h,float inset,float scoop){          // carved frame line with scooped corners
  float d=-rbox(q,h-inset,1.5);
  float c=length(abs(q)-(h-inset))-scoop;
  return min(d,c);
}
vec2 bevelPar(bool panel){ return panel?vec2(15.0,9.0):vec2(11.0,7.0); }   // width, height
float slabH(vec2 q,vec2 h,vec2 so,bool panel,out float d,out float gr){
  vec2 b=bevelPar(panel);
  d=slabD(q,h,so,panel);
  float t=clamp(d/b.x,0.0,1.0);
  float H=b.y*(1.0-(1.0-t)*(1.0-t));
  float g1=grooveD(q,h,panel?30.0:17.0,panel?24.0:11.0);
  float w=panel?3.4:2.4;
  gr=exp(-g1*g1/(w*w));
  H-=gr*(panel?3.4:2.4);
  if(panel){ float g2=grooveD(q,h,41.0,24.0); float e=exp(-g2*g2/2.6); H-=e*1.2; gr=max(gr,e*0.45); }
  return H;
}
vec4 slab(){
  vec2 q=vLocal,h=vP0.xy; bool panel=vP0.w>0.5; float hover=vP0.z;
  vec2 so=vP1.xy; float pressed=vP1.z,enabled=vP1.w;
  float d,gr,dx,dy,g_;
  float e=max(1.0,1.0/uScale);
  float H=slabH(q,h,so,panel,d,gr);
  float Hx=slabH(q+vec2(e,0),h,so,panel,dx,g_),Hy=slabH(q+vec2(0,e),h,so,panel,dy,g_);
  vec2 slope=vec2(Hx-H,Hy-H)/e;
  vec2 su=(q+so)/STONE;
  vec4 A=texture(uStoneA,su),B=texture(uStoneB,su);
  float broken=smoothstep(0.0,1.0,clamp((-rbox(q,h,6.0)-d)/6.0,0.0,1.0))*smoothstep(14.0,2.0,d);   // freshly chipped surface
  vec2 nt=(B.rg*2.0-1.0)*vec2(1.0,-1.0);
  vec3 N=normalize(vec3(-slope+nt*((panel?0.42:0.46)+0.9*broken),1.0));
  float dif=max(dot(N,L),0.0);
  vec3 V=vec3(0,0,1),Hv=normalize(L+V);
  float spec=pow(max(dot(N,Hv),0.0),22.0)*0.10*(0.4+B.a);
  vec3 alb=A.rgb; alb=mix(alb,alb*1.18+0.02,broken);
  float large=texture(uStoneA,su*0.23+0.17).a; alb*=0.86+0.30*large;
  if(panel) alb*=vec3(0.40,0.40,0.42);
  float occ=(1.0-0.50*gr)*mix(0.72,1.0,smoothstep(0.0,panel?26.0:12.0,d))*(0.80+0.32*B.a);
  vec3 col=alb*(vec3(0.34,0.37,0.43)*(0.65-0.35*N.y)+vec3(1.18,1.08,0.93)*dif*1.02)*occ+spec*vec3(1.0,0.93,0.8);
  col*=mix(1.10,0.90,(q.y/h.y)*0.5+0.5);
  if(panel) col*=mix(0.80,1.0,smoothstep(0.0,90.0,d));
  if(enabled<0.5) col=mix(vec3(dot(col,vec3(0.33))),col,0.35)*0.62;
  col*=1.0-0.20*pressed;
  if(hover>0.001){                                     // heat rises through the cracks and the carved line
    float f=flick(q+so);
    float cr=B.b; float heat=pow(cr,1.35)*1.15+gr*0.72*(0.65+0.7*A.a)+0.16*smoothstep(22.0,0.0,d)*A.a;
    vec3 em=ember(clamp(heat*f,0.0,1.25));
    col=col*(1.0-0.26*hover)+em*hover*(1.0-0.25*pressed);
    col+=vec3(0.10,0.035,0.006)*hover*f*smoothstep(-h.y,h.y,q.y);
  }
  float aa=0.75/uScale;
  float cov=smoothstep(-aa,aa,d);
  // the slab has thickness: a darker side below, then a soft shadow on whatever is behind
  float th=mix(panel?9.0:8.0,2.0,pressed);
  float side=0.0; for(int i=1;i<=4;i++) side=max(side,smoothstep(-aa,aa,slabD(q-vec2(0,th*float(i)*0.25),h,so,panel)));
  vec3 sc=A.rgb*(panel?0.13:0.24)*(0.7+0.6*B.a);
  if(hover>0.001) sc+=ember(0.35*A.a)*hover*0.5;
  float sd=rbox(q-vec2(3.0,th+5.0),h-4.0,10.0);
  float sh=exp(-max(sd,0.0)*max(sd,0.0)/(panel?420.0:170.0))*0.62;
  vec4 o=vec4(0,0,0,sh);
  if(hover>0.001){ float od=max(rbox(q,h,8.0),0.0); o.rgb+=vec3(1.0,0.36,0.06)*exp(-od/9.0)*0.34*hover*flick(q+so); }
  o=mix(o,vec4(sc,1.0),side);
  o=mix(o,vec4(col,1.0),cov);
  return o*vColor.a;
}

// ---- text -----------------------------------------------------------------
// vP0: x = distance field range in framebuffer pixels, yz = texel, w = style parameter
float fd(vec2 uv){ return (texture(uFont,uv).r-0.50196)*2.0*vP0.x; }     // signed distance in framebuffer pixels, + inside
vec2 fgrad(vec2 uv){
  vec2 t=vP0.yz*1.25;
  vec2 g=vec2(texture(uFont,uv+vec2(t.x,0)).r-texture(uFont,uv-vec2(t.x,0)).r,texture(uFont,uv+vec2(0,t.y)).r-texture(uFont,uv-vec2(0,t.y)).r);
  float l=length(g); return l>1e-4?g/max(l,0.02):vec2(0);
}
vec4 engraved(){
  float hover=vP1.x,pressed=vP1.y,enabled=vP1.z,sz=vP1.w;  // sz: glyph size in framebuffer pixels
  float d=fd(vUV); vec2 g=fgrad(vUV);
  float aa=0.7, cov=smoothstep(-aa,aa,d);
  float bev=max(sz*0.060,1.2);
  float wall=1.0-smoothstep(bev*0.55,bev*1.25,d);
  vec2 su=vLocal/STONE; vec4 A=texture(uStoneA,su),B=texture(uStoneB,su);
  vec2 nt=(B.rg*2.0-1.0)*vec2(1.0,-1.0);
  vec3 N=normalize(vec3(g*wall*1.55+nt*0.45,1.0));           // walls lean inwards: height falls towards the inside
  float dif=max(dot(N,L),0.0);
  vec2 px=vP0.yz*(vP1.w>0.0?vP0.w:1.0);                      // one framebuffer pixel in uv
  float sh=1.0-smoothstep(-0.8,sz*0.05+0.8,fd(vUV+normalize(L.xy)*px*sz*0.075));   // shadow cast by the upper left rim
  vec3 alb=A.rgb*mix(0.46,0.24,smoothstep(0.0,bev*1.5,d));
  vec3 col=alb*(vec3(0.24,0.26,0.30)+vec3(1.25,1.12,0.94)*dif*(1.0-0.88*sh))*(1.0-0.45*sh);
  // light catching the lower right rim of the cut, dark line on the upper left
  float rim=exp(-pow((d+0.9)/max(0.028*sz,0.9),2.0));
  float side=dot(g,normalize(L.xy));                           // g points inside; >0 on the lower right edge
  float hi=rim*clamp(side,0.0,1.0)*0.55, lo=rim*clamp(-side,0.0,1.0)*0.28;
  if(enabled<0.5){ col=mix(vec3(dot(col,vec3(0.33))),col,0.3)*0.85; hi*=0.4; cov*=0.75; }
  vec4 o=vec4(vec3(1.0,0.95,0.84)*hi*(1.0-cov),lo*(1.0-cov)+hi*0.35*(1.0-cov));
  if(hover>0.001){
    float f=flick(vLocal);
    float heat=(0.72+0.50*smoothstep(0.0,bev*1.4,d)+0.25*(A.a-0.5))*(0.35+0.65*f)+0.08;
    col=mix(col,ember(heat*mix(0.30,1.0,hover))*1.08,min(hover*2.4,0.95));
    o.rgb+=vec3(1.0,0.33,0.05)*hover*0.42*f*exp(min(d,0.0)/(sz*0.075))*(1.0-cov);
  }
  o=mix(o,vec4(col,1.0),cov);
  return o*vColor.a;
}
vec4 relief(){                                               // raised worn metal letters
  float glow=vP1.x,sz=vP1.w; float d=fd(vUV); vec2 g=fgrad(vUV);
  float bev=sz*0.070,t=clamp(d/bev,0.0,1.0);
  vec2 su=vLocal/STONE*1.4; vec4 A=texture(uStoneA,su),B=texture(uStoneB,su);
  vec2 nt=(B.rg*2.0-1.0)*vec2(1.0,-1.0);
  vec3 N=normalize(vec3(-g*(1.0-t)*1.35+nt*0.13,1.0));
  float dif=max(dot(N,L),0.0),sp=pow(max(dot(N,normalize(L+vec3(0,0,1))),0.0),26.0);
  float sky=0.5-0.5*N.y;
  vec3 col=vColor.rgb*(0.20+0.30*sky+0.72*dif)+mix(vec3(1),vColor.rgb,0.4)*sp*0.42;
  col*=mix(1.22,0.62,clamp((vLocal.y-vP1.y)/vP1.z,0.0,1.0));
  col*=1.0-0.45*B.b*0.9; col*=0.82+0.36*A.a;
  float cov=smoothstep(-0.7,0.7,d);
  vec2 px=vP0.yz*vP0.w;
  float ds=fd(vUV-vec2(0.6,1.0)*px*sz*0.035);
  float sh=smoothstep(-sz*0.10,sz*0.02,ds)*0.72; sh=max(sh,smoothstep(-sz*0.028-0.7,-sz*0.028+0.7,d)*0.85);
  vec4 o=vec4(0,0,0,sh);
  o.rgb+=vec3(1.0,0.42,0.10)*glow*0.5*exp(min(d,0.0)/(sz*0.055))*flick(vLocal)*smoothstep(-vP0.x*0.96,-vP0.x*0.5,d);
  o=mix(o,vec4(col,1.0),cov);
  return o*vColor.a;
}

// ---- bars -----------------------------------------------------------------
vec4 bar(){
  vec2 q=vLocal,h=vP0.xy; float val=vP0.z,del=vP0.w; bool orn=vP1.x>0.5;
  float aa=0.75/uScale, r=orn?2.0:min(3.0,h.y*0.4), fw=orn?max(3.0,h.y*0.26):1.6;
  float d=-rbox(q,h+fw,r+fw), di=-rbox(q,h,r);
  float sh=exp(-pow(max(-d,0.0)/5.0,2.0))*0.55;
  vec4 o=vec4(0,0,0,sh);
  vec4 A=texture(uStoneA,(q+vP1.yz)/STONE*1.6);
  // frame
  float t=clamp((d)/fw,0.0,1.0); vec2 en=abs(q.x)-h.x>abs(q.y)-h.y?vec2(sign(q.x),0):vec2(0,sign(q.y));
  float s=(0.5-t)*2.0; float lt=dot(en,L.xy)*s;
  vec3 fr=orn?vec3(0.78,0.58,0.27)*(0.42+0.85*max(lt,0.0)+0.32*(1.0-abs(s)))*(0.72+0.55*A.a):vec3(0.16,0.145,0.13)*(0.9+1.1*lt)*(0.6+0.8*A.a);
  // fill
  float u=(q.x+h.x)/(2.0*h.x),v=(q.y+h.y)/(2.0*h.y),pw=aa/(2.0*h.x);
  vec3 bg=vec3(0.050,0.045,0.045)*(0.55+0.9*v)*(0.7+0.6*A.a);
  float shine=0.62+0.62*exp(-pow((v-0.26)/0.20,2.0))-0.30*smoothstep(0.55,1.0,v);
  vec3 c=vColor.rgb*shine*(0.84+0.32*A.a); c+=vColor.rgb*0.10*sin(u*h.x*0.045-uTime*1.4)*(orn?1.0:0.5);
  float edge=exp(-pow((u-val)*2.0*h.x/3.0,2.0)); c+=vec3(1.0,0.85,0.65)*edge*0.38*step(0.004,val)*step(val,0.996);
  vec3 dc=vec3(0.86,0.70,0.40)*shine*0.85;
  vec3 f=mix(bg,dc,1.0-smoothstep(del-pw,del+pw,u)); f=mix(f,c,step(0.0001,val)*(1.0-smoothstep(val-pw,val+pw,u)));
  f*=mix(0.45,1.0,smoothstep(0.0,2.4,di+(v>0.5?1.6:0.0)));
  o=mix(o,vec4(fr,1.0),smoothstep(-aa,aa,d));
  o=mix(o,vec4(f,orn?1.0:0.94),smoothstep(-aa,aa,di));
  return o*vColor.a;
}

void main(){
  if(vMode==0){ float d=rbox(vLocal,vP0.xy,min(vP0.z,min(vP0.x,vP0.y))); float aa=0.5/uScale;
    float a=vP0.z>0.0?1.0-smoothstep(-aa,aa,d):1.0; oColor=vec4(vColor.rgb,1.0)*(vColor.a*a); }
  else if(vMode==1){ vec4 t=texture(uImage,vUV); oColor=vec4(t.rgb*vColor.rgb,t.a)*vColor.a; }
  else if(vMode==2){ float a=texture(uFont,vUV).r; a=pow(a,0.86); oColor=vec4(vColor.rgb,1.0)*(vColor.a*a); }          // bitmap glyph
  else if(vMode==3){ float a=smoothstep(-vP0.w,vP0.w,fd(vUV)+vP1.x); oColor=vec4(vColor.rgb,1.0)*(vColor.a*a); }        // sdf glyph / soft shadow
  else if(vMode==4) oColor=slab();
  else if(vMode==5) oColor=engraved();
  else if(vMode==6) oColor=relief();
  else if(vMode==7) oColor=bar();
  else oColor=vec4(1,0,1,1);
}
