#!/usr/bin/env python3
"""Prepare only the qualified app-owned playback callback stack candidate."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_app_stack_candidate.py APPROVED_MIX_CPP NEW_CPP")
src=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(src).hexdigest()!="1e828628a375d0c7724d1ccae7d40daeda6477b088d2e6a6b3891962d201d82a":
    raise SystemExit("unexpected app mixer source")
a=b"    return 256u<<10;\n}\n#else"
if src.count(a)!=1:raise SystemExit("ambiguous app selector")
with pathlib.Path(sys.argv[2]).open("xb") as f:f.write(src.replace(a,b"    return 128u<<10;\n}\n#else"))
