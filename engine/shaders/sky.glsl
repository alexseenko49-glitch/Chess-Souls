uniform vec3 uSunDir,uSunCol,uZenith,uHorizon,uGround,uFogCol; uniform float uCloud; uniform int uIndoor;
float cfbm(vec2 p,int o){ float s=0.,a=.5,t=0.; for(int i=0;i<o;i++){ s+=a*vnoise2(p); t+=a; a*=.5; p=mat2(1.6,1.2,-1.2,1.6)*p+3.1; } return s/t; }
float cloudDen(vec2 p,int o){ float d=cfbm(p,o); float big=vnoise2(p*.27+11.); d+=(big-.5)*.35; return smoothstep(.72-.42*uCloud,1.02-.34*uCloud,d); }
vec3 skyBase(vec3 d){ float y=max(d.y,0.); float mu=max(dot(d,uSunDir),0.); float h=exp(-y*3.6);
  vec3 c=mix(uZenith,uHorizon,h); c+=uZenith*.25*exp(-y*1.2);
  float low=1.-smoothstep(.0,.65,uSunDir.y);
  c+=uSunCol*(.10*pow(mu,3.)*h*(.4+low)+.16*pow(mu,14.)+.35*pow(mu,90.));                     // forward scattering
  c+=uSunCol*vec3(1.,.55,.30)*low*.10*exp(-y*9.)*(.35+.65*mu);
  return c; }
vec3 skyColor(vec3 d,int oct,bool disc){
  if(uIndoor!=0){ // stone hall: dim walls, warm light openings and a cool window so polished pieces have something to mirror
    float a=atan(d.x,d.z); float wall=mix(.55,1.1,vnoise2(vec2(a*3.+20.,d.y*5.)))*(1.-.5*smoothstep(.2,1.,abs(d.y)));
    vec3 c=mix(uGround,uHorizon,.45+.35*d.y)*wall*.35; float bays=smoothstep(.80,.97,cos(a*5.+.6))*smoothstep(-.10,.02,d.y)*(1.-smoothstep(.45,.62,d.y));
    c+=vec3(1.,.62,.32)*bays*1.1; c+=uZenith*2.2*smoothstep(.93,.99,cos(a*3.-1.1))*smoothstep(.12,.2,d.y)*(1.-smoothstep(.62,.72,d.y)); return c; }
  vec3 c=skyBase(d); float mu=max(dot(d,uSunDir),0.);
  if(d.y>.005){
    vec2 p=d.xz/(d.y+.11)*1.15+uTime*vec2(.006,.0035); float den=cloudDen(p,oct);
    if(den>.002){ vec2 ls=normalize(uSunDir.xz+1e-4)*.13; float l1=cloudDen(p+ls,max(oct-2,2)); float lit=exp(-l1*2.1)*(.55+.45*exp(-den*1.6)); float silver=pow(mu,10.)*exp(-den*2.2);
      vec3 shade=mix(uZenith*.75+uHorizon*.20,uHorizon*.55,.45); vec3 cc=shade+uSunCol*(.30*lit+.75*silver); cc=mix(cc,uHorizon*1.02,exp(-d.y*7.));
      c=mix(c,cc,den*smoothstep(.0,.10,d.y)*.95); }
    float wisps=smoothstep(.45,.95,cfbm(vec2(d.x,d.z)/(d.y+.25)*vec2(.8,3.2)+uTime*.002,4)); c=mix(c,uHorizon*.8+uSunCol*(.10+.22*pow(mu,5.)),wisps*.30*(1.-den)*smoothstep(.05,.35,d.y)); }
  if(disc){ float s=smoothstep(.99985,.99995,mu); c+=uSunCol*s*14.*step(0.,d.y); }
  // distant mountain ridges
  vec2 az=normalize(d.xz+1e-5)*5.; for(int i=0;i<2;i++){ float fi=float(i); float rh=(.055-.026*fi)*(.35+1.35*cfbm(az*(.8+fi*1.1)+40.+17.*fi,5))-.008; float m=smoothstep(rh+.0016,rh-.0016,d.y); vec3 mc=mix(mix(uZenith,uGround,.6),uFogCol*(1.+.3*pow(mu,4.)),.80-.16*fi); c=mix(c,mc,m); }
  c=mix(c,uFogCol*(1.+.25*pow(mu,4.)),smoothstep(.035,-.05,d.y)); c=mix(c,mix(uFogCol,uGround,.55),smoothstep(-.05,-.7,d.y)*.9);
  return c; }
