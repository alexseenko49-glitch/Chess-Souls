in vec2 vUV; out vec4 o; uniform sampler2D uSrc; uniform vec2 uPx; uniform int uFirst;
vec4 S(vec2 d){ vec4 c=textureLod(uSrc,vUV+d*uPx,0.); if(uFirst!=0){ c=min(c,vec4(64.)); c*=1./(1.+max(c.r,max(c.g,c.b))*.12); } return c; }
void main(){ vec4 a=S(vec2(-2,2)),b=S(vec2(0,2)),c=S(vec2(2,2)),d=S(vec2(-2,0)),e=S(vec2(0)),f=S(vec2(2,0)),g=S(vec2(-2,-2)),h=S(vec2(0,-2)),i=S(vec2(2,-2)),j=S(vec2(-1,1)),k=S(vec2(1,1)),l=S(vec2(-1,-1)),m=S(vec2(1,-1)); o=e*.125+(a+c+g+i)*.03125+(b+d+f+h)*.0625+(j+k+l+m)*.125; o=max(o,vec4(0.)); }
