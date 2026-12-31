#!/usr/bin/env python3
"""Generate the exact independent corrected public PBGL client-state owner."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:
    raise SystemExit("usage: prepare_xbox_pbgl_client_state.py PINNED_STATE_C NEW_C")
src,dst=map(pathlib.Path,sys.argv[1:])
raw=src.read_bytes()
if hashlib.sha256(raw).hexdigest()!="95c793e854f54448179ec251a74f4e5ef67d3b73453f36e04198cab2e9da5335":
    raise SystemExit("unexpected pinned PBGL state source")
old="  if (arr == VARR_TEXCOORD && pbgl.tex[pbgl.active_tex_cl].varray.enabled != value) {\n    pbgl.tex[pbgl.active_tex_cl].varray.enabled = value;\n    pbgl.tex[pbgl.active_tex_cl].varray.dirty = GL_TRUE;\n  } else if (pbgl.varray[arr].enabled != value) {\n    pbgl.varray[arr].enabled = value;\n    pbgl.varray[arr].dirty = GL_TRUE;\n  }\n"
new="  // Texture-coordinate client arrays have their own per-unit owner.\n  // A repeated enable/disable is a no-op, not a regular array operation.\n  varray_state_t *array;\n  if (arr == VARR_TEXCOORD) {\n    if (pbgl.active_tex_cl < 0 || pbgl.active_tex_cl >= TEXUNIT_COUNT) {\n      pbgl_set_error(GL_INVALID_OPERATION);\n      return;\n    }\n    array = &pbgl.tex[pbgl.active_tex_cl].varray;\n  } else {\n    if (arr >= VARR_COUNT) {\n      pbgl_set_error(GL_INVALID_ENUM);\n      return;\n    }\n    array = &pbgl.varray[arr];\n  }\n  if (array->enabled != value) {\n    array->enabled = value;\n    array->dirty = GL_TRUE;\n  }\n"
s=raw.decode()
if s.count(old)!=1:
    raise SystemExit("nonunique PBGL client-state seam")
out=s.replace(old,new,1).encode()
with dst.open("xb") as f:
    f.write(out)
print("generated PBGL client-state owner SHA256",hashlib.sha256(out).hexdigest())
