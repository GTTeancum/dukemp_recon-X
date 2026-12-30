#!/usr/bin/env python3
"""Generate an optional diagnostic copy of the exact pinned SDK SDL2
playback source. Preserve its license and every real audio operation.
No SDK checkout edits, audio files or sample reads."""
import hashlib
import pathlib
import subprocess
import sys

if len(sys.argv) != 3:
    raise SystemExit("usage: prepare_xbox_sdl_audio_trace.py NXDK NEW_OUT_C")
root = pathlib.Path(sys.argv[1]) / "lib/sdl/SDL2"
if subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"], text=True).strip() != "6e358f7ae77c2df55541cf63a6b1c878764ee1f5":
    raise SystemExit("unexpected pinned SDL2 revision")
data = (root / "src/audio/SDL_audio.c").read_bytes()
if hashlib.sha256(data).hexdigest() != "25f13ceeeffc5cd6f7db033084762d3bdb62285c9cbc41d2e3260a557a9cdaa7":
    raise SystemExit("unexpected pinned SDL2 playback source")
start = data.index(b"SDL_RunAudio(void *devicep)\n{")
end = data.index(b"/* !!! FIXME: this needs to deal with device spec changes. */", start)
body = data[start:end]
before = data[:start]
after = data[end:]
def once(old, new, count=1):
    global body
    if body.count(old) != count:
        raise SystemExit("unexpected SDL playback anchor")
    body = body.replace(old, new)
def hook(phase, arg=b"0"):
    return b"port_xbox_sdl_audio_thread_trace(device->id, " + str(phase).encode() + b", " + arg + b");"
once(b"    SDL_assert(!device->iscapture);",
     b"    SDL_assert(!device->iscapture);\n    " + hook(1,b"(int)device->callbackspec.size"))
once(b"    current_audio.impl.ThreadInit(device);",
     b"    "+hook(2)+b"\n    current_audio.impl.ThreadInit(device);\n    "+hook(3))
once(b"    while (!SDL_AtomicGet(&device->shutdown)) {\n        current_audio.impl.BeginLoopIteration(device);",
     b"    while (!SDL_AtomicGet(&device->shutdown)) {\n        "+hook(4)+b"\n        current_audio.impl.BeginLoopIteration(device);")
once(b"            data = current_audio.impl.GetDeviceBuf(device);",
     b"            "+hook(19)+b"\n            data = current_audio.impl.GetDeviceBuf(device);\n            "+hook(20,b"data != NULL"))
once(b"        SDL_LockMutex(device->mixer_lock);",
     b"        "+hook(5)+b"\n        SDL_LockMutex(device->mixer_lock);\n        "+hook(6))
once(b"        if (SDL_AtomicGet(&device->paused)) {\n            SDL_memset(data, device->spec.silence, data_len);\n        } else {\n            callback(udata, data, data_len);\n        }",
     b"        if (SDL_AtomicGet(&device->paused)) {\n            "+hook(7,b"data_len")+b"\n            SDL_memset(data, device->spec.silence, data_len);\n        } else {\n            "+hook(8,b"data_len")+b"\n            callback(udata, data, data_len);\n            "+hook(9,b"data_len")+b"\n        }")
once(b"        SDL_UnlockMutex(device->mixer_lock);",
     b"        SDL_UnlockMutex(device->mixer_lock);\n        "+hook(10))
for indent in (b"                    ",b"            "):
    old = indent+b"current_audio.impl.PlayDevice(device);\n"+indent+b"current_audio.impl.WaitDevice(device);"
    new = (indent+hook(11)+b"\n"+indent+b"current_audio.impl.PlayDevice(device);\n"+indent+hook(12)+b"\n"+
           indent+hook(13)+b"\n"+indent+b"current_audio.impl.WaitDevice(device);\n"+indent+hook(14))
    once(old,new)
once(b"            /* nothing to do; pause like we queued a buffer to play. */",
     b"            "+hook(15)+b"\n            /* nothing to do; pause like we queued a buffer to play. */")
once(b"    current_audio.impl.PrepareToClose(device);",
     b"    "+hook(16)+b"\n    current_audio.impl.PrepareToClose(device);")
once(b"    current_audio.impl.ThreadDeinit(device);\n\n    return 0;",
     b"    current_audio.impl.ThreadDeinit(device);\n    "+hook(17)+b"\n    "+hook(18)+b"\n\n    return 0;")
# Keep the SDK's entire license notice and include graph, with a clearly
# marked alteration and one external metadata-only observer declaration.
anchor = b'#include "../thread/SDL_systhread.h"\n'
if before.count(anchor) != 1:
    raise SystemExit("unexpected SDL include anchor")
before = before.replace(anchor, anchor + b'\n/* DukeMP optional diagnostic alteration: actual playback thread metadata only. */\nextern void port_xbox_sdl_audio_thread_trace(unsigned device, unsigned phase, int argument);\n')
output = pathlib.Path(sys.argv[2])
if output.exists():
    raise SystemExit("refusing to replace existing generated output")
output.write_bytes(before + body + after)
