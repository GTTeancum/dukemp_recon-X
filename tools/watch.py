"""Watches the original program while it runs: what lies in memory at chosen instructions, and who wrote it. Observation only: nothing here has any say in what counts as STRICT.

Used by scenarios (Python files that import this module), on the disposable copy build/run/orig of `tools/runtest.py setup`. assets/ is never touched and no file of the program is changed: a stop is an
int3 in the memory of the process, put back before the instruction runs. The program gets a desktop of its own, so nothing is seen and nobody's keys or focus are taken; commands go into the buffer of its
console (cmd_add of prism3d.exe, 0x1a880) while it stands still.

  g = Game({'g_demo': '2'})                       settings that this run has in config.cfg
  g.stop('duke_base', 0xb6532, f)                 f(regs) at each time; regs: eax ... eip, and g.u32(a), g.f32(a, n), g.read(a, n)
  g.writes(address, f)                            f(regs) after each write to these four bytes (a register of the processor for that, up to four)
  g.at(5.0, 'map e06p03_a02')                     a command that many seconds after the first frame
  g.run(60)                                       until it ends, at most 60 s
"""
import ctypes as C, os, re, struct, sys, time
from ctypes import wintypes as w
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import pelib
ROOT = Path(__file__).resolve().parent.parent
k = C.WinDLL('kernel32', use_last_error=True); u = C.WinDLL('user32', use_last_error=True)
for f in (k.OpenThread, u.CreateDesktopW): f.restype = w.HANDLE
u.CreateDesktopW.argtypes = [w.LPCWSTR, C.c_void_p, C.c_void_p, w.DWORD, w.DWORD, C.c_void_p]; u.CloseDesktop.argtypes = [w.HANDLE]
k.ReadProcessMemory.argtypes = k.WriteProcessMemory.argtypes = [w.HANDLE, C.c_uint64, C.c_void_p, C.c_size_t, C.c_void_p]
k.FlushInstructionCache.argtypes = [w.HANDLE, C.c_uint64, C.c_size_t]; k.CloseHandle.argtypes = [w.HANDLE]
k.GetFinalPathNameByHandleW.argtypes = [w.HANDLE, w.LPWSTR, w.DWORD, w.DWORD]; k.TerminateProcess.argtypes = [w.HANDLE, w.UINT]
k.Wow64GetThreadContext.argtypes = k.Wow64SetThreadContext.argtypes = [w.HANDLE, C.c_void_p]; k.ContinueDebugEvent.argtypes = [w.DWORD] * 3


os.environ['_NO_DEBUG_HEAP'] = '1'  # or Windows gives a program with a debugger another heap, which fills new memory with a pattern: what malloc leaves in new memory would be made up


class SI(C.Structure): _fields_ = [('cb', w.DWORD), ('a', C.c_void_p), ('desktop', w.LPWSTR), ('c', C.c_void_p), ('b', w.DWORD * 8), ('d', w.WORD * 2), ('e', C.c_void_p * 4)]
class PI(C.Structure): _fields_ = [('p', w.HANDLE), ('t', w.HANDLE), ('pid', w.DWORD), ('tid', w.DWORD)]


REGS = {'edi': 0x9c, 'esi': 0xa0, 'ebx': 0xa4, 'edx': 0xa8, 'ecx': 0xac, 'eax': 0xb0, 'ebp': 0xb4, 'eip': 0xb8, 'flags': 0xc0, 'esp': 0xc4}  # in WOW64_CONTEXT
CMD_ADD, CMD_BUFFER, CMD_PENDING, CMD_FLUSH = 0x1a880, 0x98d50, 0x9bf58, 0x1a8e0


