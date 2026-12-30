// Game-free link fixture. It calls the genuine ordinary audio open path,
// but contains no media, voice or generated sound and is not a playback test.
#include <windows.h>
#include "port.h"
unsigned int (*port_work)(void (*)(void *),void*,const char*);
void (*port_aside)(void (*)());
int main() {
    const char *error=port_sound_open(44100);
    if(error)return 1;
    Sleep(5000);
    port_sound_close();
    return 0;
}
