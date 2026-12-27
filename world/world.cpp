#include "kit.h"
namespace world {
namespace {
const char* CS="castle_stone"; const char* CD="castle_stone_dark";

void valley(Kit& k,float cx,float cz,float corridor,float floorY,float size=520){ // chasm along the path, mountains around
  auto h=[=](float x,float z){ float d=std::fabs(x-cx),n=fbm(x*0.02f,z*0.02f),m=fbm(x*0.006f+5,z*0.006f+3);
    float v=smooth((d-corridor)/130.f); float ends=smooth((std::fabs(z-cz)-size*0.42f)/90.f); v=std::max(v,ends*0.8f);
    return floorY+n*14+v*(50+m*120+n*26); };
  k.terrain("grass",cx-size/2,cz-size/2,cx+size/2,cz+size/2,110,[=](float x,float z){return h(x,z);});
  k.terrain("stone_rough",cx-size/2,cz-size/2,cx+size/2,cz+size/2,110,[=](float x,float z){ float e=2.5f,s=std::fabs(h(x+e,z)-h(x-e,z))+std::fabs(h(x,z+e)-h(x,z-e)); return h(x,z)-2.2f+clampf(s*0.75f-1.2f,0,4.6f); });
}
// Outside face of a hall: buttresses, string courses, lancet windows, a great window above the gate. Visual only.
void facade(Kit& k,Vec3 c,float yaw,float w,float H,const char* mat,bool door){
  Vec3 X{std::cos(yaw),0,-std::sin(yaw)},N=yawDir(yaw); int n=std::max(2,(int)std::round(w/8)); float st=w/n;
  for(float y:{H*0.36f,H*0.7f,H-1.2f}) k.box(mat,c+N*0.2f+Vec3{0,y,0},{w,0.4f,0.45f},yaw,false,0.12f);
  k.box(mat,c+N*0.15f+Vec3{0,0.9f,0}-X*((w+4.5f)/2),{(w-4.5f)/2,0.9f,0.3f},yaw,false,0.1f); k.box(mat,c+N*0.15f+Vec3{0,0.9f,0}+X*((w+4.5f)/2),{(w-4.5f)/2,0.9f,0.3f},yaw,false,0.1f);
  for(int i=-n;i<=n;i++){ float x=i*st; if(std::fabs(x)<5) continue; Vec3 p=c+X*x; k.box(mat,p+N*0.45f+Vec3{0,H*0.18f,0},{1.1f,H*0.18f,0.75f},yaw,false,0.12f); k.box(mat,p+N*0.3f+Vec3{0,H*0.53f,0},{0.8f,H*0.17f,0.5f},yaw,false,0.12f); k.box(mat,p+N*0.2f+Vec3{0,H*0.84f,0},{0.55f,H*0.14f,0.35f},yaw,false,0.1f); }
  for(int i=-n;i<n;i++){ float x=(i+0.5f)*st; Vec3 p=c+X*x+N*0.03f; if(!door||std::fabs(x)>6.5f) k.prop("window_arch",p+Vec3{0,H*0.42f,0},yaw,H*0.075f,false); if(std::fabs(x)>5||!door) k.prop("window_arch",p+Vec3{0,H*0.76f,0},yaw,H*0.045f,false); }
  if(door){ for(int s=-1;s<=1;s++) k.prop("window_arch",c+X*(s*3.6f)+N*0.03f+Vec3{0,H*0.42f,0},yaw,H*(s?0.085f:0.115f),false);
    for(int s=-1;s<=1;s+=2){ k.box(mat,c+X*(s*4.6f)+N*0.7f+Vec3{0,5.5f,0},{0.8f,5.5f,0.8f},yaw,false,0.15f); k.cone("roof_tiles",c+X*(s*4.6f)+N*0.7f+Vec3{0,11,0},1.3f,3.2f,4); } k.box(mat,c+N*0.6f+Vec3{0,9.6f,0},{4,0.7f,0.7f},yaw,false,0.15f); }
}
// Rectangular boss hall: arena centre c, half extents hx/hz, door openings on -Z and one more side.
void hall(Kit& k,Vec3 c,float hx,float hz,float H,const char* mat,const char* floorMat,bool south,bool north,bool east,float roofKeep,float deep=1){
  const float T=3; float X=hx+T/2,Z=hz+T/2;
  k.box(floorMat,c+Vec3{0,-0.25f,0},{hx+T-0.06f,0.25f,hz+T-0.06f});
  auto w=[&](Vec3 a,Vec3 b,bool door){ std::vector<Opening> o; if(door) o.push_back({length(b-a)/2,6,8,false}); k.wall(mat,c+a,c+b,H,T,o); };
  w({-X-T/2,0,-Z},{X+T/2,0,-Z},south); w({-X-T/2,0,Z},{X+T/2,0,Z},north); w({X,0,-hz},{X,0,hz},east); w({-X,0,-hz},{-X,0,hz},false);
  // pilasters, cornices, windows and torches (visual only: walls stay flat for ricochets)
  auto side=[&](Vec3 a,Vec3 b,float yaw){ Vec3 d=b-a; float len=length(d); d=d/len; int n=std::max(2,(int)(len/9)); float st=len/n;
    k.box(mat,(a+b)*0.5f+Vec3{0,0.5f,0},{len/2,0.5f,0.18f},yaw,false,0.08f); k.box(mat,(a+b)*0.5f+Vec3{0,H*0.62f,0},{len/2,0.35f,0.35f},yaw,false,0.1f);
    for(int i=0;i<=n;i++){ Vec3 p=a+d*(st*i); if(i>0&&i<n){ k.box(mat,p+Vec3{0,H*0.31f,0},{0.8f,H*0.31f,0.35f},yaw,false,0.1f); k.box(mat,p+Vec3{0,H*0.6f,0},{1.1f,0.5f,0.55f},yaw,false,0.12f); }
      if(i<n){ Vec3 q=a+d*(st*(i+0.5f)); bool mid=std::fabs(st*(i+0.5f)-len/2)<5; k.prop("window_arch",q+Vec3{0,H*0.7f,0}+yawDir(yaw)*0.02f,yaw,1.7f,false);
        if(!mid){ if(i%2==0) k.torch(q+Vec3{0,3.2f,0},yaw,1.5f); else k.prop("banner_black",q+Vec3{0,H*0.22f,0}+yawDir(yaw)*0.05f,yaw,1.6f,false); } } } };
  side(c+Vec3{-hx,0,-hz},c+Vec3{hx,0,-hz},0); side(c+Vec3{-hx,0,hz},c+Vec3{hx,0,hz},PI); side(c+Vec3{-hx,0,-hz},c+Vec3{-hx,0,hz},PI/2); side(c+Vec3{hx,0,-hz},c+Vec3{hx,0,hz},-PI/2);
  k.battlements(mat,c+Vec3{-X,H,-Z},c+Vec3{X,H,-Z},T); k.battlements(mat,c+Vec3{-X,H,Z},c+Vec3{X,H,Z},T); k.battlements(mat,c+Vec3{X,H,-hz},c+Vec3{X,H,hz},T); k.battlements(mat,c+Vec3{-X,H,-hz},c+Vec3{-X,H,hz},T);
  int ribs=(int)(hz*2/11); for(int i=1;i<ribs;i++) k.archRib(mat,c+Vec3{0,H*0.62f,-hz+2*hz*i/ribs},0,2*hx,H*0.3f,1.4f,1.4f);
  if(roofKeep>0) for(int i=0;i<ribs;i++) for(int j=0;j<8;j++) if(k.rnd()<roofKeep) k.box("planks",c+Vec3{-hx+2*hx*(j+0.5f)/8,H-0.4f,-hz+2*hz*(i+0.5f)/ribs},{hx/8,0.2f,hz/ribs},0,false);
  for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2) k.roundTower(mat,c+Vec3{sx*(X+1),-deep,sz*(Z+1)},5,H+8+deep);
  if(deep>2) k.box(mat,c+Vec3{0,-0.06f-deep/2,0},{X+T/2+0.4f,deep/2,Z+T/2+0.4f},0,false);
  facade(k,c+Vec3{0,0,-Z-T/2},PI,X-4,H,mat,south); facade(k,c+Vec3{0,0,Z+T/2},0,X-4,H,mat,north); facade(k,c+Vec3{X+T/2,0,0},PI/2,Z-4,H,mat,east); facade(k,c+Vec3{-X-T/2,0,0},-PI/2,Z-4,H,mat,false);
  for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2) k.brazier(c+Vec3{sx*(hx-2.2f),0,sz*(hz-2.2f)},1.6f);
}
void tunnel(Kit& k,Vec3 c,float yaw,float len,const char* mat){ // 6 wide, 8 high passage centred at c
  Vec3 X{std::cos(yaw),0,-std::sin(yaw)}; k.box("floor_tiles",c+Vec3{0,-0.25f,0},{5,0.25f,len/2},yaw);
  for(int s=-1;s<=1;s+=2) k.box(mat,c+X*(s*4.f)+Vec3{0,5,0},{1,5,len/2},yaw);
  k.box(mat,c+Vec3{0,9,0},{3,1,len/2},yaw);
}
void houseRow(Kit& k,float x,float z0,float z1,float yaw){ const char* n[3]={"house_a","house_b","house_c"};
  for(float z=z0;z<=z1;z+=7.6f){ k.prop(n[(int)(k.rnd()*2.99f)],{x+k.rnd(-0.4f,0.4f),0,z},yaw,k.rnd(0.95f,1.12f)); }
  float s=yaw>0?1.f:-1.f; for(float z=z0+3.8f;z<z1;z+=15.2f){ Vec3 p{x+s*4.7f,0,z}; k.prop("lamp_post",p); PointLight l; l.pos=p+Vec3{0,3.4f,0}; l.color={1,0.72f,0.4f}; l.intensity=18; l.radius=13; k.L.lights.push_back(l); }
}
void clutter(Kit& k,float x0,float x1,float z0,float z1,int n){ const char* p[]={"barrel","crate","pot","hay","bench","cart"};
  for(int i=0;i<n;i++) k.prop(p[(int)(k.rnd()*5.99f)],{k.rnd()<0.5f?x0+k.rnd(0,1.2f):x1-k.rnd(0,1.2f),0,k.rnd(z0,z1)},k.rnd(0,6.28f)); }

