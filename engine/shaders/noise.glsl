uniform sampler2D uNoise;   // 256^2 tiling white noise, G is R shifted by (37,17) so one fetch gives two z slices
float vnoise3(vec3 x){ vec3 p=floor(x),f=fract(x); f=f*f*(3.-2.*f); vec2 uv=(p.xy+vec2(37.,17.)*p.z)+f.xy; vec2 rg=textureLod(uNoise,(uv+.5)/256.,0.).yx; return mix(rg.x,rg.y,f.z); }
float vnoise2(vec2 x){ vec2 p=floor(x),f=fract(x); f=f*f*(3.-2.*f); return textureLod(uNoise,(p+f+.5)/256.,0.).x; }
float fbm3(vec3 p){ return vnoise3(p)*.5+vnoise3(p*2.03+7.1)*.25+vnoise3(p*4.1+3.7)*.125+.0625; }
