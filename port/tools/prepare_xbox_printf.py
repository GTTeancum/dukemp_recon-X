#!/usr/bin/env python3
"""Build the pinned public-domain SDK formatter with MSVCRT-compatible
null string handling, without modifying the SDK checkout."""
import hashlib
import pathlib
import sys

src = pathlib.Path(sys.argv[1]) / "lib/pdclib/functions/_PDCLIB/_PDCLIB_print.c"
data = src.read_bytes()
if hashlib.sha256(data).hexdigest() != "572bca7e4367c95d58442422acfe25d21fe3171cc4f378a66ae92c2351f09658":
    raise SystemExit("unexpected pinned PDCLib formatter source")
old = b"static void stringformat( const char * s, struct _PDCLIB_status_t * status )\n{\n"
new = old + b'    /* The original Windows engine may pass null optional strings. */\n    if ( s == NULL ) s = "(null)";\n'
if data.count(old) != 1:
    raise SystemExit("formatter anchor changed")
pathlib.Path(sys.argv[2]).write_bytes(data.replace(old, new))
