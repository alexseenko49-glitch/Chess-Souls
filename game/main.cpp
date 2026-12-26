#include "app/app.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
int main(int argc,char** argv){
  app::Options o; for(int i=1;i<argc;i++){ auto is=[&](const char* n){ return !std::strcmp(argv[i],n); }; auto next=[&]{ return i+1<argc?argv[++i]:""; };
    if(is("--shot")) o.shot=next(); else if(is("--state")) o.state=next(); else if(is("--level")){ o.level=next(); if(o.state.empty()) o.state="play"; } else if(is("--marker")) o.marker=next(); else if(is("--frames")) o.frames=std::atoi(next()); else if(is("--size")) std::sscanf(next(),"%dx%d",&o.w,&o.h); else if(is("--no-audio")) o.noAudio=true; else if(is("--windowed")) o.windowed=true; else if(is("--touch")) o.touch=true; else if(is("--yaw")) o.yaw=(float)std::atof(next()); else if(is("--pitch")) o.pitch=(float)std::atof(next()); }
  if(!o.shot.empty()&&!o.w){ o.w=1280; o.h=720; } int rc=app::App().run(o); app::shutdownWindow(); return rc; }
