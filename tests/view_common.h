#pragma once
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include "../engine/gfx/renderer.h"
#include "../models/models.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <chrono>
namespace view {
using namespace ce;
inline GLFWwindow* window(int w,int h){ if(!glfwInit()) return nullptr; glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3); glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE); glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GLFW_TRUE); glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE); auto* g=glfwCreateWindow(w,h,"view",nullptr,nullptr); if(!g){ std::fprintf(stderr,"no GL 3.3 window\n"); return nullptr; } glfwMakeContextCurrent(g); if(!gladLoadGL(glfwGetProcAddress)) return nullptr; return g; }
inline int glErrors(const char* where){ int n=0; while(GLenum e=glGetError()){ std::fprintf(stderr,"GL ERROR 0x%x at %s\n",e,where); if(++n>8) break; } return n; }
}
