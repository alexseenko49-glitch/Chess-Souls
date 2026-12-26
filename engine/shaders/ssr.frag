in vec2 vUV; out vec4 o; uniform sampler2D uAlb,uNor,uOrm,uDepth,uHDR; uniform mat4 uIP,uP; uniform mat3 uV; 
vec3 vpos(vec2 u){ float z=textureLod(uDepth,u,0.).r; vec4 p=uIP*vec4(vec3(u,z)*2.-1.,1.); return p.xyz/p.w; }
void main(){ o=vec4(0.); float z=textureLod(uDepth,vUV,0.).r; if(z>=1.) return; vec4 NR=textureLod(uNor,vUV,0.); float r=NR.w; if(r>.42) return; vec3 P=vpos(vUV); if(P.z<-90.) return; vec3 N=normalize(uV*NR.xyz),V=normalize(P),R=reflect(V,N); if(R.z>.6) return;
  float len=min(24.,R.z>0.?(-P.z-.15)/R.z:24.); vec3 O=P+N*(.02-P.z*.002); float j=ign(gl_FragCoord.xy); const int n=26; float t0=0.; 
  for(int i=0;i<n;i++){ float f=(float(i)+j+.2)/float(n); float t=len*f*f; vec3 q=O+R*t; vec4 c=uP*vec4(q,1.); vec2 u=c.xy/c.w*.5+.5; if(any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.)))) return; float sz=vpos(u).z; float d=sz-q.z; float th=.12+(t-t0)*1.6;
    if(d>0.&&d<th){ float a=t0,b=t; for(int k=0;k<5;k++){ float m=(a+b)*.5; vec3 qq=O+R*m; vec4 cc=uP*vec4(qq,1.); vec2 uu=cc.xy/cc.w*.5+.5; if(vpos(uu).z>qq.z) b=m; else a=m; u=uu; t=m; }
      vec3 hn=normalize(uV*textureLod(uNor,u,0.).xyz); if(dot(hn,R)>.25) return; vec2 e=smoothstep(vec2(0.),vec2(.12),u)*smoothstep(vec2(1.),vec2(.88),u); float conf=e.x*e.y*(1.-smoothstep(.25,.42,r))*(1.-smoothstep(.5,1.,t/24.))*smoothstep(.6,.1,R.z); o=vec4(min(textureLod(uHDR,u,clamp(r*(1.+t*1.4)*4.,0.,5.)).rgb,vec3(12.)),1.)*conf; return; }
    t0=t; } }
