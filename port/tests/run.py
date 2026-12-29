"""Checks of the port that need the data of the game.  python -I port/tests/run.py [--exe EXE] [--data assets/gog] [start ...]

Each check starts the program in a new folder under build/run/tests; the folder with the data is only read. Without names all checks run but "levels".
"""
import argparse, array, collections, os, random, re, shutil, subprocess, sys, time, zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
MAIN = next((p for p in (ROOT, *ROOT.parents) if (p / 'assets/gog/duke/base/db_cor.zipfs').exists()), ROOT)   # the tree of a lane has only the programs
CHECKS = {}
MENU = '2500 key 0x01\n'   # Esc: past the logos to the menu; a level loaded before that is replaced by the demo that starts behind them


def picture(p):
    """(width, height, number of colours, part that is not black, mean brightness)"""
    b = p.read_bytes(); w, h = map(int, b.split(b' ', 3)[1:3]); d = b[b.index(b'\n') + 1:]; c = collections.Counter(d[i:i + 3] for i in range(0, w * h * 3, 3))
    return w, h, len(c), 1 - c[b'\0\0\0'] / (w * h), sum(d) / len(d)


def blocks(p, top=0, width=0):
    """Mean of the colours in squares of a twelfth of the height below the row top (of 480): the coarse look of a picture, or of the part of that width in its middle"""
    b = p.read_bytes(); w, h = map(int, b.split(None, 3)[1:3]); d = b[-w * h * 3:]; n = h // 12; top = top * h // 480; left = (w - width) // 2 if width else 0
    return [sum(sum(d[(y * w + x) * 3 + c:(y * w + x + n) * 3:3]) for y in range(y0, y0 + n, 4)) / (n * len(range(0, n, 4))) for y0 in range(top, h - n + 1, n) for x in range(left, w - left - n + 1, n) for c in range(3)]


def difference(p, q, top=0, width=0):
    """Mean difference of the blocks, 0 to 255; 999: a picture is missing. The logo over the menu pulses: top=160 leaves it out"""
    if not p or not q or not p.exists() or not q.exists(): return 999
    a, b = blocks(p, top, width), blocks(q, top, width); return sum(abs(x - y) for x, y in zip(a, b)) / len(a) if len(a) == len(b) else 999


class Run:
    def __init__(self, a, name, args, files={}, env={}, timeout=60):
        self.dir = ROOT / 'build/run/tests' / name; shutil.rmtree(self.dir, ignore_errors=True); self.dir.mkdir(parents=True)
        files = {'duke/base/config.cfg': 'uset g_demo "0"\n', **files}     # not the settings that the original left in the folder of the game
        for f, t in files.items(): p = self.dir / f; p.parent.mkdir(parents=True, exist_ok=True); p.write_text(t, newline='\n')
        t = time.time(); e = {**os.environ, 'DUKEMP_DATA': str(a.data), 'DUKEMP_HIDDEN': '1', 'DUKEMP_TEST_PAD': '0', 'DUKEMP_WINDOW': a.window, 'SDL_AUDIO_DRIVER': 'dummy', **env}
        try: self.code = subprocess.run([str(a.exe), *args], cwd=self.dir, env=e, timeout=timeout, stdout=subprocess.DEVNULL, stderr=(self.dir / 'stderr.txt').open('w')).returncode
        except subprocess.TimeoutExpired: self.code = 'time out'
        self.time = time.time() - t; self.pictures = {q.stem: picture(q) for q in self.dir.glob('*.ppm')}; self.log = (self.dir / 'prism3d.log').read_text(encoding='latin1') if (self.dir / 'prism3d.log').exists() else ''
        self.errors = [l.split(' : ', 1)[-1] for l in self.log.splitlines() if '*** ERROR' in l]


def check(f): CHECKS[f.__name__] = f; return f


