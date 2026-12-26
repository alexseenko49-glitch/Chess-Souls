layout(location=0) in vec3 aPos; layout(location=2) in vec4 aTan; uniform mat4 uVP,uM; out vec3 vOP;
vec3 sway(vec3 p,float w){ if(w<.001) return vec3(0); float g=.6+.4*sin(uTime*.7+p.x*.13+p.z*.17); return vec3(sin(uTime*1.9+p.x*1.3+p.y*1.7),.25*sin(uTime*2.7+p.z*2.1),cos(uTime*1.6+p.z*1.1+p.y*1.4))*w*g*.11; }
void main(){ vOP=aPos; vec4 w=uM*vec4(aPos,1); w.xyz+=sway(w.xyz,max(abs(aTan.w)-1.,0.)); gl_Position=uVP*w; }
