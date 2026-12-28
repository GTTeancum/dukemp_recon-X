"""Plays the original program and the port with the same clock and the same random numbers and compares, frame by frame, what moves and what is drawn. Observation only, like tools/watch.py.

  python -I tools/runs.py original OUT 'play demo000' [--frames 780] [--copy orig] [--from PORT_RUN]
  python -I tools/runs.py port OUT 'play demo000' [--env DUKEMP_PLAIN=1 ...]
  python -I tools/runs.py compare OUT1 OUT2
  python -I tools/runs.py control          the comparison must find made-up differences, and nothing in equal runs (part of tools/verify.py)

With an empty command the demo behind the menu (--demo N) is recorded from the start. --from RUN: the original begins like that run of the port (its start.json).
The original: tmr_read of prism3d.exe answers 1 s + 33,333 us for each picture so far, the clock of the engine and the two sequences of random numbers begin as in the port, and every sound is over at once, in both.
Both write state.txt (a line for each frame with the place in the sequence of rand(), then the objects that have changed: uid, class, place, velocity, rotation as bits; health, state and animation of figures;
each piece of debris; how many objects there are) and draws.txt (all shaders in the order in which they are drawn, and the camera).
A tool to find where two runs part, not a test that must pass: port/docs/ROUNDING.md says which differences are accepted.
"""
import argparse, json, os, shutil, struct, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
ROOT = Path(__file__).resolve().parent.parent; STEP = int(os.environ.get("DUKEMP_STEP", 33333))
TMR_READ, SYS_FRAME, SYS_TIME, SWAP, FLUSH, TIMER, POOLS, WINDOW = 0x2c70, 0x24f0, 0x76438, 0x1f990, 0x1f790, 0x75b9c, 0xa0890, 0xa1c70     # prism3d.exe
SND_PLAYING = 0x2dc0     # ds8.dll
CAMERA, PLAYER_STATS = 0xa1278, 0x111c     # prism3d.exe: rend_camera; actor_player_e::field_111c
MINDS = {'boss_wozma': (0xb38, 0, 0), 'boss_porkchopper': (0x145c, 0x145a, 1), 'boss_queenroach': (0x1690, 0x16cc, 4), 'boss_mechnukem_head': (0x1090, 0xf4c, 4)}     # health, state and its size, as mind() of port/include/play_report.h
DIRTY = 0x98c, 0x98d     # object_e: t_dirty, w_pos_dirty
ZERO = ' '.join(['00000000'] * 9)
PIECES = ('debris', 'particle')     # many in one object, all with its number, written in every frame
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
    def mind(e, m, c):
        user = struct.unpack_from('<I', m, 0x4c)[0]
        if user & 0x100 and m[0x48] & 2: s = g.u32(e + PLAYER_STATS); return struct.pack('<f', struct.unpack('<h', g.read(s, 2))[0] if s else 0) + g.read(e + 0xb7c, 4) + g.read(e + 0xc10, 4)
        if user & 0x20 and c.startswith('monst_'): return g.read(e + 0xb84, 4) + g.read(e + 0xb94, 4) + g.read(e + 0xc68, 4)
        if c in MINDS: h, s, n = MINDS[c]; return g.read(e + h, 4) + g.read(e + s, n).ljust(4, b'\0') + bytes(4)
    def say(what): b = g.base['prism3d']; n = g.u32(b + watch.CMD_PENDING); g.write(b + watch.CMD_BUFFER + 128 * n, what.encode() + b'\0'); g.write(b + watch.CMD_PENDING, struct.pack('<I', n + 1))
    todo = [(int(n), what) for n, what in (l.split(' ', 1) for l in a.script.split('|') if l)]
    def turn(r):
        """before each turn of the engine: what the last one has done"""
        b = g.base['prism3d']; S['frame'] += 1
        if S['frame'] == 1: g.write(g.u32(b + TIMER), struct.pack('<Q', 1000000 - a.first))     # vtimer_t::last of the clock of the engine
        if S['frame'] == a.at:
            if start: g.write(b + SYS_TIME, struct.pack('<d', start['time'])); S['rand'] and g.write(S['rand'], struct.pack('<I', start['rand']))
            if a.command: say(a.command)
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
            if len(m) < 0x1cc: continue     # smaller than an object and at the end of the memory
            if m[0x48] & 1 and m[0x90:0x94] == bytes(4):     # one that has been told to end is left out, as spawn_search_get does
                x = m[0x18c:0x198] + m[0x1c0:0x1cc] + m[0x1a8:0x1b4]; uid = struct.unpack_from('<i', m, 0x74)[0]; c = classname(e); found.append((uid, c, x, e, mind(e, m, c)))
        while todo and t * 1000 > (a.at + todo[0][0] - .5 - (not todo[0][1].startswith('put '))) * STEP / 1000:     # a command waits for the next turn; as the port does it: what the frame shows is written first
            what = todo.pop(0)[1]
            if what.startswith('put '):
                for uid, c, x, e, w in found:
                    if c == 'actor_player': g.write(e + 0x18c, struct.pack('<3f', *map(float, what.split()[1:]))); g.write(e + 0x1c0, bytes(12)); g.write(e + DIRTY[0], b'\1'); g.write(e + DIRTY[1], b'\1')
            else: say(what)
        for uid, c, x, e, w in found:
            if seen.get(uid) != x or uid < 0: state.append(f'{uid} {c} ' + ' '.join(f'{v:08x}' for v in struct.unpack('<9I', x)) + ' 0'); seen[uid] = x
            if w and (seen.get((uid, 'mind')) != w or uid < 0): state.append(f'{uid} {c}:mind ' + ' '.join(f'{v:08x}' for v in struct.unpack('<3I', w))); seen[uid, 'mind'] = w
            if c == 'actor_debris':
                d = g.u32(e + 0xca0)
                while d: m = g.read(d, 0x78); v = struct.unpack_from('<9I', m, 0x18)[:6] + struct.unpack_from('<3I', m, 0); state.append(f'{uid} debris ' + ' '.join(f'{x:08x}' for x in v) + f' {m[0x64]}'); d = struct.unpack_from('<I', m, 0x68)[0]
                d = g.u32(e + 0xca4)
                while d: m = g.read(d, 0x94); v = struct.unpack_from('<3I', m, a.pos) + struct.unpack_from('<3I', m, 0x30) + struct.unpack_from('<I', m, a.sz) + struct.unpack_from('<I', m, 0x4c) + struct.unpack_from('<I', m, 0x40); state.append(f'{uid} particle ' + ' '.join(f'{x:08x}' for x in v) + f' {m[0x8c]}'); d = struct.unpack_from('<I', m, 0x2c)[0]
        state.append(f'0 objects {len(found):08x}')
    items = {}
    def flush(r):
        if not S['on']: return
        b = g.base['prism3d']; t = struct.unpack('<d', g.read(b + SYS_TIME, 8))[0]
        if S.get('drawn') != t: draws.append(f'frame {t * 1000:.3f}'); S['drawn'] = t; S['view'] = ZERO
        n = g.u32(b + POOLS)
        if n and (q := g.u32(b + CAMERA)): v = struct.unpack('<16I', g.read(q, 64)); v = ' '.join(f'{v[i]:08x}' for i in (3, 7, 11, 0, 1, 2, 8, 9, 10)); v == S['view'] or draws.append('view ' + v); S['view'] = v     # where the picture is seen from, and two of its axes
        while n:
            _, n, pool = struct.unpack('<3I', g.read(n, 12)); ops, _, q = struct.unpack('<3I', g.read(pool, 12)); name = items.get(ops) or items.setdefault(ops, g.text(g.u32(ops + 4)))
            while q:
                _, q, k = struct.unpack('<3I', g.read(q, 12)); m = g.read(k, 0x2c); it, count, prio, z = struct.unpack_from('<I', m, 8)[0], struct.unpack_from('<I', m, 0x1c)[0], *struct.unpack_from('<2i', m, 0x24)
                h = g.read(it, 0x98); draws.append(f"{h[0x58:].split(bytes(1))[0].decode('latin1')} {struct.unpack_from('<I', h, 4)[0]} {struct.unpack_from('<I', m, 4)[0]} {prio} {z} {count} {name} {it:08x}")
    g.stop('prism3d', TMR_READ, tmr); g.stop('prism3d', SWAP, swap); g.stop('prism3d', SYS_FRAME, turn); g.stop('prism3d', FLUSH, flush); g.stop('msvcrt', RAND, rand); g.stop('ds8', SND_PLAYING, over); t = time.time(); g.run(a.time)
    (out / 'state.txt').write_text('\n'.join(state) + '\n'); (out / 'draws.txt').write_text('\n'.join(draws) + '\n'); print(f'{S["frame"]} turns, {S["swaps"]} pictures, {len(state)} and {len(draws)} lines, {time.time() - t:.0f} s, crash {g.crash}')


