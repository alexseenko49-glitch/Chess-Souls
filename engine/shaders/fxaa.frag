in vec2 vUV; out vec4 o; uniform sampler2D uSrc; uniform vec2 uPx; uniform int uOn; uniform vec2 uOut;
float L(vec2 u){ return textureLod(uSrc,u,0.).a; }
vec3 aa(vec2 u){ float M=L(u),n=L(u+vec2(0,uPx.y)),s=L(u-vec2(0,uPx.y)),e=L(u+vec2(uPx.x,0)),w=L(u-vec2(uPx.x,0)); float hi=max(M,max(max(n,s),max(e,w))),lo=min(M,min(min(n,s),min(e,w))),R=hi-lo; if(R<max(.03,hi*.10)) return textureLod(uSrc,u,0.).rgb;
  float nw=L(u+vec2(-uPx.x,uPx.y)),ne=L(u+uPx),sw=L(u-uPx),se=L(u+vec2(uPx.x,-uPx.y)); float fl=abs((2.*(n+s+e+w)+nw+ne+sw+se)/12.-M); float sub=smoothstep(0.,1.,clamp(fl/R,0.,1.)); sub=sub*sub*.72;
  float hz=2.*abs(n+s-2.*M)+abs(ne+se-2.*e)+abs(nw+sw-2.*w),vt=2.*abs(e+w-2.*M)+abs(ne+nw-2.*n)+abs(se+sw-2.*s); bool H=hz>=vt; float st=H?uPx.y:uPx.x; float a=H?n:e,b=H?s:w; float ga=abs(a-M),gb=abs(b-M); float g,op; if(ga>=gb){ op=a; g=ga; } else { op=b; g=gb; st=-st; }
  vec2 eu=u; if(H) eu.y+=st*.5; else eu.x+=st*.5; vec2 es=H?vec2(uPx.x,0):vec2(0,uPx.y); float el=(M+op)*.5,gt=g*.25; vec2 pu=eu,nu=eu; float pd=0.,nd=0.; bool pe=false,ne2=false; float stp[8]=float[8](1.,1.,1.5,2.,2.,3.,4.,8.);
  for(int i=0;i<8&&!pe;i++){ pu+=es*stp[i]; pd=L(pu)-el; pe=abs(pd)>=gt; } for(int i=0;i<8&&!ne2;i++){ nu-=es*stp[i]; nd=L(nu)-el; ne2=abs(nd)>=gt; }
  float dp=H?pu.x-u.x:pu.y-u.y,dn=H?u.x-nu.x:u.y-nu.y; float sd; bool ds; if(dp<=dn){ sd=dp; ds=pd>=0.; } else { sd=dn; ds=nd>=0.; } float eb=(ds==(M-el>=0.))?0.:.5-sd/(dp+dn); float f=max(sub,eb); if(H) u.y+=st*f; else u.x+=st*f; return textureLod(uSrc,u,0.).rgb; }
void main(){ vec3 c=uOn!=0?aa(vUV):textureLod(uSrc,vUV,0.).rgb; float g=hash12(gl_FragCoord.xy+fract(uTime*7.13)*vec2(311.,173.))-.5; float l=dot(c,vec3(.333)); c+=g*.022*(1.-l*.6); o=vec4(c,1.); }
