#include <math.h>
#ifndef DUKEMP_PROJECTION_NATIVE_CALC
#error fixture owner macro required
#endif
static projection_t root_projection;
static projection_t *projection=&root_projection;
static rect_t workspace;
static int depth=1;
static float xedge=1.0f,yedge=1.0f;
static void port_edges(float *x,float *y){*x=xedge;*y=yedge;}
#define DEG2RAD(a) ((a)*0.01745329251994f)
extern "C" void DUKEMP_PROJECTION_NATIVE_SET(const projection_input_t *p){
    workspace=p->workspace;root_projection=p->projection;depth=p->depth;xedge=p->xedge;yedge=p->yedge;
}
