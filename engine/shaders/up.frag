in vec2 vUV; out vec4 o; uniform sampler2D uSrc; uniform vec2 uPx; uniform float uMix;
void main(){ vec4 s=vec4(0.); for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++) s+=textureLod(uSrc,vUV+vec2(x,y)*uPx,0.)*float((2-abs(x))*(2-abs(y))); o=vec4(s.rgb/16.,uMix); }