void foe2(Kit& k,const char* id,Vec3 p,float yaw){ k.marker(id,p,yaw); }
Level tower(){
  Level L; L.id="tower"; L.title="Заброшенная башня"; Kit k(L); k.seed=77;
  L.env.sunDir=normalize({-0.55f,0.42f,0.35f}); L.env.sunColor={1,0.74f,0.48f}; L.env.sunIntensity=5; L.env.skyZenith={0.13f,0.22f,0.42f}; L.env.skyHorizon={0.9f,0.6f,0.38f}; L.env.fogColor={0.72f,0.55f,0.42f}; L.env.fogDensity=0.0035f; L.env.fogHeight=10; L.killY=-25;
  // old tower
  k.cylinder("floor_tiles",{0,-0.5f,0},9.3f,9.3f,0.5f,36); k.cylinder(CD,{0,-46,0},14,11.5f,45.5f,36,false);
  auto H=[](float a){ return 14.f+7.f*fbm(std::sin(a)*2+4,std::cos(a)*2+7,3)*(1+0.5f*std::sin(a*1.0f+0.6f)); };
  k.ringWall(CD,{0,0,0},9,1.7f,H,0.17f,4.6f,40);
  for(int i=0;i<13;i++){ float a=0.9f+i*0.23f,y=0.35f+i*0.38f; if(i==8||i==9) continue; k.box(CD,yawDir(a)*8.0f+Vec3{0,y-0.15f,0},{0.55f,0.15f,1.0f},a,true,0.04f); } // broken spiral stair
  k.box("wood",{0,9.5f,2},{0.25f,0.25f,8.6f},0.5f,false,0.04f); k.box("wood",{1,9.1f,0},{0.22f,0.22f,8.5f},1.9f,false,0.04f); k.box("planks",{-4.5f,9.8f,-3},{2.2f,0.06f,1.6f},0.6f,false);
  k.prop("rubble",{5.4f,0,-4.6f},0.6f,0.75f); k.prop("rubble",{-6.2f,0,5.0f},2.4f,0.45f,false); k.prop("banner_white",yawDir(2.6f)*8.93f+Vec3{0,2.6f,0},2.6f+PI,1.1f,false);
  k.brazier({-2.6f,0,-7.1f}); k.torch(yawDir(0.5f)*8.95f+Vec3{0,2.3f,0},0.5f+PI); k.torch(yawDir(-0.5f)*8.95f+Vec3{0,2.3f,0},-0.5f+PI);
  k.prop("barrel",{6.9f,0,2.6f}); k.prop("barrel",{7.3f,0,1.4f},1); k.prop("pot",{-7.4f,0,-1.6f}); k.prop("hay",{1.6f,0,-7.3f},0.3f,1,false);
  k.marker("player_start",{0,0,-5.2f},0);
  Vec3 cr[6]={{-5.6f,0,-4.6f},{-6.7f,0,-3.1f},{5.9f,0,-0.6f},{-6.9f,0,1.2f},{4.5f,0,5.2f},{3.3f,0,6.3f}}; for(int i=0;i<6;i++) k.marker("crate_"+std::to_string(i),cr[i],k.rnd(0,1.5f));
  k.marker("broken_sword",{-4.6f,0,4.0f},0.7f); k.marker("tower_exit",{0,1.5f,10.2f},0,{2,2,0.8f});
  // ledge and bridge
  k.box("cobblestone",{0,-0.3f,16},{9,0.3f,6.5f}); k.box("stone_rough",{0,-23.6f,15},{10,23,8},0,false,0.5f);
  k.box(CD,{-9,0.5f,16},{0.4f,0.5f,6.5f},0,true,0.05f); k.box(CD,{9,0.5f,16},{0.4f,0.5f,6.5f},0,true,0.05f);
  k.blocker({-9,3,15},{0.4f,3,8}); k.blocker({9,3,15},{0.4f,3,8}); for(int s=-1;s<=1;s+=2){ k.box(CD,{s*6.4f,0.5f,22.3f},{2.7f,0.5f,0.4f},0,true,0.05f); k.blocker({s*6.4f,3,22.3f},{2.7f,3,0.4f}); k.blocker({s*7.3f,3,9.5f},{3.2f,3,1}); }
  k.prop("tree_dead",{-7.2f,0,19.5f},1); k.prop("rock_a",{7.4f,0,20.2f},0.4f,0.8f); k.prop("bush",{7.6f,0,12.6f},0,1,false);
  k.marker("shrine_0",{5.4f,0,16.5f},-PI/2);
  k.marker("note_tower1",{5.6f,0,6.4f},PI*0.8f+PI/2); k.marker("note_tower2",{-6.4f,0,13},PI/2); k.marker("who_zeitnot",{1.6f,0,49.5f},PI); k.marker("chest_potion_1",{-1.9f,0,76},PI*0.9f); foe2(k,"foe_pawn_bridge_901",{1.4f,0,36},PI); foe2(k,"foe_pawn_bridge_902",{-1.4f,0,66},PI); k.marker("page_0",{-19,0,86},0.6f);
  k.bridge(CD,0,22,82,7,0,42);
  k.prop("cart",{-1.9f,0,47},0.4f); k.prop("crate_broken",{2.4f,0,58},1,1,false); k.prop("rubble",{2.6f,0,68},0,0.3f,false);
  // castle forecourt
  k.box("cobblestone",{0,-0.3f,91},{22,0.3f,9.5f}); k.box("stone_rough",{0,-23.6f,92},{24,23,11},0,false,0.5f);
  for(int s=-1;s<=1;s+=2){ k.box(CS,{s*12.9f,0.5f,81.6f},{9.1f,0.5f,0.4f},0,true,0.05f); k.blocker({s*12.9f,3,81.6f},{9.1f,3,0.4f}); k.box(CS,{s*21.7f,0.5f,91},{0.4f,0.5f,9.5f},0,true,0.05f); k.blocker({s*21.7f,3,91},{0.4f,3,9.5f});
    k.roundTower(CS,{s*9.f,-1,101.5f},4.2f,29,true); k.brazier({s*4.8f,0,97.2f},1.4f); k.prop("banner_black",{s*5.5f,6.5f,99.9f},PI,1.8f,false); k.prop("statue_king",{s*15.f,0,95},PI); }
  k.wall(CS,{-24,0,101.5f},{24,0,101.5f},22,3,{{24,6,8,false}}); k.battlements(CS,{-24,22,101.5f},{24,22,101.5f},3);
  k.marker("shrine_1",{-8.5f,0,85.5f},0); k.marker("guard_0",{-3.4f,0,95},PI); k.marker("guard_1",{3.4f,0,95},PI); k.gate("castle_gate","portcullis",{0,0,100.7f},0);
  k.box("floor_tiles",{0,-0.25f,101.65f},{3.4f,0.25f,1.25f});
  tunnel(k,{0,0,105.0f},0,4.2f,CS); k.torch({2.95f,2.6f,105},-PI/2); 
  // boss hall
  Vec3 A{0,0,145}; hall(k,A,35,35,34,CS,"chess_floor",true,true,true,0.45f,48);
  k.gate("arena_gate","gate_door",{0,0,108.6f},0); k.gate("city_gate","portcullis",{36.5f,0,145},PI/2);
  tunnel(k,{45,0,145},PI/2,14,CS); k.torch({44,2.6f,142.05f},0); k.box(CS,{53,5,145},{1,5,6}); k.marker("exit_bishop_city",{45,1.5f,145},PI/2,{3,2,3});
  k.marker("boss_rook",{0,0,162},PI); k.marker("arena_rook",A,0,{35,20,35});
  // alcove with the grand stairs behind bars
  k.box("floor_tiles",{0,-0.25f,195},{14,0.25f,12}); k.box(CS,{-13,15,194},{1,15,11}); k.box(CS,{13,15,194},{1,15,11}); k.box(CS,{0,15,206},{14,15,1});
  k.box(CS,{0,11.5f,202.5f},{12,0.5f,3},0,true,0.05f); k.torch({-11.95f,3,190},PI/2,1.6f); k.torch({11.95f,3,190},-PI/2,1.6f); k.prop("portcullis",{0,0,181.5f},0,1,false); k.blocker({0,4.5f,181.5f},{3.1f,4.5f,0.6f});
  Dynamic si; si.id="stairs_intact"; si.pos={0,0,186}; std::vector<Collider> tmp; k.stairs(si.model,tmp,"floor_tiles",{0,0,0},0,8,11.5f,14); L.dynamics.push_back(std::move(si));
  Dynamic sr; sr.id="stairs_rubble"; sr.pos={0,0,192}; ModelData rb=models::makeProp("rubble"); for(int i=0;i<7;i++) sr.model.append(rb,Mat4::translate({k.rnd(-6,6),k.rnd(-0.3f,0.5f),k.rnd(-5,6)})*Mat4::rotY(k.rnd(0,6))*Mat4::scale(k.rnd(0.9f,1.7f))); L.dynamics.push_back(std::move(sr));
  valley(k,0,90,26,-52,620); return L;
}

