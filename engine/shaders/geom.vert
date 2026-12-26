layout(location=0) in vec3 aPos; layout(location=1) in vec3 aNor; layout(location=2) in vec4 aTan; layout(location=3) in vec2 aUV;
uniform mat4 uVP,uM; uniform mat3 uN;
out vec3 vWP,vOP,vON,vN,vT; out float vSg; out vec2 vUV;
vec3 sway(vec3 p,float w){ if(w<.001) return vec3(0); float g=.6+.4*sin(uTime*.7+p.x*.13+p.z*.17); return vec3(sin(uTime*1.9+p.x*1.3+p.y*1.7),.25*sin(uTime*2.7+p.z*2.1),cos(uTime*1.6+p.z*1.1+p.y*1.4))*w*g*.11; }
void main(){ float sw=max(abs(aTan.w)-1.,0.); vOP=aPos; vON=aNor; vUV=aUV; vec4 w=uM*vec4(aPos,1); w.xyz+=sway(w.xyz,sw); vWP=w.xyz; vN=uN*aNor; vT=mat3(uM)*aTan.xyz; vSg=sign(aTan.w); gl_Position=uVP*w; }
