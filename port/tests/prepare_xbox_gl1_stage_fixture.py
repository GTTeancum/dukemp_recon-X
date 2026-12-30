#!/usr/bin/env python3
"""Private fixture-only staging retirement interface; normal source unchanged."""
import pathlib,sys
if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_gl1_stage_fixture.py COMPAT_CPP NEW_CPP")
p=pathlib.Path(sys.argv[1]);s=p.read_text()
a='void port_xbox_gl1_reset_clients() {'
assert s.count(a)==1
extra='''extern "C" uint32_t duke_gl1_stage_fixture_bytes(void) {
    if(!arena)return 0;
    uint32_t bytes=stage_owned_bytes();
    if(!bytes)hold("invalid stage fixture allocation");
    return bytes;
}
extern "C" uint32_t duke_gl1_stage_fixture_retire(void) {
    if(!arena)return 0;
    glFinish(); checked("stage fixture completion");
    uint32_t actual=duke_gl1_stage_fixture_bytes();
    drop_stage_after_finish();
    return actual;
}
'''
# stage_owned_bytes is normally stage-pressure guarded. Expose only in this
# test copy, without activating production pressure decision.
start=s.index('uint32_t stage_owned_bytes() {')
end=s.index('uint32_t stage_trim_sequence',start)
owner=s[start:end]
s=s[:start]+s[end:]
a2='void drop_stage_after_finish() {'
start=s.index(a2);end=s.index('#if defined(DUKEMP_XBOX_STAGE_PRESSURE)',start)
s=s[:end]+owner+s[end:]
# Fixture query uses native MmQueryAllocationSize without stage policy.
s=s.replace('#if defined(DUKEMP_XBOX_STAGE_PRESSURE)\n#include <xboxkrnl/xboxkrnl.h>\n#endif','#include <xboxkrnl/xboxkrnl.h>',1)
s=s.replace(a,extra+a,1)
with pathlib.Path(sys.argv[2]).open("x") as f:f.write(s)
