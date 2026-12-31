"""The modules of the original (one exe, DLLs) as groups of objects in one program.

  python -I port/tools/modules.py units                        lines "module;unit" for CMake: config/link.json without the units of port/replaced.txt, with their replacements;
                                                                then granny.dll: config/units_granny.json in the order of the addresses, and the drafts of port/drafts.json that are units
  python -I port/tools/modules.py isolate MODULE OUT.a TOOLS [LIB.a ...] < list of objects      see below
  python -I port/tools/modules.py table OUT.cpp MODULE.a...    the table of names for port/engine/modules.cpp

isolate: every name that the objects of MODULE define gets the ending .MODULE, so that modules cannot see each other's functions, inline functions and operator new: in the
original each DLL has its own. Names that remain open come from p3shared, which keeps its names, from SDL and the C library, or from a module in LIB (NEEDS: pmd for duke_base, granny for skmod).
The addresses of static constructors move from .init_array/.ctors (Apple: __mod_init_func) to a section ctor_MODULE; port_open_module runs them when the original would load the DLL, and before that those of the module it NEEDS.
TOOLS: folder with llvm-nm, llvm-ar and llvm-objcopy (Android), or with nm, ar and objcopy of MinGW.
"""
import json, os, re, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
FILE = {'loaders': 'sys/loaders', 'gl': 'sys/gl', 'ds8': 'sys/ds8', 'input': 'sys/input', 'psm': 'sys/psm', 'pmd': 'sys/pmd', 'skmod': 'sys/skmod', 'client': 'sys/client', 'duke_base': 'duke/sys/duke_base', 'prism3d': '', 'p3shared': 'p3shared', 'granny': 'granny'}
NEEDS = {'duke_base': 'pmd', 'skmod': 'granny'}  # linked with the import library of the other; the same in port/CMakeLists.txt
EXTRA = {'prism3d': ['port/engine/window.cpp', 'port/engine/touch.cpp', 'port/engine/controls.cpp', 'port/engine/check.cpp'], 'granny': ['port/granny/bink_assembler.c', 'port/granny/win32.cpp']}

HEAD = """#ifdef _WIN32
#define CTOR_SECTION(x) __attribute__((section(x), used)) static
#define FIRST(m) (&a_##m + 1)
#define LAST(m) (&z_##m)
#elif defined(__APPLE__)  // the linker makes the two names for every section
#define CTOR_SECTION(x) [[maybe_unused]] static
#define CTOR_ENTRY(m) __attribute__((section("__DATA,ctor_" #m), used)) static port_constructor_t e_##m = 0; \
	extern port_constructor_t f_##m[] __asm__("section$start$__DATA$ctor_" #m); extern port_constructor_t l_##m[] __asm__("section$end$__DATA$ctor_" #m);
#define FIRST(m) f_##m
#define LAST(m) l_##m
#else  // the linker makes the two names for a section whose name is a word of C
#define CTOR_SECTION(x) [[maybe_unused]] static
#define CTOR_ENTRY(m) __attribute__((section("ctor_" #m), used, retain)) static port_constructor_t e_##m = 0;  // so that every module has the section
#define FIRST(m) __start_ctor_##m
#define LAST(m) __stop_ctor_##m
#endif
#ifdef DUKEMP_XBOX
#define CTOR_VALUE port_constructor_t const
#else
#define CTOR_VALUE port_constructor_t
#endif"""


