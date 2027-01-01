#!/usr/bin/env python3
"""Prepare an optional terminal public audio admission receipt, without changing format admission."""
import pathlib,hashlib,sys
PINS={
    "0c88d3d9d3882cc0108ad3be94310d02665e8dc2073a58163abb0ab3d1b0bcd0",
    "7ebed2d5421d8deacbf34046baaa740b92659bb462b588e5e9c8419da5893edf",
}
def generate(s):
    assert hashlib.sha256(s.encode()).hexdigest() in PINS
    a=s.index("port_sound_t *port_sound_new(const void *file, int size)\n")
    b=s.index("\nvoid port_sound_delete(port_sound_t *s)",a)
    part=s[a:b]
    def one(x,y):
        nonlocal part
        assert part.count(x)==1,x
        part=part.replace(x,y,1)
    one("port_sound_t *port_sound_new(const void *file, int size)\n",
'''#if defined(DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE) && DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE
#if !defined(DUKEMP_XBOX)
#error "native public audio admission observation only"
#endif
#include "xbox_audio_admission.h"
extern "C" {
alignas(16) volatile port_xbox_audio_admission_receipt_t duke_xbox_audio_admission_receipt={
    {0x454b5544,0x4d444141,0x314c4758,0x54504352},1,sizeof(port_xbox_audio_admission_receipt_t),
    0,0,0,0,{},0,0,0
};
}
#define DUKE_AUDIO_ADMISSION(reason) port_xbox_audio_admission_record(duke_xbox_audio_admission_receipt,GetCurrentThreadId(),reason)
#else
#define DUKE_AUDIO_ADMISSION(reason) ((void)0)
#endif

port_sound_t *port_sound_new(const void *file, int size)
''')
    one("\tif (!file || size<=0 || size==INT_MAX) return 0;",
'''\tif (!file || size<=0 || size==INT_MAX) {
        DUKE_AUDIO_ADMISSION(AUDIO_ADMISSION_BAD_ARGUMENT);
        return 0;
    }''')
    one("\tport_sound_t *s = output ? (port_sound_t *)SDL_calloc(1, sizeof(port_sound_t)) : 0;\n\tif (!s)\n\t\treturn 0;",
'''#if defined(DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE) && DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE
    const bool admission_device=output!=0;
    port_sound_t *s = admission_device ? (port_sound_t *)SDL_calloc(1, sizeof(port_sound_t)) : 0;
#else
\tport_sound_t *s = output ? (port_sound_t *)SDL_calloc(1, sizeof(port_sound_t)) : 0;
#endif
\tif (!s) {
        DUKE_AUDIO_ADMISSION(admission_device?AUDIO_ADMISSION_SOUND_OWNER_ALLOCATION_FAILED:AUDIO_ADMISSION_NO_DEVICE);
\t\treturn 0;
    }''')
    one('\tif (size > 12 && !SDL_memcmp(file, "RIFF", 4))\n',
'''#if defined(DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE) && DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE
    const bool admission_wav=size > 12 && !SDL_memcmp(file, "RIFF", 4);
    if (admission_wav)
#else
\tif (size > 12 && !SDL_memcmp(file, "RIFF", 4))
#endif
''')
    one("\tif (!ok) {\n\t\tSDL_free((void *)s->file);",
'''\tif (!ok) {
#if defined(DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE) && DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE
        const uint32_t admission_reason=!admission_wav&&!s->file
            ?AUDIO_ADMISSION_FILE_COPY_ALLOCATION_FAILED:AUDIO_ADMISSION_OTHER_REJECTED;
#endif
\t\tSDL_free((void *)s->file);''')
    one("\t\tSDL_free(s);\n\t\treturn 0;\n\t}",
'''\t\tSDL_free(s);
        DUKE_AUDIO_ADMISSION(admission_reason);
\t\treturn 0;
\t}''')
    one("\torder(ORDER_SOUND, s, 0);\n\treturn s;",
'''\torder(ORDER_SOUND, s, 0);
    DUKE_AUDIO_ADMISSION(AUDIO_ADMISSION_SOUND_QUEUED);
\treturn s;''')
    return s[:a]+part+"#undef DUKE_AUDIO_ADMISSION\n"+s[b:]
if __name__=="__main__":
    p,q=map(pathlib.Path,sys.argv[1:]);s=generate(p.read_text())
    with q.open("x") as f:f.write(s)
