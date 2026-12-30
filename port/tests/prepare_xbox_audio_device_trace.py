#!/usr/bin/env python3
"""Test-only pinned public NXDK HAL and SDL Xbox device observation.
Only existing source values are counted. No added hardware access or signals."""
import hashlib
import pathlib
import subprocess
import sys
if len(sys.argv)!=3:
    raise SystemExit("usage: prepare_xbox_audio_device_trace.py NXDK NEW_OUT_DIR")
root=pathlib.Path(sys.argv[1]);out=pathlib.Path(sys.argv[2])
def pin(p,want):
    if subprocess.check_output(["git","-C",str(p),"rev-parse","HEAD"],text=True).strip()!=want:
        raise SystemExit("wrong audio SDK pin")
def source(p,sha):
    raw=p.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=sha:
        raise SystemExit("wrong audio SDK source")
    return raw.decode("utf-8")
def once(s,old,new):
    if s.count(old)!=1:raise SystemExit("unexpected pinned audio source anchor: "+old[:48])
    return s.replace(old,new)
pin(root,"112f0f4a52076a6db1f8f67c6ca7b118cc9341e9")
sdl=root/"lib/sdl/SDL2"
pin(sdl,"6e358f7ae77c2df55541cf63a6b1c878764ee1f5")
hal=source(root/"lib/hal/audio.c","6cf57fc5946c614acdae37194a03cb2b850f722e160bbcf43b84d15646b335ec")
driver=source(sdl/"src/audio/xbox/SDL_xboxaudio.c","755c47ac302cc09238dc4f56e47698e16d9513f7591064cdeab9f5acf9cbc687")
hal=once(hal,"#include <xboxkrnl/xboxkrnl.h>\n", """#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>

/* DukeMP test-only ordinary metadata from the existing HAL source path. */
struct duke_hal_audio_trace_t {
    uint32_t magic[4],version,size;
    uint32_t init_enter,init_return,connect_attempt,connect_success,connect_failure,
        play_return,pause_return,provide_return,provided_bytes,isr_calls,
        analog_nonzero,digital_nonzero,analog_ioc,digital_ioc,analog_consumed,digital_consumed,
        wait_completed,dpc_queue_attempt,dpc_queue_success,dpc_enter,callback_begin,callback_return,
        last_analog_status,last_digital_status,last_analog_count,last_digital_count;
};
_Static_assert(sizeof(struct duke_hal_audio_trace_t)==128,"HAL receipt");
__attribute__((aligned(16))) volatile struct duke_hal_audio_trace_t duke_hal_audio_device_trace={
    .magic={0x454b5544,0x4c414841,0x31545644,0x54504352},.version=1,
    .size=sizeof(struct duke_hal_audio_trace_t)
};
#define HAL_INC(f) ((void)__atomic_add_fetch(&duke_hal_audio_device_trace.f,1,__ATOMIC_RELAXED))
#define HAL_ADD(f,v) ((void)__atomic_add_fetch(&duke_hal_audio_device_trace.f,(uint32_t)(v),__ATOMIC_RELAXED))
#define HAL_SET(f,v) __atomic_store_n(&duke_hal_audio_device_trace.f,(uint32_t)(v),__ATOMIC_RELAXED)
""")
hal=once(hal,
    "\tpac97device = &ac97Device;\n\tif (pac97device)\n\t\tif (pac97device->callback)\n\t\t\t(pac97device->callback)((void *)pac97device, pac97device->callbackData);",
    "\tpac97device = &ac97Device;\n\tHAL_INC(dpc_enter);\n\tif (pac97device)\n\t\tif (pac97device->callback) {\n\t\t\tHAL_INC(callback_begin);\n\t\t\t(pac97device->callback)((void *)pac97device, pac97device->callbackData);\n\t\t\tHAL_INC(callback_return);\n\t\t}")
hal=once(hal,"\tbool waitCompleted = false;",
    "\tHAL_INC(isr_calls);\n\tHAL_SET(last_analog_status,analogInterrupt);\n"
    "\tHAL_SET(last_digital_status,digitalInterrupt);\n"
    "\tif(analogInterrupt)HAL_INC(analog_nonzero);\n\tif(digitalInterrupt)HAL_INC(digital_nonzero);\n"
    "\tif(analogInterrupt&8)HAL_INC(analog_ioc);\n\tif(digitalInterrupt&8)HAL_INC(digital_ioc);\n\n"
    "\tbool waitCompleted = false;")
