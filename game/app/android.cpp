// Android window layer: implements the few GLFW functions the app uses on top of NativeActivity + EGL, so app.cpp stays the same on every platform.
#ifdef __ANDROID__
#include "app.h"
#include "platform.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <EGL/egl.h>
#include <android/asset_manager.h>
#include <android/log.h>
#include <android/window.h>
#include <android_native_app_glue.h>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
#include <unistd.h>
#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"ChessSouls",__VA_ARGS__)
struct GLFWwindow { void* user=nullptr; GLFWkeyfun key=nullptr; };
namespace {
android_app* A=nullptr; GLFWwindow W; EGLDisplay dpy=EGL_NO_DISPLAY; EGLContext ctx=EGL_NO_CONTEXT; EGLSurface surf=EGL_NO_SURFACE; EGLConfig conf; int fbW=1280,fbH=720,interval=1; bool resumed=false,made=false,suspended=false,closing=false; GLFWgamepadstate pad{}; bool havePad=false; float winPxW=1280,winPxH=720;
void makeSurface(){
  if(!made||!A->window||surf!=EGL_NO_SURFACE) return; ANativeWindow_setBuffersGeometry(A->window,0,0,0); int w=ANativeWindow_getWidth(A->window),h=ANativeWindow_getHeight(A->window); if(w<1||h<1) return; winPxW=(float)w; winPxH=(float)h; EGLint fmt; eglGetConfigAttrib(dpy,conf,EGL_NATIVE_VISUAL_ID,&fmt);
  float k=h>1080?1080.f/h:1.f; ANativeWindow_setBuffersGeometry(A->window,(int)(w*k),(int)(h*k),fmt);   // the display scaler does the rest
  surf=eglCreateWindowSurface(dpy,conf,A->window,nullptr); if(surf==EGL_NO_SURFACE){ LOG("eglCreateWindowSurface 0x%x",eglGetError()); return; }
  if(!eglMakeCurrent(dpy,surf,surf,ctx)){ LOG("eglMakeCurrent 0x%x: restart needed",eglGetError()); std::_Exit(0); }   // context lost while in background; progress is already saved
  eglSwapInterval(dpy,interval); eglQuerySurface(dpy,surf,EGL_WIDTH,&fbW); eglQuerySurface(dpy,surf,EGL_HEIGHT,&fbH); LOG("surface %dx%d (window %dx%d)",fbW,fbH,w,h); }
void dropSurface(){ if(surf==EGL_NO_SURFACE) return; eglMakeCurrent(dpy,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT); eglDestroySurface(dpy,surf); surf=EGL_NO_SURFACE; }
void background(bool on){ if(suspended==on) return; suspended=on; if(app::onActive) app::onActive(!on); }
void onCmd(android_app*,int32_t c){ switch(c){ case APP_CMD_INIT_WINDOW: makeSurface(); break; case APP_CMD_TERM_WINDOW: background(true); dropSurface(); break; case APP_CMD_RESUME: resumed=true; break; case APP_CMD_PAUSE: resumed=false; background(true); break;
  case APP_CMD_WINDOW_RESIZED: case APP_CMD_CONFIG_CHANGED: if(A->window&&surf!=EGL_NO_SURFACE){ int w=ANativeWindow_getWidth(A->window),h=ANativeWindow_getHeight(A->window); if(w>0&&h>0&&std::abs((float)w/h-(float)fbW/fbH)>0.02f){ dropSurface(); makeSurface(); } } break; default: break; } }
int padButton(int k){ switch(k){ case AKEYCODE_BUTTON_A: return GLFW_GAMEPAD_BUTTON_A; case AKEYCODE_BUTTON_B: return GLFW_GAMEPAD_BUTTON_B; case AKEYCODE_BUTTON_X: return GLFW_GAMEPAD_BUTTON_X; case AKEYCODE_BUTTON_Y: return GLFW_GAMEPAD_BUTTON_Y; case AKEYCODE_BUTTON_L1: return GLFW_GAMEPAD_BUTTON_LEFT_BUMPER; case AKEYCODE_BUTTON_R1: return GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER; case AKEYCODE_BUTTON_THUMBL: return GLFW_GAMEPAD_BUTTON_LEFT_THUMB; case AKEYCODE_BUTTON_THUMBR: return GLFW_GAMEPAD_BUTTON_RIGHT_THUMB; case AKEYCODE_BUTTON_START: return GLFW_GAMEPAD_BUTTON_START; case AKEYCODE_BUTTON_SELECT: return GLFW_GAMEPAD_BUTTON_BACK; case AKEYCODE_DPAD_UP: return GLFW_GAMEPAD_BUTTON_DPAD_UP; case AKEYCODE_DPAD_DOWN: return GLFW_GAMEPAD_BUTTON_DPAD_DOWN; case AKEYCODE_DPAD_LEFT: return GLFW_GAMEPAD_BUTTON_DPAD_LEFT; case AKEYCODE_DPAD_RIGHT: return GLFW_GAMEPAD_BUTTON_DPAD_RIGHT; default: return -1; } }
int32_t onInput(android_app*,AInputEvent* e){
  if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY){ int k=AKeyEvent_getKeyCode(e),act=AKeyEvent_getAction(e); bool gp=(AInputEvent_getSource(e)&AINPUT_SOURCE_GAMEPAD)==AINPUT_SOURCE_GAMEPAD;
    if(k==AKEYCODE_BACK&&!gp){ if(W.key&&(act==AKEY_EVENT_ACTION_DOWN||act==AKEY_EVENT_ACTION_UP)) W.key(&W,GLFW_KEY_ESCAPE,0,act==AKEY_EVENT_ACTION_DOWN?GLFW_PRESS:GLFW_RELEASE,0); return 1; }
    int b=padButton(k); if(b>=0){ havePad=true; pad.buttons[b]=act==AKEY_EVENT_ACTION_DOWN; return 1; } if(k==AKEYCODE_BUTTON_L2||k==AKEYCODE_BUTTON_R2){ havePad=true; pad.axes[k==AKEYCODE_BUTTON_L2?4:5]=act==AKEY_EVENT_ACTION_DOWN?1.f:-1.f; return 1; } return 0; }
  if((AInputEvent_getSource(e)&AINPUT_SOURCE_JOYSTICK)==AINPUT_SOURCE_JOYSTICK){ auto ax=[&](int a){ return AMotionEvent_getAxisValue(e,a,0); }; havePad=true; pad.axes[0]=ax(AMOTION_EVENT_AXIS_X); pad.axes[1]=ax(AMOTION_EVENT_AXIS_Y); pad.axes[2]=ax(AMOTION_EVENT_AXIS_Z); pad.axes[3]=ax(AMOTION_EVENT_AXIS_RZ); pad.axes[4]=std::max(ax(AMOTION_EVENT_AXIS_LTRIGGER),ax(AMOTION_EVENT_AXIS_BRAKE))*2-1; pad.axes[5]=std::max(ax(AMOTION_EVENT_AXIS_RTRIGGER),ax(AMOTION_EVENT_AXIS_GAS))*2-1;
    float hx=ax(AMOTION_EVENT_AXIS_HAT_X),hy=ax(AMOTION_EVENT_AXIS_HAT_Y); pad.buttons[GLFW_GAMEPAD_BUTTON_DPAD_LEFT]=hx<-0.5f; pad.buttons[GLFW_GAMEPAD_BUTTON_DPAD_RIGHT]=hx>0.5f; pad.buttons[GLFW_GAMEPAD_BUTTON_DPAD_UP]=hy<-0.5f; pad.buttons[GLFW_GAMEPAD_BUTTON_DPAD_DOWN]=hy>0.5f; return 1; }
  int act=AMotionEvent_getAction(e),m=act&AMOTION_EVENT_ACTION_MASK; size_t idx=(size_t)(act&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
  auto put=[&](app::TouchEvent::Type t,size_t i){ app::pushTouch({t,AMotionEvent_getPointerId(e,i),AMotionEvent_getX(e,i)/winPxW,AMotionEvent_getY(e,i)/winPxH}); };
  if(m==AMOTION_EVENT_ACTION_DOWN||m==AMOTION_EVENT_ACTION_POINTER_DOWN) put(app::TouchEvent::Down,idx); else if(m==AMOTION_EVENT_ACTION_UP||m==AMOTION_EVENT_ACTION_POINTER_UP) put(app::TouchEvent::Up,idx); else if(m==AMOTION_EVENT_ACTION_MOVE) for(size_t i=0;i<AMotionEvent_getPointerCount(e);i++) put(app::TouchEvent::Move,i); else if(m==AMOTION_EVENT_ACTION_CANCEL) for(size_t i=0;i<AMotionEvent_getPointerCount(e);i++) put(app::TouchEvent::Up,i);
  return 1; }
void pump(int timeout){ int ev; android_poll_source* s; for(;;){ s=nullptr; int r=ALooper_pollOnce(timeout,nullptr,&ev,(void**)&s); if(r==ALOOPER_POLL_TIMEOUT||r==ALOOPER_POLL_ERROR) return; if(s) s->process(A,s); timeout=0; if(A->destroyRequested){ closing=true; return; } } }
// APK assets are unpacked once per version, so the engine can keep using plain files.
std::string readAsset(const std::string& n){ AAsset* a=AAssetManager_open(A->activity->assetManager,n.c_str(),AASSET_MODE_BUFFER); if(!a) return {}; std::string s((size_t)AAsset_getLength64(a),'\0'); AAsset_read(a,s.data(),s.size()); AAsset_close(a); return s; }
bool unpack(const std::string& root){ namespace fs=std::filesystem; std::string list=readAsset("files.txt"); if(list.empty()) return false; { std::ifstream f(root+"/.files"); std::stringstream s; s<<f.rdbuf(); if(s.str()==list) return true; }
  std::error_code ec; fs::remove_all(root+"/assets",ec); fs::remove_all(root+"/shaders",ec); std::istringstream l(list); std::string n; std::getline(l,n); // first line: build stamp
  while(std::getline(l,n)){ if(n.empty()) continue; fs::path p=root+"/"+n; fs::create_directories(p.parent_path(),ec); std::string d=readAsset("data/"+n); std::ofstream f(p,std::ios::binary); f.write(d.data(),(std::streamsize)d.size()); if(!f){ LOG("cannot unpack %s",n.c_str()); return false; } } std::ofstream(root+"/.files")<<list; LOG("assets unpacked"); return true; }
void logStderr(){ static int fd[2]; pipe(fd); dup2(fd[1],2); dup2(fd[1],1); setvbuf(stdout,nullptr,_IOLBF,0); std::thread([]{ FILE* f=fdopen(fd[0],"r"); char b[1024]; while(f&&std::fgets(b,sizeof b,f)) __android_log_write(ANDROID_LOG_WARN,"ChessSouls",b); }).detach(); }
}
extern "C" {
int glfwInit(){ while(!A->window&&!A->destroyRequested) pump(100); return A->window!=nullptr; }
void glfwWindowHint(int,int){} GLFWmonitor* glfwGetPrimaryMonitor(){ return nullptr; } const GLFWvidmode* glfwGetVideoMode(GLFWmonitor*){ return nullptr; } void glfwSetWindowMonitor(GLFWwindow*,GLFWmonitor*,int,int,int,int,int){}
GLFWwindow* glfwCreateWindow(int,int,const char*,GLFWmonitor*,GLFWwindow*){
  dpy=eglGetDisplay(EGL_DEFAULT_DISPLAY); if(!eglInitialize(dpy,nullptr,nullptr)) return nullptr; const EGLint c[]={EGL_RENDERABLE_TYPE,0x0040/*ES3*/,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,0,EGL_DEPTH_SIZE,0,EGL_NONE}; EGLint n=0; if(!eglChooseConfig(dpy,c,&conf,1,&n)||n<1) return nullptr;
  const EGLint a[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE}; ctx=eglCreateContext(dpy,conf,EGL_NO_CONTEXT,a); if(ctx==EGL_NO_CONTEXT) return nullptr; made=true; makeSurface(); return surf!=EGL_NO_SURFACE?&W:nullptr; }
void glfwSetWindowUserPointer(GLFWwindow* w,void* p){ w->user=p; } void* glfwGetWindowUserPointer(GLFWwindow* w){ return w->user; } GLFWkeyfun glfwSetKeyCallback(GLFWwindow* w,GLFWkeyfun f){ w->key=f; return nullptr; } GLFWmousebuttonfun glfwSetMouseButtonCallback(GLFWwindow*,GLFWmousebuttonfun){ return nullptr; } GLFWscrollfun glfwSetScrollCallback(GLFWwindow*,GLFWscrollfun){ return nullptr; }
void glfwMakeContextCurrent(GLFWwindow*){} GLFWglproc glfwGetProcAddress(const char* n){ return (GLFWglproc)eglGetProcAddress(n); } void glfwSwapInterval(int i){ interval=i; if(surf!=EGL_NO_SURFACE) eglSwapInterval(dpy,i); }
void glfwGetFramebufferSize(GLFWwindow*,int* w,int* h){ *w=fbW; *h=fbH; } void glfwGetWindowSize(GLFWwindow*,int* w,int* h){ *w=fbW; *h=fbH; }
void glfwSwapBuffers(GLFWwindow*){ if(surf!=EGL_NO_SURFACE&&!eglSwapBuffers(dpy,surf)&&eglGetError()==EGL_CONTEXT_LOST) std::_Exit(0); }
void glfwPollEvents(){ pump(0); while(!closing&&(!resumed||surf==EGL_NO_SURFACE)) pump(-1); if(!closing) background(false); }   // sleeps in background
int glfwWindowShouldClose(GLFWwindow*){ return closing; } void glfwSetInputMode(GLFWwindow*,int,int){} int glfwRawMouseMotionSupported(){ return 0; } void glfwGetCursorPos(GLFWwindow*,double* x,double* y){ *x=*y=0; }
int glfwJoystickIsGamepad(int j){ return j==0&&havePad; } int glfwGetGamepadState(int,GLFWgamepadstate* s){ *s=pad; return 1; } void glfwTerminate(){}
}
void android_main(android_app* a){ A=a; a->onAppCmd=onCmd; a->onInputEvent=onInput; logStderr(); ANativeActivity_setWindowFlags(a->activity,AWINDOW_FLAG_KEEP_SCREEN_ON|AWINDOW_FLAG_FULLSCREEN,0);
  pad.axes[4]=pad.axes[5]=-1; app::touchMode=true; app::platformData=a->activity->internalDataPath; if(!unpack(app::platformData)) LOG("unpack failed"); app::Options o; o.touch=true; int rc=app::App().run(o); LOG("exit %d",rc); dropSurface();
  ANativeActivity_finish(a->activity); while(!a->destroyRequested) pump(200); std::_Exit(rc); }   // a fresh process next time: no stale statics
#endif
