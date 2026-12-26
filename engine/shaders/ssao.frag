in vec2 vUV; out float o; uniform sampler2D uDepth,uNor; uniform mat4 uIP,uP; uniform mat3 uV;
vec3 vpos(vec2 u){ float z=textureLod(uDepth,u,0.).r; vec4 p=uIP*vec4(vec3(u,z)*2.-1.,1.); return p.xyz/p.w; }
void main(){ if(textureLod(uDepth,vUV,0.).r>=1.){ o=1.; return; } vec3 P=vpos(vUV),N=normalize(uV*textureLod(uNor,vUV,0.).xyz); float rad=mix(.45,2.2,clamp(-P.z/45.,0.,1.)); P+=N*(.012-P.z*.0012);
  float rot=ign(gl_FragCoord.xy)*2.*PI; float occ=0.; const int n=14; float rs=min(rad*uP[1][1]*.5/-P.z,.22); vec2 asp=vec2(uP[0][0]/uP[1][1],1.);
  for(int i=0;i<n;i++){ float r=(float(i)+.5)/float(n); float a=rot+float(i)*2.39996; vec2 u=vUV+vec2(cos(a),sin(a))*asp*rs*r; vec3 d=vpos(u)-P; float l2=dot(d,d); float c=max(dot(d,N)-.02,0.)/(sqrt(l2)+.03); occ+=c*clamp(1.-l2/(rad*rad),0.,1.); }
  o=clamp(1.-occ/float(n)*2.5,0.,1.); }
