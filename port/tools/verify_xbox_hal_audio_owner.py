#!/usr/bin/env python3
"""Check the ordinary generated pinned HAL owner; no device data read."""
import pathlib,subprocess,sys
if len(sys.argv)!=5: raise SystemExit('usage: verify_xbox_hal_audio_owner.py LLVM_NM BASELINE CANDIDATE MAP')
nm,baseline,candidate,map_path=sys.argv[1:]
expected={'_XAudioInit':'T','_XAudioPause':'T','_XAudioPlay':'T','_XAudioProvideSamples':'T','_XDumpAudioStatus':'T','_ac97Device':'B'}
def exports(p):
 out={}
 for line in subprocess.check_output([nm,'-g','--defined-only',p],text=True).splitlines():
  fields=line.split()
  if len(fields)!=3 or fields[2] in out: raise SystemExit('unexpected HAL defined symbol row')
  out[fields[2]]=fields[1]
 return out
if exports(baseline)!=expected or exports(candidate)!=expected: raise SystemExit('HAL exports differ')
undef=[x.split() for x in subprocess.check_output([nm,'-u',candidate],text=True).splitlines()]
if undef.count(['U','__imp__KeSynchronizeExecution@12'])!=1: raise SystemExit('missing real HAL synchronization owner')
if ['U','_XVideoGetEncoderSettings'] in undef: raise SystemExit('unexpected cable-dependent route selection')
rows=[x.split() for x in pathlib.Path(map_path).read_text().splitlines()]
owner=pathlib.Path(candidate).name
for sym in expected:
 matches=[x[-1] for x in rows if len(x)>=4 and x[1]==sym]
 if matches!=[owner]: raise SystemExit(f'wrong HAL owner {sym}: {matches}')
if any(x and x[-1]=='nxdk_hal:audio.obj' for x in rows): raise SystemExit('original HAL audio owner unexpectedly linked')
print('PASS exact six pinned HAL audio symbols exclusively generated')
