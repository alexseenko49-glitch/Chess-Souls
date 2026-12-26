// Headless screenshots of the UI kit.  usage: ui_gallery <outDir> [height=720] [page ...]
#include "engine/ui/ui2d.h"
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "stb_image_write.h"
#include "stb_image.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#ifndef CE_ROOT
#define CE_ROOT "."   // run from the repository root
#endif
using namespace ce;
static GLuint bgProg,bgVao;
static void background(int page){       // stand-in for the 3D scene
  if(!bgProg){ const char* v="#version 330 core\nout vec2 p;void main(){p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0,1);}";
    const char* f="#version 330 core\nin vec2 p;out vec4 o;uniform float k;void main(){vec3 a=mix(vec3(.62,.47,.36),vec3(.16,.2,.3),smoothstep(.3,1.,p.y));float h=.32+.05*sin(p.x*9.)+.03*sin(p.x*23.+1.);a=mix(a,vec3(.10,.10,.12),smoothstep(h+.004,h,p.y));a+=vec3(.4,.25,.1)*exp(-8.*length(p-vec2(.75,.42)));o=vec4(a*k,1);}";
    GLuint s[2]={glCreateShader(GL_VERTEX_SHADER),glCreateShader(GL_FRAGMENT_SHADER)}; glShaderSource(s[0],1,&v,0); glShaderSource(s[1],1,&f,0); bgProg=glCreateProgram();
    for(GLuint x:s){ glCompileShader(x); glAttachShader(bgProg,x);} glLinkProgram(bgProg); glGenVertexArrays(1,&bgVao); }
  glUseProgram(bgProg); glUniform1f(glGetUniformLocation(bgProg,"k"),page==0?1.f:.8f); glBindVertexArray(bgVao); glDrawArrays(GL_TRIANGLES,0,3);
}
static const Vec4 INK{0.93f,0.89f,0.80f,1},DIM{0.72f,0.68f,0.60f,1},GOLD{0.95f,0.78f,0.42f,1},RED{0.62f,0.07f,0.06f,1},GREEN{0.30f,0.52f,0.20f,1};
static void menu(UI2D& u){
  u.image("vignette",0,0,u.width(),1080);
  u.reliefText(Font::Title,"CHESS SOULS",110,96,150,{0.93f,0.80f,0.55f,1},Align::Left,0.25f);
  u.image("title_ornament",110,262,820,164*0.9f);
  const char* n[4]={"Новая Игра","Сохранения","Настройки","Выйти"}; float hov[4]={1,0,0,0},pr[4]={0,0,0,0};
  for(int i=0;i<4;i++) u.stoneButton(140,452+i*132.f,520,104,n[i],hov[i],pr[i]);
  u.text(Font::Body,"Версия 1.0 — Chess Engine",u.width()-40,1030,22,DIM,Align::Right);
}
static void hud(UI2D& u){
  u.bar(70,50,460,20,0.72f,0.85f,RED); u.bar(70,82,340,12,0.55f,0.55f,GREEN);
  u.image("slot",60,900,120,120); u.image("sword_steel",76,916,88,88); u.image("slot",190,900,120,120); u.image("knife",206,916,88,88); u.image("slot",320,900,120,120); u.image("potion",336,916,88,88);
  u.text(Font::Body,"5",428,976,30,INK,Align::Right); u.text(Font::Body,"12",298,976,30,INK,Align::Right);
  u.image("chesscoin",u.width()-250,960,64,64); u.text(Font::Title,"450",u.width()-60,966,46,GOLD,Align::Right);
  u.text(Font::Title,"Чёрная Ладья",u.width()/2,812,40,INK,Align::Center); u.bar(u.width()/2-420,868,840,20,0.64f,0.78f,RED,true);
  u.image("keycap",u.width()/2-150,700,52,52); u.text(Font::Body,"E",u.width()/2-124,703,30,INK,Align::Center); u.text(Font::Body,"Подобрать каменный меч",u.width()/2-84,706,30,INK);
  u.reliefText(Font::Title,"БОСС ПОВЕРЖЕН",u.width()/2,330,120,{0.95f,0.80f,0.50f,1},Align::Center,1);
  u.image("divider",u.width()/2-400,480,800,72);
  u.image("quest",u.width()-420,60,64,64); u.text(Font::Body,"Башня Bishko",u.width()-345,58,28,GOLD); u.text(Font::Body,"Устранить чёрного слона",u.width()-345,92,24,INK);
}
static void dialog(UI2D& u){
  float w=1240,x=(u.width()-w)/2; u.stonePanel(x,560,w,380);
  u.text(Font::Title,"Чёрная ладья, торговка ножами",x+70,612,40,GOLD);
  u.image("divider",x+60,660,w-120,60,{1,1,1,.8f});
  u.textWrapped(Font::Body,"«Слушай, у меня есть для тебя предложение за 450 ChessCoin… Устрани чёрного слона огромного на башне Bishko. Ещё увидимся — если вернёшься живой, съешь этих мягких булок: ёжик, щётка, № 7.»",x+70,722,w-140,34,INK);
  u.stoneButton(x+70,970,420,84,"Согласиться",0,0,true,36); u.stoneButton(x+w-490,970,420,84,"Отказаться",0.0f,1,true,36);
  u.stoneButton(x,60,360,84,"Недоступно",0,0,false,36); u.stoneButton(x+400,60,360,84,"Продолжить",0.5f,0,true,36); u.stoneButton(x+800,60,440,84,"Щёлкни мышью",1,1,true,36);
  for(int i=0;i<6;i++) u.text(Font::Body,"Размер текста: Съешь ещё этих мягких французских булок 0123456789",x,190+i*44.f,16+i*4.f,INK);
}
static void shop(UI2D& u){
  float w=1100,x=(u.width()-w)/2; u.stonePanel(x,70,w,900);
  u.text(Font::Title,"Лавка белого слона",u.width()/2,116,56,GOLD,Align::Center); u.image("divider",x+100,180,w-200,80);
  struct{const char*i,*n,*t;int p;}it[]={{"sword_steel","Стальной меч","Урон +60. Клинок королевской стражи.",400},{"armor","Доспех пешки","Урон по вам снижен на 35 %.",350},{"potion","Целебное зелье","Восстанавливает 60 здоровья.",40},{"knife","Метательный нож","Острый, как эндшпиль.",15},{"checkpoint","Свет святилища","Возрождение у ближайшего огня.",90}};
  float y=270; for(auto&e:it){ u.rect(x+70,y,w-140,108,{0,0,0,.32f},8); u.image("slot",x+80,y+4,100,100); u.image(e.i,x+92,y+16,76,76); u.text(Font::Body,e.n,x+206,y+14,34,INK); u.text(Font::Body,e.t,x+206,y+60,25,DIM);
    u.text(Font::Title,std::to_string(e.p),x+w-150,y+30,42,GOLD,Align::Right); u.image("chesscoin",x+w-140,y+30,48,48); y+=122; }
  u.image("nonexistent_image",0,0,100,100);
  u.stoneButton(u.width()/2-190,888,380,72,"Уйти",0,0,true,34);
}
int main(int argc,char** argv){
  std::string out=argc>1?argv[1]:"."; int H=argc>2?std::atoi(argv[2]):720,W=H*16/9;
  if(!glfwInit()) return 1;
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3); glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE); glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
  GLFWwindow* win=glfwCreateWindow(64,64,"ui",nullptr,nullptr); if(!win) return 2; glfwMakeContextCurrent(win); gladLoadGL(glfwGetProcAddress);
  GLuint fbo,rb; glGenFramebuffers(1,&fbo); glGenRenderbuffers(1,&rb); glBindRenderbuffer(GL_RENDERBUFFER,rb); glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,W,H);
  glBindFramebuffer(GL_FRAMEBUFFER,fbo); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb); glViewport(0,0,W,H);
  std::string root=CE_ROOT; UI2D ui; if(!ui.init(root+"/assets",root+"/engine/shaders")){ std::printf("init failed\n"); return 3; }
  void(*pages[])(UI2D&)={menu,hud,dialog,shop}; const char* names[]={"menu","hud","dialog","shop"};
  for(int i=0;i<4;i++){ if(argc>3){ bool on=false; for(int k=3;k<argc;k++) on|=std::string(argv[k])==names[i]; if(!on) continue; }
    background(i); glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); double t=glfwGetTime(); ui.begin(W,H); pages[i](ui); ui.end();
    if(!glIsEnabled(GL_DEPTH_TEST)||!glIsEnabled(GL_CULL_FACE)||glIsEnabled(GL_BLEND)) std::printf("STATE NOT RESTORED\n"); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    std::vector<unsigned char> px((size_t)W*H*3); glPixelStorei(GL_PACK_ALIGNMENT,1); glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,px.data());
    stbi_flip_vertically_on_write(1); std::string f=out+"/ui_"+names[i]+"_"+std::to_string(H)+".png"; stbi_write_png(f.c_str(),W,H,3,px.data(),W*3);
    std::printf("%s %.0f ms, glError %x\n",f.c_str(),(glfwGetTime()-t)*1000,glGetError()); }
  glfwTerminate();
}