hal=once(hal,"\t\t\t\tanalogBufferCount--;",
    "\t\t\t\tanalogBufferCount--;\n\t\t\t\tHAL_INC(analog_consumed);")
hal=once(hal,"\t\t\t\tdigitalBufferCount--;",
    "\t\t\t\tdigitalBufferCount--;\n\t\t\t\tHAL_INC(digital_consumed);")
hal=once(hal,"\t// If a buffer was consumed by analog and digital output, we ask for a DPC\n\tif (waitCompleted) {",
    "\tHAL_SET(last_analog_count,analogBufferCount);\n\tHAL_SET(last_digital_count,digitalBufferCount);\n"
    "\t// If a buffer was consumed by analog and digital output, we ask for a DPC\n\tif (waitCompleted) {\n"
    "\t\tHAL_INC(wait_completed);")
hal=once(hal,"\t\tKeInsertQueueDpc(&DPCObject,NULL,NULL); //calls user callback soon",
    "\t\tBOOLEAN queued;\n\t\tHAL_INC(dpc_queue_attempt);\n"
    "\t\tqueued=KeInsertQueueDpc(&DPCObject,NULL,NULL); //calls user callback soon\n"
    "\t\tif(queued)HAL_INC(dpc_queue_success);")
hal=once(hal,"\tULONG vector;\n\n\t// Hack to prevent",
    "\tULONG vector;\n\tHAL_INC(init_enter);\n\n\t// Hack to prevent")
hal=once(hal,"\tKeConnectInterrupt(&InterruptObject);\n}",
    "\t{\n\t\tBOOLEAN connected;\n\t\tHAL_INC(connect_attempt);\n"
    "\t\tconnected=KeConnectInterrupt(&InterruptObject);\n"
    "\t\tif(connected)HAL_INC(connect_success);else HAL_INC(connect_failure);\n"
    "\t}\n\tHAL_INC(init_return);\n}")
def finish_function(s,signature,statement):
    if s.count(signature)!=1:raise SystemExit("unexpected HAL function")
    end=s.index("\n}",s.index(signature))
    return s[:end]+"\n\t"+statement+s[end:]
hal=finish_function(hal,"void XAudioPlay(void)\n{","HAL_INC(play_return);")
hal=finish_function(hal,"void XAudioPause(void)\n{","HAL_INC(pause_return);")
hal=once(hal,"\tpac97device->nextDescriptor = (pac97device->nextDescriptor + 1) % 32;\n}",
    "\tpac97device->nextDescriptor = (pac97device->nextDescriptor + 1) % 32;\n"
    "\tHAL_INC(provide_return);\n\tHAL_ADD(provided_bytes,bufferLength);\n}")
driver=once(driver,"#include <hal/audio.h>\n", """#include <hal/audio.h>
#include <stdint.h>

/* DukeMP test-only ordinary values from the actual SDL Xbox device owner. */
struct duke_sdl_audio_device_trace_t {
    uint32_t magic[4],version,size;
    uint32_t open_enter,hidden_alloc,sem_created,hal_init_return,buffers_allocated,
        buffer_alloc_failure,buffer_bytes,prequeued,play_return,open_return,
        hal_callback_enter,post_success,post_failure,wait_enter,wait_return,wait_success,wait_failure,
        getbuf,play_device_return,close_enter,close_return,last_post_result,last_wait_result,
        last_next_buffer,buffers_released,sem_destroyed;
};
_Static_assert(sizeof(struct duke_sdl_audio_device_trace_t)==128,"SDL device receipt");
__attribute__((aligned(16))) volatile struct duke_sdl_audio_device_trace_t duke_sdl_audio_device_trace={
    .magic={0x454b5544,0x4c445341,0x31545644,0x54504352},.version=1,
    .size=sizeof(struct duke_sdl_audio_device_trace_t)
};
#define SDK_INC(f) ((void)__atomic_add_fetch(&duke_sdl_audio_device_trace.f,1,__ATOMIC_RELAXED))
#define SDK_SET(f,v) __atomic_store_n(&duke_sdl_audio_device_trace.f,(uint32_t)(v),__ATOMIC_RELAXED)
""")
driver=once(driver,"    SDL_SemPost(audiodata->playsem);",
    "    {\n        int result;\n        SDK_INC(hal_callback_enter);\n"
    "        result=SDL_SemPost(audiodata->playsem);\n        SDK_SET(last_post_result,result);\n"
    "        if(result==0)SDK_INC(post_success);else SDK_INC(post_failure);\n    }")
