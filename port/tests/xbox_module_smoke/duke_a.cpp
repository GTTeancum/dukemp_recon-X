extern "C" volatile unsigned fixture_trace,fixture_seen;
extern "C" int fixture_dep();
extern "C" int DLL_register(){return 202;}
struct C{C(){fixture_trace=fixture_trace*10+3;fixture_seen=fixture_dep();}}; static C c;
