// Prepended to every shader after #version (see Program loader in renderer.cpp)
#define PI 3.14159265359
uniform float uTime;
float hash12(vec2 p){ vec3 p3=fract(vec3(p.xyx)*.1031); p3+=dot(p3,p3.yzx+33.33); return fract((p3.x+p3.y)*p3.z); }
float ign(vec2 p){ return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }
float sq(float x){ return x*x; }
