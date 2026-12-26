in vec2 vUV; out vec4 o; uniform mat3 uFace;
void main(){ vec3 d=normalize(uFace*vec3(vUV*2.-1.,1.)); vec3 c=skyColor(d,4,false);
  if(uIndoor==0){ // soft fake skyline: towers and hills give polished stone something to mirror
    float a=atan(d.x,d.z); float h=.07+.34*vnoise2(vec2(floor(a*5.)*.73+5.,1.3))*step(.35,vnoise2(vec2(floor(a*5.)*1.7,8.)))+.03*vnoise2(vec2(a*9.,2.)); float s=smoothstep(h+.012,h-.012,d.y); vec3 st=mix(uGround*.8,uFogCol,.20)*(.6+.5*vnoise2(vec2(a*30.,d.y*40.))); st+=uSunCol*.05*max(dot(d.xz,-uSunDir.xz),0.); c=mix(c,st,s*(1.-smoothstep(-.02,-.25,d.y)*.0)); vec3 gr=mix(uGround,uFogCol,.14)*(.8+.4*vnoise2(d.xz/(abs(d.y)+.08)*2.)); c=mix(c,gr+uSunCol*max(uSunDir.y,0.)*.035,smoothstep(-.02,-.10,d.y)); }
  o=vec4(min(c,vec3(24.)),1.); }
