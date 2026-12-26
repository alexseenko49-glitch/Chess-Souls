in vec2 vUV; out vec4 o; uniform sampler2D uDepth,uVol; uniform mat4 uIVP; uniform vec3 uCam; uniform float uFogD,uFogH,uVolOn; uniform vec3 uSunL; 
void main(){ float z=textureLod(uDepth,vUV,0.).r; vec4 h=uIVP*vec4(vec3(vUV,z)*2.-1.,1.); vec3 e=h.xyz/h.w-uCam; float L=length(e); vec3 d=e/L; float T=1.; vec3 c=vec3(0.); float mu=max(dot(d,uSunDir),0.);
  if(z<1.){ float k=d.y/uFogH; float hf=exp(-max(uCam.y,0.)/uFogH); float dn=uFogD*hf*(abs(k)>1e-5?(1.-exp(-clamp(k*L,-20.,20.)))/k:L); T=exp(-max(dn,0.)); c=uFogCol*(1.+.35*pow(mu,5.)*(uIndoor!=0?0.:1.))+uSunL*.02*pow(mu,8.)*(uIndoor!=0?0.:1.); c*=(1.-T); }
  if(uVolOn>.5) c+=textureLod(uVol,vUV,0.).rgb; o=vec4(c,T); }
