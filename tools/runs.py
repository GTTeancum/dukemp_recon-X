"""Plays the original program and the port with the same clock and the same random numbers and compares, frame by frame, what moves and what is drawn. Observation only, like tools/watch.py.

  python -I tools/runs.py original OUT 'play demo000' [--frames 780] [--copy orig] [--from PORT_RUN]
  python -I tools/runs.py port OUT 'play demo000' [--env DUKEMP_PLAIN=1 ...]
  python -I tools/runs.py compare OUT1 OUT2

With an empty command the demo behind the menu (--demo N) is recorded from the start. --from RUN: the original begins like that run of the port (its start.json).
The original: tmr_read of prism3d.exe answers 1 s + 33,333 us for each picture so far, the clock of the engine and the two sequences of random numbers begin as in the port, and every sound is over at once, in both.
Both write state.txt (a line for each frame with the place in the sequence of rand(), then the objects: uid, class, place, velocity, rotation as bits) and draws.txt (all shaders in the order in which they are drawn).
A tool to find where two runs part, not a test that must pass: port/docs/ROUNDING.md says which differences are accepted.
"""
import argparse, json, os, shutil, struct, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
ROOT = Path(__file__).resolve().parent.parent; STEP = 33333
TMR_READ, SYS_FRAME, SYS_TIME, SWAP, FLUSH, TIMER, POOLS, WINDOW = 0x2c70, 0x24f0, 0x76438, 0x1f990, 0x1f790, 0x75b9c, 0xa0890, 0xa1c70     # prism3d.exe
SND_PLAYING = 0x2dc0     # ds8.dll
RAND = 0x5e305     # msvcrt.dll of Windows 11: eax + 0x14 is the place in the sequence


