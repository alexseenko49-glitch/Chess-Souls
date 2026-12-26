in vec2 vUV; out vec4 o; uniform sampler2D uHDR,uBloom; uniform float uExp,uBloomK,uBlur,uHit; uniform vec2 uRes;
vec3 aces(vec3 v){ v=mat3(.59719,.07600,.02840,.35458,.90834,.13383,.04823,.01566,.83777)*v; vec3 a=v*(v+.0245786)-.000090537,b=v*(.983729*v+.4329510)+.238081; v=a/b; return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*v,0.,1.); }
void main(){ vec3 c=textureLod(uHDR,vUV,0.).rgb; vec3 b=uBloomK+uBlur>0.?textureLod(uBloom,vUV,0.).rgb:vec3(0.); c=mix(c,b,uBloomK); if(uBlur>0.) c=mix(c,b*mix(1.,.42,uBlur),clamp(uBlur*1.6,0.,1.));
  vec2 q=vUV-.5; float v=dot(q*vec2(1.05,1.),q); c*=1.-smoothstep(.12,.75,v)*.62; if(uHit>0.){ float h=smoothstep(.07,.62,v)*uHit; c=mix(c,vec3(.30,.006,.004)*(.25+1.2*dot(c,vec3(.4))),clamp(h*1.1,0.,.80)); }
  c=aces(c*uExp*1.35); c=mix(vec3(dot(c,vec3(.2126,.7152,.0722))),c,1.06); c=mix(12.92*c,1.055*pow(max(c,vec3(1e-6)),vec3(1./2.4))-.055,step(.0031308,c)); o=vec4(c,dot(c,vec3(.299,.587,.114))); }