Level bishopCity(){
  Level L; L.id="bishop_city"; L.title="Bishop City"; Kit k(L); k.seed=1234;
  L.env.sunDir=normalize({0.62f,0.5f,-0.28f}); L.env.sunColor={1,0.86f,0.66f}; L.env.sunIntensity=4.6f; L.env.skyZenith={0.16f,0.3f,0.55f}; L.env.skyHorizon={0.8f,0.72f,0.6f}; L.env.fogColor={0.7f,0.64f,0.56f}; L.env.fogDensity=0.003f; L.env.cloudCover=0.45f;
  k.box("cobblestone",{0,-0.3f,52},{44,0.3f,58}); k.terrain("grass",-260,-160,260,340,80,[](float x,float z){ float d=std::max(std::fabs(x)-46,std::max(-8-z,z-168)); return -0.7f+smooth(d/120)*70*fbm(x*0.012f,z*0.012f)-(d<4?0.4f:0); });
  k.wall(CS,{-45,0,-5},{45,0,-5},14,3,{{45,6,8,false}}); k.battlements(CS,{-45,14,-5},{45,14,-5},3); k.wall(CS,{45,0,-3},{45,0,110},14,3); k.wall(CS,{-45,0,-3},{-45,0,110},14,3);
  k.battlements(CS,{45,14,-3},{45,14,110},3); k.battlements(CS,{-45,14,-3},{-45,14,110},3); k.prop("portcullis",{0,0,-5},0,1,false); k.blocker({0,4.5f,-5},{3.1f,4.5f,0.6f});
  for(int s=-1;s<=1;s+=2){ k.roundTower(CS,{s*7.f,-0.5f,-5},3.6f,18); k.roundTower(CS,{s*45.f,-0.5f,-5},4.5f,20); k.roundTower(CS,{s*45.f,-0.5f,52},4,19); }
  k.marker("entry",{0,0,0},0);
  houseRow(k,-10,6,37,PI/2); houseRow(k,10,6,37,-PI/2); houseRow(k,-26,4,38,-PI/2); houseRow(k,26,4,38,PI/2); houseRow(k,-38,6,90,PI/2); houseRow(k,38,6,90,-PI/2);
  clutter(k,-6,6,8,36,9);
  // market square
  k.prop("fountain",{0,0,60}); const char* st[2]={"stall_red","stall_blue"}; for(int i=0;i<4;i++){ k.prop(st[i%2],{-19,0,48+i*7.f},PI/2); if(i!=2) k.prop(st[(i+1)%2],{19,0,48+i*7.f},-PI/2); }
  k.prop("stall_knives",{19,0,62},-PI/2); k.marker("merchant_rook",{16.2f,0,62},-PI/2); k.torch({21.3f,2.2f,59.6f},-PI/2,0.5f);
  for(int i=0;i<3;i++){ k.prop("cart",{-12.f+i*10,0,43.5f},k.rnd(0,3)); k.prop("barrel",{-15.5f,0,50+i*7.f}); k.prop("crate",{15.8f,0,51.5f+i*8.f},k.rnd()); k.prop("bench",{-5.f+i*5,0,68},PI); }
  k.prop("well",{-11,0,72}); for(int s=-1;s<=1;s+=2){ k.prop("tree",{s*9.f,0,50},s,0.9f); k.prop("tree",{s*8.f,0,74},s*2,0.9f); k.brazier({s*5.5f,0,82}); }
  k.marker("shrine_0",{-4.5f,0,44},PI);
  k.marker("who_zeitnot",{3.2f,0,6},PI); k.marker("goto_catacombs",{-11,0,74},PI); k.marker("from_catacombs",{-11,0,76.5f},0); k.marker("who_asya",{-6.8f,0,40.5f},PI/2); k.marker("who_sage",{13,0,76},-PI*0.7f); k.marker("who_smith",{-15.6f,0,70},PI/2); k.marker("who_hunter",{9.5f,0,42},PI*0.9f); k.marker("note_city1",{4.6f,0,40.4f},PI); k.marker("page_8",{-30.5f,0,88},0.5f); k.marker("chest_coins70_1",{30,0,92},-0.6f); k.marker("note_city2",{-30,0,60},PI/2);
  Vec3 pw[8]={{-3,0,12},{3,0,22},{-8,0,55},{8,0,53},{-14,0,64},{11,0,70},{-2,0,78},{4,0,34}}; for(int i=0;i<8;i++) k.marker("npc_pawn_"+std::to_string(i),pw[i],k.rnd(0,6));
  Vec3 kn[4]={{7,0,64},{-7,0,46},{-12,0,80},{2,0,28}}; Vec3 bs[4]={{-6,0,66},{12,0,46},{-15.6f,0,56},{6,0,80}}; for(int i=0;i<4;i++){ k.marker("npc_knight_"+std::to_string(i),kn[i],k.rnd(0,6)); k.marker("npc_bishop_"+std::to_string(i),bs[i],k.rnd(0,6)); }
  // Bishko tower
  Vec3 A{0,0,136}; for(int s=-1;s<=1;s+=2){ k.prop("statue_king",{s*6.5f,0,92},PI); k.prop("banner_black",{s*5.2f,6.5f,109.9f},PI,1.8f,false); k.brazier({s*4.8f,0,107}); }
  k.marker("bishko_door",{0,1.5f,108},0,{3,2,1.5f}); k.marker("shrine_1",{7.5f,0,102},PI); k.wall(CS,{-45,0,111.5f},{-25,0,111.5f},14,3); k.wall(CS,{25,0,111.5f},{45,0,111.5f},14,3);
  hall(k,A,23,23,46,CD,"chess_floor",true,true,false,0.55f);
  k.gate("arena_gate","gate_door",{0,0,111.7f},0); k.gate("exit_gate","portcullis",{0,0,160.5f},0); k.marker("boss_bishop",{0,0,143},PI); k.marker("arena_bishop",A,0,{23,20,23}); k.marker("rook_drop",{0,0,136},PI);
  tunnel(k,{0,0,169},0,14,CD); k.torch({2.95f,2.6f,168},-PI/2); k.box(CD,{0,5,177},{6,5,1}); k.marker("exit_knight_queen",{0,1.5f,169},0,{3,2,3});
  return L;
}