def original(a):
    import watch
    class Game(watch.Game):
        def _module(self, file, base):
            s = watch.C.create_unicode_buffer(500); watch.k.GetFinalPathNameByHandleW(file, s, 500, 0)
            if s.value.lower().endswith('\\msvcrt.dll'): self.base['msvcrt'] = base; self.size['msvcrt'] = 0xc0000; self._arm('msvcrt')
            super()._module(file, base)
    g = Game({'s_music_enabled': '0', 's_sfx_enabled': '0', 'g_demo': a.demo}, copy=a.copy); out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    S = {'swaps': 0, 'frame': 0, 'rand': 0, 'on': False, 'worlds': 0}; state, draws, names, seen = [], [], {}, {}; start = json.loads((Path(a.like) / 'start.json').read_text()) if a.like else None

    def tmr(r):
        if not S['frame'] and g.where(g.u32(r.esp)).startswith('p3shared'): return     # p3shared.dll measures the processor with it: the clock has to go
        r.set('eax', (v := 1000000 + S['swaps'] * STEP) & 0xffffffff); r.set('edx', v >> 32); r.set('eip', g.u32(r.esp)); r.set('esp', r.esp + 4)
    def over(r): r.set('eax', -1); r.set('eip', g.u32(r.esp)); r.set('esp', r.esp + 8)     # no sound lasts: when one ends is the clock of the sound card, and grenades, flashes and talk wait for it
    def swap(r): S['swaps'] += 1
    def rand(r): S['rand'] = r.eax + 0x14; g.unstop('msvcrt', RAND)
    def classname(e):
        v = g.u32(e)
        if v not in names:
            f = g.u32(v + 4); c = g.read(f, 6); p = struct.unpack('<I', c[1:5])[0]
            names[v] = g.text(p) if c[0] == 0xb8 else g.text(g.u32(p)) if c[0] == 0xa1 else f'?{c.hex()}'
        return names[v]
    def turn(r):
        """before each turn of the engine: what the last one has done"""
        b = g.base['prism3d']; S['frame'] += 1
        if S['frame'] == 1: g.write(g.u32(b + TIMER), struct.pack('<Q', 1000000 - a.first))     # vtimer_t::last of the clock of the engine
        if S['frame'] == a.at:
            if start: g.write(b + SYS_TIME, struct.pack('<d', start['time'])); S['rand'] and g.write(S['rand'], struct.pack('<I', start['rand']))
            if a.command: n = g.u32(b + watch.CMD_PENDING); g.write(b + watch.CMD_BUFFER + 128 * n, a.command.encode() + b'\0'); g.write(b + watch.CMD_PENDING, struct.pack('<I', n + 1))
            S['on'] = True
        if not S['on']: return
        if S['frame'] > a.at + a.frames: g.over = True; return
        t = struct.unpack('<d', g.read(b + SYS_TIME, 8))[0]; state.append(f'frame {t * 1000:.3f} {g.u32(S["rand"]) if S["rand"] else 0:08x}')
        e = g.u32(b + WINDOW + 8) if g.read(b + WINDOW, 1) != b'\0' else 0
        if not e: return
        n = g.u32(g.u32(e + 0xe0) + 0x368); found = []     # the list of all entities of its level
        while n:
            _, n, e = struct.unpack('<3I', g.read(n, 12))
            m = g.read(e, 0x1cc)
            if len(m) < 0x1cc: break
            if m[0x48] & 1:
                x = m[0x18c:0x198] + m[0x1c0:0x1cc] + m[0x1a8:0x1b4]; uid = struct.unpack_from('<i', m, 0x74)[0]; c = classname(e); found.append((uid, c, x, e))
        for uid, c, x, e in found:
            if seen.get(uid) != x or uid < 0: state.append(f'{uid} {c} ' + ' '.join(f'{v:08x}' for v in struct.unpack('<9I', x)) + ' 0'); seen[uid] = x
            if c == 'actor_debris':
                d = g.u32(e + 0xca0)
                while d: m = g.read(d, 0x78); v = struct.unpack_from('<9I', m, 0x18)[:6] + struct.unpack_from('<3I', m, 0); state.append(f'{uid} debris ' + ' '.join(f'{x:08x}' for x in v) + f' {m[0x64]}'); d = struct.unpack_from('<I', m, 0x68)[0]
                d = g.u32(e + 0xca4)
                while d: m = g.read(d, 0x94); v = struct.unpack_from('<3I', m, a.pos) + struct.unpack_from('<3I', m, 0x30) + struct.unpack_from('<I', m, a.sz) + struct.unpack_from('<I', m, 0x4c) + struct.unpack_from('<I', m, 0x40); state.append(f'{uid} particle ' + ' '.join(f'{x:08x}' for x in v) + f' {m[0x8c]}'); d = struct.unpack_from('<I', m, 0x2c)[0]
    items = {}
    def flush(r):
        if not S['on']: return
        b = g.base['prism3d']; t = struct.unpack('<d', g.read(b + SYS_TIME, 8))[0]
        if S.get('drawn') != t: draws.append(f'frame {t * 1000:.3f}'); S['drawn'] = t
        n = g.u32(b + POOLS)
        while n:
            _, n, pool = struct.unpack('<3I', g.read(n, 12)); ops, _, q = struct.unpack('<3I', g.read(pool, 12)); name = items.get(ops) or items.setdefault(ops, g.text(g.u32(ops + 4)))
            while q:
                _, q, k = struct.unpack('<3I', g.read(q, 12)); m = g.read(k, 0x2c); it, count, prio, z = struct.unpack_from('<I', m, 8)[0], struct.unpack_from('<I', m, 0x1c)[0], *struct.unpack_from('<2i', m, 0x24)
                h = g.read(it, 0x98); draws.append(f"{h[0x58:].split(bytes(1))[0].decode('latin1')} {struct.unpack_from('<I', h, 4)[0]} {struct.unpack_from('<I', m, 4)[0]} {prio} {z} {count} {name} {it:08x}")
    g.stop('prism3d', TMR_READ, tmr); g.stop('prism3d', SWAP, swap); g.stop('prism3d', SYS_FRAME, turn); g.stop('prism3d', FLUSH, flush); g.stop('msvcrt', RAND, rand); g.stop('ds8', SND_PLAYING, over); t = time.time(); g.run(a.time)
    (out / 'state.txt').write_text('\n'.join(state) + '\n'); (out / 'draws.txt').write_text('\n'.join(draws) + '\n'); print(f'{S["frame"]} turns, {S["swaps"]} pictures, {len(state)} and {len(draws)} lines, {time.time() - t:.0f} s, crash {g.crash}')