def units(xbox=False):
    new = {l.split()[0]: l.split()[1] for l in (ROOT / 'port/replaced.txt').read_text().splitlines() if l and l[0] != '#'}
    if xbox:
        for u in ('src/gl/gl_dll.cpp', 'src/gl/gl.cpp', 'src/gl/gl_read.cpp'):
            if new.get(u) != 'port/platform/render.cpp':
                raise SystemExit(f'Unexpected original Xbox GL replacement map: {u}')
            del new[u]
    for m, c in json.loads((ROOT / 'config/link.json').read_text()).items():
        if not isinstance(c, dict): continue
        l = []
        for u in c['objects']:
            if not u or not u.endswith('.cpp'): continue
            u = new.get(u, u)
            if u != '-' and u not in l and (ROOT / u).exists(): l.append(u)
        for u in l + [x for x in EXTRA.get(m, []) if x not in l]: print(f'{m};{u}')
    address = lambda u: int(re.search(r'0x([0-9a-f]+)', (ROOT / u).read_text(encoding='latin1'))[1], 16)  # the first line of a unit has it; the order of the static constructors
    l = sorted((u['src'] for u in json.loads((ROOT / 'config/units_granny.json').read_text())['units'] if u['src'] not in new), key=address)
    l += [d['whole'] for d in json.loads((ROOT / 'port/drafts.json').read_text()) if 'whole' in d]
    for u in l + EXTRA['granny']: print(f'granny;{u}')


def tool(d, n):
    for p in (Path(d) / f'llvm-{n}.exe', Path(d) / f'llvm-{n}', Path(d) / f'{n}.exe', Path(d) / n):
        if p.exists(): return str(p)
    raise SystemExit(f'no {n} in {d}')


def names(nm, files):
    d, u = set(), set()
    for i in range(0, len(files), 100):
        for l in subprocess.run([nm, '-g', *files[i:i + 100]], capture_output=True, text=True, check=True).stdout.splitlines():
            m = re.match(r'(?:[0-9a-f]+)? *([A-Za-z]) (\S+)$', l)
            if m: (u if m[1] in 'Uw' else d).add(m[2])
    return d, u - d


def apple(path): return open(path, 'rb').read(4) == b'\xcf\xfa\xed\xfe'


