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
};
struct CollisionInfo { bool is=false; Vector3 normal,push; };
namespace NarrowPhase {
CollisionInfo IsColliding(CapsuleCollider&, BoxCollider&);
CollisionInfo ReverseCollisionInfo(CollisionInfo);
}

// PRODUCTION_FUNCTIONS

// Independent reference: minimize the convex distance with ternary search.
double referenceDistance(const CapsuleCollider& c,const BoxCollider& b) {
    auto distance=[&](double t) {
        double sum=0;
        const float a[]={c.a.x,c.a.y,c.a.z}, z[]={c.b.x,c.b.y,c.b.z};
        const float lo[]={b.pos.x,b.pos.y,b.pos.z};
        const float size[]={b.size.x,b.size.y,b.size.z};
        for(int j=0;j<3;++j) {
            double p=a[j]+t*(static_cast<double>(z[j])-a[j]);
            double d=p-std::clamp(p,static_cast<double>(lo[j]),static_cast<double>(lo[j]+size[j]));
            sum+=d*d;
        }
        return sum;
    };
    double lo=0,hi=1;
    for(int i=0;i<120;++i) {
        double l=(2*lo+hi)/3,r=(lo+2*hi)/3;
        if(distance(l)<distance(r)) hi=r; else lo=l;
    }
    return std::sqrt(std::min({distance(0),distance(1),distance((lo+hi)/2)}));
}
void check(bool condition,const char* message) {
    if(!condition) { std::cerr<<message<<'\n'; std::exit(1); }
}
void verify(CapsuleCollider c,BoxCollider box) {
    auto info=NarrowPhase::IsColliding(c,box);
    double distance=referenceDistance(c,box);
    if(std::abs(distance-c.radius)>1e-4)
        check(info.is==(distance<c.radius),"Collision disagrees with independent distance");
    if(!info.is) return;
    check(std::isfinite(info.push.Length()),"Non-finite correction");
    check(std::abs(info.normal.Length()-1)<1e-4,"Normal is not unit length");
    c.a=c.a+info.push; c.b=c.b+info.push;
    check(referenceDistance(c,box)>=c.radius-2e-4,"Correction left penetration");
    auto reversed=NarrowPhase::ReverseCollisionInfo(info);
    check((reversed.push+info.push).Length()<1e-5,"Reversed push is incorrect");
    check((reversed.normal+info.normal).Length()<1e-5,"Reversed normal is incorrect");
}
int main() {
    BoxCollider box{{0,0,0},{10,10,10}};
    const Vector3 centers[]={{5,9,5},{5,1,5},{9,5,5},{1,5,5},{5,5,9},{5,5,1}};
    const Vector3 normals[]={{0,1,0},{0,-1,0},{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}};
    for(int i=0;i<6;++i) {
        CapsuleCollider c{centers[i],centers[i],.5f};
        auto info=NarrowPhase::IsColliding(c,box);
        check((info.normal-normals[i]).Length()<1e-5,"Wrong internal escape face");
        check(std::abs(info.push.Length()-1.5f)<1e-5,"Wrong internal escape depth");
        verify(c,box);
    }
    verify({{10.5f,2,5},{10.5f,8,5},1},box); // Side
    verify({{10.5f,2,10.5f},{10.5f,8,10.5f},1},box); // Corner
    verify({{-5,-5,-5},{15,15,15},.5f},box); // Crossing core
    verify({{2,12,5},{8,12,5},.5f},box); // No contact
    verify({{11,2,5},{11,8,5},1},box); // Tangency
    verify({{5,5,5},{5,5,5},0},box); // Degenerate capsule
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> position(-15,15), size(.1f,10), radius(.01f,3);
    for(int i=0;i<3000;++i) {
        CapsuleCollider c{{position(rng),position(rng),position(rng)},
                          {position(rng),position(rng),position(rng)},radius(rng)};
        BoxCollider b{{position(rng),position(rng),position(rng)},{size(rng),size(rng),size(rng)}};
        verify(c,b);
        std::swap(c.a,c.b); verify(c,b);
    }
    std::cout<<"PASS: six internal faces, side, corner, crossing, tangency, degenerate, and 6000 randomized cases\n";
}