@check
def start(a):
    """Milestone b: without a window the program starts, mounts the archives, runs init.cfg, loads all modules and reads files right."""
    where, order = {}, [('db_cor', 0), *[(f'db_e0{i}', 1) for i in range(1, 9)], ('db_p101', 50)]     # duke/init.cfg
    for n, prio in order:
        z = zipfile.ZipFile(a.data / f'duke/base/{n}.zipfs')
        for i in z.infolist():
            if not i.is_dir(): where.setdefault(i.filename.lower().lstrip('/'), []).append((prio, i.file_size, i.CRC))
    names = [n for n in sorted(where) if len({x[0] for x in where[n]}) == len(where[n])]
    pick = [n for n in names if len(where[n]) > 1] + names[::max(1, len(names) // 400)]; pick = list(dict.fromkeys(pick))
    r = Run(a, 'start', ['-portcheck'], {'portcheck.in': ''.join(n + '\n' for n in pick)}); got = {}
    for l in (r.dir / 'portcheck.out').read_text(encoding='latin1').splitlines() if (r.dir / 'portcheck.out').exists() else []: n, *v = l.split('\t'); got[n] = v
    bad = [n for n in pick if got.get(n) != [str((b := max(where[n]))[1]), f'{b[2]:08x}']]
    linked = set(re.findall(r'<sys> linking (\S+)', r.log)); left = [e for e in r.errors if not re.search(r'sys/(gl|dx8|ds8|input)> can.t load library', e)]     # no device modules yet
    optional = re.findall(r'mount \S+ \S+ duke/base/db_lang\.zipfs /\n\S+ : (\*\*\* ERROR \*\*\* mount failed: No such file or directory)', r.log)     # "if present", says init.cfg
    for e in optional: left.remove(e)
    decals = (r.dir / 'decals.out').read_text().splitlines() if (r.dir / 'decals.out').exists() else []
    return [(r.code == 0, f'exit code {r.code} after {r.time:.1f} s'), (not bad, f'{len(pick) - len(bad)} of {len(pick)} files of {len(where)} as in the archives ' + ' '.join(f'{n}: {got.get(n)}' for n in bad[:3])),
            (decals == ['original 1', 'written 1', 'port 0.12 1'], f'decals of saved states: {", ".join(decals)}'),
            ({'sys/loaders', 'sys/skmod', 'duke/sys/duke_base', 'sys/client'} <= linked, f'{len(linked)} modules asked for'), (r.log.count('<cor> class ') > 100, f'{r.log.count("<cor> class ")} classes registered'), (bool(r.log) and not left, f'no error but {len(r.errors)} expected ones' if not left else str(left[:5]))]


BROKEN_SHADER = re.compile(r'(shader of )?program \d+: ')     # as port/platform/gl_programs.cpp writes it


def finished(r):
    """The program did everything of its script, up to the word quit"""
    return r.code == 0 and re.search(r'<port> \d+: quit', r.log) is not None


def play(a, name, script, timeout=60, env={}): return Run(a, name, [], {'script.txt': script}, {'DUKEMP_SCRIPT': 'script.txt', **env}, timeout)


# What check_touch in engine/check.cpp does: the impulses while a finger is down, and those after it. The key Space skips films; input.cfg has it for kick, too
TOUCH = [w + ' | ' for w in ('left', 'right', 'up', 'down', 'right up', 'jump', 'attack', 'kick', 'up', 'pipebomb')] + ['| next ', '| prev ', '| next ', 'look | ', 'skip | ', '| escape ']
PLACES = dict(pad=(.23, .27), jump=(-.12, .2), fire=(-.33, .205), kick=(-.12, .395), use=(-.32, .41), bomb=(-.1, .57), weapon=(-.27, .59), look=(-.1, .715), go=(-.12, -.12), menu=(.09, -.09), places=(-.08, -.08))    # touch_at_* in engine/touch.cpp


def finger(name, dx=0.0, dy=0.0, w=1280, h=720):
    """Place of a control, moved by parts of the height (down positive), as the scripts of engine/check.cpp want it"""
    x, y = PLACES[name]; return f'{round((x + (w / h if x < 0 else 0) + dx) * h)} {round(((1 if y > 0 else 0) - y + dy) * h)}'


def offers(r):
    """The lines of the script word offers: (time, state of the player, his weapon, controls that do something, those that are seen, held ones, impulses)"""
    f = r.dir / 'offers.txt'; out = []
    for l in f.read_text().splitlines() if f.exists() else []:
        m = re.match(r'(\d+) (-?\d+)/(\d+)([^:]*):([^|]*)\|([^|]*)\|(.*)', l); seen = m[5].split()
        out.append((int(m[1]), int(m[2]), int(m[3]), {x for x in seen if x[0] != '-'}, {x.lstrip('-') for x in seen}, m[6].split(), m[7].split()))
    return out


WALK = 'pad jump fire kick menu'
SCENES = {
    # name: (level, script, [(what, time, state, controls that do something)]); every row of the table in docs/TOUCH.md
    'walk': ('e01p01_a01', f'''17000 touch 0 {finger('pad')}\n17100 slide 0 {finger('pad', .1)}\n19000 lift 0 0 0\n19500 touch 0 {finger('pad')}\n19600 slide 0 {finger('pad', 0, .1)}\n21000 lift 0 0 0
21500 give weap 2\n23000 give weap 1\n23100 give ammo\n24000 give jetpack\n26000 key 0x01\n28000 quit\n''', [
        ('film that cannot be skipped', 12000, 0, ''), ('stands', 16900, 3, WALK + ' look'), ('walks', 18900, 3, WALK), ('crouches', 20900, 3, WALK.replace(' kick', '')),
        ('two weapons', 22900, 3, WALK + ' weapon look'), ('bombs', 23900, 3, WALK + ' weapon bomb look'), ('jetpack', 25900, 12, 'pad jump fire weapon bomb menu'), ('menu', 27900, -1, 'menu')]),
    'ladder': ('e01p01_a01', f'''16000 put 2848 -300 128\n18000 touch 0 {finger('use')}\n20000 lift 0 0 0\n22000 kill\n23800 quit\n''', [
        ('ladder', 17900, 3, WALK + ' use look'), ('climbs', 19900, 6, 'pad jump fire menu'), ('rests on it', 21900, 6, 'pad jump fire look menu'), ('dead', 23700, 0, '')]),
    'switches': ('e01p01_a02', '16000 put 8344 -1336 128\n18000 put 8160 -1352 128\n20000 put 7906 -1724 128\n22000 put 5156 -1440 128\n24000 quit\n', [
        ('switch', 17900, 3, WALK + ' use look'), ('babe', 19900, 3, WALK + ' use look'), ('lock', 21900, 3, WALK + ' use look'), ('locked door', 23900, 3, WALK + ' look')]),
    'teleporter': ('e05p03_a01', '16000 put 2172 -276 -152\n18000 quit\n', [('teleporter', 17900, 3, WALK + ' use look')]),
    'bars': ('e02p02_a02', '15000 put 2000 372 -64\n18000 quit\n', [('monkey bars', 17900, 10, 'pad jump fire look menu')]),
    'hang': ('e04p01_a01', '15000 put -2500 -1598 -1856\n18000 quit\n', [('hangs on an edge', 17900, 8, 'pad jump look menu')]),
    'all': ('e01p01_a01', '16000 uset touch_all 1\n18000 uset touch_all 0\n22000 uset touch_all 1\n23000 kill\n24800 quit\n', [
        ('"always show everything"', 17900, 3, WALK + ' use bomb weapon look'), ('switched off again', 21900, 3, WALK + ' look'), ('dead with it', 24700, 0, '')]),
    'camera': ('e02p03_a01', f'''16000 put 168 352 424\n18000 touch 0 {finger('use')}\n18300 lift 0 0 0\n22000 touch 0 {finger('go')}\n22100 lift 0 0 0\n24000 quit\n''', [
        ('switch of a camera', 17900, 3, WALK + ' use look'), ('camera that waits for a key', 21900, 0, 'go'), ('back from the camera', 23900, 3, WALK + ' use look')]),
    'film': ('e01_intro', f'''9000 touch 0 600 300\n9100 lift 0 600 300\n14000 touch 0 {finger('go')}\n14100 lift 0 {finger('go')}\n30000 quit\n''', [
        ('"press any key"', 8900, 0, 'go'), ('film that can be skipped', 13900, 0, 'go'), ('skipped to the first level', 29900, 3, WALK + ' look')]),
    'results': ('e01p01_a02', '16000 put 8068 -1690 128\n26000 touch 0 600 300\n26100 lift 0 600 300\n34000 quit\n', [
        ('results of a part', 25900, -1, 'go'), ('a tap leads to the next part', 33900, 3, WALK + ' look')]),
}
# One level for what fingers do: (time, the controls they hold, impulses)
FINGERS = f'''16000 give all\n16500 touch 0 {finger('jump')}\n16700 slide 0 {finger('jump', 0, -.1)}\n16800 slide 0 {finger('kick')}\n17000 lift 0 0 0
18000 touch 1 {finger('weapon')}\n18100 lift 1 0 0\n20000 touch 1 {finger('weapon')}\n20100 slide 1 {finger('weapon', -.08)}\n20200 lift 1 0 0\n22000 touch 1 {finger('weapon')}\n22100 slide 1 {finger('weapon', 0, -.14)}
22200 slide 1 {finger('weapon', .0, -.27)}\n22300 lift 1 0 0\n25000 put 2848 -300 128\n25500 touch 0 200 500\n25600 slide 0 200 420\n26500 touch 1 {finger('use')}\n28500 lift 0 0 0\n29000 lift 1 0 0\n30500 quit\n'''
HOLD = [(16600, 'jump', 'jump'), (16900, 'kick', 'kick'), (17400, '', ''), (18050, 'weapon', ''), (22150, 'weapon', ''), (25550, 'pad', ''), (26400, 'pad', 'up'), (28400, 'pad use', 'up'), (28900, 'use', 'up'), (29900, '', '')]
FLICKER = '16000 put 2848 -300 128\n' + ''.join(f'{17000 + 250 * i} put {2848 if i % 2 else 2700} -300 128\n' for i in range(12)) + '21500 quit\n'     # in and out of the ladder


@check
def touch(a):
    """The controls for fingers: each gives its impulse of input.cfg and nothing else, and nothing when it is let go; none with a gamepad. In the menu a finger is the pointer: QUIT, YES.
    In the levels each situation of docs/TOUCH.md shows its own controls and no other"""
    r = Run(a, 'touch', ['-portcheck'], env={'DUKEMP_TOUCH': '1', 'DUKEMP_TEST_PAD': '1'}); f = r.dir / 'touch.out'; got = f.read_text().splitlines() if f.exists() else []; want = TOUCH + ['1 gamepad, controls hidden']
    env = {'DUKEMP_TOUCH': '1', 'DUKEMP_WINDOW': '1280x720'}; steps = {**env, 'DUKEMP_STEP': '16667'}; level = lambda n, l, s: ex.submit(play, a, 'touch_' + n, MENU + f'5000 map {l}\n5100 offers offers.txt\n' + s, 60, steps)     # equal steps: by the real time an enemy sometimes pushes Duke away from the switch
    tool = lambda n: f'{round(640 + (n % 6 - (2.5 if n < 6 else 2)) * .15 * 720)} {round((.25 + n // 6 * .15) * 720)}'     # BIGGER is 1, DONE 10
    page = f'''4500 touch 0 {finger('places')}\n4600 lift 0 0 0\n5000 offers offers.txt\n5200 touch 0 {tool(1)}\n5300 lift 0 0 0\n5500 touch 0 {finger('fire')}\n5600 slide 0 {finger('fire', -.2, -.05)}\n5700 lift 0 0 0\n6500 touch 0 {tool(10)}\n6600 lift 0 0 0\n7000 quit\n'''
    with ThreadPoolExecutor(6) as ex:
        m = ex.submit(play, a, 'finger', MENU + '4500 touch 0 320 392\n4600 lift 0 320 392\n6500 touch 0 426 326\n6600 lift 0 426 326\n', 20, {'DUKEMP_TOUCH': '1'})
        tap = lambda t, x, y: f'{t} touch 0 {x} {y}\n{t + 60} lift 0 {x} {y}\n'     # 640x480: NEW GAME opens to EASY, NORMAL, HARD in its place; OPTIONS to GRAPHICS, GAME, CONTROLS
        once = ex.submit(play, a, 'tap_once', MENU + tap(4500, 320, 203) + tap(6000, 320, 299) + tap(7500, 147, 203) + '9000 shot open.ppm\n9500 quit\n', 20, {'DUKEMP_TOUCH': '1'}); fast = [ex.submit(play, a, f'tap_{n}', MENU + tap(4500, 320, 203) + '6500 quit\n', 30, {'DUKEMP_TOUCH': '1', 'DUKEMP_STEP': n}) for n in ('16667', '8333', '4167')]; twice = ex.submit(play, a, 'tap_twice', MENU + tap(4500, 320, 203) + tap(6000, 147, 203) + '12000 quit\n', 30, {'DUKEMP_TOUCH': '1'})
        still = {'DUKEMP_STEP': '16667'}; lost, kept_on = (ex.submit(play, a, n, MENU + f'{s}7500 shot after.ppm\n8000 quit\n', 60, still) for n, s in (('lost', '5500 lost\n'), ('lost_not', '')))
        scenes = {n: level(n, l, s) for n, (l, s, _) in SCENES.items()}; hold = level('fingers', 'e01p01_a01', FINGERS); edge = level('edge', 'e01p01_a01', FLICKER)
        page = ex.submit(play, a, 'touch_page', MENU + page, 20, env); m, lost, kept_on, hold, edge, page = (x.result() for x in (m, lost, kept_on, hold, edge, page)); scenes = {n: x.result() for n, x in scenes.items()}
    d = difference(lost.dir / 'after.ppm', kept_on.dir / 'after.ppm')     # the menu moves: the same moment of a run without the loss
    out = [(got == want, f'{max(len(got) - 1, 0)} touches: ' + ('each its own impulse, hidden with a gamepad' if got == want else str(got))), (m.code == 0, f'finger on QUIT and YES: exit code {m.code} after {m.time:.1f} s'),
           (lost.code == 0 and d < 0.5 and lost.pictures['after'][2] > 300, f'GL context lost: the menu after it differs by {d:.2f} of 255 from one without the loss')]
    once, twice = once.result(), twice.result(); began = lambda r: "world_alloc('e01" in r.log.split('ui_hdl_mainmenu ui/')[-1]
    out += [(once.code == 0 and not began(once) and 'menu_game:screen' not in once.log, 'a tap on NEW GAME, OPTIONS, NEW GAME only opens them'), (began(twice), f'the second tap, on EASY, starts the game (exit code {twice.code})'), (all(r.result().code == 0 and not began(r.result()) for r in fast), 'one tap only opens at 60, 120 and 240 frames in a second')]
    at = lambda lines, t: next((x for x in reversed(lines) if x[0] <= t), (0, None, 0, None, None, None, None)); bad, count = [], 0
    for n, (_, _, rows) in SCENES.items():
        lines = offers(scenes[n])
        if scenes[n].code: bad.append(f'{n}: exit code {scenes[n].code}')
        for what, t, state, controls in rows:
            x = at(lines, t); count += 1     # one that a finger holds is seen, too
            if (x[1], x[3], x[4]) != (state, set(controls.split()), set(controls.split()) | set(x[5] or [])): bad.append(f'{what}: state {x[1]}, {x[3]}, seen {x[4]}')
    out.append((not bad, f'{count} situations, each with its own controls' if not bad else '; '.join(bad)))
    lines = offers(hold); wrong = [(t, x[5:]) for t, h, i in HOLD if (x := at(lines, t))[5:] != (h.split(), i.split())]; weapons = [at(lines, t)[2] for t in (17900, 19900, 21900, 24900)]
    out += [(hold.code == 0 and not wrong, 'the thumb slides from jump to kick; pad and "use" are held together' if not wrong else str(wrong)), (weapons == [0, 1, 0, 6], f'weapons after a tap, a short way to the left and a choice from the list: {weapons}')]
    climb = [x for x in lines if 26500 <= x[0] < 29000 and 'use' in x[5]]; off = [x[0] for x in climb if not x[6]]; on = [x[0] for x in climb if x[6] == ['up']]
    out += [(bool(climb) and climb[-1][1] == 6 and all('use' in x[4] and 'use' not in x[3] for x in climb), 'the button "use" that a finger holds stays while Duke climbs'), (bool(off and on) and off[-1] < on[0] < off[0] + 100, f'up is let go before "use" presses it again: {on[0] - off[0] if off and on else 0} ms')]
    lines = [x for x in offers(edge) if 17000 <= x[0] < 20000]; shown = ['use' in x[4] for x in lines]; changes = sum(('use' in x[3]) != ('use' in y[3]) for x, y in zip(lines, lines[1:]))
    out.append((edge.code == 0 and changes > 5 and all(shown), f'at the edge of an area "use" comes and goes {changes} times and is always seen' if all(shown) else 'it flickers at the edge of an area'))
    lines = offers(page); kept = dict(re.findall(r'uset (touch_\w+) "(.*?)"', (page.dir / 'duke/base/config.cfg').read_text(encoding='latin1'))) if (page.dir / 'duke/base/config.cfg').exists() else {}
    moved = [float(x) for x in kept.get('touch_at_fire', '0 0').split()]; ok = kept.get('touch_size') == '110' and abs(moved[0] + .512) < .003 and abs(moved[1] - .25) < .003 and kept.get('touch_at_jump') == '-0.12 0.20'
    return out + [(page.code == 0 and ok, f'page for the places: size {kept.get("touch_size")}, fire at {moved}, kept in config.cfg')]


@check
def screen(a):
    """The start as in the release of GOG, without the question for the CD: three logos, then the main menu, drawn by port/platform/render.cpp"""
    r = play(a, 'screen', '2500 shot logos.ppm\n12000 shot menu.ppm\n12500 quit\n'); shown = []
    for n in ('logos', 'menu'): w, h, colours, lit, mean = r.pictures.get(n, (0,) * 5); shown.append(((w, h) == (640, 480) and colours > 300 and 0.05 < lit < 0.6, f'{n}: {w}x{h}, {colours} colours, {lit:.0%} not black'))
    asked = [l for l in r.log.splitlines() if 'msgbox' in l and 'ui s' in l]
    return [(r.code == 0, f'exit code {r.code}'), *shown, ('ui_hdl_intro' in r.log and 'ui_hdl_mainmenu ui/' in r.log and not asked, 'logos and menu without a question before them'), ('<gl> picture ' in r.log and not BROKEN_SHADER.search(r.log), 'all shaders built')]


@check
def input(a):
    """Keyboard, mouse and a gamepad (one that SDL pretends) choose QUIT in the menu; YES ends the program, NO does not"""
    skip, yes = MENU, '7000 key 0xcb\n7600 key 0x1c\n'; down = lambda key: ''.join(f'{t} key {key}\n' for t in (4500, 4800, 5100)) + '5500 key 0x1c\n'
    pad = ''.join(f'{t} pad 0 {y} 0\n' for i in range(3) for t, y in ((4500 + 400 * i, 1), (4700 + 400 * i, 0))) + '5800 pad 0 0 1\n6000 pad 0 0 0\n'
    with ThreadPoolExecutor(4) as ex:
        k = ex.submit(play, a, 'keyboard', skip + down('0xd0') + yes, 20); n = ex.submit(play, a, 'keyboard_no', skip + down('0xd0') + yes.replace('0xcb', '0xcd') + '9500 quit\n', 20)
        m = ex.submit(play, a, 'mouse', skip + '4500 pointer 320 392\n5000 button 0\n6500 pointer 426 326\n7100 button 0\n', 20)
        p = ex.submit(Run, a, 'gamepad', [], {'script.txt': skip + pad + yes}, {'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_TEST_PAD': '1'}, 20); k, n, m, p = (x.result() for x in (k, n, m, p))
    return [(n.code == 0 and re.search(r'ui_hdl_quit ui/.*ui_hdl_mainmenu ui/.*<port> \d+: quit', n.log, re.S) is not None, 'NO goes back to the menu'), (p.code == 0, f'gamepad: exit code {p.code} after {p.time:.1f} s'), (k.code == 0, f'keyboard: exit code {k.code} after {k.time:.1f} s'), (m.code == 0, f'mouse: exit code {m.code} after {m.time:.1f} s')]


@check
def pad(a):
    """The game with nothing but a gamepad, as on a handheld: a new game, saving under the name that is there, or not; loading, deleting, leaving; films, credits, help, options, the weapon on the triggers"""
    A, START, L2, R2, UP, DOWN, LEFT, RIGHT = 1, 0x80, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000
    def press(t, *buttons): return ''.join(f'{t + 300 * i} pad 0 0 {b}\n{t + 300 * i + 120} pad 0 0 0\n' for i, b in enumerate(buttons))
    begin = press(2500, START); level = begin + '5000 new 1\n9000 map e01p01_a01\n11000 quicksave\n'; saved = level + press(13000, A); loads = saved + press(16000, START) + press(16500, A) + press(17000, DOWN, DOWN)
    options = begin + '5000 ui s o:screen:ui_hdl_options_game ui/scripts/scr_options_game.sc\n'; games = lambda r: [f.name for f in r.dir.rglob('*.sav')]
    def setting(r, name): return float(re.search(rf'{name} "([\d.]+)', next(r.dir.rglob('config.cfg')).read_text(errors='replace'))[1])
    scripts = dict(new=begin + press(4500, UP, A) + press(5700, A) + press(12000, A) + press(18000, A) + press(21000, A) + '30500 quicksave\n' + press(33000, A) + '36000 quit\n', ending=level.replace('11000 quicksave', '11000 quit') + press(13000, A), save=saved + '16000 quit\n', dont=level + press(13000, LEFT, A) + '16000 quit\n', again=level + press(13000, LEFT, RIGHT, A) + '16000 quit\n',
        load=loads + press(17800, A) + press(19000, A) + '26000 quit\n', delete=loads + press(17800, RIGHT, A) + press(19000, LEFT, A) + '21000 quit\n', keep=loads + press(17800, RIGHT, A) + press(19000, A) + '21000 quit\n', leave=saved + press(16000, START) + press(16500, DOWN, DOWN, DOWN, A) + press(18500, LEFT, A) + '30000 crash\n',
        film=begin + '5000 map e01_intro\n' + press(9000, A) + '14000 quit\n', film_whole=begin + '5000 map e01_intro\n14000 quit\n', credits=begin + '5000 ui s menu_credits:screen:ui_hdl_credits ui/scripts/scr_credits.sc\n' + press(9000, A) + '12000 quit\n',
        help=begin + '5000 ui s h:screen:ui_hdl_help ui/scripts/scr_help.sc\n6000 shot one.ppm\n' + press(6500, RIGHT) + '7000 shot two.ppm\n8000 quit\n', volume=options + press(5500, DOWN, DOWN, DOWN, LEFT, LEFT, LEFT) + '8000 quit\n',
        weapon=begin + '5000 map e01p01_a01\n6000 bind_cmd js_lt "map trig_left"\n6100 bind_cmd js_rt "map trig_right"\n' + press(13000, R2, L2) + '15000 quit\n', menu=begin + '5000 map e01p01_a01\n' + press(13000, START) + press(15000, START) + '17000 quit\n')
    env = {'DUKEMP_TEST_PAD': '1', 'DUKEMP_STEP': '16667', 'DUKEMP_FAST': '1'}
    with ThreadPoolExecutor(4) as ex: r = dict(zip(scripts, ex.map(lambda n: play(a, 'pad_' + n, scripts[n], 20, env), scripts)))
    log = lambda n: r[n].log; one, two = (next(r['help'].dir.rglob(n + '.ppm')).read_bytes() for n in ('one', 'two'))
    return [(all(x.code == 0 for x in r.values()), f'exit codes { {n: x.code for n, x in r.items() if x.code} }'), (all(games(r[n]) == ['my game.sav'] for n in ('new', 'ending', 'save', 'again', 'keep')), 'SAVE writes the game: from a new game, when the program is told to end, at once, after left and right; NO keeps it'),
        (not games(r['dont']), "DON'T SAVE writes none"), (not games(r['delete']), 'DELETE and YES take it away'), ('ui h menu_main:screen' in log('load').split('ui_hdl_episode ')[-1], 'LOAD and PLAY go into the game'),
        ('ui_hdl_quit ' in log('leave') and ': crash' not in log('leave'), 'QUIT and YES leave'), ('ui s:l:f:b scr_tv_intro.sc' in log('film').split('> 9', 1)[-1] and log('film').count('ui s:l:f:b scr_tv_intro.sc') == log('film_whole').count('ui s:l:f:b scr_tv_intro.sc') + 1, 'a film can be skipped'), ('ui_hdl_mainmenu ' in log('credits').split('ui_hdl_credits ')[-1], 'the credits can be left'), (one != two, 'the cross turns the pages of the help'),
        (setting(r['volume'], 'ds8_sfx_volume') < 0.75, 'the volume can be changed'), (all(f"map 'trig_{n}' was not found" in log('weapon') for n in ('left', 'right')), 'the triggers change the weapon'), ('ui h menu_main:screen' in log('menu').split('ui_hdl_mainmenu ')[-1] and log('menu').count('ui_hdl_mainmenu ') > 1, 'Start opens the menu and leaves it')]


@check
def demos(a):
    """The four demos of the disc: each begins with a whole saved state of the original, so a structure that is read with another size or layout shows here"""
    out = []; names = sorted(p.stem for p in (a.data / 'duke/base/demo').glob('*.dem'))
    with ThreadPoolExecutor(4) as ex: runs = list(ex.map(lambda n: play(a, 'demos_' + n, f'{MENU}4000 play {n} 0 1\n9000 quit\n', 40), names))
    for n, r in zip(names, runs):
        begun = r.log.count(f"playing demo from 'demo/{n}.dem'"); lost = re.findall(r'damaged shard|cannot find parent|cannot play demo', r.log)
        out.append((r.code == 0 and begun and not lost and 'restored from provided file' in r.log[r.log.rindex(f'demo/{n}.dem'):], f'{n}: exit code {r.code}, begun {begun} times, {len(lost)} complaints {lost[:2]}'))
    return out or [(False, 'no demos')]


@check
def answers(a):
    """DUKEMP_CHECK=1: wherever the port takes a short way to an answer of the engine, the way of the original is gone as well. In the four demos both must say the same each time"""
    names = sorted(p.stem for p in (a.data / 'duke/base/demo').glob('*.dem')); total = {}; out = [] if names else [(False, 'no demos')]
    with ThreadPoolExecutor(4) as ex: runs = list(ex.map(lambda n: play(a, 'answers_' + n, f'{MENU}4000 play {n}\n30500 quit\n', 100, {'DUKEMP_CHECK': '1', 'DUKEMP_STEP': '33333'}), names))
    for n, r in zip(names, runs):
        last = {what: (int(count), int(other)) for what, count, other in re.findall(r'(?m)^check: (.+): (\d+) compared, (\d+) different', (r.dir / 'stderr.txt').read_text())}
        for what, c in last.items(): t = total.setdefault(what, [0, 0]); t[0] += c[0]; t[1] += c[1]
        out.append((finished(r) and 'restored from provided file' in r.log[r.log.rfind(f'demo/{n}.dem'):] and len(last) > 0, f'{n}: exit code {r.code}, compared: {last}'))
    return out + [(total.get(w, [0, 1])[0] > 100 and not total[w][1], f'{w}: %d compared, %d different' % tuple(total.get(w, [0, 0]))) for w in ('debris that lies', 'part of a light map')]


def both_ways(a, name, files={}):
    """The demos played as the original draws (no thread, no joined draws, none of the short ways of the port) and with all of these: the same pictures and the same places and velocities of everything, to the last bit"""
    names = sorted(p.stem for p in (a.data / 'duke/base/demo').glob('*.dem')); times = range(10, 31, 5); jobs = [(n, t) for n in names for t in '01']
    script = '1000 uset s_music_enabled 0\n1000 uset s_sfx_enabled 0\n' + MENU + '4000 play {}\n4500 state state.txt\n' + ''.join(f'{t}000 shot s{t}.ppm\n' for t in times) + '30500 quit\n'
    env = lambda t: {'DUKEMP_SCRIPT': 'script.txt', 'DUKEMP_GL': 'es3', 'DUKEMP_STEP': '33333', 'DUKEMP_THREAD': t, 'DUKEMP_JOIN': t, 'DUKEMP_ASIDE': t, 'DUKEMP_PLAIN': '10'[int(t)], 'DUKEMP_SPEED': '1'}
    with ThreadPoolExecutor(4) as ex: runs = dict(zip(jobs, ex.map(lambda j: Run(a, f'{name}_{j[0]}_{j[1]}', [], {**files, 'script.txt': script.format(j[0])}, env(j[1]), 100), jobs)))
    out = []
    for n in names:
        one, two = ([(r.dir / f's{t}.ppm').read_bytes() if (r.dir / f's{t}.ppm').exists() else None for t in times] for r in (runs[n, '0'], runs[n, '1'])); same = sum(x is not None and x == y for x, y in zip(one, two))
        played = all(re.findall(r"playing demo from 'demo/(\w+)", runs[n, t].log)[-1:] == [n] and 'restored from provided file' in runs[n, t].log for t in '01')
        work = [set(re.findall(r'(models|opengl) \d', ' '.join(re.findall(r'ms of work in a frame: (.*)', runs[n, t].log)))) for t in '01']; played &= work == [set(), {'models', 'opengl'}]     # the threads that there were
        one, two = ((runs[n, t].dir / 'state.txt').read_text().split('frame ') for t in '01'); first = next((x.split()[0] for x, y in zip(one, two) if x != y), None if len(one) == len(two) else 'the end')
        out.append((played and same == len(times) and len(one) > 700 and not first and all(finished(runs[n, t]) for t in '01'), f'{n}: {same} of {len(times)} pictures the same, {len(one)} frames, another state from: {first}, the right demo played by one thread and by three: {played}'))
        # What spawner_entity_e throws out flies up, as the original does it (750 units a second at first); from a variable that nobody had set it once fell to the ground
        if n == 'demo002': out.append((re.search(r'(?m)^107 ego \S+ \S+ \S+ \S+ 43a5', one[0] + ''.join(one[1:])) is not None, 'demo002: the ego is thrown up'))
    return out or [(False, 'no demos')], runs


@check
def threads(a): return both_ways(a, 'threads')[0]


def strange(text, r):
    """A shader as somebody else might write it: the pictures of this one, and for each pass and layer some of all that the language has (src/loaders/shd_proc.cpp)"""
    num = lambda lo, hi: f'{r.uniform(lo, hi):.2f}'; wave = lambda: f'{r.choice(["sin", "square", "triangle", "saw", "inversesaw", "const", "linear"])} {num(0, 1)} {num(-1, 1)} {num(-2, 2)} {num(0, 1)}'
    rgb = lambda: ' '.join(num(-.2, 1.5) for _ in 'rgb'); lit = lambda: r.choice(['vertex', 'evertex', 'mcenter', 'mcenteri']) + r.choice(['', '', ' dynamic']); dot = lambda: f'{r.choice(["dot", "dotabs", "planedot", "planedotabs"])} {wave()} {rgb()}'
    color = lambda: r.choice([[], ['colorgen select 0'], ['colorgen select 0', 'coloradd ' + lit()], ['colorgen select 0', 'coloradd evertex dynamic'], ['colorgen ' + lit()], ['colorgen select 0', 'colormod ' + lit()], ['colorgen identity'],
        ['colorgen direct ' + rgb()], ['colorgen wave ' + wave() + ' ' + rgb()], ['colorgen ' + dot()], ['colorgen const 0', 'colormod evertex'], ['colorgen select 0', 'colormod wave ' + wave() + ' ' + rgb(), 'coloradd ' + lit()],
        ['colorgen select 0', 'coloradd wave ' + wave() + ' ' + rgb()], ['colorgen evertex', 'colormod ' + dot()], ['colorgen select 0', 'colormod direct ' + rgb(), 'coloradd direct ' + rgb()], ['colorgen select 0', 'colormod mcenter', 'coloradd mcenteri']])
    alpha = lambda: r.choice([[]] * 4 + [['alphagen direct ' + num(0, 1)], ['alphagen wave ' + wave()], ['alphagen iwave ' + wave()], [f'alphagen dot {wave()} {num(0, 1)}'], ['alphagen planedot ' + wave() + ' ' + rgb()], [f'alphamod wave {wave()} {num(0, 1)}']])
    state = lambda: r.choice([[]] * 4 + [['blendfunc ' + r.choice(['SRC_ALPHA ONE_MINUS_SRC_ALPHA', 'ONE ONE', 'DST_COLOR ZERO', 'ZERO SRC_COLOR', 'ONE ONE_MINUS_SRC_COLOR', 'SRC_ALPHA ONE']), 'depthmask false']]) + r.choice([[]] * 6 + [
        ['cull none'], ['cull front'], ['cull frontthenback'], ['alphafunc GEQUAL 0.5'], ['alphafunc LESS 0.3'], ['alphafunc GREATER 0'], ['depthoffset 2'], ['depthfunc LESS'], ['depthfunc ALWAYS'],
        ['fogcolor direct 0.3 0.1 0.5', 'fogdensity direct linear 100 2000'], ['fogcolor direct 0.8 0.8 0.8', 'fogdensity direct exp 0.001'], ['fogcolor direct 0 0.4 0', 'fogdensity direct exp2 0.001'], ['fogcolor area', 'fogdensity area']])
    mod = lambda: r.choice([f'uvmod {k} {wave()} {num(-1, 1)} {num(-1, 1)}' for k in ('scale', 'scroll', 'stretch', 'rotate')] + ['uvmod turb ' + ' '.join(num(0, .3) for _ in 'abcd'), 'mipbias ' + num(-2, 2)])
    uv = lambda: r.choice(['uvgen environment', 'uvgen environment', 'uvgen fog', f'uvgen plane {num(-.02, .02)} {num(-.02, .02)} {num(-.02, .02)}'])
    text = re.sub(r'#.*|//.*', '', text); common = re.search(r'common\s*\{[^}]*\}', text, re.I); out = common[0] + '\n' if common else ''; passes = []
    for body in re.findall(r'pass\s*\{((?:[^{}]|\{[^{}]*\})*)\}', text, re.I):
        layers = []
        for l in re.findall(r'layer\s*\{([^{}]*)\}', body, re.I):
            if r.random() < .5: l = l.rstrip() + '\n' + '\n'.join(mod() for _ in range(r.randint(1, 2)))
            if r.random() < .2 and '$lightmap' not in l.lower(): l = re.sub(r'uvgen\s+\w+(\s+[\d.]+)?', uv(), l, flags=re.I)
            if r.random() < .2: l = l.rstrip() + '\ntexenv ' + r.choice(['modulate', 'replace', 'rep'])
            if r.random() < .1: l = l.rstrip() + f'\nminfilter {r.choice(["nearest", "linear"])}\nmagfilter nearest'
            layers.append('layer {\n' + l.strip() + '\n}')
        rest = re.sub(r'layer\s*\{[^{}]*\}', '', body, flags=re.I)
        if r.random() < .8: rest = re.sub(r'(?im)^\s*(color|alpha)(gen|mod|add).*$', '', rest) + '\n' + '\n'.join(color() + alpha())
        passes.append('pass {\n' + rest.strip() + '\n' + '\n'.join(state() + layers) + '\n}')
    if passes and r.random() < .15: passes.append('pass {\nblendfunc ONE ONE\ndepthmask false\n' + '\n'.join(color()) + '\nlayer {\nuvgen environment\nsource shaders/e01/env.png\n}\n}')
    return out + '\n'.join(passes) + '\n'


@check
def mods(a):
    """Not only what the game has: the shaders of levels, models and effects written anew with a bit of all that the language can do, a third of them each time; again both ways the same pictures"""
    texts, out = {}, []
    for f in sorted((a.data / 'duke/base').glob('*.zipfs')):
        with zipfile.ZipFile(f) as z: texts.update({n.lower().lstrip('/'): z.read(n).decode('latin1') for n in z.namelist() if n.lower().endswith('.shd') and re.match(r'/?(shaders|models|maps)/', n, re.I)})
    for seed in (1, 2):
        r = random.Random(seed); files = {f'duke/base/{n}': strange(t, r) for n, t in sorted(texts.items()) if r.random() < (.33, .8)[seed - 1]}
        checks, runs = both_ways(a, f'mods{seed}', files); programs = len(set(re.findall(r'<gl> program (\w+)', ''.join(x.log for x in runs.values())))); bad = {e for x in runs.values() for e in x.errors if 'token' in e or '<gl>' in e}
        out += [(ok, f'{len(files)} shaders, {text}') for ok, text in checks] + [(programs > 20 and not bad, f'{programs} programs of OpenGL' + ''.join(f'; {e}' for e in sorted(bad)[:3]))]
    return out


@check
def frames(a):
    """A walk of one second and a jump are the same at 30 to 240 frames in a second, and the player moves by even steps"""
    script = MENU + '5000 map e01p01_a01\n15000 where where.txt\n16000 keydown 0x1d\n16100 keyup 0x1d\n19000 keydown 0xcd\n20000 keyup 0xcd\n21500 where\n21600 quit\n'; rates = (30, 60, 120, 240); seen = {}; out = []
    with ThreadPoolExecutor(4) as ex: runs = list(ex.map(lambda n: play(a, f'frames_{n}', script, 60, {'DUKEMP_STEP': str(round(1e6 / n))}), rates))
    for n, r in zip(rates, runs):
        f = r.dir / 'where.txt'; p = [tuple(map(float, l.split())) for l in f.read_text().splitlines()] if f.exists() else []
        if r.code or len(p) < 5 * n: out.append((False, f'{n} in a second: exit code {r.code}, {len(p)} frames')); continue
        jump = max(q[2] for q in p) - p[0][2]; walk = p[-1][1] - p[0][1]; moves = [y[1] - x[1] for x, y in zip(p, p[1:]) if y[1] - x[1] > 0.01]
        even = moves[len(moves) // 3:len(moves) * 2 // 3]; spread = (max(even) - min(even)) / (sum(even) / len(even)); seen[n] = jump, walk
        out.append((abs(jump - 99.7) < 4 and abs(walk - 290.3) < 290.3 / n * 1.5 and spread < 0.02, f'{n} in a second: jump {jump:.1f}, walk {walk:.1f}, steps of {sum(even) / len(even):.2f} that differ by {spread:.1%}'))
    return out


@check
def shapes(a):
    """A wide window frames the world as the original does: the width of 4:3, less above and below; the same after a change of the size while the game runs, and with half the render scale. With r_widescreen 100 it shows all of the 4:3 picture and more at the sides. Displays keep their shape in the middle"""
    begin = MENU + '5000 map e01p01_a01\n'; end = '18500 reach\n19000 shot level.ppm\n19500 quit\n'; size = lambda s: {'DUKEMP_WINDOW': s}
    with ThreadPoolExecutor(4) as ex:
        m = ex.submit(play, a, 'shape_more', begin + '16000 uset r_widescreen 100\n' + end, 60, size('1280x720')); n = ex.submit(play, a, 'shape_43', begin + end, 60, size('1280x960')); w = ex.submit(play, a, 'shape_wide', begin + end, 60, size('1280x720'))
        c = ex.submit(play, a, 'shape_changed', begin + '16000 size 1280 720\n17000 uset r_scale 50\n' + end, 60, size('960x720')); n, w, c, m = (x.result() for x in (n, w, c, m))
    p, q, r, s = (x.dir / 'level.ppm' for x in (n, w, c, m)); u, v = (blocks(p, 60), blocks(s, 60, 960)) if s.exists() and p.exists() else ([0], []); whole = sum(abs(i - k) for i, k in zip(u, v)) / len(u) if len(u) == len(v) else 999; changed = difference(q, r); world = re.findall(r'<gl> picture (\S+), world (\S+)', c.log)
    def rows(f, first, count):     # of a picture 1280 wide
        b = f.read_bytes() if f.exists() else b''; d = b[-1280 * int(b.split(None, 3)[2]) * 3:] if b else bytes(3840 * 960); return d[3840 * first:3840 * (first + count)]
    x, y = rows(p, 120 + 60, 560), rows(q, 60, 560); framed = sum(abs(s - t) for s, t in zip(x[::7], y[::7])) / len(y[::7]); lit = sum(y[::7]) / len(y[::7])     # without the text above and the displays below
    far = [sum(map(float, m)) for m in (re.findall(r'<port> reach (\S+) (\S+)', x.log)[-1] if '<port> reach' in x.log else (0, 0) for x in (n, w, c, m))]; more = far.pop()
    return [(n.code == w.code == c.code == m.code == 0, 'three sizes: exit code 0'), (framed < 2 and lit > 20, f'1280x720 shows the middle of 1280x960, not more: differs by {framed:.2f} of 255'),
            (changed < 3 and world and world[-1] == ('1280x720', '640x360'), f'changed while it runs, at a scale of 50: differs by {changed:.2f}, {world[-1:]}'),
            (far[0] > 0 and all(abs(x / far[0] - 1) < 0.02 for x in far[1:]), f'shots fly as far as in 4:3: {far[0]:.0f} from left to right in 4:3, {far[1]:.0f} and {far[2]:.0f} in 1280x720'),
            (whole < 3, f'widescreen view 100: 1280x720 has the whole picture of 1280x960 in its middle: differs by {whole:.2f}'), (far[0] > 0 and 1.2 < more / far[0] < 1.6, f'and shots fly to its edges: {more:.0f}')]


@check
def filters(a):
    """The four filters of the menu: a level is drawn with each, and a finer one shows more of the textures (mean step from one pixel to the next)"""
    names = {3: 'nearest', 4: 'bilinear', 5: 'trilinear', 6: 'anisotropic'}; out = []; fine = {}
    with ThreadPoolExecutor(4) as ex: runs = list(ex.map(lambda n: play(a, 'filter_' + names[n], f'1000 uset r_tex_filter {n}\n{MENU}5000 map e02p01_a02\n17000 shot level.ppm\n17500 quit\n', 60, {'DUKEMP_WINDOW': '1280x720', 'DUKEMP_STEP': '16667'}), names))
    for n, r in zip(names, runs):
        p = r.dir / 'level.ppm'; b = p.read_bytes()[-1280 * 720 * 3:] if p.exists() else bytes(1280 * 720 * 3); road = [b[y * 3840 + 1:(y + 1) * 3840:3] for y in range(480, 600)]
        fine[n] = sum(abs(s - t) for x, y in zip(road, road[1:]) for s, t in zip(x, y)) / (1280 * 119); out.append((r.code == 0 and fine[n] > 0, f'{names[n]}: exit code {r.code}, detail of the road {fine[n]:.2f}'))
    most = int((re.search(r'<gl> anisotropic filter: (\d+)', runs[-1].log) or (0, 0))[1])
    return out + [(fine[3] > fine[4] and fine[5] != fine[4] and (fine[6] > fine[5] * 1.05 or most < 2), f'each looks different; anisotropic {most}x')]


def angle():
    """OpenGL ES of Chrome, which comes with the emulator of Android: apart from the driver of the computer, and strict"""
    d = Path(os.environ.get('ANDROID_HOME') or Path(os.environ.get('LOCALAPPDATA', '/')) / 'Android/Sdk') / 'emulator/lib64/gles_angle'
    return {'SDL_OPENGL_ES_DRIVER': '1', 'SDL_EGL_LIBRARY': str(d / 'libEGL.dll'), 'PATH': f'{d};{os.environ["PATH"]}'} if os.name == 'nt' and (d / 'libEGL.dll').exists() else None


@check
def drivers(a):
    """OpenGL 3.3, OpenGL ES 3.0 and ES 2.0 draw the same, ES also on a second thread: the menu; a level with the controls for fingers, at a scale of 50"""
    kinds = {'core': {'DUKEMP_GL': 'core'}, 'es3': {'DUKEMP_GL': 'es3'}, 'es2': {'DUKEMP_GL': 'es2'}, 'thread es3': {'DUKEMP_GL': 'es3', 'DUKEMP_THREAD': '1'}, 'thread es2': {'DUKEMP_GL': 'es2', 'DUKEMP_THREAD': '1'}, **({f'angle {k}': {'DUKEMP_GL': k, **angle()} for k in ('es3', 'es2')} if angle() else {})}; out = []
    scripts = {'menu': '12000 shot level.ppm\n12500 quit\n', 'level': f'1000 uset r_scale 50\n{MENU}5000 map e01p01_a01\n17000 touch 0 {finger("pad", dx=.07)}\n18000 shot level.ppm\n18500 quit\n'}; jobs = [(s, k) for s in scripts for k in kinds]
    with ThreadPoolExecutor(5) as ex: runs = dict(zip(jobs, ex.map(lambda j: play(a, f'driver_{j[0]}_{j[1].replace(" ", "_")}', scripts[j[0]], 90, {'DUKEMP_WINDOW': '1280x720', 'DUKEMP_STEP': '16667', 'DUKEMP_TOUCH': '1', **kinds[j[1]]}), jobs)))
    for (s, k), r in runs.items():
        p, q = (x.dir / 'level.ppm' for x in (runs[s, 'core'], r)); b, c = (x.read_bytes()[-1280 * 720 * 3:] if x.exists() else b'' for x in (p, q)); d = [abs(x - y) for x, y in zip(b, c)] or [255]; far = sum(x > 8 for x in d) / len(d)
        kind = (re.search(r'<gl> drawing with OpenGL (.*)', r.log) or (0, 'nothing'))[1]; bad = [e for e in r.errors if '<gl>' in e]
        out.append((r.code == 0 and not bad and kind == {'core': '3.3', 'es3': 'ES 3.0', 'es2': 'ES 2.0'}[k.split()[-1]] + (', on a thread of its own' if 'thread' in k else '') and sum(c) > len(c) and far < 0.002, f'{s}, {k}: {kind}, {far:.3%} of the numbers differ by more than 8 of 255, at most {max(d)} {bad[:2]}'))
    return out


@check
def limit(a):
    """The limit of the menu for frames in a second, by the clock of the computer; one run after the other"""
    out = []
    for sync, rate in ((0, 30), (0, 60), (0, 144), (1, 30), (1, 0)):
        r = play(a, f'limit_{sync}_{rate}', f'{MENU}3000 uset r_sync {sync}\n3000 uset r_maxfps {rate}\n4000 where where.txt\n8000 where\n8100 quit\n', 40); f = r.dir / 'where.txt'
        n = len(f.read_text().splitlines()) / 4 if f.exists() else 0; out.append((r.code == 0 and (abs(n / rate - 1) < 0.05 if rate else n > 20), f'limit {rate or "as the screen"}, vsync {"on" if sync else "off"}: {n:.1f} frames in a second'))
    return out


@check
def sound(a):
    """What the mixer gives in the first level (written to a file, nothing is heard): music and sounds on both sides; silence when both are switched off"""
    def loudness(name, commands):
        r = Run(a, name, [], {'script.txt': commands + MENU + '5000 map e01p01_a01\n9500 s_info\n10000 quit\n'}, {'DUKEMP_SCRIPT': 'script.txt', 'SDL_AUDIO_DRIVER': 'disk', 'SDL_AUDIO_DISK_OUTPUT_FILE': 'sound.raw'}, 60)
        raw = r.dir / 'sound.raw'; d = array.array('f', raw.read_bytes() if raw.exists() else bytes(16)); d = d[len(d) // 2 & ~1:]; raw.unlink(missing_ok=True)
        return r, [(sum(x * x for x in d[i::2]) / (len(d) / 2)) ** 0.5 for i in (0, 1)]
    r, (left, right) = loudness('sound', ''); q, silent = loudness('silence', '1000 uset s_music_enabled 0\n1000 uset s_sfx_enabled 0\n'); n = int((re.search(r'Sounds: (\d+)', r.log) or (0, 0))[1])
    return [(r.code == 0 and left > 0.02 and right > 0.02 and left != right, f'level: left {left:.3f}, right {right:.3f}, {n} sounds'), ('<ds8> error' not in r.log and n > 3, 'all sounds read'),
            (q.code == 0 and '<ds8> sound through' in q.log and max(silent) == 0, f'switched off: {max(silent):.3f}')]


def level_names(a):
    return sorted({m[1] for p in (a.data / 'duke/base').glob('*.zipfs') for n in zipfile.ZipFile(p).namelist() if (m := re.match(r'maps/(e\d\dp\d\d_a\d\d)/mesh\.gdt$', n))})


def level(a, name):
    r = play(a, 'level_' + name, MENU + f'5000 map {name}\n11500 shot level.ppm\n12000 quit\n', 90); w, h, colours, lit, mean = r.pictures.get('level', (0,) * 5)
    return (r.code == 0 and colours > 3000 and lit > 0.5, f'{name}: exit code {r.code}, {colours} colours, {lit:.0%} not black, brightness {mean:.0f}')


@check
def first_level(a): return [level(a, 'e01p01_a01')]


@check
def levels(a):
    """All levels, six at a time; about two minutes; only by name"""
    with ThreadPoolExecutor(6) as ex: return list(ex.map(lambda n: level(a, n), level_names(a))) or [(False, 'no levels')]


@check
def granny(a):
    """All models and animations of the game against the reader of tests/granny.py; needs the program granny_dump beside --exe (ninja granny_dump)"""
    exe = a.exe.resolve().parent / 'granny_dump.exe'
    if not exe.exists(): return [(False, f'no {exe.name}: ninja -C {exe.parent} granny_dump')]
    r = subprocess.run([sys.executable, '-I', str(ROOT / 'port/tests/granny.py'), str(exe), str(a.data), str(ROOT / 'build/run/tests/granny')], capture_output=True, text=True); l = r.stdout.splitlines()
    return [(r.returncode == 0, f'{l[0] if l else r.stderr[-600:]}'), *[(False, x) for x in l[2:12] if r.returncode]]


@check
def sounds(a):
    """What the mixer gives for every sound of the game against what libvorbis decodes; needs the program sound_files beside --exe (ninja sound_files)"""
    exe = a.exe.resolve().parent / 'sound_files.exe'
    if not exe.exists(): return [(False, f'no {exe.name}: ninja -C {exe.parent} sound_files')]
    d = ROOT / 'build/run/tests/sounds'; d.mkdir(parents=True, exist_ok=True)
    with open(d / 'sounds.bin', 'wb') as f:
        for p in sorted((a.data / 'duke/base').glob('*.zipfs')):
            z = zipfile.ZipFile(p)
            for n in z.namelist():
                if n.endswith('.ogg'): b = z.read(n); f.write(len(b).to_bytes(4, 'little') + b)
    r = subprocess.run([str(exe), str(d / 'sounds.bin')], capture_output=True, text=True); l = (r.stderr + r.stdout).splitlines(); (d / 'sounds.bin').unlink()
    return [(r.returncode == 0, l[-1] if l else f'exit code {r.returncode}'), *[(False, x) for x in l[:10] if r.returncode]]


@check
def format(a):
    """long_format.h, a part of the port for Android only, as a small program of its own"""
    return [small('long_format')]


@check
def sort(a):
    """sort.cpp gives the order of Microsoft's qsort"""
    return [small('sort', 'port/platform/sort.cpp')]


def small(name, *more):
    sys.path.insert(0, str(ROOT / 'port/tools')); import survey
    d = ROOT / 'build/run/tests' / name; d.mkdir(parents=True, exist_ok=True); exe = d / f'{name}.exe'
    c = subprocess.run([str(survey.CLANG), '--target=x86_64-w64-mingw32', '--sysroot=C:/msys64/mingw64', '-fuse-ld=lld', '-nostdinc++', '-nostdlib++', str(ROOT / f'port/tests/{name}.cpp'), *[str(ROOT / m) for m in more], '-o', str(exe)], capture_output=True, text=True)
    if c.returncode: return False, c.stderr[:500]
    r = subprocess.run([str(exe)], capture_output=True, text=True); return r.returncode == 0, r.stdout.strip()


def main():
    p = argparse.ArgumentParser(); p.add_argument('names', nargs='*'); p.add_argument('--exe', type=Path, default=ROOT / 'build/run/pc/dukemp.exe'); p.add_argument('--data', type=Path, default=MAIN / 'assets/gog'); p.add_argument('--window', default='640x480', help='size of the picture, for the levels'); a = p.parse_args(); ok = True
    for n in a.names or [c for c in CHECKS if c != 'levels']:
        for good, text in CHECKS[n](a): ok &= bool(good); print('ok    ' if good else 'FAILED', n + ':', text)
    sys.exit(not ok)


if __name__ == '__main__': main()
