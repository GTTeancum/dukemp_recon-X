#!/usr/bin/env python3
"""Detached standard-AV endpoint qualification from verified lifecycle trace.
No digital ownership, submissions or start when actual standard AV is selected."""
import hashlib
import pathlib
import sys
if len(sys.argv)!=4:
    raise SystemExit("usage: prepare_xbox_standard_av_probe.py TRACE_HAL_C SDL_PROBE_CPP NEW_OUT")
def verified(path,digest):
    b=pathlib.Path(path).read_bytes()
    if hashlib.sha256(b).hexdigest()!=digest:raise SystemExit("wrong verified fixture input")
    return b.decode("utf-8")
def once(s,old,new):
    if s.count(old)!=1:raise SystemExit("unexpected source anchor: "+old[:45])
    return s.replace(old,new)
hal=verified(sys.argv[1],"6bfc26cf594e8c7b9cec49a8ad7db723a1f59781521ef9ee065db5a0be474f21")
app=verified(sys.argv[2],"70311f0946037409cb5d9feaf84951f0f3498ac8cf44732889ba152a9e064647")
hal=once(hal,"#include <stdint.h>\n","#include <stdint.h>\n#include <hal/video.h>\n")
anchor="#define HAL_SET(f,v) __atomic_store_n(&duke_hal_audio_device_trace.f,(uint32_t)(v),__ATOMIC_RELAXED)\n"
hal=once(hal,anchor,anchor+"""
/* Test-only genuine endpoint selection. No source modification for other AV packs. */
static bool standard_analog_only;
struct duke_hal_analog_route_t {
    uint32_t magic[4],version,size,adapter,analog_only,init_count,
        analog_started,digital_started,analog_submitted,digital_submitted;
};
_Static_assert(sizeof(struct duke_hal_analog_route_t)==52,"route receipt");
__attribute__((aligned(16))) volatile struct duke_hal_analog_route_t duke_hal_analog_route={
    .magic={0x454b5544,0x524c4148,0x31545644,0x54504352},.version=1,
    .size=sizeof(struct duke_hal_analog_route_t)
};
#define ROUTE_INC(f) ((void)__atomic_add_fetch(&duke_hal_analog_route.f,1,__ATOMIC_RELAXED))
#define ROUTE_SET(f,v) __atomic_store_n(&duke_hal_analog_route.f,(uint32_t)(v),__ATOMIC_RELAXED)
""")
hal=once(hal,"\tULONG vector;\n\tHAL_INC(init_enter);",
    "\tULONG vector;\n\tDWORD adapter=XVideoGetEncoderSettings()&VIDEO_ADAPTER_MASK;\n"
    "\tstandard_analog_only=adapter==AV_PACK_STANDARD;\n"
    "\tROUTE_SET(adapter,adapter);\n\tROUTE_SET(analog_only,standard_analog_only);\n\tROUTE_INC(init_count);\n"
    "\tHAL_INC(init_enter);")
# Existing reset/pause always applies to both hardware paths; only publish a real
# digital descriptor base if digital is actually enabled by this test owner.
lines=hal.splitlines(keepends=True)
matches=[i for i,line in enumerate(lines) if "MmGetPhysicalAddress((void *)spdifAddress)" in line]
if len(matches)!=1:raise SystemExit("unexpected digital descriptor base")
i=matches[0];line=lines[i]
lines[i]="\tif(!standard_analog_only) {\n\t"+line+"\t}\n"
hal="".join(lines)
# Existing XAudioPlay starts both outputs. Retain the original first run and
# original second run verbatim; skip the second only for analog-only ownership.
start=hal.index("void XAudioPlay(void)\n{")
end=hal.index("\n}",start)
play=hal[start:end]
lines=play.splitlines(keepends=True)
runs=[i for i,line in enumerate(lines) if "// PCM out - run, allow interrupts" in line]
if len(runs)!=2:raise SystemExit("unexpected actual playback start sites")
i,j=runs
lines[i]=lines[i]+"\tROUTE_INC(analog_started);\n"
lines[j]="\tif(!standard_analog_only) {\n\t"+lines[j]+"\t\tROUTE_INC(digital_started);\n\t}\n"
hal=hal[:start]+"".join(lines)+hal[end:]
# The digital path has no live descriptor delivery or count in analog-only
# mode. All other packs retain the original digital submission path.
hal=once(hal,"\tanalogBufferCount++;\n","\tanalogBufferCount++;\n\tROUTE_INC(analog_submitted);\n")
base=hal.index("void XAudioProvideSamples(")
a=hal.index("\tpac97device->pcmSpdifDescriptor[pac97device->nextDescriptor].bufferStartAddress",base)
b=hal.index("\tdigitalBufferCount++;",a)+len("\tdigitalBufferCount++;")
digital=hal[a:b]
hal=hal[:a]+"\tif(!standard_analog_only) {\n"+ "".join("\t"+line+"\n" for line in digital.splitlines())+"\t\tROUTE_INC(digital_submitted);\n\t}"+hal[b:]

# This fixture refuses to initiate SDL playback unless the actual adapter
# reports STANDARD. It records the saved audio value separately, not as proof
# of optical connection or selection. Read-only ordinary SDK settings APIs.
app=once(app,"#include <string.h>\n","#include <string.h>\n#include <hal/video.h>\n#include <xboxkrnl/xboxkrnl.h>\n")
anchor="static SDL_atomic_t callbacks,bytes,nonzero;\n"
app=once(app,anchor,"""
struct duke_standard_av_probe_t {
    uint32_t magic[4],version,size,status,encoder_settings,adapter,
        audio_query_status,audio_query_type,audio_query_length,audio_query_value,selected;
};
static_assert(sizeof(duke_standard_av_probe_t)==56,"endpoint receipt");
extern "C" {
alignas(16) volatile duke_standard_av_probe_t duke_standard_av_probe={
    {0x454b5544,0x56414453,0x31545644,0x54504352},1,sizeof(duke_standard_av_probe_t),
    0,0,0,0,0,0,0,0
};
}
"""+anchor)
app=once(app,"int main()\n{\n    if (SDL_InitSubSystem(SDL_INIT_AUDIO)!=0) {",
    """int main()
{
    auto& endpoint=duke_standard_av_probe;
    ULONG type=0,value=0,length=0;
    const DWORD encoder=XVideoGetEncoderSettings();
    endpoint.encoder_settings=encoder;
    endpoint.adapter=encoder&VIDEO_ADAPTER_MASK;
    const NTSTATUS query=ExQueryNonVolatileSetting(XC_AUDIO,&type,&value,sizeof(value),&length);
    endpoint.audio_query_status=(uint32_t)query;
    endpoint.audio_query_type=type;endpoint.audio_query_length=length;
    endpoint.audio_query_value=NT_SUCCESS(query)&&length==sizeof(value)?value:0;
    endpoint.selected=endpoint.adapter==AV_PACK_STANDARD;
    endpoint.status=endpoint.selected?1:2;
    if(!endpoint.selected) {
        duke_sdl2_audio_probe.hold=5;publish(2);
        for(;;)Sleep(1000);
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)!=0) {""")
out=pathlib.Path(sys.argv[3])
if out.exists():raise SystemExit("refusing to overwrite test output")
out.mkdir()
(out/"xbox_hal_audio_analog_trace.c").write_bytes(hal.encode())
(out/"xbox_standard_av_probe.cpp").write_bytes(app.encode())
