in vec2 vP; in vec4 vC; flat in int vK; in float vVZ; in vec3 vWP; flat in float vSeed; out vec4 o; uniform sampler2D uDepth; uniform vec2 uRes; uniform float uNear,uFar; uniform vec3 uAmbC,uSunL;
void main(){ float z=textureLod(uDepth,gl_FragCoord.xy/uRes,0.).r; float sd=uNear*uFar/(uFar-z*(uFar-uNear)); float df=sd-vVZ; if(df<0.) discard; float r=length(vP); float a; vec3 c=vC.rgb; float soft=1.; bool add=false;
  if(vK==0||vK==2){ float n=fbm3(vec3(vP*(vK==0?1.7:2.4)+vSeed*31.,uTime*.25+vSeed*9.)); a=smoothstep(1.,.15,r+ (n-.5)*1.1)*(.35+.9*n); vec3 nn=normalize(vec3(vP,.7)); c*=(uAmbC*(.8+.3*nn.y)+uSunL*.10)*1.0; soft=clamp(df/(vK==0?.9:.45),0.,1.); }
  else if(vK==1){ a=exp(-dot(vP,vP)*4.5); c*=mix(1.,5.,a)*2.; add=true; }
  else if(vK==3){ a=exp(-r*r*4.)-.018; a=max(a,0.); c*=2.2; add=true; soft=clamp(df/.5,0.,1.); }
  else if(vK==4){ float w=smoothstep(1.,.0,abs(vP.y)*1.3+.35*sin(vP.x*3.+vSeed*6.)*.4)*smoothstep(1.,.4,abs(vP.x)); a=w*(.4+.8*vnoise2(vec2(vP.x*3.-uTime*6.,vP.y*5.+vSeed*20.))); c*=uAmbC*1.2+uSunL*.08; soft=clamp(df/.5,0.,1.); }
  else { float e=max(abs(vP.x)*1.2+vP.y*.55,-vP.y*.95+abs(vP.x)*.3); a=smoothstep(.72,.66,e); c*=(uAmbC+uSunL*.12)*(.7+.5*step(0.,vP.x+vP.y*.3)); }
  a*=vC.a*soft*smoothstep(.15,.6,vVZ); if(a<.002) discard; o=add?vec4(c*a,0.):vec4(c*a,a); }