class Regs:
    def __init__(self, tid):
        self.h = k.OpenThread(0x1fffff, False, tid); self.c = (C.c_byte * 716)(); struct.pack_into('<I', self.c, 0, 0x1001f); self.dirty = False
        if not k.Wow64GetThreadContext(self.h, self.c): raise OSError(C.get_last_error())
    def __getattr__(self, n):
        if n in REGS: return struct.unpack_from('<I', self.c, REGS[n])[0]
        raise AttributeError(n)
    def set(self, n, v): struct.pack_into('<I', self.c, REGS[n] if isinstance(n, str) else n, v & 0xffffffff); self.dirty = True
    def done(self):
        if self.dirty and not k.Wow64SetThreadContext(self.h, self.c): raise OSError(C.get_last_error())
        k.CloseHandle(self.h)


class Game:
    def __init__(self, settings={}, args='', copy='orig', hidden=True, quiet=True):
        self.d = ROOT / 'build/run' / copy; self.cfg = self.d / 'duke/base/config.cfg'; self.stops = {}; self.ready = {}; self.base = {}; self.commands = []; self.step = {}; self.watched = {}; self.hits = {}
        self.settings = {'r_fullscreen': '0', 'gl_fullscreen': '0', 'dx8_fullscreen': '0', **({'ds8_sfx_volume': '0', 'ds8_music_volume': '0'} if quiet else {}), **settings}; self.args = args; self.hidden = hidden
        self.first = None; self.main = None; self.over = False; self.stop('prism3d', CMD_FLUSH, self._flush)

    # ---- memory
    def read(self, a, n):
        b = C.create_string_buffer(n); g = C.c_size_t(); return b.raw if k.ReadProcessMemory(self.p, a, b, n, C.byref(g)) else b''
    def write(self, a, x):
        g = C.c_size_t(); ok = k.WriteProcessMemory(self.p, a, x, len(x), C.byref(g)); k.FlushInstructionCache(self.p, a, len(x)); return ok
    def u32(self, a): b = self.read(a, 4); return struct.unpack('<I', b)[0] if b else None
    def f32(self, a, n=1): b = self.read(a, 4 * n); v = struct.unpack(f'<{n}f', b) if b else (None,) * n; return v if n > 1 else v[0]
    def text(self, a, n=64): return self.read(a, n).split(b'\0')[0].decode('latin1')
    def where(self, a):
        """module+offset of an address of code"""
        for key, b in self.base.items():
            if b <= a < b + self.size[key]: return f'{key}+{a - b:#x}'
        return hex(a)

    # ---- what to watch
    def stop(self, module, rva, f): self.stops.setdefault(module, {})[rva] = f; module in self.base and self._arm(module)
    def unstop(self, module, rva):
        self.stops[module].pop(rva); a = self.base[module] + rva; self.write(a, self.ready.pop(a)[0])
    def at(self, seconds, command): self.commands.append((seconds, command)); self.commands.sort(key=lambda c: c[0])
    def writes(self, a, f, r=None):
        """from inside a callback, for the thread that stands still there (its regs)"""
        n = next(i for i in range(4) if i not in self.watched or self.watched[i][0] == a); self.watched[n] = (a, f); dr7 = 0
        r.set(4 + 4 * n, a)
        for i in self.watched: dr7 |= 1 << 2 * i | 0xd << 16 + 4 * i
        r.set(0x18, dr7)
    def unwatch(self, r): self.watched.clear(); r.set(0x18, 0)

    def _arm(self, key):
        for rva in self.stops.get(key, {}):
            a = self.base[key] + rva
            if a not in self.ready: self.ready[a] = (self.read(a, 1), key, rva); self.write(a, b'\xcc')
    def _flush(self, r):
        now = time.time(); self.first = self.first or now; self.main = r; b = self.base['prism3d']
        while self.commands and now - self.first >= self.commands[0][0]:
            n = self.u32(b + CMD_PENDING)
            if self.read(b + CMD_BUFFER + 128 * n, 1) != b'\0': break
            c = self.commands.pop(0)[1]
            if callable(c): c(r)
            else: self.write(b + CMD_BUFFER + 128 * n, c.encode() + b'\0'); self.write(b + CMD_PENDING, struct.pack('<I', n + 1))

    # ---- the loop of a debugger
    def run(self, seconds):
        keep = self.cfg.read_text(encoding='latin1'); t = keep; self.size = {}
        for n, v in self.settings.items(): t, c = re.subn(rf'uset {n} "[^"]*"', f'uset {n} "{v}"', t); t += '' if c else f'uset {n} "{v}"\n'
        self.cfg.write_text(t, encoding='latin1'); desk = u.CreateDesktopW('dukemp_watch', None, None, 0, 0x10000000, None) if self.hidden else None
        si = SI(); si.cb = C.sizeof(SI); si.desktop = 'dukemp_watch' if desk else None; pi = PI(); exe = self.d / 'prism3d.exe'; line = C.create_unicode_buffer(f'"{exe}" {self.args}')
        try:
            if not k.CreateProcessW(str(exe), line, None, None, False, 2, None, str(self.d), C.byref(si), C.byref(pi)): raise OSError(C.get_last_error())
            self.p = pi.p; ev = (C.c_byte * 256)(); end = time.time() + seconds; self.crash = None
            while time.time() < end and not self.over:
                if not k.WaitForDebugEvent(C.byref(ev), 100): continue
                code, pid, tid = struct.unpack_from('<III', ev, 0); st = 0x10002
                if code == 3: self._module(*struct.unpack_from('<Q', ev, 16), struct.unpack_from('<Q', ev, 40)[0])
                elif code == 6: self._module(*struct.unpack_from('<QQ', ev, 16))
                elif code == 7: self._gone(struct.unpack_from('<Q', ev, 16)[0])
                elif code == 5 and pid == pi.pid: k.ContinueDebugEvent(pid, tid, st); break
                elif code == 1: st = self._exception(ev, tid)
                k.ContinueDebugEvent(pid, tid, st)
        finally:
            k.TerminateProcess(pi.p, 0); k.DebugActiveProcessStop(pi.pid); k.CloseHandle(pi.p); k.CloseHandle(pi.t); desk and u.CloseDesktop(desk); time.sleep(0.3); self.cfg.write_text(keep, encoding='latin1')
        return self

    def _module(self, file, base):
        s = C.create_unicode_buffer(500); k.GetFinalPathNameByHandleW(file, s, 500, 0); k.CloseHandle(file); key = Path(s.value).stem.lower(); d = str(self.d).lower()
        if d in s.value.lower() and key in pelib.PATHS: self.base[key] = base; self.size[key] = pelib.mod(key).size; self._arm(key)

    def _gone(self, base):
        """the program loads its libraries, drops them and loads them again: the stops have to be set again then"""
        for key in [x for x, b in self.base.items() if b == base]:
            del self.base[key]; self.ready = {a: s for a, s in self.ready.items() if s[1] != key}
    def missing(self): return [(key, hex(rva)) for a, (_, key, rva) in self.ready.items() if self.read(a, 1) != b'\xcc'] + [(key, hex(rva)) for key, s in self.stops.items() for rva in s if key not in self.base]

    def _exception(self, ev, tid):
        ex = struct.unpack_from('<I', ev, 16)[0]; a = struct.unpack_from('<Q', ev, 32)[0]
        if ex in (0x80000003, 0x4000001f):
            if a not in self.ready: return 0x10002
            old, key, rva = self.ready[a]; r = Regs(tid); self.hits[key, rva] = self.hits.get((key, rva), 0) + 1; r.set('eip', a)
            self.stops[key][rva](r)
            if a in self.ready: self.write(a, old); r.set('flags', r.flags | 0x100); self.step[tid] = a
            r.done(); return 0x10002
        if ex in (0x80000004, 0x4000001e):
            r = Regs(tid); dr6 = struct.unpack_from('<I', r.c, 0x14)[0]
            if tid in self.step:
                a = self.step.pop(tid)
                if a in self.ready: self.write(a, b'\xcc')
            for i, (at, f) in list(self.watched.items()):
                if dr6 >> i & 1: f(r)
            r.set(0x14, 0); r.done(); return 0x10002
        if ex in (0xc0000005, 0xc0000094, 0xc000001d) and struct.unpack_from('<I', ev, 168)[0] == 0: self.crash = self.where(a)
        return 0x80010001