def nxdk_coff_ctors(path, expected):
    """Read-only receipt for ordinary compiler-generated i386 COFF ctor entries."""
    b = Path(path).read_bytes()
    def need(ok):
        if not ok: raise SystemExit(f'Unqualified NXDK COFF constructor metadata: {path}')
    need(len(b) >= 20)
    machine, count, _, sym, nsym, opt, _ = struct.unpack_from('<HHIIIHH', b)
    need(machine == 0x14c and count and not opt and 20+40*count <= len(b))
    end = sym + 18*nsym
    need(sym >= 20+40*count and end+4 <= len(b))
    length = struct.unpack_from('<I', b, end)[0]
    need(length >= 4 and end+length <= len(b))
    strings = b[end:end+length]
    def str_at(off):
        need(4 <= off < len(strings))
        z = strings.find(b'\0', off); need(z >= off)
        return strings[off:z].decode('ascii')
    def section_name(raw):
        raw = raw.rstrip(b'\0')
        if raw.startswith(b'/'):
            need(raw[1:].isdigit()); return str_at(int(raw[1:]))
        return raw.decode('ascii')
    symbols = {}; i = 0
    while i < nsym:
        off = sym+18*i; raw = b[off:off+8]; aux = b[off+17]
        need(i+aux < nsym)
        symbols[i] = str_at(struct.unpack_from('<I',raw,4)[0]) if raw[:4] == b'\0'*4 else raw.rstrip(b'\0').decode('ascii')
        i += 1+aux
    receipt = []
    for i in range(count):
        at = 20+40*i; name = section_name(b[at:at+8]); size, data, rel = struct.unpack_from('<III', b, at+16); nr = struct.unpack_from('<H', b, at+32)[0]
        if name != expected:
            need(not name.startswith(('.CRT$XC','.ctors','.init_array','ctor_')))
            continue
        need(size and size%4 == 0 and nr == size//4 and data+size <= len(b) and rel+10*nr <= len(b))
        records = []
        for j in range(nr):
            addr, index, kind = struct.unpack_from('<IIH', b, rel+10*j)
            need(addr == 4*j and kind == 6 and index in symbols)
            records.append((addr,kind,symbols[index]))
        receipt.append((b[data:data+size],records))
    return receipt


def move_constructors(path, m):
    """Mach-O: gives the section __mod_init_func of an object file another name and makes it plain data; llvm-objcopy cannot do that there"""
    b = bytearray(Path(path).read_bytes()); count = struct.unpack_from('<I', b, 16)[0]; at = 32; name = f'ctor_{m}'.encode(); assert len(name) <= 16
    for _ in range(count):
        cmd, size = struct.unpack_from('<II', b, at)
        if cmd == 0x19:  # LC_SEGMENT_64, in an object file one with all sections of 80 bytes
            for s in range(at + 72, at + 72 + 80 * struct.unpack_from('<I', b, at + 64)[0], 80):
                if b[s:s + 16].rstrip(b'\0') == b'__mod_init_func':
                    b[s:s + 32] = name.ljust(16, b'\0') + b'__DATA'.ljust(16, b'\0'); struct.pack_into('<I', b, s + 64, 0x10000000)  # S_REGULAR, S_ATTR_NO_DEAD_STRIP
        at += size
    Path(path).write_bytes(b)


def xbox_menu_thumbnail_bridge(module, defined, undefined, rename, enabled, nxdk, sym='_port_xbox_menu_thumbnail_eligible'):
    """A private native capture call, not a logical DLL-open dependency."""
    if not enabled:
        return
    if not nxdk:
        raise SystemExit('Xbox menu thumbnail bridge requires NXDK COFF')
    target = sym + '.duke_base'
    if module == 'duke_base':
        if sym not in defined or sym in undefined or rename.get(sym) != target:
            raise SystemExit('Unqualified menu thumbnail definition owner')
    elif module == 'prism3d':
        if sym not in undefined or sym in defined or sym in rename:
            raise SystemExit('Unqualified menu thumbnail import owner')
        rename[sym] = target
    elif sym in defined or sym in undefined or sym in rename:
        raise SystemExit('Unexpected menu thumbnail module owner')


def isolate(m, out, tools, libs):
    objs = sys.stdin.read().split(); out = Path(out); d, u = names(tool(tools, 'nm'), objs); work = out.with_suffix('.dir'); work.mkdir(parents=True, exist_ok=True)
    ren = {} if m == 'p3shared' else {x: f'{x}.{m}' for x in d if x not in ('main', '_main')}  # main: port/tests/granny_dump.cpp
    for l in libs:
        k = Path(l).stem
        have = names(tool(tools, 'nm'), [l])[0]; ren.update({x: f'{x}.{k}' for x in u if f'{x}.{k}' in have})
    thumb = os.environ.get('DUKEMP_XBOX_MENU_THUMBNAIL', '0')
    if thumb not in ('0', '1'):
        raise SystemExit('Invalid Xbox menu thumbnail bridge option')
    checkpoint = os.environ.get('DUKEMP_XBOX_CHECKPOINT_THUMBNAIL', '0')
    if checkpoint not in ('0', '1') or (checkpoint == '1' and thumb != '1'):
        raise SystemExit('Invalid Xbox checkpoint thumbnail bridge option')
    nxdk = bool(os.environ.get('DUKEMP_NXDK_COFF_OBJCOPY'))
    xbox_menu_thumbnail_bridge(m, d, u, ren, thumb == '1', nxdk)
    xbox_menu_thumbnail_bridge(m, d, u, ren, checkpoint == '1', nxdk, '_port_xbox_checkpoint_thumbnail_eligible')
    r = work / 'names.txt'; t = ''.join(f'{a} {b}\n' for a, b in sorted(ren.items())); same = r.exists() and r.read_text() == t
    if not same: r.write_text(t)
    nxdk_copy = os.environ.get('DUKEMP_NXDK_COFF_OBJCOPY')
    mode = 'nxdk-coff:' + str(Path(nxdk_copy).resolve()) if nxdk_copy else 'default'
    backend = work / 'backend.txt'
    same_backend = backend.exists() and backend.read_text() == mode
    same = same and same_backend
    if not same_backend: backend.write_text(mode)
    if nxdk_copy:
        if not Path(nxdk_copy).is_file(): raise SystemExit(f'No explicit NXDK COFF objcopy: {nxdk_copy}')
        same = False  # initial NXDK backend always revalidates ordinary COFF
        mac = False; ctor = f'ctor_{m}$m'
        cmd = [nxdk_copy, f'--redefine-syms={r}', '--rename-section', f'.CRT$XCU={ctor}', '--remove-section', '.drectve']
    else:
        mac = apple(objs[0]); cmd = [tool(tools, 'objcopy'), f'--redefine-syms={r}']
        if not mac: cmd += ['--rename-section', f'.init_array=ctor_{m}', '--rename-section', f'.ctors=ctor_{m}$m', '--remove-section', '.drectve']
    def one(x):
        i, o = x; n = work / f'{i:03}_{Path(o).name}'
        if not (same and n.exists() and n.stat().st_mtime > max(os.stat(o).st_mtime, os.stat(__file__).st_mtime)): 
            if nxdk_copy: before = nxdk_coff_ctors(o, '.CRT$XCU')
            subprocess.run([*cmd, o, str(n)], check=True)
            if nxdk_copy:
                want = [(raw, [(a,k,ren.get(symbol,symbol)) for a,k,symbol in records]) for raw,records in before]
                if nxdk_coff_ctors(n,ctor) != want: raise SystemExit(f'NXDK constructor relocation/order changed: {o}')
            if mac: move_constructors(n, m)
        return str(n)
    with ThreadPoolExecutor(6) as ex: new = list(ex.map(one, enumerate(objs)))
    out.unlink(missing_ok=True)
    for i in range(0, len(new), 100): subprocess.run([tool(tools, 'ar'), 'qcS', str(out), *new[i:i + 100]], check=True)
    subprocess.run([tool(tools, 'ar'), 's', str(out)], check=True)


def table(out, tools, libs):
    # 32-bit Windows and Apple put _ in front of the names of C; asm names are given as the object file has them
    all_defined = names(tool(tools, 'nm'), libs)[0]
    under = '_' if any(n in all_defined for n in ('_DLL_register', *('_DLL_register.' + Path(l).stem for l in libs))) else ''
    want = set()
    for p in [*(ROOT / 'src').rglob('*.cpp'), *(ROOT / 'port').rglob('*.cpp')]: want.update(re.findall(r'GetProcAddress\([^;]*?, "(\w+)"\)', p.read_text(encoding='latin1')))
    s = ['// Generated by port/tools/modules.py: the names that modules look up in each other.', '#include "modules.h"', HEAD]; e = []
    for l in libs:
        m = Path(l).stem; have = names(tool(tools, 'nm'), [l])[0]; end = '' if m == 'p3shared' else '.' + m; l = sorted(n for n in want if under + n + end in have)
        s += [f'extern char s_{m}_{n} __asm__("{under}{n}{end}");' for n in l]
        s += [f'static const port_symbol_t t_{m}[] = {{', *(f'\t{{ "{n}", &s_{m}_{n} }},' for n in l), '\t{ 0, 0 }', '};']
        # the ends of the section with the constructors; the linker sorts what follows the $
        s += [f'CTOR_SECTION("ctor_{m}$a") CTOR_VALUE a_{m} = 0;', f'CTOR_SECTION("ctor_{m}$z") CTOR_VALUE z_{m} = 0;', '#ifndef _WIN32', '#ifndef __APPLE__', f'extern "C" port_constructor_t __start_ctor_{m}[], __stop_ctor_{m}[];', '#endif', f'CTOR_ENTRY({m})', '#endif']
        e.append(f'\t{{ "{FILE[m]}", t_{m}, FIRST({m}), LAST({m}), {json.dumps(FILE[NEEDS[m]]) if m in NEEDS else 0}, false }},')
    s += ['port_module_t port_modules[] = {', *e, '\t{ 0, 0, 0, 0, 0, false }', '};', '']
    Path(out).write_bytes('\n'.join(s).encode())


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == 'units': units()
    elif a[0] == 'units-xbox': units(True)
    elif a[0] == 'isolate': isolate(a[1], a[2], a[3], a[4:])
    else: table(a[1], a[2], a[3:])
