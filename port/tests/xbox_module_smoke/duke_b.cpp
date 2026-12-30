extern "C" volatile unsigned fixture_trace;
struct D{D(){fixture_trace=fixture_trace*10+4;}}; static D d;
