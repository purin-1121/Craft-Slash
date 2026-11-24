// The test runner inserts the production Capsule/Box function before main.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
namespace SimpleMath {
struct Vector3 {
    float x = 0, y = 0, z = 0;
    Vector3() = default;
    Vector3(float a, float b, float c) : x(a), y(b), z(c) {}
    Vector3 operator+(Vector3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vector3 operator-(Vector3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vector3 operator-() const { return {-x,-y,-z}; }
    Vector3 operator*(float k) const { return {x*k,y*k,z*k}; }
    Vector3 operator/(float k) const { return *this * (1/k); }
    float Length() const { return std::sqrt(x*x+y*y+z*z); }
    static const Vector3 Up, Down, Right, Left;
};
const Vector3 Vector3::Up{0,1,0}, Vector3::Down{0,-1,0};
const Vector3 Vector3::Right{1,0,0}, Vector3::Left{-1,0,0};
Vector3 operator*(float k, Vector3 v) { return v*k; }
}
using SimpleMath::Vector3;
namespace MathLib { float Clamp(float x,float lo,float hi) { return std::clamp(x,lo,hi); } }
struct CapsuleCollider {
    Vector3 a,b; float radius;
    Vector3 GetSegmentStart() const { return a; }
    Vector3 GetSegmentEnd() const { return b; }
    float GetRadius() const { return radius; }
};
struct BoxCollider {
    Vector3 pos,size;
    Vector3 GetPos() const { return pos; }
    Vector3 GetSize() const { return size; }
    Vector3 GetPosOffset() const { return {7,-11,19}; }
};
struct CollisionInfo { bool is=false; Vector3 normal,push; };
struct SphereCollider { Vector3 pos; float radius; Vector3 GetCenter() const {return pos;} Vector3 GetPosOffset() const {return {3,5,7};} float GetRadius() const {return radius;} };
namespace NarrowPhase {
CollisionInfo IsColliding(BoxCollider&, SphereCollider&);
CollisionInfo IsColliding(CapsuleCollider&, BoxCollider&);
CollisionInfo ReverseCollisionInfo(CollisionInfo);
}

// PRODUCTION_FUNCTIONS
void check(bool ok,const char* msg){if(!ok){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){
 BoxCollider box{{0,0,0},{10,10,10}};
 for(int axis=0;axis<3;++axis) for(int sign : {-1,1}) {
  for(bool inside : {false,true}) {
   SphereCollider sphere{{5,5,5},.2f};
   float* c=axis==0?&sphere.pos.x:axis==1?&sphere.pos.y:&sphere.pos.z;
   *c=sign>0?(inside?9.9f:10.1f):(inside?.1f:-.1f);
   auto info=NarrowPhase::IsColliding(box,sphere);
   auto sphereInfo=NarrowPhase::ReverseCollisionInfo(info);
   const float n=axis==0?sphereInfo.normal.x:axis==1?sphereInfo.normal.y:sphereInfo.normal.z;
   check(info.is && n==sign,"Sphere is pushed into box");
   check(std::abs(sphereInfo.push.Length()-(inside?.3f:.1f))<1e-5f,"Incorrect depth");
   sphere.pos=sphere.pos+sphereInfo.push;
   auto after=NarrowPhase::IsColliding(box,sphere);
   check(!after.is || after.push.Length()<1e-5f,"Correction leaves penetration");
   // Both colliders moving must also resolve relative penetration.
   sphere.pos=sphere.pos-sphereInfo.push;
   BoxCollider movingBox=box;
   movingBox.pos=movingBox.pos+info.push*.5f;
   sphere.pos=sphere.pos+sphereInfo.push*.5f;
   after=NarrowPhase::IsColliding(movingBox,sphere);
   check(!after.is || after.push.Length()<1e-5f,"Split correction leaves penetration");
  }
  for(float radius : {.2f,2.f}) {
   SphereCollider sphere{{5,5,5},radius};
   float* c=axis==0?&sphere.pos.x:axis==1?&sphere.pos.y:&sphere.pos.z;
   *c=sign>0?10+radius*.75f:-radius*.75f;
   check(NarrowPhase::IsColliding(box,sphere).is,"Radius versus squared-radius regression");
   *c=sign>0?10+radius*1.25f:-radius*1.25f;
   check(!NarrowPhase::IsColliding(box,sphere).is,"False contact outside radius");
  }
 }
 std::cout<<"Box/Sphere: six faces, inside/outside, offsets, split correction and radii passed\n";
}