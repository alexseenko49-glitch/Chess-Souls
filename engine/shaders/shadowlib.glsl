uniform sampler2DArrayShadow uShadow; uniform mat4 uSVP[3]; uniform vec4 uSplit; uniform vec3 uSTexel; uniform int uShadowQ;
float shadowAt(int c,vec3 wp,float bias){ vec4 q=uSVP[c]*vec4(wp,1.); vec3 p=q.xyz*.5+.5; if(any(greaterThan(abs(p.xy-.5),vec2(.4995)))) return 1.; return texture(uShadow,vec4(p.xy,float(c),min(p.z,.99999)-bias)); }
int cascadeOf(float vz){ return vz<uSplit.x?0:vz<uSplit.y?1:2; }
