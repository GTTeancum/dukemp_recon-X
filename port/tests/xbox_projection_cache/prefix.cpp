#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fenv.h>
#include <errno.h>
struct rect_t { float l,r,t,b; };
struct matrix_t { float data[16]; };
struct projection_t { float z_near,z_far,fov; };
static projection_t root_projection;
static projection_t *projection=&root_projection;
static rect_t workspace;
static int depth=1;
static float xedge=1.0f,yedge=1.0f;
static unsigned long workspace_calls,baseline_tans,candidate_tans,checks,cases,hits,misses;
static void port_edges(float *x,float *y){*x=xedge;*y=yedge;}
#define DEG2RAD(a) ((a)*0.01745329251994f)
static double baseline_tan(double x){++baseline_tans;return ::tan(x);}
static double candidate_tan(double x){++candidate_tans;return ::tan(x);}
struct fp_observation {uint16_t cw,sw;uint32_t mx;};
static fp_observation fp_now(){fp_observation f;__asm__ volatile("fnstcw %0\n\tfnstsw %1\n\tstmxcsr %2":"=m"(f.cw),"=m"(f.sw),"=m"(f.mx)::"memory");return f;}
static float fb(uint32_t u){float v;__builtin_memcpy(&v,&u,4);return v;}
static uint32_t bits(float v){uint32_t u;__builtin_memcpy(&u,&v,4);return u;}
