in vec2 vUV; out vec4 o; uniform sampler2D uSrc,uDepth; uniform vec2 uPx; uniform float uNear,uFar; uniform int uRad;
float lin(float z){ return uNear*uFar/(uFar-z*(uFar-uNear)); }
void main(){ float d0=lin(textureLod(uDepth,vUV,0.).r); vec4 s=vec4(0.); float w=0.; for(int y=-uRad;y<uRad;y++)for(int x=-uRad;x<uRad;x++){ vec2 u=vUV+(vec2(x,y)+.5)*uPx; float d=lin(textureLod(uDepth,u,0.).r); float k=exp(-abs(d-d0)/(d0*.03+.05)*2.)+1e-3; s+=textureLod(uSrc,u,0.)*k; w+=k; } o=s/w; }
