#!/usr/bin/env python3
"""Add detached-only stage epoch counters to the existing stage fixture copy."""
import pathlib,sys
if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_gl1_epoch_fixture.py STAGE_FIXTURE_CPP NEW_CPP")
s=pathlib.Path(sys.argv[1]).read_text()
def once(old,new):
 global s
 if s.count(old)!=1:raise SystemExit("unexpected stage fixture anchor: "+old[:60])
 s=s.replace(old,new,1)
a='void stage(unsigned first, unsigned count) {'
once(a,'uint32_t fixture_epoch_draws,fixture_epoch_fences,fixture_epoch_appends,fixture_epoch_grows;\n'+a)
a='    if(epoch.action!=duke_gl1_epoch_action::append) {'
once(a,'''    if(epoch.action==duke_gl1_epoch_action::grow)++fixture_epoch_grows;
    if(epoch.action==duke_gl1_epoch_action::append)++fixture_epoch_appends;
    else ++fixture_epoch_fences;
'''+a)
a='#else\n    glFinish();\n    checked("prior draw completion");\n#endif'
once(a,'''#else
    ++fixture_epoch_fences;
    if(bytes>arena_size)++fixture_epoch_grows;
    glFinish();
    checked("prior draw completion");
#endif''')
a='    checked("binding actual staged client arrays");'
once(a,a+'\n    ++fixture_epoch_draws;')
a='extern "C" uint32_t duke_gl1_stage_fixture_bytes(void) {'
once(a,'''extern "C" void duke_gl1_stage_epoch_fixture_stats(uint32_t out[6]) {
    out[0]=fixture_epoch_draws;out[1]=fixture_epoch_fences;
    out[2]=fixture_epoch_appends;out[3]=fixture_epoch_grows;
#if defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH
    out[4]=(uint32_t)arena_epoch_cursor;
#else
    out[4]=0;
#endif
    out[5]=(uint32_t)arena_capacity;
}
'''+a)
with pathlib.Path(sys.argv[2]).open("x") as f:f.write(s)
