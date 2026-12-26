#pragma once
// Chess Engine math: column-major, right-handed, Y up. Units: metres. Yaw 0 faces +Z; yaw is CCW about +Y.
#include <cmath>
#include <algorithm>
namespace ce {
constexpr float PI = 3.14159265358979f;
struct Vec2 { float x=0,y=0; };
inline Vec2 operator+(Vec2 a,Vec2 b){return{a.x+b.x,a.y+b.y};}
inline Vec2 operator-(Vec2 a,Vec2 b){return{a.x-b.x,a.y-b.y};}
inline Vec2 operator*(Vec2 a,float s){return{a.x*s,a.y*s};}
struct Vec3 { float x=0,y=0,z=0;
  Vec3& operator+=(Vec3 b){x+=b.x;y+=b.y;z+=b.z;return*this;}
  Vec3& operator-=(Vec3 b){x-=b.x;y-=b.y;z-=b.z;return*this;}
  Vec3& operator*=(float s){x*=s;y*=s;z*=s;return*this;} };
inline Vec3 operator+(Vec3 a,Vec3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 operator-(Vec3 a,Vec3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 operator-(Vec3 a){return{-a.x,-a.y,-a.z};}
inline Vec3 operator*(Vec3 a,float s){return{a.x*s,a.y*s,a.z*s};}
inline Vec3 operator*(float s,Vec3 a){return a*s;}
inline Vec3 operator*(Vec3 a,Vec3 b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
inline Vec3 operator/(Vec3 a,float s){return a*(1.f/s);}
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(Vec3 a){return std::sqrt(dot(a,a));}
inline Vec3 normalize(Vec3 a){float l=length(a);return l>1e-8f?a*(1.f/l):Vec3{0,0,0};}
inline float lengthXZ(Vec3 a){return std::sqrt(a.x*a.x+a.z*a.z);}
struct Vec4 { float x=0,y=0,z=0,w=0; };
inline float clampf(float v,float a,float b){return v<a?a:(v>b?b:v);}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline Vec3 lerp(Vec3 a,Vec3 b,float t){return a+(b-a)*t;}
inline float smooth(float t){t=clampf(t,0,1);return t*t*(3-2*t);}
inline float radians(float d){return d*PI/180.f;}
inline float wrapAngle(float a){while(a>PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}
inline Vec3 yawDir(float yaw){return{std::sin(yaw),0,std::cos(yaw)};}      // forward vector of a yaw
inline float dirYaw(Vec3 d){return std::atan2(d.x,d.z);}
struct Mat4 { float m[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
  static Mat4 translate(Vec3 t){Mat4 r;r.m[12]=t.x;r.m[13]=t.y;r.m[14]=t.z;return r;}
  static Mat4 scale(Vec3 s){Mat4 r;r.m[0]=s.x;r.m[5]=s.y;r.m[10]=s.z;return r;}
  static Mat4 scale(float s){return scale(Vec3{s,s,s});}
  static Mat4 rotX(float a){Mat4 r;float c=std::cos(a),s=std::sin(a);r.m[5]=c;r.m[6]=s;r.m[9]=-s;r.m[10]=c;return r;}
  static Mat4 rotY(float a){Mat4 r;float c=std::cos(a),s=std::sin(a);r.m[0]=c;r.m[2]=-s;r.m[8]=s;r.m[10]=c;return r;}
  static Mat4 rotZ(float a){Mat4 r;float c=std::cos(a),s=std::sin(a);r.m[0]=c;r.m[1]=s;r.m[4]=-s;r.m[5]=c;return r;}
  static Mat4 perspective(float fovy,float asp,float n,float f){Mat4 r;float t=1/std::tan(fovy/2);
    r.m[0]=t/asp;r.m[5]=t;r.m[10]=(f+n)/(n-f);r.m[11]=-1;r.m[14]=2*f*n/(n-f);r.m[15]=0;return r;}
  static Mat4 ortho(float l,float R,float b,float t,float n,float f){Mat4 r;r.m[0]=2/(R-l);r.m[5]=2/(t-b);r.m[10]=-2/(f-n);
    r.m[12]=-(R+l)/(R-l);r.m[13]=-(t+b)/(t-b);r.m[14]=-(f+n)/(f-n);return r;}
  static Mat4 lookAt(Vec3 e,Vec3 c,Vec3 up){Vec3 f=normalize(c-e),s=normalize(cross(f,up)),u=cross(s,f);Mat4 r;
    r.m[0]=s.x;r.m[4]=s.y;r.m[8]=s.z;r.m[1]=u.x;r.m[5]=u.y;r.m[9]=u.z;r.m[2]=-f.x;r.m[6]=-f.y;r.m[10]=-f.z;
    r.m[12]=-dot(s,e);r.m[13]=-dot(u,e);r.m[14]=dot(f,e);return r;} };
inline Mat4 operator*(const Mat4&a,const Mat4&b){Mat4 r;for(int c=0;c<4;c++)for(int i=0;i<4;i++){float s=0;for(int k=0;k<4;k++)s+=a.m[k*4+i]*b.m[c*4+k];r.m[c*4+i]=s;}return r;}
inline Vec4 operator*(const Mat4&a,Vec4 v){return{a.m[0]*v.x+a.m[4]*v.y+a.m[8]*v.z+a.m[12]*v.w,a.m[1]*v.x+a.m[5]*v.y+a.m[9]*v.z+a.m[13]*v.w,
  a.m[2]*v.x+a.m[6]*v.y+a.m[10]*v.z+a.m[14]*v.w,a.m[3]*v.x+a.m[7]*v.y+a.m[11]*v.z+a.m[15]*v.w};}
inline Vec3 mulPoint(const Mat4&a,Vec3 p){Vec4 r=a*Vec4{p.x,p.y,p.z,1};return{r.x,r.y,r.z};}
inline Vec3 mulDir(const Mat4&a,Vec3 p){Vec4 r=a*Vec4{p.x,p.y,p.z,0};return{r.x,r.y,r.z};}
inline Mat4 inverse(const Mat4&A){const float*m=A.m;Mat4 R;float inv[16];
  inv[0]=m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
  inv[4]=-m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
  inv[8]=m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
  inv[12]=-m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
  inv[1]=-m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
  inv[5]=m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
  inv[9]=-m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9];
  inv[13]=m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
  inv[2]=m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
  inv[6]=-m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
  inv[10]=m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
  inv[14]=-m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
  inv[3]=-m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
  inv[7]=m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
  inv[11]=-m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5];
  inv[15]=m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
  float d=m[0]*inv[0]+m[1]*inv[4]+m[2]*inv[8]+m[3]*inv[12];if(std::fabs(d)<1e-20f)return R;d=1/d;for(int i=0;i<16;i++)R.m[i]=inv[i]*d;return R;}
}
