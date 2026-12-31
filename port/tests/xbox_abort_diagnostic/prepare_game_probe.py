#!/usr/bin/env python3
"""Generate private test-only entry/GL1 failure detail sources from exact public inputs."""
import hashlib
from pathlib import Path
import sys

PINS = {"xbox_main.cpp": "f72878972b71458e6b7af2ac0b43ccc16d44749fc5b6aafab3621ccde4848ab8",
        "xbox_pbgl_compat.cpp": "0cbc8095fda7a9c247efcc719cdc986f6d50ddaa6cb19a4450ea509908fd39c3"}

def once(text, old, new):
    if text.count(old) != 1:
        raise ValueError("missing or ambiguous exact source anchor")
    return text.replace(old, new, 1)

def generate(source):
    data = {}
    for name, sha in PINS.items():
        b = (source / name).read_bytes()
        if hashlib.sha256(b).hexdigest() != sha:
            raise ValueError("unexpected source: " + name)
        data[name] = b.decode()
    s = data['xbox_main.cpp']
    anchor = '// Generated port module table, not the NXDK dynamic-loader API.'
    s = once(s, anchor, 'extern "C" int port_xbox_abort_diag_init(const char *home);\n' + anchor)
    anchor = '    publish(2, 0, 0, 0);'
    s = once(s, anchor, '    if (!port_xbox_abort_diag_init(home)) return hold(2, "explicit abort diagnostic could not arm", GetLastError());\n' + anchor)
    data['xbox_main.cpp'] = s
    s = data['xbox_pbgl_compat.cpp']
    s = 'extern "C" void port_xbox_abort_diag_reason(const char *why);\n' + s
    anchor = '#include <stdint.h>'
    s = once(s, anchor, anchor + '\nextern "C" void port_xbox_abort_diag_texture_detail(const uint32_t values[20]);')
    anchor = '[[noreturn]] void hold(const char *why) {\n'
    s = once(s, anchor, anchor + '    port_xbox_abort_diag_reason(why);\n')
    anchor = 'bool release(pixels_t &pixels) {'
    helper = '''// Test-only numeric capture of the already-published terminal image receipt.
void diag_image_failure(unsigned path, GLenum error, bool released) {
    const volatile resource_receipt_t &r=duke_xbox_resource_receipt;
    const volatile chunk_receipt_t &c=duke_xbox_gl1_chunk_receipt;
    const bool matched=path==2 && c.status==4 && c.kind==r.kind && c.id==r.id && c.level==r.level && c.width==r.width && c.height==r.height;
    const uint32_t v[20]={r.kind,path,error,released?1u:0u,r.id,r.level,r.width,r.height,r.source_format,r.internal_format,r.native_type,r.input_bytes,r.scratch_bytes,r.expected_mips,r.free_before,r.free_converted,r.free_uploaded,r.free_released,matched?c.chunks:UINT32_MAX,matched?c.done:UINT32_MAX};
    port_xbox_abort_diag_texture_detail(v);
}
'''
    s = once(s, anchor, helper + anchor)
    s = once(s, '''        if(chunk_texture(p,1,t->name,target,level,internal,0,0,w,h,border,data)!=GL_NO_ERROR)
            hold("texture upload/release");''', '''        GLenum error=chunk_texture(p,1,t->name,target,level,internal,0,0,w,h,border,data);
        if(error!=GL_NO_ERROR) { diag_image_failure(2,error,true); hold("texture upload/release"); }''')
    s = once(s, '        if (error!=GL_NO_ERROR || !released) hold("texture upload/release");', '        if (error!=GL_NO_ERROR || !released) { diag_image_failure(1,error,released); hold("texture upload/release"); }')
    data['xbox_pbgl_compat.cpp'] = s
    return data

if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('usage: prepare_game_probe.py EXACT_PORT_PLATFORM NEW_DIR')
    out = Path(sys.argv[2])
    result = generate(Path(sys.argv[1]))
    out.mkdir(parents=True, exist_ok=False)
    for name, text in result.items():
        (out / name).write_bytes(text.encode())
        print(name, hashlib.sha256(text.encode()).hexdigest())
