#include "kit.h"
namespace world {
namespace {
enum { N=1,S=2,E=4,W=8 };
struct Rm { Kit& k; const char* mat; const char* floor; bool cliff=false, roof=true; float dw=4, dh=5;
  // rough rock face made of overlapping boulders; collision is a plain wall
  void face(Vec3 a,Vec3 b,float h,Vec3 out){ Vec3 d=b-a; float len=length(d); if(len<0.3f) return; d=d/len; float yaw=std::atan2(-d.z,d.x); k.blocker((a+b)*0.5f+out*0.75f+Vec3{0,h/2+2,0},{len/2,h/2+2,0.75f},yaw);
    int n=std::max(1,(int)std::round(len/3.2f)); for(int i=0;i<n;i++){ float hh=h*k.rnd(0.75f,1.35f); Vec3 p=a+d*((i+0.5f)*len/n)+out*k.rnd(0.9f,1.6f); k.box(mat,p+Vec3{0,hh/2-0.4f,0},{len/n*k.rnd(0.55f,0.72f),hh/2,k.rnd(0.9f,1.5f)},yaw+k.rnd(-0.16f,0.16f),false,0.35f);
      if(k.rnd()<0.5f) k.box(mat,p-out*0.7f+Vec3{0,hh*0.15f,0},{len/n*0.35f,hh*0.2f,0.7f},yaw+k.rnd(-0.4f,0.4f),false,0.25f); } }
  void side(Vec3 a,Vec3 b,float h,bool door,Vec3 out){ if(!cliff){ std::vector<Opening> o; if(door) o.push_back({length(b-a)/2,dw,dh}); Vec3 ex=normalize(b-a)*1.5f; if(door) o[0].at+=1.5f; k.wall(mat,a-ex+out*0.75f,b+ex+out*0.75f,h,1.5f,o); return; }
    if(!door){ face(a,b,h,out); return; } Vec3 m=(a+b)*0.5f,d=normalize(b-a); face(a,m-d*(dw/2),h,out); face(m+d*(dw/2),b,h,out); }
  void room(Vec3 c,float hx,float hz,float h,int doors){ k.box(floor,c+Vec3{0,-0.25f,0},{hx+1.5f,0.25f,hz+1.5f});
    side(c+Vec3{-hx,0,hz},c+Vec3{hx,0,hz},h,doors&N,{0,0,1}); side(c+Vec3{-hx,0,-hz},c+Vec3{hx,0,-hz},h,doors&S,{0,0,-1}); side(c+Vec3{hx,0,-hz},c+Vec3{hx,0,hz},h,doors&E,{1,0,0}); side(c+Vec3{-hx,0,-hz},c+Vec3{-hx,0,hz},h,doors&W,{-1,0,0});
    if(roof) k.box(mat,c+Vec3{0,h+0.4f,0},{hx+1.5f,0.4f,hz+1.5f}); }
  void hallZ(float x,float z0,float z1,float y=0){ float hw=dw/2,m=(z0+z1)/2,l=(z1-z0)/2; k.box(floor,{x,y-0.25f,m},{hw+1,0.25f,l}); sides({x-hw,y,z0},{x-hw,y,z1},{x+hw,y,z0},{x+hw,y,z1},{-1,0,0}); if(roof) k.box(mat,{x,y+dh+0.4f,m},{hw+1,0.4f,l}); }
  void hallX(float z,float x0,float x1){ float hw=dw/2,m=(x0+x1)/2,l=(x1-x0)/2; k.box(floor,{m,-0.25f,z},{l,0.25f,hw+1}); sides({x0,0,z-hw},{x1,0,z-hw},{x0,0,z+hw},{x1,0,z+hw},{0,0,-1}); if(roof) k.box(mat,{m,dh+0.4f,z},{l,0.4f,hw+1}); }
  void sides(Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 out){ if(cliff){ face(a,b,5,out); face(c,d,5,-out); } else { k.wall(mat,a+out*0.5f,b+out*0.5f,dh,1,{}); k.wall(mat,c-out*0.5f,d-out*0.5f,dh,1,{}); } }
};
void smallGate(Kit& k,const std::string& id,Vec3 p,float yaw,float w=4,float h=5){ Dynamic d; d.id=id; d.model.append(models::makeProp("portcullis"),Mat4::scale(Vec3{w/6,h/8,0.8f})); d.pos=p; d.yaw=yaw; d.colliders.push_back({Shape::Box,p+Vec3{0,h/2,0},{w/2+0.1f,h/2,0.35f},yaw,false}); k.L.dynamics.push_back(std::move(d)); }
void tomb(Kit& k,Vec3 p,float yaw){ k.box("castle_stone",p+Vec3{0,0.45f,0},{0.8f,0.45f,1.5f},yaw,true,0.06f); k.box("floor_tiles",p+Vec3{0,1.0f,0},{0.95f,0.12f,1.65f},yaw,false,0.05f); k.box("stone_rough",p+Vec3{0,1.2f,0}-yawDir(yaw)*1.3f,{0.5f,0.75f,0.13f},yaw,false,0.08f); }
void columns(Kit& k,Vec3 c,float dx,float dz,float h,const char* mat){ for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2){ Vec3 p=c+Vec3{a*dx,0,b*dz}; k.box(mat,p+Vec3{0,h/2,0},{0.7f,h/2,0.7f},0,true,0.12f); k.box(mat,p+Vec3{0,0.35f,0},{1,0.35f,1},0,false,0.1f); k.box(mat,p+Vec3{0,h-0.4f,0},{1.05f,0.4f,1.05f},0,false,0.1f); } }
void foe(Kit& k,const std::string& type,const std::string& group,Vec3 p,float yaw){ static int n=0; k.marker("foe_"+type+"_"+group+"_"+std::to_string(++n%1000),p,yaw); }
void torches(Kit& k,Vec3 c,float hx,float hz,float pw=1.2f){ for(int s=-1;s<=1;s+=2){ k.torch(c+Vec3{s*(hx-0.05f),2.4f,hz*0.5f},-s*PI/2,pw); k.torch(c+Vec3{s*(hx-0.05f),2.4f,-hz*0.5f},-s*PI/2,pw); } }

Level catacombs(){
  Level L; L.id="catacombs"; L.title="Катакомбы Битых Фигур"; Kit k(L); k.seed=606; auto& e=L.env; e.indoor=true; e.sunIntensity=0.02f; e.ambient=0.95f; e.skyZenith={0.10f,0.14f,0.2f}; e.skyHorizon={0.16f,0.19f,0.22f}; e.fogColor={0.07f,0.1f,0.12f}; e.fogDensity=0.012f; e.fogHeight=20; e.exposure=1.25f;
  Rm r{k,"castle_stone_dark","floor_tiles"};
  r.room({0,0,0},8,8,7,N); r.hallZ(0,9.5f,18.5f); r.room({0,0,36},16,16,8,N|S|E|W); r.hallX(36,-22.5f,-17.5f); r.room({-36,0,36},12,12,7,E); r.hallX(36,17.5f,22.5f); r.room({36,0,36},12,12,8,W);
  r.hallZ(0,53.5f,60.5f); r.room({0,0,78},18,16,9,N|S); r.hallZ(0,95.5f,102.5f); r.room({0,0,122},18,18,12,N|S); r.hallZ(0,141.5f,148.5f); r.room({0,0,156},6,6,6,S);
  k.marker("entry",{0,0,-4},0); k.marker("shrine_0",{-5,0,2},PI/2); torches(k,{0,0,0},8,8); k.marker("goto_bishop_city",{0,0,-6.8f},0); k.prop("rubble",{5.2f,0,-4},0,0.6f); k.marker("note_cata1",{4.5f,0,4},-PI/2);
  for(int i=0;i<4;i++) for(int s=-1;s<=1;s+=2) tomb(k,{s*(6.f+4.6f*(i%2)),0,26.f+i*6.4f},s*PI/2); torches(k,{0,0,36},16,16,1.4f); columns(k,{0,0,36},4.2f,10.5f,8,"castle_stone_dark"); k.brazier({0,0,36},1.2f);
  foe(k,"pawn","hall",{-5,0,30},PI); foe(k,"pawn","hall",{5,0,33},PI); foe(k,"pawn","hall",{-3,0,43},PI); foe(k,"rook","hall",{4,0,48},PI); foe(k,"pawn","crypt",{-33,0,31},PI/2); foe(k,"pawn","crypt",{-33,0,41},PI/2); foe(k,"bishop","hall",{7,0,47},PI); k.marker("chest_coins60_1",{-14,0,49.5f},PI*0.75f); k.marker("note_cata2",{13,0,24},0);
  // west: the shade of the White Queen
  k.marker("who_shade",{-41,0,36},PI/2); torches(k,{-36,0,36},12,12,0.8f); for(int i=0;i<3;i++) tomb(k,{-44.f+i*7,0,45.5f},PI); k.prop("statue_king",{-45,0,28},PI/4); k.prop("banner_white",{-47.9f,2.5f,36},PI/2,1.2f,false); k.marker("page_1",{-28,0,45},PI); k.marker("chest_knives8_2",{-29,0,27.5f},0.6f);
  // east: the knight's board
  k.box("chess_floor",{36,-0.02f,36},{8,0.05f,8},0,false); for(int c=0;c<5;c++)for(int q=0;q<5;q++) k.marker("cell_"+std::to_string(c)+"_"+std::to_string(q),{36.f+(c-2)*3,0,36.f+(q-2)*3}); torches(k,{36,0,36},12,12); k.marker("note_board",{27.5f,0,28},0.6f); foe(k,"pawn","east",{27,0,40},-PI/2); foe(k,"bishop","east",{46,0,28},-PI/2); k.prop("statue_king",{45.5f,0,45.5f},-PI*0.75f);
  smallGate(k,"gate_board",{0,0,57},0); k.torch({1.95f,2.4f,59},-PI/2,0.8f);
  torches(k,{0,0,78},18,16,1.3f); columns(k,{0,0,78},8,7,9,"castle_stone_dark"); for(int i=0;i<3;i++){ tomb(k,{-14,0,70.f+i*8},PI/2); tomb(k,{14,0,70.f+i*8},-PI/2); }
  foe(k,"knight","Gbones",{-7,0,76},PI); foe(k,"knight","Gbones",{7,0,80},PI); foe(k,"bishop","Gbones",{0,0,90},PI); foe(k,"bishop","Gbones",{-12,0,88},PI); foe(k,"pawn","Gbones",{3,0,72},PI); foe(k,"pawn","Gbones",{-3,0,73},PI);
  smallGate(k,"gate_Gbones",{0,0,99},0); k.marker("chest_flask_3",{15.5f,0,91.5f},-2.4f); k.marker("page_2",{-15.5f,0,64.5f},0.5f); k.marker("shrine_1",{5,0,91},PI); 
  for(int s=-1;s<=1;s+=2){ k.brazier({s*14.f,0,136},1.5f); k.brazier({s*14.f,0,108},1.5f); k.prop("banner_black",{s*17.9f,4,122},-s*PI/2,1.5f,false); } columns(k,{0,0,122},12,12,12,"castle_stone_dark"); k.prop("cart",{-13.5f,0,122},0.3f); k.prop("rubble",{14,0,119},0,0.7f);
  k.marker("elite_gravedigger",{0,0,130},PI); smallGate(k,"gate_gravedigger",{0,0,145},0); k.marker("goto_bishop_city_2",{0,0,160},0); k.marker("chest_coins120_4",{4,0,156},-PI/2); k.torch({-5.95f,2.4f,156},PI/2); k.marker("note_cata3",{-4,0,153},0.5f);
  return L; }

void grove(Kit& k,Vec3 c,float hx,float hz,int trees,const char* kind="tree"){ for(int i=0;i<trees;i++){ float a=k.rnd(0,6.28f); Vec3 p=c+Vec3{std::sin(a)*(hx-k.rnd(1.6f,4)),0,std::cos(a)*(hz-k.rnd(1.6f,4))}; if(std::fabs(p.x-c.x)<4||std::fabs(p.z-c.z)<4) continue; k.prop(kind,p,k.rnd(0,6),k.rnd(0.9f,1.6f)); }
  for(int i=0;i<trees;i++){ Vec3 p=c+Vec3{k.rnd(-hx+1.5f,hx-1.5f),0,k.rnd(-hz+1.5f,hz-1.5f)}; k.prop("bush",p,k.rnd(0,6),k.rnd(0.6f,1.1f),false); }
  for(int i=0;i<trees*2;i++){ float a=k.rnd(0,6.28f); Vec3 p=c+Vec3{std::sin(a)*(hx+k.rnd(4,13)),k.rnd(3,5),std::cos(a)*(hz+k.rnd(4,13))}; k.prop(k.rnd()<0.75f?"tree":"tree_dead",p,k.rnd(0,6),k.rnd(1.4f,2.4f),false); } }
Level forest(){
  Level L; L.id="forest"; L.title="Лес Вилок"; Kit k(L); k.seed=808; auto& e=L.env; e.sunDir=normalize({0.5f,0.32f,0.55f}); e.sunColor={0.62f,0.74f,1.0f}; e.sunIntensity=2.3f; e.skyZenith={0.05f,0.08f,0.17f}; e.skyHorizon={0.24f,0.32f,0.42f}; e.fogColor={0.2f,0.27f,0.34f}; e.fogDensity=0.011f; e.fogHeight=9; e.cloudCover=0.6f; e.exposure=1.3f;
  Rm r{k,"stone_rough","grass",true,false,6,6};
  k.terrain("grass",-130,-70,130,190,70,[](float x,float z){ float d=std::max(std::max(-18-z,z-138),std::fabs(x)-66); return -0.9f+smooth((d+6)/60)*46*fbm(x*0.016f,z*0.016f)+2.2f*fbm(x*0.05f,z*0.05f)*smooth((d+30)/20)*0.2f; });
  r.room({0,0,0},10,10,6,N); r.hallZ(0,11.5f,20.5f); r.room({0,0,38},16,16,7,N|S|E|W); r.hallX(38,-25.5f,-17.5f); r.room({-42,0,38},15,15,7,E); r.hallX(38,17.5f,25.5f); r.room({42,0,38},15,15,7,W|N); r.hallZ(42,54.5f,62.5f); r.room({42,0,78},14,14,7,S);
  r.hallZ(0,55.5f,64.5f); r.room({0,0,84},18,18,8,N|S); r.hallZ(0,103.5f,110.5f); r.room({0,0,120},8,8,6,S|N); r.hallZ(0,129.5f,137);
  k.marker("entry",{0,0,-6},0); k.marker("shrine_0",{-6,0,0},PI/2); k.marker("who_zeitnot",{3.5f,0,3},PI); k.marker("note_forest1",{6.5f,0,-4},-PI/2); grove(k,{0,0,0},10,10,5); auto lamp=[&](Vec3 p){ k.prop("lamp_post",p); PointLight l; l.pos=p+Vec3{0,3.4f,0}; l.color={1,0.72f,0.4f}; l.intensity=22; l.radius=15; L.lights.push_back(l); };
  lamp({2.4f,0,9}); lamp({-2.4f,0,24}); lamp({14,0,41.5f}); lamp({-14,0,34.5f}); lamp({39,0,52}); lamp({3,0,67.5f}); lamp({-3,0,101});
  grove(k,{0,0,38},16,16,12); foe(k,"pawn","road",{-4,0,37},PI); foe(k,"pawn","road",{4,0,39},PI); foe(k,"pawn","road",{0,0,44},PI); foe(k,"knight","road",{8,0,45},PI); k.prop("rock_b",{-10,0,46},1); k.prop("cart",{8,0,30},0.8f); k.marker("item_ore_1",{-12.5f,0,49.5f},0); k.marker("chest_coins90_1",{12.8f,0,26},-0.7f);
  // west: robbers' camp with the caged White Knight
  k.brazier({-42,0,38},1.8f); k.prop("stall_red",{-52,0,30},PI/3); k.prop("stall_blue",{-52,0,46},PI*0.7f); k.prop("barrel",{-49,0,49}); k.prop("crate",{-35,0,50},0.4f); k.prop("hay",{-34,0,27}); grove(k,{-42,0,38},15,15,6,"tree_dead");
  foe(k,"pawn","Gcamp",{-39,0,42},PI/2); foe(k,"pawn","Gcamp",{-45,0,34},PI/2); foe(k,"pawn","Gcamp",{-46,0,42},PI/2); foe(k,"bishop","Gcamp",{-51,0,38},PI/2); foe(k,"rook","Gcamp",{-44,0,38},PI/2); k.marker("cage_gambit",{-53.5f,0,38},PI/2); k.marker("chest_potion_2",{-47,0,26.5f},0.3f); k.marker("page_3",{-31,0,48.5f},PI);
  // east: four beacons
  const char* bc[4]={"rook","pawn","bishop","knight"}; Vec3 bp[4]={{33,0,45},{51,0,45},{33,0,31},{51,0,31}}; for(int i=0;i<4;i++) k.marker(std::string("beacon_")+bc[i],bp[i],0); k.marker("note_beacons",{42,0,38},-PI/2); foe(k,"pawn","fires",{46,0,44},-PI/2); foe(k,"pawn","fires",{38,0,33},-PI/2); foe(k,"bishop","fires",{52,0,41},-PI/2); foe(k,"knight","fires",{44,0,49},PI); grove(k,{42,0,38},15,15,7); k.marker("item_ore_2",{54,0,38},0);
  // north-east: lair of the mad knight (bounty)
  grove(k,{42,0,78},14,14,8,"tree_dead"); k.prop("rock_a",{50,0,86},2,1.4f); k.prop("rock_b",{33,0,87},1,1.3f); k.marker("elite_madknight",{42,0,83},PI); foe(k,"pawn","lair",{37,0,71},PI); foe(k,"bishop","lair",{48,0,73},PI); k.marker("item_ore_3",{52,0,69},0); k.marker("chest_perkqueen_3",{42,0,90},PI); k.marker("page_4",{32,0,69},0.8f);
  smallGate(k,"gate_beacons",{0,0,60},0,6.4f,6); grove(k,{0,0,84},18,18,12); for(int s=-1;s<=1;s+=2){ k.brazier({s*12.f,0,95},1.5f); k.brazier({s*12.f,0,73},1.5f); }
  k.marker("elite_fork",{0,0,92},PI); foe(k,"pawn","glade",{-8,0,74},PI); foe(k,"pawn","glade",{8,0,74},PI); foe(k,"knight","glade",{0,0,78},PI); smallGate(k,"gate_fork",{0,0,107},0,6.4f,6); k.marker("shrine_1",{-4.5f,0,120},PI/2); k.marker("note_forest2",{4.5f,0,118},-PI/2); lamp({4,0,125}); k.marker("exit_tower",{0,1.5f,133},0,{3,2,1.5f}); k.blocker({0,3,137.5f},{4,3,0.5f}); k.wall("castle_stone_dark",{-9,0,138.5f},{9,0,138.5f},16,2,{}); k.battlements("castle_stone_dark",{-9,16,138.5f},{9,16,138.5f},2);
  return L; }

Level mines(){
  Level L; L.id="mines"; L.title="Каменоломни"; Kit k(L); k.seed=909; auto& e=L.env; e.indoor=true; e.sunIntensity=0.02f; e.ambient=0.95f; e.skyZenith={0.2f,0.13f,0.08f}; e.skyHorizon={0.26f,0.17f,0.1f}; e.fogColor={0.16f,0.09f,0.05f}; e.fogDensity=0.01f; e.fogHeight=20; e.exposure=1.25f;
  Rm r{k,"stone_rough","dirt",true,true,5,6};
  auto cap=[&](Vec3 c,float hx,float hz,float h){ k.box("stone_rough",c+Vec3{0,h+1,0},{hx+3,1,hz+3},0,false,0.5f); };
  r.roof=false; auto rm=[&](Vec3 c,float hx,float hz,float h,int d){ r.room(c,hx,hz,h*1.45f,d); cap(c,hx,hz,h); for(int i=0;i<5;i++) k.box("wood",c+Vec3{hx*(-0.8f+0.4f*i),h-0.5f,0},{0.22f,0.25f,hz},0,false,0.05f); };
  rm({0,0,0},10,10,7,N); r.roof=true; r.hallZ(0,11.5f,16.5f); r.roof=false; rm({0,0,36},18,18,10,N|S|E|W); r.roof=true; r.hallX(36,-26.5f,-19.5f); r.hallX(36,19.5f,26.5f); r.roof=false; rm({-42,0,36},14,14,8,E); rm({42,0,36},14,14,8,W); r.roof=true; r.hallZ(0,55.5f,75.5f); r.roof=false; rm({0,0,97},20,20,12,N|S); r.roof=true; r.hallZ(0,118.5f,123.5f); r.roof=false; rm({0,0,133},8,8,6,S|N); r.roof=true; r.hallZ(0,142.5f,150);
  auto post=[&](Vec3 p,float pw=1){ k.box("wood",p+Vec3{0,1.4f,0},{0.16f,1.4f,0.16f},0,true,0.03f); k.torch(p+Vec3{0,1.6f,0.17f},0,pw); }; auto rails=[&](Vec3 a,Vec3 b){ Vec3 d=b-a; float l=length(d); d=d/l; float y=std::atan2(d.x,d.z); Vec3 s{d.z,0,-d.x}; for(int i=-1;i<=1;i+=2) k.box("iron",(a+b)*0.5f+s*(i*0.6f)+Vec3{0,0.1f,0},{0.06f,0.06f,l/2},y,false); for(float t=0.5f;t<l;t+=1.2f) k.box("wood",a+d*t+Vec3{0,0.03f,0},{0.95f,0.05f,0.14f},y,false); };
  k.marker("entry",{0,0,-6},0); k.marker("shrine_0",{-6,0,-2},PI/2); post({6,0,4},1.3f); post({-6,0,6},1.3f); k.marker("note_mines1",{6,0,-3},-PI/2); rails({0,0,-8},{0,0,54}); k.prop("cart",{0,0,8.5f},0,0.9f,false); k.marker("who_zeitnot",{3.4f,0,2},PI);
  for(int s=-1;s<=1;s+=2){ post({s*9.f,0,26},1.6f); post({s*9.f,0,46},1.6f); k.prop("rock_b",{s*14.f,0,50},s,1.2f); k.prop("rubble",{s*14.5f,0,22},s,0.8f); } k.prop("cart",{6,0,38},0.7f); k.prop("barrel",{-7,0,34}); k.brazier({0,0,36},1.7f);
  foe(k,"rook","yard",{0,0,40},PI); foe(k,"pawn","yard",{-6,0,30},PI); foe(k,"pawn","yard",{6,0,30},PI); foe(k,"bishop","yard",{0,0,50},PI); foe(k,"knight","yard",{-11,0,40},PI/2); foe(k,"knight","yard",{11,0,40},-PI/2);
  const char* lv="ABCD"; Vec3 lp[4]={{-15,0,28},{15,0,28},{-15,0,44},{15,0,44}}; for(int i=0;i<4;i++) k.marker(std::string("lever_")+lv[i],lp[i],lp[i].x<0?PI/2:-PI/2); k.marker("note_levers",{4.5f,0,51.5f},PI);
  for(int i=0;i<4;i++) smallGate(k,"lg_"+std::to_string(i+1),{0,0,58.f+i*5},0,5.2f,6); k.torch({2.45f,2.4f,60.5f},-PI/2); k.torch({-2.45f,2.4f,70.5f},PI/2);
  k.marker("cage_1",{-10,0,51},PI); k.marker("cage_2",{10,0,51},PI); k.marker("cage_3",{-53,0,30},PI/2); k.marker("cage_4",{-53,0,42},PI/2); k.marker("cage_5",{53,0,30},-PI/2); k.marker("cage_6",{53,0,42},-PI/2);
  post({-36,0,45},1.5f); post({-48,0,27},1.5f); post({-48,0,46},1.5f); k.brazier({-42,0,36},1.4f); foe(k,"knight","west",{-40,0,40},PI/2); foe(k,"pawn","west",{-44,0,32},PI/2); foe(k,"rook","west",{-47,0,36},PI/2); k.marker("who_temp",{-42,0,47},PI); k.marker("chest_coins150_1",{-33,0,26},0.4f); k.marker("page_6",{-51,0,25.5f},0.7f); k.prop("rock_a",{-34,0,47},1,1.1f);
  post({36,0,45},1.5f); post({48,0,27},1.5f); post({48,0,46},1.5f); k.brazier({42,0,36},1.4f); foe(k,"bishop","east",{47,0,40},-PI/2); foe(k,"bishop","east",{47,0,32},-PI/2); foe(k,"rook","east",{41,0,40},-PI/2); foe(k,"pawn","east",{39,0,31},-PI/2); k.marker("chest_perkrook_2",{42,0,47.5f},PI); k.marker("page_7",{33,0,25},0.4f); k.prop("rock_b",{51,0,48},2,1.2f);
  for(int s=-1;s<=1;s+=2){ k.brazier({s*15.f,0,82},1.7f); k.brazier({s*15.f,0,112},1.7f); post({s*8.f,0,115},1.4f); } k.prop("rubble",{-16,0,98},1,0.9f); k.prop("cart",{16,0,98},0.5f); rails({0,0,80},{0,0,116}); k.marker("elite_overseer",{0,0,106},PI); foe(k,"rook","pit",{-9,0,86},PI); foe(k,"pawn","pit",{9,0,86},PI); foe(k,"pawn","pit",{0,0,84},PI); foe(k,"bishop","pit",{13,0,92},PI); smallGate(k,"gate_overseer",{0,0,121},0,5.2f,6);
  k.marker("shrine_1",{-4.5f,0,133},PI/2); post({5,0,137},1.3f); k.marker("note_mines2",{4.5f,0,130},-PI/2); k.marker("exit_king",{0,1.5f,146},0,{2.4f,2,1.5f}); k.blocker({0,3,150.5f},{3,3,0.5f}); k.box("window_glow",{0,3,150.2f},{2.4f,3,0.05f},0,false); PointLight l; l.pos={0,3,148}; l.color={1,0.85f,0.6f}; l.intensity=40; l.radius=16; l.flicker=false; L.lights.push_back(l);
  return L; }

Level clockTower(){
  Level L; L.id="clock"; L.title="Часовая башня"; Kit k(L); k.seed=1212; auto& e=L.env; e.sunDir=normalize({-0.7f,0.3f,0.25f}); e.sunColor={1,0.55f,0.32f}; e.sunIntensity=4.2f; e.skyZenith={0.15f,0.17f,0.3f}; e.skyHorizon={0.9f,0.55f,0.36f}; e.fogColor={0.6f,0.42f,0.34f}; e.fogDensity=0.0035f; e.fogHeight=60; e.cloudCover=0.6f; e.ambient=1.1f;
  const float R=18,H=9; const char* M="castle_stone";
  auto wallAll=[&](float y,bool door){ for(int s=-1;s<=1;s+=2){ std::vector<Opening> o; if(door&&s<0) o.push_back({R+1.5f,4,5}); if(y>1){ o.push_back({R*0.5f+1.5f,2.2f,3.4f}); o.push_back({R*1.5f+1.5f,2.2f,3.4f}); } k.wall(M,{-R-1.5f,y,s*(R+0.75f)},{R+1.5f,y,s*(R+0.75f)},H,1.5f,o); k.wall(M,{s*(R+0.75f),y,-R},{s*(R+0.75f),y,R},H,1.5f,{}); if(y>1) for(int q=-1;q<=1;q+=2) k.blocker({q*R*0.5f,y+1.7f,s*(R+0.75f)},{1.1f,1.7f,0.75f}); } };
  k.box("floor_tiles",{0,-0.3f,0},{R+1.5f,0.3f,R+1.5f}); std::vector<Collider> col;
  for(int f=0;f<4;f++){ float y=f*H; int s=f%2?1:-1; wallAll(y,false); // stairs climb along one side, the next flight is opposite
    ModelData st; k.stairs(st,L.colliders,"floor_tiles",{s*(R-2.75f),y,-s*-12.f*1.f},s>0?PI:0,5,H,24); L.geometry.append(st,Mat4{});
    float y1=y+H; k.box("planks",{-s*2.75f,y1-0.25f,0},{R-2.75f,0.25f,R}); k.box("planks",{s*(R-2.75f),y1-0.25f,-s*15.f},{2.75f,0.25f,3}); for(int i=-3;i<=3;i++) k.box("wood",{-s*2.75f,y1-0.65f,i*5.f},{R-2.75f,0.18f,0.2f},0,false,0.04f);
    k.box("wood",{s*(R-5.35f),y1+0.5f,s*3.f},{0.12f,0.5f,15},0,true,0.03f); }
  // fix-up of what the loop leaves: lights and life per floor
  auto lit=[&](float y,float pw){ for(int a=-1;a<=1;a+=2){ k.torch({a*9.f,y+2.6f,R-0.05f},PI,pw); k.torch({a*4.f,y+2.6f,-R+0.05f},0,pw); } };
  k.marker("entry",{0,0,-14},0); k.prop("gate_door",{0,0,-17.95f},0,0.75f,false); k.marker("goto_king_city",{0,0,-17.2f},0); k.marker("shrine_0",{8,0,-13},PI); k.marker("note_clock1",{-5.5f,0,-14},0.4f); lit(0,1.5f); k.brazier({6,0,6},1.5f); k.brazier({-4,0,6},1.5f); foe(k,"rook","f0",{3,0,4},PI); foe(k,"pawn","f0",{-3,0,8},PI); foe(k,"pawn","f0",{8,0,10},PI); foe(k,"bishop","f0",{0,0,14},PI); k.prop("crate",{14,0,14},0.4f); k.prop("barrel",{12.5f,0,15}); k.marker("chest_coins120_1",{15,0,-15},-0.8f);
  float y=H; lit(y,1.4f); foe(k,"knight","f1",{-4,y,-3},PI); foe(k,"bishop","f1",{-10,y,2},PI); foe(k,"knight","f1",{2,y,-10},PI); foe(k,"rook","f1",{4,y,4},PI); k.marker("item_gear_1",{-9.5f,y,-11},0); k.marker("note_clock2",{-9,y,14},PI); k.prop("crate",{-8,y,-15},0.7f); k.marker("page_9",{4,y,15.5f},PI);
  y=2*H; lit(y,1.4f); foe(k,"bishop","f2",{6,y,2},0); foe(k,"bishop","f2",{10,y,-6},0); foe(k,"rook","f2",{5,y,-1},0); foe(k,"pawn","f2",{0,y,6},0); k.marker("item_gear_2",{8,y,14},0); k.marker("chest_potion_2",{15,y,-15},-0.8f); k.prop("barrel",{0,y,15.5f}); smallGate(k,"gate_queens",{-15.25f,y,-12.4f},0,5.4f,5); k.box(M,{-12.55f,y+2.2f,-8.4f},{0.2f,2.2f,4.3f},0,true,0.05f); for(int c=0;c<4;c++)for(int q=0;q<4;q++) k.marker("queen_"+std::to_string(c)+"_"+std::to_string(q),{-7.5f+c*2.6f,y,-14.5f+q*2.6f}); k.marker("note_queens",{-10.6f,y,-13},PI/2);
  y=3*H; lit(y,1.4f); k.marker("item_gear_3",{-9,y,-14.5f},0); foe(k,"knight","f3",{-6,y,0},PI); foe(k,"rook","f3",{-10,y,-8},PI); foe(k,"bishop","f3",{0,y,-13},PI); foe(k,"knight","f3",{4,y,4},PI); foe(k,"pawn","f3",{-2,y,8},PI); k.marker("shrine_1",{-9,y,12},PI/2); k.marker("note_clock3",{3,y,15.5f},PI);
  y=4*H; for(int s=-1;s<=1;s+=2){ k.wall(M,{-R-1.5f,y,s*(R+0.75f)},{R+1.5f,y,s*(R+0.75f)},1.2f,1.5f,{}); k.wall(M,{s*(R+0.75f),y,-R},{s*(R+0.75f),y,R},1.2f,1.5f,{}); k.battlements(M,{-R-1.5f,y+1.2f,s*(R+0.75f)},{R+1.5f,y+1.2f,s*(R+0.75f)},1.5f); k.battlements(M,{s*(R+0.75f),y+1.2f,-R},{s*(R+0.75f),y+1.2f,R},1.5f); k.blocker({0,y+4,s*(R+0.5f)},{R+1,4,0.5f}); k.blocker({s*(R+0.5f),y+4,0},{0.5f,4,R+1}); }
  k.marker("clockwork",{0,y,-15},0); k.marker("who_zeitnot",{-3.5f,y,-13},0); k.marker("elite_shadow",{0,y,8},PI); for(int s=-1;s<=1;s+=2){ k.brazier({s*8.f,y,-15},1.8f); }
  for(int s=-1;s<=1;s+=2) k.box(M,{s*4.6f,y+4,-17},{0.9f,4,0.9f},0,true,0.1f); k.box(M,{0,y+8.6f,-17},{6.2f,0.7f,1.1f},0,false,0.12f);
  // the capital below
  k.terrain("grass",-360,-360,360,360,70,[](float x,float z){ float d=std::sqrt(x*x+z*z); return -3+smooth((d-150)/190)*110*fbm(x*0.01f,z*0.01f)-(d<40?1.f:0.f); }); const char* hs[3]={"house_a","house_b","house_c"}; for(int i=0;i<46;i++){ float a=k.rnd(0,6.28f),d=k.rnd(44,125); k.prop(hs[i%3],{std::sin(a)*d,-3,std::cos(a)*d},k.rnd(0,6),k.rnd(1,1.3f),false); } k.box("cobblestone",{0,-0.9f,-34},{9,0.6f,14}); k.box(M,{0,-2,0},{R+2.2f,1.9f,R+2.2f},0,false);
  k.roundTower(M,{70,-4,95},9,82,true,false); for(int s=-1;s<=1;s+=2) k.roundTower(M,{70.f+s*22,-4,90},6,58,true,false); k.box(M,{70,14,75},{26,18,22},0,false); L.killY=-20; return L; }

Level colosseum(){
  Level L; L.id="colosseum"; L.title="Колизей"; Kit k(L); k.seed=1313; auto& e=L.env; e.sunDir=normalize({0.4f,0.6f,0.3f}); e.sunColor={1,0.86f,0.64f}; e.sunIntensity=5; e.skyZenith={0.16f,0.27f,0.5f}; e.skyHorizon={0.85f,0.7f,0.52f}; e.fogColor={0.75f,0.62f,0.48f}; e.fogDensity=0.003f; e.cloudCover=0.35f; const char* M="castle_stone";
  k.box("dirt",{0,-0.3f,0},{30,0.3f,30}); k.ringWall(M,{0,0,0},24,1.6f,[](float){return 5.f;},0.1f,4.4f,48);
  for(int t=0;t<5;t++){ float r=25.6f+t*2.6f,h=5+t*1.7f; k.ringWall("floor_tiles",{0,0,0},r,2.6f,[=](float){return h;},0.1f,4.4f,48); } k.ringWall(M,{0,0,0},38.6f,2,[](float a){return 19.f+1.6f*std::fabs(std::sin(a*8));},0.09f,6,48);
  for(int i=0;i<12;i++){ float a=(i+0.5f)*PI/6; k.torch(yawDir(a)*23.95f+Vec3{0,2.6f,0},a+PI,1.4f); if(i%2) k.prop("banner_black",yawDir(a+0.13f)*23.95f+Vec3{0,1.6f,0},a+0.13f+PI,1,false); }
  for(int i=0;i<90;i++){ float a=k.rnd(0.25f,6.03f); int t=(int)(k.rnd()*4.99f); models::Piece ps[4]={models::Piece::Pawn,models::Piece::Pawn,models::Piece::Knight,models::Piece::Bishop}; Vec3 p=yawDir(a)*(26.9f+t*2.6f)+Vec3{0,5+t*1.7f,0}; L.geometry.append(models::makePiece(ps[i%4],false,0),Mat4::translate(p)*Mat4::rotY(a+PI)*Mat4::scale(k.rnd(1.9f,2.6f))); }
  k.box("dirt",{0,-0.3f,40},{4,0.3f,14}); for(int s=-1;s<=1;s+=2) k.box(M,{s*3.6f,2.6f,47},{0.8f,2.6f,6.5f}); k.box(M,{0,5.6f,47},{4.4f,0.4f,6.5f},0,false); k.box(M,{0,2.6f,54},{4.4f,2.6f,0.6f}); k.marker("entry",{0,0,49},PI); k.marker("goto_king_city",{0,0,52.6f},PI); k.marker("shrine_0",{1.7f,0,45.5f},PI);
  k.marker("who_herald",{4,0,20},PI); for(int i=0;i<8;i++){ float a=PI+(i-3.5f)*0.42f; k.marker("wave_"+std::to_string(i),yawDir(a)*17,a+PI); } smallGate(k,"gate_ring",{0,0,26},0,5,5); return L; }
}
bool buildStory(const std::string& id,Level& out){ if(id=="catacombs") out=catacombs(); else if(id=="forest") out=forest(); else if(id=="mines") out=mines(); else if(id=="clock") out=clockTower(); else if(id=="colosseum") out=colosseum(); else return false; return true; }
}
