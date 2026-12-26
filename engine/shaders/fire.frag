in vec2 vUV; in vec3 vWP,vN; flat in float vCard; in float vSeed; out vec4 o; uniform sampler2D uAlb; uniform vec3 uMatEmi,uTint,uCam; uniform float uDissolve;
void main(){ if(vCard<.5){ float n=fbm3(vWP*11.); float p=.6+.4*sin(uTime*2.3+n*17.); vec3 c=mix(vec3(.05,.008,.002),vec3(1.,.27,.04),smoothstep(.42,.62,n+.08*p))*uMatEmi*.55*p; o=vec4(c*uTint,1.); return; }
  float y=vUV.y,t=uTime+vSeed*37.; vec2 q=vec2(vUV.x,y); q.x+=(vnoise2(vec2(y*2.6-t*2.3,vSeed*50.))-.5)*1.15*y; float n=vnoise2(vec2(q.x*2.1+vSeed*30.,y*2.6-t*2.9))*.62+vnoise2(vec2(q.x*5.+7.,y*6.-t*5.2))*.38;
  float w=mix(.62,.05,pow(y,.85))*smoothstep(-.12,.16,y)*(1.+.25*sin(t*6.+y*4.)*y); float d=1.-abs(q.x)/max(w,.02); float f=clamp(d*1.15+(n-.5)*mix(1.1,2.5,y)-y*.32,0.,1.)*smoothstep(1.,.72,y);
  float heat=clamp(f*1.45*(1.-y*.55),0.,1.); vec3 c=mix(vec3(.75,.07,.005),vec3(1.,.36,.05),smoothstep(.05,.45,heat)); c=mix(c,vec3(1.,.72,.30),smoothstep(.45,.95,heat)); c=mix(c,vec3(.18,.22,.75),.55*smoothstep(.12,.0,y)*(1.-heat)); float a=smoothstep(.02,.35,f);
  o=vec4(c*uTint*uMatEmi*(.20+1.05*heat*heat)*a*(1.-uDissolve),a*.35); }
