extern "C" volatile unsigned fixture_trace;
extern "C" int fixture_dep(){return 17;}
extern "C" int DLL_register(){return 101;}
struct A{A(){fixture_trace=fixture_trace*10+1;}}; static A a;