driver=once(driver,"    /* Reset hardware and disable callback */",
    "    SDK_INC(close_enter);\n    /* Reset hardware and disable callback */")
driver=once(driver,"            MmFreeContiguousMemory(_this->hidden->buffers[i]);",
    "            MmFreeContiguousMemory(_this->hidden->buffers[i]);\n            SDK_INC(buffers_released);")
driver=once(driver,"        SDL_DestroySemaphore(_this->hidden->playsem);",
    "        SDL_DestroySemaphore(_this->hidden->playsem);\n        SDK_INC(sem_destroyed);")
driver=once(driver,"    SDL_free(_this->hidden);\n\n    return;",
    "    SDL_free(_this->hidden);\n    SDK_INC(close_return);\n\n    return;")
driver=once(driver,"    _this->hidden = (SDL_PrivateAudioData *) SDL_calloc",
    "    SDK_INC(open_enter);\n    _this->hidden = (SDL_PrivateAudioData *) SDL_calloc")
driver=once(driver,
    "    if (_this->hidden == NULL) {\n        return SDL_OutOfMemory();\n    }\n\n    _this->spec.freq",
    "    if (_this->hidden == NULL) {\n        return SDL_OutOfMemory();\n    }\n"
    "    SDK_INC(hidden_alloc);\n\n    _this->spec.freq")
driver=once(driver,"    SDL_CalculateAudioSpec(&_this->spec);",
    "    SDL_CalculateAudioSpec(&_this->spec);\n    SDK_SET(buffer_bytes,_this->spec.size);")
driver=once(driver,
    "    if (!_this->hidden->playsem) {\n        return SDL_SetError(\"Open device failed!\");\n    }\n\n    XAudioInit",
    "    if (!_this->hidden->playsem) {\n        return SDL_SetError(\"Open device failed!\");\n    }\n"
    "    SDK_INC(sem_created);\n\n    XAudioInit")
driver=once(driver,"    XAudioInit(16, 2, xbox_audio_callback, (void *)_this->hidden);",
    "    XAudioInit(16, 2, xbox_audio_callback, (void *)_this->hidden);\n    SDK_INC(hal_init_return);")
driver=once(driver,
    "        if (_this->hidden->buffers[i] == NULL) {\n            return SDL_OutOfMemory();\n        }",
    "        if (_this->hidden->buffers[i] == NULL) {\n"
    "            SDK_INC(buffer_alloc_failure);\n            return SDL_OutOfMemory();\n        }\n"
    "        SDK_INC(buffers_allocated);")
driver=once(driver,
    "        XAudioProvideSamples(_this->hidden->buffers[i], _this->spec.size, FALSE);",
    "        XAudioProvideSamples(_this->hidden->buffers[i], _this->spec.size, FALSE);\n        SDK_INC(prequeued);")
driver=once(driver,"    XAudioPlay();\n\n    return 0;",
    "    XAudioPlay();\n    SDK_INC(play_return);\n    SDK_INC(open_return);\n\n    return 0;")
driver=once(driver,"    SDL_SemWait(_this->hidden->playsem);",
    "    {\n        int result;\n        SDK_INC(wait_enter);\n"
    "        result=SDL_SemWait(_this->hidden->playsem);\n        SDK_SET(last_wait_result,result);\n"
    "        SDK_INC(wait_return);\n        if(result==0)SDK_INC(wait_success);else SDK_INC(wait_failure);\n    }")
driver=once(driver,"    return _this->hidden->buffers[_this->hidden->next_buffer];",
    "    SDK_INC(getbuf);\n    return _this->hidden->buffers[_this->hidden->next_buffer];")
driver=once(driver,"    _this->hidden->next_buffer = (_this->hidden->next_buffer + 1) % BUFFER_COUNT;",
    "    _this->hidden->next_buffer = (_this->hidden->next_buffer + 1) % BUFFER_COUNT;\n"
    "    SDK_SET(last_next_buffer,_this->hidden->next_buffer);\n    SDK_INC(play_device_return);")
if out.exists():raise SystemExit("refusing to overwrite output")
out.mkdir()
(out/"xbox_hal_audio_trace.c").write_bytes(hal.encode())
(out/"xbox_sdl_driver_trace.c").write_bytes(driver.encode())
