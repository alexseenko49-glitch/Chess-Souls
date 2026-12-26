#version 330 core
layout(location=0) in vec2 aPos;    // framebuffer pixels, origin top-left
layout(location=1) in vec2 aUV;
layout(location=2) in vec2 aLocal;  // virtual pixels
layout(location=3) in vec4 aColor;
layout(location=4) in vec4 aP0;
layout(location=5) in vec4 aP1;
layout(location=6) in float aMode;
uniform vec2 uScreen;
out vec2 vUV; out vec2 vLocal; out vec4 vColor;
flat out vec4 vP0; flat out vec4 vP1; flat out int vMode;
void main(){
  vUV=aUV; vLocal=aLocal; vColor=aColor; vP0=aP0; vP1=aP1; vMode=int(aMode+0.5);
  gl_Position=vec4(aPos.x/uScreen.x*2.0-1.0,1.0-aPos.y/uScreen.y*2.0,0.0,1.0);
}
