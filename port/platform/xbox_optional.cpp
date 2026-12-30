// Xbox first native startup: optional host tracing/talk/aside workers are
// deliberately disabled as upstream supports when their options are absent.
// No renderer/audio/input operation is mocked here.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "port.h"

bool port_trace_on, port_plain, port_compare;
unsigned int port_sums[PORT_SUMS];
void (*port_ask)(const char *what);

static void trace_hold()
{
    if (port_trace_on) {
        fprintf(stderr, "duke xbox: optional trace backend is not implemented\n");
        abort();
    }
}
void port_trace_start()
{
    port_trace_on = false; // absent DUKEMP_TRACE, exactly upstream disabled mode
    port_plain = false;
    port_compare = false;
}
void port_trace_save() { trace_hold(); }
void port_trace_thread(const char *) { trace_hold(); }
void port_trace_frame() { trace_hold(); }
void port_trace_begin(const char *, int, int) { trace_hold(); }
void port_trace_end() { trace_hold(); }
void port_trace_count(const char *, int) { trace_hold(); }
void port_compared(const char *what, bool same)
{
    // If a source comparison nevertheless runs, do not conceal its outcome.
    fprintf(stderr, "duke xbox comparison %s: %s\n", what ? what : "(unnamed)", same ? "same" : "different");
}
void port_speed_thread(const char *) {}
bool port_speed(char (*)[256]) { return false; } // optional periodic report disabled

bool port_threads(int cores)
{
    if (cores <= 0) return false;
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return info.dwNumberOfProcessors >= (unsigned int)cores;
}
void port_aside_start()
{
    // Upstream also leaves module-owned port_work/aside pointers null on a
    // single core. No fake completed job or asynchronous success.
    if (port_work || port_aside) {
        fprintf(stderr, "duke xbox: unexpected optional worker ownership\n");
        abort();
    }
}

bool port_talking() { return false; } // no requested/connected host test talk stream
bool port_talk_read(char *, int) { return false; }
void port_say(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    fputc('>', stdout);
    vfprintf(stdout, format, args);
    fputc('\n', stdout);
    va_end(args);
}
void port_note(const char *, ...) {} // same upstream no-talking branch
void port_say_notes() {}
