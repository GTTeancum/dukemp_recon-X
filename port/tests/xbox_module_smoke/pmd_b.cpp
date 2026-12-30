extern "C" volatile unsigned fixture_trace;
struct B{B(){fixture_trace=fixture_trace*10+2;}}; static B b;
