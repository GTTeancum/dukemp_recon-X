#include <initializer_list>
#include <cmath>
#include <cstdio>
#include <cstdint>
struct vec3_t {
 float x[3];vec3_t():x{}{} vec3_t(float a,float b,float c):x{a,b,c}{}
 vec3_t operator-(const vec3_t&b)const{return {x[0]-b.x[0],x[1]-b.x[1],x[2]-b.x[2]};}
 vec3_t operator+(const vec3_t&b)const{return {x[0]+b.x[0],x[1]+b.x[1],x[2]+b.x[2]};}
 vec3_t operator*(float f)const{return {x[0]*f,x[1]*f,x[2]*f};}
 float operator^(const vec3_t&b)const{return x[0]*b.x[0]+x[1]*b.x[1]+x[2]*b.x[2];}
 float length()const{return std::sqrt((*this)^(*this));}
 void normalize(){float f=length();if(f>0)*this*=1.0f/f;}
 void operator*=(float f){x[0]*=f;x[1]*=f;x[2]*=f;}
};
struct game_module_t {void apply_camera_spring(vec3_t*,const vec3_t&,const vec3_t&,const vec3_t&,float,float,float,float);};