Level knightQueen(){
  Level L; L.id="knight_queen"; L.title="Башня Коня"; Kit k(L); k.seed=991;
  L.env.sunDir=normalize({-0.6f,0.33f,-0.45f}); L.env.sunColor={0.95f,0.72f,0.6f}; L.env.sunIntensity=3.6f; L.env.skyZenith={0.1f,0.13f,0.26f}; L.env.skyHorizon={0.62f,0.45f,0.45f}; L.env.cloudCover=0.8f; L.env.fogColor={0.45f,0.38f,0.4f}; L.env.fogDensity=0.0045f; L.env.fogHeight=12; L.killY=-25;
  k.box("cobblestone",{0,-0.3f,3},{12,0.3f,11}); k.box("stone_rough",{0,-23.6f,3},{13,23,12},0,false,0.5f); k.wall(CD,{-12,0,-8},{12,0,-8},12,2.5f); for(int s=-1;s<=1;s+=2){ k.wall(CD,{s*12.f,0,-7},{s*12.f,0,13.2f},5,1.2f); k.brazier({s*4.8f,0,10}); }
  k.marker("entry",{0,0,-3},0); k.marker("shrine_0",{-6.5f,0,4},PI/2); k.prop("rubble",{8,0,-3},0,0.6f); k.prop("statue_king",{8,0,6},-PI/2);
  Vec3 A{0,0,41}; hall(k,A,25,25,40,CD,"chess_floor",true,true,false,0.25f,48); k.box("stone_rough",{0,-24,41},{29,23.4f,29},0,false,0.5f);
  k.gate("arena_gate_knight","gate_door",{0,0,14.6f},0); k.gate("gate_knight","portcullis",{0,0,67.4f},0); k.marker("boss_knight",{0,0,53},PI); k.marker("arena_knight",A,0,{25,20,25});
  // long bridge with the merchant's bastion
  k.bridge(CS,0,69,102,9,0,42); k.cylinder(CS,{0,-44,110},9.5f,11.5f,44,36,false); k.cylinder("floor_tiles",{0,-0.5f,110},11.4f,11.4f,0.5f,36);
  for(int i=0;i<36;i++){ float a=2*PI*i/36; Vec3 d=yawDir(a); if(std::fabs(d.x*11)<4.6f) continue; k.box(CS,Vec3{0,0.5f,110}+d*11.1f,{0.98f,0.5f,0.3f},a,true,0.05f); k.blocker(Vec3{0,3,110}+d*11.1f,{1,3,0.3f},a); }
  k.prop("stall_blue",{7.2f,0,110},-PI/2); k.marker("merchant_bishop",{4.6f,0,110},-PI/2); k.marker("who_gambit",{-3.5f,0,103},PI*0.2f); k.marker("note_bridge1",{3.4f,0,73},-PI/2); k.marker("page_5",{8.2f,0,-5},-0.5f); k.marker("note_bridge2",{3.4f,0,228},-PI/2); k.marker("chest_coins110_1",{-3.2f,0,150},PI); k.brazier({5.5f,0,104.5f}); k.prop("banner_white",{7.4f,1.2f,114.8f},-PI*0.75f,1,false); k.prop("chest",{6.6f,0,113.6f},-2.2f); k.marker("shrine_1",{-7,0,110},PI/2);
  k.bridge(CS,0,118,156,9,0,42); k.marker("guard_0",{-2,0,86},PI); k.marker("guard_1",{2,0,92},PI); k.marker("guard_2",{-2.4f,0,134},PI); k.marker("guard_3",{2.4f,0,140},PI); foe2(k,"foe_bishop_span_903",{0,0,147},PI); foe2(k,"foe_knight_span_904",{0,0,128},PI);
  for(float z:{76.f,96.f,126.f,146.f}) for(int s=-1;s<=1;s+=2){ k.prop("lamp_post",{s*3.9f,0,z},0,1); PointLight l; l.pos={s*3.9f,3.4f,z}; l.color={1,0.7f,0.4f}; l.intensity=20; l.radius=14; L.lights.push_back(l); }
  k.box("floor_tiles",{0,-0.3f,157.5f},{6,0.3f,3}); Vec3 B{0,0,189}; hall(k,B,28,28,42,CS,"chess_floor",true,true,false,0.35f,48); k.box("stone_rough",{0,-24,189},{32,23.4f,32},0,false,0.5f);
  k.gate("arena_gate_queen","gate_door",{0,0,159.6f},0); k.gate("gate_queen","portcullis",{0,0,218.5f},0); k.marker("boss_queen",{0,0,203},PI); k.marker("arena_queen",B,0,{28,20,28});
  k.box("floor_tiles",{0,-0.3f,221},{6,0.3f,2.5f}); k.bridge(CS,0,222,268,9,0,42); k.marker("shrine_2",{-3,0,226},PI/2); k.marker("exit_king_city",{0,1.5f,262},0,{4,2,2}); k.box("floor_tiles",{0,-0.3f,269.5f},{6,0.3f,1.5f}); k.wall(CS,{-18,0,269.5f},{18,0,269.5f},22,3,{{18,6,8,false}}); k.battlements(CS,{-18,22,269.5f},{18,22,269.5f},3); k.prop("portcullis",{0,0,269.5f},0,1,false); k.blocker({0,4.5f,269.5f},{3.1f,4.5f,0.6f});
  for(int s=-1;s<=1;s+=2) k.roundTower(CS,{s*9.f,-2,269.5f},4,30);
  for(int s=-1;s<=1;s+=2) for(float e:{155.8f,221.6f}){ k.box(CS,{s*5.7f,0.5f,e},{0.3f,0.5f,1.9f},0,true,0.05f); k.blocker({s*5.7f,3,e},{0.3f,3,1.9f});
    float f=e<200?154.7f:223.3f; k.box(CS,{s*5.2f,0.5f,f},{0.8f,0.5f,0.3f},0,true,0.05f); k.blocker({s*5.2f,3,f},{0.8f,3,0.3f}); }
  valley(k,0,130,42,-52,700); return L;
}