def port(a):
    out = Path(a.out).resolve(); shutil.rmtree(out, ignore_errors=True); out.mkdir(parents=True); ms = a.at * STEP // 1000 + 1
    keys = a.script.replace('|', '\n') + '\n' if a.script else ''
    (out / 'script.txt').write_text(f'1 short\n1 uset s_music_enabled 0\n1 uset s_sfx_enabled 0\n1 uset g_demo {a.demo}\n{max(ms - 100, 1)} state state.txt\n{ms} draws draws.txt\n{ms} {a.command}\n{keys}{ms + a.frames * 34} quit\n', newline='\n')
    e = {**os.environ, 'DUKEMP_DATA': str(ROOT / 'assets/gog'), 'DUKEMP_HIDDEN': '1', 'DUKEMP_WINDOW': '640x480', 'SDL_AUDIO_DRIVER': 'dummy', 'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_STEP': str(STEP), 'DUKEMP_FAST': '1', **dict(x.split('=', 1) for x in a.env)}
    c = subprocess.run([str(Path(a.exe).resolve())], cwd=out, env=e, timeout=a.time, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
    f = [l for l in (out / 'state.txt').open() if l.startswith('frame') and float(l.split()[1]) <= ms][-1].split(); (out / 'start.json').write_text(json.dumps({'time': float(f[1]) / 1000, 'rand': int(f[2], 16)})); print('exit code', c, 'starts at', f[1:])


def frames(f):
    out, now = [], None
    for l in open(f, encoding='latin1'):
        w = l.split()
        if w[0] == 'frame': now = (w[1], w[2] if len(w) > 2 else '', []); out.append(now)
        elif now: now[2].append(w)
    return out


def real(x): return struct.unpack('<f', struct.pack('<I', int(x, 16)))[0]


def compare(a):
    """the first difference of each kind, and how large they get; frames are paired by their time, from the second picture after the command on, when the level is there"""
    one, two = Path(a.out), Path(a.command); A = frames(one / 'state.txt'); B = {t: (r, l) for t, r, l in frames(two / 'state.txt')}; first, worst, P, Q = {}, {}, {}, {}; common = [f for f in A if f[0] in B]
    note = lambda k, *v: first.setdefault(k, v); far = lambda x, y: max(abs(real(u) - real(v)) for u, v in zip(x[:3], y[:3])); print(len(A), 'and', len(B), 'frames,', len(common), 'at the same time')
    for n, (t, r, l) in enumerate(common):
        r2, l2 = B[t]; r != r2 and note('random numbers', t, r, r2)
        for old, new in ((P, l), (Q, l2)):
            for w in new:
                if int(w[0]) > 0: old[int(w[0]), w[1]] = w[2:11]
        if n < 2: continue
        for k in sorted({w[1] for w in l + l2 if int(w[0]) < 0}):     # things without a number: in their order
            x, y = ([w[2:11] for w in m if w[1] == k and int(w[0]) < 0] for m in (l, l2))
            if len(x) != len(y): note(f'number of {k}', t, len(x), len(y))
            elif x != y: d = max(map(far, x, y)); note(k, t, next((i, [(real(u), real(v)) for u, v in zip(p, q) if u != v]) for i, (p, q) in enumerate(zip(x, y)) if p != q)); worst[k] = max(worst.get(k, 0), d)
        for k in {(int(w[0]), w[1]) for w in l + l2 if int(w[0]) > 0}:
            if (k in P) != (k in Q): note(f'only in one: {k[1]} {k[0]}', t)
            elif P[k] != Q[k]: s = f'{k[1]} {k[0]}'; note(s, t, {('x', 'y', 'z', 'vx', 'vy', 'vz', 'yaw', 'pitch', 'roll')[i]: (real(u), real(v)) for i, (u, v) in enumerate(zip(P[k], Q[k])) if u != v}); worst[s] = max(worst.get(s, 0), far(P[k], Q[k]))
    for k, v in sorted(first.items(), key=lambda x: float(x[1][0]))[:a.show]: print(f'  first difference, {k}: {str(v)[:230]}' + (f'; farthest apart {worst[k]:.4g}' if k in worst else ''))
    if not first: print('  states and random numbers are the same in all of them')
    A, B = frames(one / 'draws.txt'), {t: l for t, _, l in frames(two / 'draws.txt')}; kinds = {}; pairs = [(t, l, B[t]) for t, _, l in A if t in B]
    for t, l, m in pairs[2:]:
        x, y = [w[0] for w in l], [w[0] for w in m]; k = 'same' if x == y else 'same shaders, other order' if sorted(x) == sorted(y) else 'other shaders'; kinds.setdefault(k, []).append((t, l, m))
    print('draws:', {k: len(v) for k, v in kinds.items()})
    for k in ('same shaders, other order', 'other shaders'):
        for t, l, m in kinds.get(k, [])[:a.draws]: x, y = [w[0] for w in l], [w[0] for w in m]; i = next((i for i, (u, v) in enumerate(zip(x, y)) if u != v), min(len(x), len(y))); print(f'  {k}: {t}, at {i} of {len(x)} and {len(y)}:', *('\n      ' + ' | '.join(w) for w in l[i:i + 3]), '\n     -', *('\n      ' + ' | '.join(w) for w in m[i:i + 3]))


if __name__ == '__main__':
    p = argparse.ArgumentParser(); p.add_argument('what', choices=['original', 'port', 'compare']); p.add_argument('out'); p.add_argument('command'); p.add_argument('--frames', type=int, default=780); p.add_argument('--first', type=int, default=STEP); p.add_argument('--copy', default='orig'); p.add_argument('--demo', default='0', help='g_demo: the demo behind the menu is the next one')
    p.add_argument('--from', dest='like'); p.add_argument('--env', nargs='*', default=[]); p.add_argument('--exe', default=str(ROOT / 'build/run/pc/dukemp.exe')); p.add_argument('--time', type=float, default=110); p.add_argument('--at', type=int, default=2, help='turn of the engine at which the records begin')
    p.add_argument('--show', type=int, default=14); p.add_argument('--draws', type=int, default=1); p.add_argument('--script', default=''); p.add_argument('--pos', type=lambda s: int(s, 0), default=0); p.add_argument('--sz', type=lambda s: int(s, 0), default=0x10); a = p.parse_args(); {'original': original, 'port': port, 'compare': compare}[a.what](a)
