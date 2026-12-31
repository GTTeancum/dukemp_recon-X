#!/usr/bin/env python3
"""Prepare only the qualified app-owned playback callback stack candidate."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_app_stack_candidate.py APPROVED_MIX_CPP NEW_CPP")
src=pathlib.Path(sys.argv[1]).read_bytes()
# Exact explicitly reviewed source revisions: original stack candidate,
# queue diagnostics, and optional source-request metadata.
if hashlib.sha256(src).hexdigest() not in {
    "1e828628a375d0c7724d1ccae7d40daeda6477b088d2e6a6b3891962d201d82a",
    "044cdc4f58beeb3bc695dce8074c518a498977e88ffb6991907720a45a8cc75d",
    "0a1c7dfca7edb00c5d4b47c43278855f2a92893d298a17abcd356f5425b500d6",
    "c79678af651833b0a44841d598ea29060898fde2f1294379f530e4f57f0f68a0",
    "0c88d3d9d3882cc0108ad3be94310d02665e8dc2073a58163abb0ab3d1b0bcd0",
}:
    raise SystemExit("unexpected app mixer source")
a=b"    return 256u<<10;\n}\n#else"
if src.count(a)!=1:raise SystemExit("ambiguous app selector")
with pathlib.Path(sys.argv[2]).open("xb") as f:f.write(src.replace(a,b"    return 128u<<10;\n}\n#else"))