Level kingCity(){
  Level L; L.id="king_city"; L.title="King City"; Kit k(L); k.seed=4321;
  L.env.sunDir=normalize({-0.7f,0.3f,0.25f}); L.env.sunColor={1,0.55f,0.32f}; L.env.sunIntensity=4.8f; L.env.skyZenith={0.15f,0.17f,0.3f}; L.env.skyHorizon={0.9f,0.55f,0.36f}; L.env.fogColor={0.6f,0.42f,0.34f}; L.env.fogDensity=0.0032f; L.env.cloudCover=0.6f;
  k.box("floor_tiles",{0,-0.3f,55},{52,0.3f,62}); k.terrain("grass",-280,-160,280,380,80,[](float x,float z){ float d=std::max(std::fabs(x)-54,std::max(-8-z,z-215)); return -0.7f+smooth(d/120)*80*fbm(x*0.012f+3,z*0.012f)-(d<4?0.4f:0); });
  k.wall(CS,{-53,0,-6},{53,0,-6},18,3,{{53,6,8,false}}); k.battlements(CS,{-53,18,-6},{53,18,-6},3); k.wall(CS,{53,0,-4},{53,0,117},18,3); k.wall(CS,{-53,0,-4},{-53,0,117},18,3); k.battlements(CS,{53,18,-4},{53,18,117},3); k.battlements(CS,{-53,18,-4},{-53,18,117},3); k.prop("portcullis",{0,0,-6},0,1,false); k.blocker({0,4.5f,-6},{3.1f,4.5f,0.6f});
  for(int s=-1;s<=1;s+=2){ k.roundTower(CS,{s*8.f,-0.5f,-6},4,24); k.roundTower(CS,{s*53.f,-0.5f,-6},5,25); k.roundTower(CS,{s*53.f,-0.5f,55},5,25); }
  k.marker("entry",{0,0,0},0); k.marker("shrine_0",{-5.5f,0,5},PI/2);
  k.marker("who_zeitnot",{4,0,8},PI); k.marker("who_tura",{-19,0,69.5f},PI/2+0.6f); k.marker("who_archivist",{17,0,46},-PI*0.8f); k.marker("who_general",{17,0,72},-PI*0.6f); k.marker("who_baker",{-17,0,46.5f},PI*0.8f); k.marker("who_whitebishop",{12.5f,0,100},-PI/2); k.marker("goto_colosseum",{38,0,72},-PI/2); k.marker("from_colosseum",{35,0,72},-PI/2); k.marker("goto_clock",{-38,0,72},PI/2); k.marker("from_clock",{-35,0,72},PI/2); k.marker("note_king1",{4.6f,0,41},PI); k.marker("note_king2",{-13,0,92},PI/2); k.marker("item_book_1",{33,0,100},0); k.marker("item_book_2",{-33.5f,0,42},0); k.marker("item_book_3",{22,0,10},0); k.marker("chest_coins200_1",{-22,0,9},0.8f);
  for(int s=-1;s<=1;s+=2){ Vec3 g{s*40.f,0,72}; for(int q=-1;q<=1;q+=2) k.box(CS,g+Vec3{0,3.4f,q*3.f},{1,3.4f,0.9f},0,true,0.12f); k.box(CS,g+Vec3{0,7.2f,0},{1.2f,0.7f,4.4f},0,false,0.12f); k.box("wood",g+Vec3{s*0.3f,3.2f,0},{0.2f,3.2f,2.2f},0,true); k.torch(g+Vec3{-s*1.02f,3,3},-s*PI/2,1.3f); k.torch(g+Vec3{-s*1.02f,3,-3},-s*PI/2,1.3f); }
  houseRow(k,-14,12,36,PI/2); houseRow(k,14,12,36,-PI/2); houseRow(k,-30,4,38,-PI/2); houseRow(k,30,4,38,PI/2); for(int q=-1;q<=1;q+=2){ houseRow(k,q*45.f,6,62,-q*PI/2); houseRow(k,q*45.f,82,104,-q*PI/2); }
  for(int i=0;i<3;i++) for(int s=-1;s<=1;s+=2){ k.prop("banner_black",{s*8.6f,2.2f,13+i*7.6f},-s*PI/2,1,false); k.prop("bench",{s*7.f,0,16+i*7.6f},-s*PI/2); }
  k.prop("fountain",{0,0,60},0,1.25f); const char* st[3]={"stall_red","stall_blue","stall_knives"}; for(int i=0;i<4;i++){ k.prop(st[i%2],{-24,0,48+i*7.f},PI/2); if(i!=1) k.prop(st[(i+1)%2],{24,0,48+i*7.f},-PI/2); }
  k.prop(st[2],{24,0,55},-PI/2); k.marker("merchant_pawn",{21.4f,0,55},-PI/2); clutter(k,-20,20,46,74,10);
  for(int s=-1;s<=1;s+=2){ k.prop("tree",{s*11.f,0,50},s,1); k.prop("tree",{s*11.f,0,70},s*2,1); k.prop("statue_king",{s*10.f,0,84},-s*PI/2,1.3f); k.prop("statue_king",{s*10.f,0,96},-s*PI/2,1.3f); k.brazier({s*7.f,0,90},1.4f); k.brazier({s*5.f,0,113},1.6f); k.prop("banner_black",{s*5.6f,7,116.9f},PI,2.1f,false); }
  Vec3 pw[8]={{-3,0,14},{4,0,24},{-9,0,56},{8,0,53},{-17,0,64},{13,0,66},{-4,0,74},{3,0,36}}; for(int i=0;i<8;i++) k.marker("npc_pawn_"+std::to_string(i),pw[i],k.rnd(0,6));
  Vec3 kn[4]={{9,0,64},{-7,0,46},{-15,0,76},{2,0,30}}; Vec3 bs[4]={{-8,0,68},{15,0,46},{-19,0,53},{7,0,76}}; for(int i=0;i<4;i++){ k.marker("npc_knight_"+std::to_string(i),kn[i],k.rnd(0,6)); k.marker("npc_bishop_"+std::to_string(i),bs[i],k.rnd(0,6)); }
  k.marker("shrine_1",{-7.5f,0,80},PI/2); Vec3 g[4]={{-4,0,103},{4,0,103},{-3,0,109},{3,0,109}}; for(int i=0;i<4;i++) k.marker("guard_"+std::to_string(i),g[i],PI);
  // the King's castle
  k.wall(CS,{-53,0,118.5f},{-39,0,118.5f},18,3); k.wall(CS,{39,0,118.5f},{53,0,118.5f},18,3); Vec3 A{0,0,155}; k.gate("castle_gate","gate_door",{0,0,117.2f},0); 
  hall(k,A,35,35,46,CS,"chess_floor",true,false,false,0.6f); k.gate("arena_gate","portcullis",{0,0,119.2f},0);
  k.marker("boss_king",{0,0,175},PI); k.marker("arena_king",A,0,{35,20,35}); k.prop("throne",{0,0,188.2f},PI,2.2f,false); for(int s=-1;s<=1;s+=2) k.prop("statue_king",{s*12.f,0,188},PI,1.8f,false);
  // keep silhouettes behind the hall
  k.roundTower(CS,{0,0,206},9,82); for(int s=-1;s<=1;s+=2){ k.roundTower(CS,{s*20.f,0,203},6,66); k.roundTower(CS,{s*42.f,0,160},5,58); }
  return L;
}

