#!/usr/bin/env python3
"""Verify the generated pinned SDL2 audio owner, not any device activity."""
import pathlib
import subprocess
import sys
if len(sys.argv) != 5:
    raise SystemExit("usage: verify_xbox_sdl_audio_owner.py LLVM_NM BASELINE CANDIDATE MAP")
nm, baseline, candidate, map_path = sys.argv[1:]
def code_exports(path):
    result = set()
    for line in subprocess.check_output([nm, "-g", "--defined-only", path], text=True).splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[1] == "T":
            result.add(fields[2])
    return result
expected = code_exports(baseline)
if len(expected) != 30 or expected != code_exports(candidate):
    raise SystemExit("generated SDL audio code exports differ from pinned SDK")
undefined = subprocess.check_output([nm, "-u", candidate], text=True).splitlines()
if sum(line.split() == ["U", "_port_xbox_sdl_audio_stack_size"] for line in undefined) != 1:
    raise SystemExit("generated SDL audio owner lacks exact app stack-selection reference")
lines = pathlib.Path(map_path).read_text().splitlines()
for symbol in sorted(expected):
    owners = [fields[-1] for line in lines if len(fields := line.split()) >= 4 and fields[1] == symbol]
    if owners != ["xbox_sdl_audio_trace.obj"]:
        raise SystemExit(f"wrong SDL owner for {symbol}: {owners}")
if any(line.split() and line.split()[-1].split(":")[-1].split("/")[-1] == "SDL_audio.obj" for line in lines):
    raise SystemExit("original SDK SDL_audio.obj unexpectedly linked")
print("PASS 30 pinned SDL audio functions exclusively generated; app stack selector in use")
