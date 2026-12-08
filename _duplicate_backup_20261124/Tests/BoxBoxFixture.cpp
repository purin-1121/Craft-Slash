#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
namespace SimpleMath {
struct Vector3 {
 float x=0,y=0,z=0;
 Vector3()=default;
 Vector3(float a,float b,float c):x(a),y(b),z(c){}
 Vector3 operator+(Vector3 b) const {return {x+b.x,y+b.y,z+b.z};}
 Vector3 operator-() const {return {-x,-y,-z};}
};
Vector3 operator*(float k,Vector3 v){return {k*v.x,k*v.y,k*v.z};}
}
using SimpleMath::Vector3;
struct BoxCollider {
 Vector3 pos,size,offset;
 Vector3 GetPos() const {return pos;}
 Vector3 GetSize() const {return size;}
 Vector3 GetPosOffset() const {return offset;}
};
struct CollisionInfo {bool is=false; Vector3 normal,push;};
namespace NarrowPhase {
CollisionInfo IsColliding(BoxCollider&,BoxCollider&);
CollisionInfo ReverseCollisionInfo(CollisionInfo);
}
// PRODUCTION_FUNCTIONS
void check(bool ok){if(!ok){std::cerr<<"Box regression failed\n";std::exit(1);}}
int main(){
 for(int axis=0;axis<3;++axis) for(int sign : {-1,1}) {
  BoxCollider b{{0,0,0},{10,10,10},{0,0,0}};
  BoxCollider a{{4,4,4},{2,2,2},{13,-7,21}};
  float* position=axis==0?&a.pos.x:axis==1?&a.pos.y:&a.pos.z;
  for(bool contained : {false,true}) {
   *position=sign>0?(contained?8.f:9.f):(contained?0.f:-1.f);
   auto i=NarrowPhase::IsColliding(a,b);
   const float n=axis==0?i.normal.x:axis==1?i.normal.y:i.normal.z;
   const float p=axis==0?i.push.x:axis==1?i.push.y:i.push.z;
   check(i.is && n==sign);
   check(std::abs(p-sign*((contained?2.f:1.f)-.005f)*.8f)<1e-5f);
   auto reverse=NarrowPhase::IsColliding(b,a);
   check(std::abs(reverse.push.x+i.push.x)+std::abs(reverse.push.y+i.push.y)+std::abs(reverse.push.z+i.push.z)<1e-5f);
  }
  *position=sign>0?11.f:-3.f;
  check(!NarrowPhase::IsColliding(a,b).is);
 }
 std::cout<<"Box/Box: XYZ +/- overlap, containment, offsets, reverse order and separation passed\n";
}