def port(a):
    out = Path(a.out).resolve(); shutil.rmtree(out, ignore_errors=True); out.mkdir(parents=True); ms = a.at * STEP // 1000 + 1
    keys = ''.join(f'{(a.at + int(n)) * STEP // 1000 + 1} {what}\n' for n, what in (l.split(' ', 1) for l in a.script.split('|') if l))
    (out / 'script.txt').write_text(f'1 short\n1 uset s_music_enabled 0\n1 uset s_sfx_enabled 0\n1 uset g_demo {a.demo}\n{max(ms - 100, 1)} state state.txt\n{ms} draws draws.txt\n{ms} {a.command}\n{keys}{ms + a.frames * (STEP // 1000 + 1)} quit\n', newline='\n')
    e = {**os.environ, 'DUKEMP_DATA': str(ROOT / 'assets/gog'), 'DUKEMP_HIDDEN': '1', 'DUKEMP_WINDOW': '640x480', 'SDL_AUDIO_DRIVER': 'dummy', 'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_STEP': str(STEP), 'DUKEMP_FAST': '1', **dict(x.split('=', 1) for x in a.env)}
    c = subprocess.run([str(Path(a.exe).resolve())], cwd=out, env=e, timeout=a.time, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
    f = [l for l in (out / 'state.txt').open() if l.startswith('frame') and float(l.split()[1]) <= ms][-1].split(); (out / 'start.json').write_text(json.dumps({'time': float(f[1]) / 1000, 'rand': int(f[2], 16)})); print('exit code', c, 'starts at', f[1:])


def frames(f):
    f = Path(f)
    out, now = [], None
    for l in open(f, encoding='latin1'):
        w = l.split()
        if w[0] == 'frame':
            keep = [x for x in out.pop()[2] if len(x) > 1 and x[1] not in PIECES and x[0].isdigit()] if now and now[0] == w[1] and f.name == 'state.txt' else []     # two turns within one picture: the last one counts, and what only the first one had written
            now = (w[1], w[2] if len(w) > 2 else '', keep); out.append(now)
        elif now: now[2].append(w)
    return out


def real(x): return struct.unpack('<f', struct.pack('<I', int(x, 16)))[0]


def group(l):
    """the records of one picture by number and kind. A thing without a number shares its key with others of its kind, and so do the pieces of one object: these come in their order, and in every picture"""
    out = {}
    for w in l: out.setdefault((max(int(w[0]), -1), w[1]), []).append(w[2:])
    return out


def many(k): return k[0] < 0 or k[1] in PIECES


def differ(F, G):
    """the first difference of each kind and how far things were apart at most: {what: (time, ...)}, {what: distance}. F, G: pictures of the same times, [(time, random numbers, records)]"""
    first, worst, P, Q = {}, {}, {}, {}; note = lambda k, *v: first.setdefault(k, v); NAMES = ('x', 'y', 'z', 'vx', 'vy', 'vz', 'yaw', 'pitch', 'roll', 'flag')
    def one(k, s, t, x, y, *at):
        if k[1] == 'objects': note(s, t, int(x[0], 16), int(y[0], 16)); return
        if k[1].endswith(':mind'): note(s, t, 'health, state, animation', (real(x[0]), int(x[1], 16), int(x[2], 16)), (real(y[0]), int(y[1], 16), int(y[2], 16))); return
        note(s, t, *at, {n: (real(u), real(v)) if n != 'flag' else (u, v) for n, u, v in zip(NAMES, x, y) if u != v}); worst[s] = max(worst.get(s, 0), max(abs(real(u) - real(v)) for u, v in zip(x[:3], y[:3])))
    for n, ((t, r, l), (_, r2, l2)) in enumerate(zip(F, G)):
        if r != r2: note('random numbers', t, r, r2)
        x, y = group(l), group(l2)
        for old, new in ((P, x), (Q, y)): old.update({k: v[-1] for k, v in new.items() if not many(k)})
        if n < 2: continue
        for k in sorted({k for k in (*x, *y) if many(k)}):
            u, v = x.get(k, []), y.get(k, []); s = k[1] if k[0] < 0 else f'{k[1]} of {k[0]}'
            if len(u) != len(v): note(f'number of {s}', t, len(u), len(v)); continue
            for i, (p, q) in enumerate(zip(u, v)):
                if p != q: one(k, s, t, p, q, f'no. {i}')
        for k in {k for k in (*x, *y) if not many(k)}:
            s = f'{k[1]} {k[0]}' if k[0] else k[1]
            if (k in P) != (k in Q): note(f'only in one: {s}', t)
            elif P[k] != Q[k]: one(k, s, t, P[k], Q[k])
    return first, worst


def compare(a):
    """the first difference of each kind, and how large they get; frames are paired by their time, from the second picture after the command on, when the level is there"""
    one, two = Path(a.out), Path(a.command); A = frames(one / 'state.txt'); B = frames(two / 'state.txt')
    # the original may show a picture more before the level is there: the time that counts is that of the level
    sums = {round(float(f[0]), 1): f for f in B}; pair = lambda n: [(f, sums[k]) for f in A if (k := round(float(f[0]) - n * STEP / 1000, 1)) in sums]
    late = max(range(-4, 5), key=lambda n: (sum(f[1] == g[1] for f, g in pair(n)), -abs(n))); common = pair(late)
    print(len(A), 'and', len(B), 'frames,', len(common), 'at the same time' + (f', the first run {late} pictures later' if late else ''))
    first, worst = differ([f for f, _ in common], [g for _, g in common])
    for k, v in sorted(first.items(), key=lambda x: float(x[1][0]))[:a.show]: print(f'  first difference, {k}: {str(v)[:230]}' + (f'; farthest apart {worst[k]:.4g}' if k in worst else ''))
    print(f'  random numbers the same in {sum(f[1] == g[1] for f, g in common)} of {len(common)} pictures')
    if not first: print('  states and random numbers are the same in all of them')
    A, B = frames(one / 'draws.txt'), {round(float(t), 1): l for t, _, l in frames(two / 'draws.txt')}; kinds = {}; pairs = [(t, l, B[k]) for t, _, l in A if (k := round(float(t) - late * STEP / 1000, 1)) in B]
    views = [(max(abs(real(u) - real(v)) for p, q in zip(x, y) for u, v in zip(p[1:4], q[1:4])), max(abs(real(u) - real(v)) for p, q in zip(x, y) for u, v in zip(p[4:], q[4:])), t) for t, l, m in pairs[2:] if (x := [w for w in l if w[0] == 'view']) and len(x) == len(y := [w for w in m if w[0] == 'view'])]
    if views: print(f'camera: {len(views)} pictures, {sum(v[0] == v[1] == 0 for v in views)} the same; farthest apart {max(views)[0]:.4g} at {max(views)[2]}, axes {max(v[1] for v in views):.3g}')
    for t, l, m in pairs[2:]:
        x, y = [w[0] for w in l], [w[0] for w in m]; k = 'same' if x == y else 'same shaders, other order' if sorted(x) == sorted(y) else 'other shaders'; kinds.setdefault(k, []).append((t, l, m))
    print('draws:', {k: len(v) for k, v in kinds.items()})
    for k in ('same shaders, other order', 'other shaders'):
        for t, l, m in kinds.get(k, [])[:a.draws]: x, y = [w[0] for w in l], [w[0] for w in m]; i = next((i for i, (u, v) in enumerate(zip(x, y)) if u != v), min(len(x), len(y))); print(f'  {k}: {t}, at {i} of {len(x)} and {len(y)}:', *('\n      ' + ' | '.join(w) for w in l[i:i + 3]), '\n     -', *('\n      ' + ' | '.join(w) for w in m[i:i + 3]))


def control():
    """records that hide each other when they are kept by number and kind alone: all of these went unseen before 2026-12-28 but the last two"""
    v = lambda *x: ' '.join(f'{struct.unpack("<I", struct.pack("<f", f))[0]:08x}' for f in (*x, *[0] * (9 - len(x)))); empty = ['7 crate ' + v(1, 2, 3) + ' 0', '0 objects 00000001']
    piece = lambda uid, kind, x, flag=0: f'{uid} {kind} {v(x)} {flag}'; run = lambda *l: [(f'{i}.000', 'aa', [w.split() for w in m]) for i, m in enumerate((empty, empty, *l, ['0 objects 00000001']))]
    old = [piece(5, 'debris', 1), piece(5, 'debris', 2), piece(5, 'debris', 3), piece(5, 'particle', 1), piece(5, 'particle', 2), piece(9, 'debris', 4), '7 crate ' + v(1, 2, 4) + ' 0', '3 monst_x:mind 42c80000 00000003 00000002']; bad = []
    def case(what, new, *want):
        got = set(differ(run(old, []), run(new, []))[0]); want == tuple(sorted(got)) or bad.append(f'{what}: found {sorted(got)}, not {want}')
    case('equal runs', old)
    case('the first of three pieces with one number', [piece(5, 'debris', 1.5), *old[1:]], 'debris of 5')
    case('the first of two particles with one number', [*old[:3], piece(5, 'particle', 7), *old[4:]], 'particle of 5')
    case('a piece less, the last one equal', old[1:], 'number of debris of 5')
    case('two pieces in another order', [old[1], old[0], *old[2:]], 'debris of 5')
    case('a piece that lies still', [piece(5, 'debris', 1, 1), *old[1:]], 'debris of 5')
    case('an object that is gone', [*old, '0 objects 00000002'], 'objects')
    case('health', [*old[:7], '3 monst_x:mind 42c60000 00000003 00000002'], 'monst_x:mind 3')
    case('an object that moved', [*old[:6], '7 crate ' + v(1, 2, 5) + ' 0', old[7]], 'crate 7')
    a = run(['-1 dust ' + v(1) + ' 0', '-1 dust ' + v(2) + ' 0']); b = run(['-1 dust ' + v(3) + ' 0', '-1 dust ' + v(2) + ' 0']); set(differ(a, b)[0]) == {'dust'} or bad.append('things without a number')
    print('comparison of runs:', *(bad or ['all made-up differences are found, none in equal runs'])); return bool(bad)


if __name__ == '__main__':
    if sys.argv[1:] == ['control']: raise SystemExit(control())
    p = argparse.ArgumentParser(); p.add_argument('what', choices=['original', 'port', 'compare']); p.add_argument('out'); p.add_argument('command'); p.add_argument('--frames', type=int, default=780); p.add_argument('--first', type=int, default=STEP); p.add_argument('--copy', default='orig'); p.add_argument('--demo', default='0', help='g_demo: the demo behind the menu is the next one')
    p.add_argument('--from', dest='like'); p.add_argument('--env', nargs='*', default=[]); p.add_argument('--exe', default=str(ROOT / 'build/run/pc/dukemp.exe')); p.add_argument('--time', type=float, default=110); p.add_argument('--at', type=int, default=2, help='turn of the engine at which the records begin')
    p.add_argument('--show', type=int, default=14); p.add_argument('--draws', type=int, default=1); p.add_argument('--script', default='', help='"PICTURES what|...", counted from the command on: put X Y Z (the player), or a command of the console'); p.add_argument('--pos', type=lambda s: int(s, 0), default=0); p.add_argument('--sz', type=lambda s: int(s, 0), default=0x10); a = p.parse_args(); {'original': original, 'port': port, 'compare': compare}[a.what](a)
