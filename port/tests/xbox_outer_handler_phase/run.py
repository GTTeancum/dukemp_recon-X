"""Actual original three handler bodies, typed synthetic source calls only."""
from pathlib import Path
import hashlib,json,subprocess,sys,tempfile
d=Path(__file__).resolve().parent;r=d.parents[2]
cases=[
 ('fielder','actor_game_fielder_e','DUKEMP_XBOX_FIELDER_HANDLER_PHASE_MEASURE','init','796bcd24294bebd138474d3d996a63c6c349200501a93aa5651344d1ad3eaa7a','common'),
 ('exploder','actor_exploder_e','DUKEMP_XBOX_EXPLODER_HANDLER_PHASE_MEASURE','play_break_effects','46b867cfef45e7853e448bfaab39c04b4a8d5005d899069bd6668f5630fa8d94','exploder_fixture'),
 ('player','actor_player_e','DUKEMP_XBOX_PLAYER_HANDLER_PHASE_MEASURE','handle_ai_request','dd043def16ad2d6256719872ad251296b0198e3ed9811def0ea6174fa04f90eb','player_fixture')]
overlay=tempfile.TemporaryDirectory()
subprocess.run([sys.executable,'-I',str(r/'port/tools/overlay.py'),overlay.name,'--xbox-gl1',str(r/'port/xbox_runtime_overlay.json'),str(r/'port/xbox_source_phase_progress_overlay.json')],check=True,stdout=subprocess.DEVNULL)
header=(r/'port/include/xbox_source_phase_progress.h').read_text()
fixture=(d/'prefix.cpp').read_text()+header
for label,cls,macro,end,h,ns in cases:
    name='src/duke_base/classes/'+cls+'.cpp'
    src=(Path(overlay.name)/'files'/name).read_text()
    assert hashlib.sha256(src.encode()).hexdigest()==h,(name,hashlib.sha256(src.encode()).hexdigest())
    i=src.index('#if defined(DUKEMP_XBOX) && defined('+macro+')');j=src.index('#endif\n',i)+len('#endif\n')
    decl=src[i:j].replace('#include "xbox_source_phase_progress.h"\n','')
    i=src.index('void '+cls+'::c_handler()');j=src.index('void '+cls+'::'+end,i)
    fixture+='\nnamespace '+ns+' {\n'+('using common::actor_game_fielder_e;\n' if label!='fielder' else '')+decl+(d/(label+'.cpp')).read_text()+src[i:j]
    if label!='player':fixture+='\n}'
fixture+=(d/'suffix.cpp').read_text()
assert len(fixture.encode())==23007 and hashlib.sha256(fixture.encode()).hexdigest()=='07e05716da45248959962d27f76d8a1e1d799e93a57188547c7973d7df41741c',(len(fixture.encode()),hashlib.sha256(fixture.encode()).hexdigest())
compiler=Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        for arm in (0,1):
            p=Path(tmp)/f'fixture-{opt}-{arm}.bc'
            subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'port/platform'),'-DDUKEMP_XBOX=1',*[f'-D{c[2]}={arm}' for c in cases],'-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
            subprocess.run([str(lli),str(p)],check=True)
