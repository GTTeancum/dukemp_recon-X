#!/usr/bin/env python3
"""Analyze only the explicitly selected self-generated cadence-fixture WAV.
No playback, conversion, waveform export, or media search. Numeric output only.
"""
import array
import json
import math
import pathlib
import struct
import sys

RATE=48000
N=24000  # 0.5 s, integer nominal periods on both channels
MAX=16*1024*1024
TARGET=(750,500)
PERIOD=(64,96)

def decode(raw):
    # Exact canonical 44-byte PCM header emitted by pinned QEMU wavcapture
    # and wavaudio; reject unfinished length fields and unrelated formats.
    if not 44<=len(raw)<=MAX:
        raise ValueError("bounded WAV extent")
    rid,rlen,tag,fmt,flen,code,channels,rate,byte_rate,align,bits,data,dlen=struct.unpack_from("<4sI4s4sIHHIIHH4sI",raw)
    if (rid,tag,fmt,flen,code,channels,rate,byte_rate,align,bits,data)!=(b"RIFF",b"WAVE",b"fmt ",16,1,2,RATE,192000,4,16,b"data"):
        raise ValueError("expected finalized 48kHz stereo PCM16LE")
    if rlen!=len(raw)-8 or dlen!=len(raw)-44 or dlen%4 or not dlen:
        raise ValueError("RIFF/data length mismatch")
    samples=array.array("h")
    if samples.itemsize!=2:raise ValueError("host short extent")
    samples.frombytes(raw[44:])
    if sys.byteorder!="little":samples.byteswap()
    return samples[::2],samples[1::2]

def amplitude(x,f):
    # Goertzel at exact half-second bins (2 Hz increments); no sample export.
    a=2*math.cos(2*math.pi*f/RATE)
    q0=q1=0.0
    for s in x:
        q0,q1=s+a*q0-q1,q0
    return 2*math.sqrt(max(0.0,q0*q0+q1*q1-a*q0*q1))/len(x)

def stats(x,wanted,other):
    mean=sum(x)/len(x)
    rms=math.sqrt(sum(v*v for v in x)/len(x))
    ac=math.sqrt(max(0.0,rms*rms-mean*mean))
    p=amplitude(x,wanted); c=amplitude(x,other)
    # Deliberately conservative identification, not proof of amplitude parity.
    # A quiet/mixed/silent result is inconclusive, never a successful tone.
    active=p>=8.0 and p>=4*max(1.0,c) and p>=0.65*ac
    longest=run=0
    for v in x:
        run=run+1 if abs(v)<=1 else 0
        longest=max(longest,run)
    return {"active":active,"mean":mean,"rms":rms,"ac_rms":ac,"peak":max(abs(min(x)),abs(max(x))),
            "fundamental_amplitude":p,"other_channel_frequency_amplitude":c,
            "nearzero_fraction":sum(abs(v)<=1 for v in x)/len(x),"longest_nearzero_frames":longest}

def characterize(x,wanted,period):
    # Peak frequency across a bounded +/-30 Hz band, 2 Hz resolution.
    # An out-of-band or ambiguous signal remains unqualified by this test.
    f,a=max(((f,amplitude(x,f)) for f in range(wanted-30,wanted+31,2)),key=lambda p:p[1])
    # Phase-folded mean and best cyclic square reference, independent of
    # capture starting phase and constant gain/DC. Diagnostic only.
    fold=[0.0]*period
    for k,v in enumerate(x):fold[k%period]+=v
    each=len(x)//period
    fold=[v/each for v in fold]
    m=sum(fold)/period
    gain=max(abs(sum((v-m)*(1 if (k+shift)%period<period//2 else -1)
                     for k,v in enumerate(fold))/period) for shift in range(period))
    # Total AC energy, not just the folded mean's energy.
    mean=sum(x)/len(x)
    ac=math.sqrt(sum((v-mean)**2 for v in x)/len(x))
    return {"peak_frequency_hz":f,"peak_bin_amplitude":a,
            "best_phase_square_gain_lsb":gain,
            "square_shape_correlation":min(1.0,gain/ac) if ac else 0.0}

def analysis(raw):
    left,right=decode(raw)
    total=len(left)
    windows=[]
    spans=[]
    span=None
    for k in range(total//N):
        p=k*N
        l=stats(left[p:p+N],750,500);r=stats(right[p:p+N],500,750)
        ok=l["active"] and r["active"]
        windows.append({"index":k,"left":l,"right":r,"both_tones":ok})
        if ok and span is None:span=k
        if not ok and span is not None:spans.append((span,k));span=None
    if span is not None:spans.append((span,len(windows)))
    best=max(spans,key=lambda ab:ab[1]-ab[0],default=None)
    out={"frames":total,"rate":RATE,"channels":2,"bits":16,
         "complete_halfsecond_windows":len(windows),"both_tone_spans_halfsecond_indexes":spans,
         "ignored_partial_tail_frames":total%N,
         "windows":windows,"tone_identity_qualified":False}
    if best is not None:
        k=(best[0]+best[1]-1)//2;p=k*N
        l=characterize(left[p:p+N],750,64);r=characterize(right[p:p+N],500,96)
        out["representative_window"]=k
        out["left_shape"]=l;out["right_shape"]=r
        # Need a sustained >=2s common run and both dominant local peaks
        # within the stated 2-Hz analysis resolution of their design rates.
        out["tone_identity_qualified"]=(best[1]-best[0]>=4 and abs(l["peak_frequency_hz"]-750)<=2 and abs(r["peak_frequency_hz"]-500)<=2)
    return out

def main():
    if len(sys.argv)!=2:raise SystemExit("usage: analyze_fixture_tone.py EXACT_SYNTHETIC_FIXTURE_WAV")
    p=pathlib.Path(sys.argv[1])
    if not p.is_file() or p.is_symlink() or not 44<=p.stat().st_size<=MAX:raise SystemExit("invalid fixture file")
    with p.open("rb") as f:raw=f.read(MAX+1)
    try:out=analysis(raw)
    except ValueError as e:raise SystemExit(str(e))
    print(json.dumps(out,indent=2))
    return 0 if out["tone_identity_qualified"] else 2

if __name__=="__main__":raise SystemExit(main())
