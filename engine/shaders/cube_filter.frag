in vec2 vUV; out vec4 o; uniform mat3 uFace; uniform samplerCube uSrc; uniform float uRough; uniform int uIrr;
vec2 ham(int i,int n){ uint b=uint(i); b=(b<<16u)|(b>>16u); b=((b&0x55555555u)<<1u)|((b&0xAAAAAAAAu)>>1u); b=((b&0x33333333u)<<2u)|((b&0xCCCCCCCCu)>>2u); b=((b&0x0F0F0F0Fu)<<4u)|((b&0xF0F0F0F0u)>>4u); b=((b&0x00FF00FFu)<<8u)|((b&0xFF00FF00u)>>8u); return vec2(float(i)/float(n),float(b)*2.3283064365386963e-10); }
void main(){ vec3 N=normalize(uFace*vec3(vUV*2.-1.,1.)); vec3 up=abs(N.y)<.99?vec3(0,1,0):vec3(1,0,0),T=normalize(cross(up,N)),B=cross(N,T); vec3 s=vec3(0.); float w=0.;
  if(uIrr!=0){ const int n=96; for(int i=0;i<n;i++){ vec2 x=ham(i,n); float r=sqrt(x.y),a=x.x*2.*PI; vec3 L=T*(r*cos(a))+B*(r*sin(a))+N*sqrt(1.-x.y); s+=textureLod(uSrc,L,3.5).rgb; } o=vec4(s/float(n),1.); return; }
  if(uRough<.02){ o=vec4(textureLod(uSrc,N,0.).rgb,1.); return; }
  const int n=64; float a2=sq(uRough*uRough); for(int i=0;i<n;i++){ vec2 x=ham(i,n); float c=sqrt((1.-x.y)/(1.+(a2-1.)*x.y)),sn=sqrt(1.-c*c),p=2.*PI*x.x; vec3 H=T*(sn*cos(p))+B*(sn*sin(p))+N*c; vec3 L=2.*dot(N,H)*H-N; float nl=dot(N,L); if(nl>0.){ float d=a2/(PI*sq(c*c*(a2-1.)+1.)); float pdf=d*.25+1e-4; float lod=.5*log2(6.*128.*128./(4.*PI*float(n)*pdf))+.5; s+=textureLod(uSrc,L,max(lod,0.)).rgb*nl; w+=nl; } }
  o=vec4(s/max(w,1e-4),1.); }