Level menu(){
  Level L; L.id="menu"; L.title="Меню"; Kit k(L); k.seed=55;
  L.env.sunDir=normalize({-0.85f,0.30f,0.12f}); L.env.sunColor={1,0.66f,0.38f}; L.env.sunIntensity=5.2f; L.env.skyZenith={0.12f,0.2f,0.42f}; L.env.skyHorizon={1.0f,0.6f,0.34f}; L.env.fogColor={0.86f,0.56f,0.38f}; L.env.fogDensity=0.0008f; L.env.fogHeight=400; L.env.cloudCover=0.55f;
  // balcony of a ruined tower high above the kingdom
  k.cylinder(CD,{0,-60,0},7.5f,6.2f,59.6f,40,false); k.cylinder("floor_tiles",{0,-0.4f,0},6.4f,6.4f,0.4f,40);
  for(int i=0;i<18;i++){ float a=2*PI*i/18; if(i<4||i>15) continue; float h=0.45f+0.35f*k.rnd(); k.box(CD,yawDir(a)*5.9f+Vec3{0,h,0},{0.8f,h,0.35f},a,true,0.07f); }
  k.prop("rubble",{-4.4f,0,1.2f},0.4f,0.35f,false); k.prop("brazier",{-2.9f,0,4.5f}); PointLight l; l.pos={-2.9f,1.9f,4.5f}; l.intensity=30; l.radius=14; L.lights.push_back(l);
  k.marker("menu_pawn",{0,0,3.6f},-0.1f); k.marker("menu_cam",{-1.35f,2.25f,0.15f},0); k.marker("menu_cam_target",{1.6f,0.75f,8.5f},0);
  // kingdom
  auto ground=[](float x,float z){ float r=std::sqrt(x*x+(z-170)*(z-170)); float river=std::exp(-std::pow((x+95+22*std::sin(z*0.018f))/11.f,2.f)); return -58+12*fbm(x*0.012f,z*0.012f)*smooth((r-70)/60)+smooth((r-190)/170)*(60+130*fbm(x*0.007f+2,z*0.007f+8))-river*7; };
  k.terrain("grass",-420,-120,420,620,150,ground); k.terrain("stone_rough",-420,-120,420,620,150,[&](float x,float z){ float e=3,s=std::fabs(ground(x+e,z)-ground(x-e,z))+std::fabs(ground(x,z+e)-ground(x,z-e)); return ground(x,z)-2.4f+clampf(s*0.6f-0.9f,0,5); });
  k.box("water",{-95,-56.5f,200},{60,0.1f,330},0,false);
  Vec3 C{4,-57,170}; auto sq=[&](float r,float h,float tr){ for(int i=0;i<4;i++){ float a=PI/4+i*PI/2,b=a+PI/2; Vec3 p=C+yawDir(a)*r,q=C+yawDir(b)*r; k.wall(CS,p,q,h,3); k.battlements(CS,p+Vec3{0,h,0},q+Vec3{0,h,0},3); k.roundTower(CS,p,tr,h*1.75f); Vec3 m=(p+q)*0.5f; k.roundTower(CS,m,tr*0.7f,h*1.35f); } };
  sq(72,14,5); sq(38,24,5.5f); k.box(CS,C+Vec3{0,20,0},{15,20,15},PI/4,false); k.roundTower(CS,C+Vec3{0,0,0},9,72); for(int i=0;i<4;i++) k.roundTower(CS,C+yawDir(i*PI/2)*19,4.5f,52+6*(i%2));
  const char* hs[3]={"house_a","house_b","house_c"}; for(int i=0;i<64;i++){ float a=k.rnd(0,6.28f),r=k.rnd(43,64); Vec3 p=C+yawDir(a)*r; if(std::fabs(std::sin(2*a))>0.93f&&r>55) continue; p.y=ground(p.x,p.z); k.prop(hs[i%3],p,k.rnd(0,6.28f),k.rnd(0.9f,1.3f),false); }
  for(int i=0;i<4;i++){ Vec3 p{-120.f+i*85,0,110+60.f*(i%2)+i*40}; if(length(p-Vec3{4,0,170})<90) p.x-=130; p.y=ground(p.x,p.z)-1; k.roundTower(CD,p,5,36+i*4.f); }
  for(int i=0;i<130;i++){ float x=k.rnd(-180,200),z=k.rnd(40,330); if(lengthXZ(Vec3{x,0,z}-C)<82||std::fabs(x+95+22*std::sin(z*0.018f))<20) continue; k.prop("tree",{x,ground(x,z)-0.3f,z},k.rnd(0,6),k.rnd(1.1f,2.0f),false); }
  return L;
}
}
bool buildStory(const std::string& id,Level& out);
Level build(const std::string& id){
  { Level s; if(buildStory(id,s)) return s; }
  if(id=="menu") return menu();
  if(id=="bishop_city") return bishopCity();
  if(id=="knight_queen") return knightQueen();
  if(id=="king_city") return kingCity();
  return tower();
}
}
