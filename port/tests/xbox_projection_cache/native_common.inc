#include <stdint.h>
#include <string.h>
struct rect_t { float l,r,t,b; };
struct matrix_t { float data[16]; };
struct projection_t { float z_near,z_far,fov; };
struct projection_input_t { rect_t workspace; projection_t projection; int depth; float xedge,yedge; };
typedef char projection_fixture_layout[(sizeof(rect_t)==16&&sizeof(matrix_t)==64&&sizeof(projection_input_t)==40)?1:-1];
