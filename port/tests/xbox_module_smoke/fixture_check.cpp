#include "port.h"
extern void *GetProcAddress(HINSTANCE__*,const char*);
extern "C" { volatile unsigned fixture_trace=0,fixture_seen=0; volatile unsigned fixture_receipt[8]={0}; }
extern "C" int fixture_check(){
 fixture_receipt[0]=fixture_trace;if(fixture_trace||fixture_seen)return 1;
 HINSTANCE__*d=port_open_module("duke/sys/duke_base");fixture_receipt[1]=fixture_trace;fixture_receipt[2]=fixture_seen;
 if(!d||fixture_trace!=1234u||fixture_seen!=17u)return 2;
 HINSTANCE__*p=port_open_module("sys/pmd");if(!p||p==d)return 3;
 typedef int(*Reg)();Reg a=(Reg)GetProcAddress(p,"DLL_register"),b=(Reg)GetProcAddress(d,"DLL_register");if(!a||!b||a==b)return 4;
 fixture_receipt[3]=a();fixture_receipt[4]=b();if(fixture_receipt[3]!=101u||fixture_receipt[4]!=202u)return 5;
 if(port_open_module("sys/pmd")!=p||port_open_module("duke/sys/duke_base")!=d)return 6;
 fixture_receipt[5]=fixture_trace;fixture_receipt[6]=(!GetProcAddress(p,"not_present")&&!port_open_module("not_present"))?1u:0u;
 if(fixture_receipt[5]!=1234u||!fixture_receipt[6])return 7;
 fixture_receipt[7]=1;return 0;
}
