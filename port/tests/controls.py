"""The controls: all actions with keyboard and mouse, with a gamepad and with fingers; the pages of OPTIONS, CONTROLS; docs/CONTROLS.md
python -I port/tests/controls.py [--exe EXE] [--data assets/gog] [NAME ...]        without names: all, side by side. Pictures and logs: build/run/play/controls_NAME"""
import argparse, re, sys, traceback
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import run
from play import Game, Dead, words
from run import finger
CHECKS = {}
A, B, X, Y, LB, RB, BACK, START, L3, R3, LT, RT, UP, DOWN, LEFT, RIGHT = (1 << i for i in range(16))
PAD, TOUCH = {'DUKEMP_TEST_PAD': '1'}, {'DUKEMP_TOUCH': '1'}
# Texts of the game, which the lines have by their names
TEXTS = dict(a_next='NEXT WEAP', a_prev='PREV WEAP', h_qsave2='QUICK SAVE', h_qload2='QUICK LOAD', h_restartl2='RESTART PART', i_help='HELP', i_choose_trigger='CHOOSE', i_defaults='DEFAULTS', i_yes='YES', i_no='NO')
PAGE, UP_ARROW, DOWN_ARROW, MESSAGE, ACCEPT, DEFAULTS, LABEL, ITEM = 55, 20, 21, 22, 30, 40, 100, 200


def text(s): return re.sub('@@(.*?)@@', lambda m: TEXTS.get(m[1].lower(), m[1].upper().removeprefix('A_')), re.sub('<[^>]*>', '', s)).strip()


def check(f): CHECKS[f.__name__] = f; return f


class Controls(Game):
    def __init__(self, a, name, env={}, **k): super().__init__(a, 'controls_' + name, env, **k); self.bad = []; self.count = 0; self.start(); self.open()
    def want(self, ok, what):
        self.count += 1
        if not ok: self.bad.append(what)
    def open(self): self.say('ui s menu_controls:screen:ui_hdl_options_controls ui/scripts/scr_options_controls.sc'); self.step(20)
    def is_open(self): return any(w[1].startswith('menu_controls') for w in self.ui())
    def views(self): return {v['id']: v for w in self.ui() if w[1].startswith('menu_controls') for v in w[3] if v['id'] >= 0}
    def rows(self):
        """[(title, what stands on the left, on the right)] of the lines that are shown"""
        out = []; v = self.views()
        for i in range(12):
            t = v.get(ITEM + i); title = text(v[LABEL + i]['text']) if LABEL + i in v else ''
            if not title or not t: continue
            left, _, right = t['text'].partition('<RIGHT>'); out.append((title.rstrip(' :'), text(left), text(right)))
        return out
    def focus(self): return next((v['id'] for v in self.views().values() if v['selected']), None)
    def message(self): v = self.views().get(MESSAGE); return text(v['text']) if v else ''
    def pad(self, buttons, frames=6, x=0, y=0, rx=0, ry=0): self.say(f'pad {x} {y} {buttons} {rx} {ry}'); self.step(frames); self.say('pad 0 0 0 0 0'); self.step(6)
    def key(self, code, frames=4): self.say(f'keydown {code}'); self.step(frames); self.say(f'keyup {code}'); self.step(6)
    def tap(self, what, frames=4):
        v = self.views()[what] if isinstance(what, int) else None
        x, y = ((v['at'][0] + v['at'][2]) / 2 * self.w, (v['at'][1] + v['at'][3]) / 2 * self.h) if v else what
        self.say(f'touch 0 {x:.0f} {y:.0f}'); self.step(frames); self.say(f'lift 0 {x:.0f} {y:.0f}'); self.step(10)
    def level(self): self.say('new 1'); self.until(lambda: self.game()['map'] == 'e01_intro' and self.game()['mode'] == '7', 10); self.intro('e01p01_a01'); self.film(); self.seconds(1.5)  # of a game that can be saved
    def look(self, name): self.say(f'look {name}.ppm'); self.step(2)  # with the controls
    def top(self): self.key(0xc7)
    def end(self): self.key(0xcf)
    def line(self, title):
        """The number of the line of an action, which is brought to sight"""
        self.top()
        for _ in range(6):
            r = [t[0] for t in self.rows()]
            if title in r: return r.index(title)
            self.key(0xd1)
        raise Dead(f'no line {title}')
    def row(self, title): i = self.line(title); return self.rows()[i]
    def give(self, title, what, wait=6):
        """Chooses the line with the mouse, then `what` is pressed. Gives the message"""
        self.point(ITEM + self.line(title)); self.want(words(self.views()[DEFAULTS]) == 'CLEAR', f'{title}: it asks: {self.message()}'); what(); self.step(wait); return self.message()
    def config(self): return (self.dir / 'duke/base/config.cfg').read_text(encoding='latin1')


@check
def keys(a):
    """Keyboard and mouse: the list from the first to the last line, a key, a mouse button and the wheel for actions, conflicts, clearing, a new start, the defaults"""
    with Controls(a, 'keys') as g:
        g.w, g.h = 640, 480; want = g.want; want(words(g.views()[PAGE]).startswith('KEYS'), 'the page with the keys is the first')
        g.top(); first = g.rows(); want(len(first) == 12 and first[0][1] == 'LEFT ARROW', f'first lines {first[:2]}'); want(g.focus() == ITEM, f'the first line is chosen: {g.focus()}')
        titles = [first[0][0]]; places = []
        for n in range(60):  # down, line by line: the chosen one is always seen
            g.key(0xd0); f = g.focus(); places.append(f)
            if not ITEM <= (f or 0) < ITEM + 12: break
            titles.append(g.rows()[f - ITEM][0])
        want(len(titles) == len(set(titles)) and titles[-1] == 'X3000', f'every line once: {titles}'); want(max(places[:-1]) == ITEM + 11 and places.count(ITEM + 11) == len(titles) - 11, f'the list moves at its edge: {places}'); want(f in (ACCEPT, DEFAULTS), f'behind the last line: {f}')
        while g.focus() not in range(ITEM, ITEM + 12): g.key(0xc8)
        want(g.rows()[g.focus() - ITEM][0] == 'X3000', 'back to the last line'); back = []
        for n in range(60):
            f = g.focus()
            if f not in range(ITEM, ITEM + 12): break
            back.append(g.rows()[f - ITEM][0]); g.key(0xc8)
        want(back == titles[::-1], f'up, line by line: {back}'); want(f == PAGE, f'above the first line: {f}')
        g.key(0xcd); want(words(g.views()[PAGE]).startswith('GAMEPAD'), 'to the right: the next page'); g.key(0xcb); want(words(g.views()[PAGE]).startswith('KEYS'), 'and back')
        # keys
        m = g.give('QUICK SAVE', lambda: g.key(0x24)); want(g.row('QUICK SAVE')[1] == 'J' and not m, f'QUICK SAVE gets J: {g.row("QUICK SAVE")} {m}')
        jump = 'JUMP'; m = g.give(jump, lambda: g.key(0x24)); want(g.row(jump)[1] == 'J' and g.row('QUICK SAVE')[1] == '' and 'NONE NOW' in m, f'jump takes J: {g.row(jump)} {g.row("QUICK SAVE")} {m}')
        m = g.give('QUICK LOAD', lambda: g.key(0x27)); want(g.row('QUICK LOAD')[1] == ';', f'QUICK LOAD gets ;: {g.row("QUICK LOAD")}')
        m = g.give('PAUSE', lambda: g.say('button 1')); want('MOUSE' in g.row('PAUSE')[1].upper(), f'PAUSE gets a mouse button: {g.row("PAUSE")}')
        m = g.give('MENU / BACK', lambda: g.key(0x1c)); want('MENUS NEED' in m, f'Enter stays: {m}')
        old = g.row('HELP'); m = g.give('HELP', lambda: g.key(0x01)); want(g.row('HELP') == old and g.is_open(), f'Escape: nothing changes and the page stays: {g.row("HELP")}'); i = g.focus()
        g.point(ITEM + g.line('HELP')); g.step(9 * 60); want('CHOOSE' not in g.message() and g.row('HELP') == old, 'after a while it does not wait any longer')
        g.point(ITEM + g.line('RESTART PART')); want(words(g.views()[DEFAULTS]) == 'CLEAR', 'CLEAR in the place of DEFAULTS'); g.point(DEFAULTS); want(g.row('RESTART PART')[1] == '', f'CLEAR: {g.row("RESTART PART")}')
        g.point(ITEM + g.line('SCREENSHOT')); g.point(ACCEPT); want(g.is_open() and g.row('SCREENSHOT')[1] == 'F11', 'CANCEL: nothing changes')
        g.top(); g.key(0xd0); g.key(0x1c); g.key(0x1c); want(g.rows()[1][1] == 'ENTER' and g.focus() == ITEM + 1, f'an impulse may have Enter, and the line stays chosen: {g.rows()[1]} {g.focus()}'); g.key(0xd3); want(g.rows()[1][1] == '', 'Delete clears')
        g.give(g.rows()[1][0], lambda: g.key(0xcd)); g.top(); before = g.rows()[0]; g.say('pointer 320 200'); g.step(2); g.say('wheel -1'); g.step(10); want(g.rows()[0] == first[3], f'the wheel moves by three: {g.rows()[0]}'); g.say('wheel 1'); g.step(10); want(g.rows()[0] == before, 'and back')
        g.point(DOWN_ARROW); want(g.rows()[0][0] != before[0], 'the arrow at the end'); g.shot('keys')
        g.end(); last = g.rows()[-1][0]; g.press('escape'); g.step(20); want(not g.is_open(), 'Escape leaves'); g.open(); want(g.rows()[-1][0] == last, 'opened again where it was')
        g.top(); page = {}
        while True:
            page.update({r[0]: r[1:] for r in g.rows()}); f = g.rows()[-1][0]; g.key(0xd1)
            if g.rows()[-1][0] == f: break
        want(len(page) == len(titles), 'page down shows all'); want(g.quit() == 0, 'it ends')
    bad, count = g.bad, g.count
    with Controls(a, 'keys', keep=True) as g:
        want = g.want; now = {}; g.top()
        for n in range(4): now.update({r[0]: r[1:] for r in g.rows()}); g.key(0xd1)
        want(now == page, f'after a new start: { {k: (page.get(k), now.get(k)) for k in {*page, *now} if page.get(k) != now.get(k)} }')
        g.map('e01p01_a01'); g.film(); y = float(g.player()['pos'].split()[1]); g.say('keydown 0x24'); g.step(15); up = float(g.player()['pos'].split()[1]) - y; g.say('keyup 0x24'); want(up > 30, f'J jumps by {up:.0f}'); g.seconds(2)
        t = lambda: float(g.game()['loc_time']); g.say('button 1'); g.step(5); x = t(); g.seconds(1); want(t() == x, 'the mouse button: pause'); g.shot('paused'); g.say('button 1'); g.step(5); g.seconds(1); want(t() > x, 'and on'); g.key(0x44); g.step(10); want(g.game()['mode'] == '7', 'F10 does nothing now')
        g.press('escape'); g.seconds(1); g.open(); g.point(DEFAULTS); want(g.row('RESTART PART')[1] == 'F10' and g.row('QUICK SAVE')[1] == 'F5', f'DEFAULTS: {g.row("RESTART PART")}'); g.quit()
    return bad + g.bad, count + g.count


@check
def pad(a):
    """A gamepad alone: pages, lines, any button for any action, the triggers and the cross apart, the button for the menu cannot be lost, layouts, dead zones"""
    with Controls(a, 'pad', PAD, window='960x544') as g:
        g.w, g.h = 960, 544; want = g.want; page = lambda: words(g.views()[PAGE])
        g.pad(DOWN); want(g.focus() is not None, 'the cross chooses'); g.pad(RB); want(page().startswith('GAMEPAD'), f'RB: {page()}'); g.pad(LB); want(page().startswith('KEYS'), f'LB: {page()}')
        def to(title):
            for n in range(80):
                f = g.focus()
                if f in range(ITEM, ITEM + 12) and g.rows()[f - ITEM][0] == title: return
                g.pad(DOWN)
            raise Dead(f'{title} cannot be reached')
        def bind(title, *b, **k): to(title); g.pad(A); g.pad(*b, **k); g.step(4); return g.rows()[g.focus() - ITEM], g.message()
        r, m = bind('QUICK SAVE', LT); want(r[2] == 'LT', f'the left trigger: {r} {m}'); r, m = bind('QUICK LOAD', RT); want(r[2] == 'RT', f'the right one: {r} {m}'); r, m = bind('PAUSE', LEFT); want('D-PAD' in r[2], f'the cross: {r} {m}')
        r, m = bind('RESTART PART', 0, ry=1); want('RIGHT STICK' in r[2] or 'R-STICK' in r[2], f'the right stick: {r} {m}')
        r, m = bind('MENU / BACK', BACK); want(r[2] == 'BACK', f'the menu on another button: {r} {m}'); r, m = bind('SKIP SCENE', BACK); g.pad(UP); to('MENU / BACK'); r = g.rows()[g.focus() - ITEM]; want(r[2] == 'BACK' and 'ONE BUTTON' in m, f'the menu keeps its button: {r} {m}')
        g.pad(X); r = g.rows()[g.focus() - ITEM]; want(r[2] != '' and 'ONE BUTTON' in g.message(), f'and cannot be cleared: {r} {g.message()}'); to('PAUSE'); g.pad(X); want(g.rows()[g.focus() - ITEM][2] == '', 'X clears'); g.shot('pad')
        g.say('pad 0 -1 0'); a0 = (g.focus(), g.rows()[0][0]); g.step(90); g.say('pad 0 0 0'); g.step(4); want((g.focus(), g.rows()[0][0]) != a0, 'a direction that is held goes on')
        g.pad(RB); r = g.rows(); want(r[0][1].startswith('TEST') and r[1][1] == 'YOUR OWN', f'the page of the gamepad: {r}'); g.shot('pad2')
        while g.focus() != ITEM + 1: g.pad(DOWN)
        seen = []
        for n in range(3): g.pad(RIGHT); seen.append(g.rows()[1][1])
        want(sorted(seen) == ['MODERN', 'ORIGINAL', 'YOUR OWN'], f'layouts: {seen}')
        while g.rows()[1][1] != 'YOUR OWN': g.pad(RIGHT)
        g.pad(LB); to('QUICK SAVE'); want(g.rows()[g.focus() - ITEM][2] == 'LT', 'its own layout is still there'); g.pad(RB)
        while g.rows()[1][1] != 'MODERN':
            while g.focus() != ITEM + 1: g.pad(DOWN)
            g.pad(RIGHT)
        while g.focus() != ITEM + 3: g.pad(DOWN)
        g.pad(LEFT); g.pad(LEFT); want(g.rows()[3][1] == '40', f'dead zone: {g.rows()[3]}')
        for n in range(20): g.pad(LEFT)
        want(g.rows()[3][1] == '10', f'not under 10: {g.rows()[3]}'); g.pad(B); g.step(20); want(not g.is_open(), 'B leaves'); want(g.quit() == 0, 'it ends')
    bad, count = g.bad, g.count
    with Controls(a, 'pad', PAD, keep=True) as g:
        want = g.want; want('joy_deadzone "10"' in g.config(), 'the dead zone is kept')
        g.level(); x = lambda: float(g.player()['pos'].split()[0]); a0 = x(); g.say('pad 0.2 0 0'); g.step(40); want(abs(x() - a0) > 30, f'a fifth of the way is enough: {x() - a0:.0f}'); g.say('pad 0 0 0'); g.step(20)
        g.say(f'pad -1 0 {X}'); g.step(20); p = g.player(); want(p.get('health') != '0', 'runs and shoots at once'); g.say('pad 0 0 0'); g.step(20); g.pad(START); g.seconds(1); want('menu_main:screen' in g.shown(), f'Start: {g.shown()}'); g.pad(B); g.seconds(1); want(g.game()['mode'] == '7', f'B: back in the game: {g.game()["mode"]}')
        g.pad(BACK); g.seconds(0.5); want('name:dialog' in g.shown() or g.game()['name'], f'Back saves: {g.shown()}'); g.pad(A); g.seconds(1); want(g.game()['mode'] == '7' and list(g.dir.rglob('*.sav')), f'saved: {g.game()["mode"]}'); g.pad(R3); g.seconds(0.5); want(g.game()['mode'] == '9', f'R3 asks: {g.game()["mode"]}'); g.pad(B); g.seconds(0.5); want(g.game()['mode'] == '7', 'B: no'); g.quit()
    return bad + g.bad, count + g.count


@check
def touch(a):
    """Fingers alone: the list follows a finger and nothing is chosen by it, a line, CLEAR, an extra button that works in the level, where it is kept"""
    with Controls(a, 'touch', TOUCH, window='1280x720') as g:
        g.w, g.h = 1280, 720; want = g.want; page = lambda: words(g.views()[PAGE])
        def drag(dy, x=640, y=400):
            g.say(f'touch 0 {x} {y}'); g.step(2)
            for n in range(1, 11): g.say(f'slide 0 {x} {y + dy * n // 10}'); g.step(1)
            g.step(8); g.say(f'lift 0 {x} {y + dy}'); g.step(20)
        first = g.rows(); drag(-126); r = g.rows(); want(r != first and r[0] in first and 'CHOOSE' not in g.message(), f'the list follows: {r[0]}'); drag(400, y=200); want(g.rows() == first, 'and back to the first line'); [drag(-250) for n in range(5)]; want(g.rows()[-1][0] == 'X3000', f'to the last line: {g.rows()[-1]}'); g.shot('touch')
        for dy, y in ((250, 300), (-250, 500)):     # a fast one goes on, but not at the end of the list: a tap there is one at once
            for n in range(5): drag(dy, y=y)
            g.say(f'touch 0 640 {y}'); g.step(1)
            for n in range(1, 6): g.say(f'slide 0 640 {y + dy * n // 5}'); g.step(1)
            g.say(f'lift 0 640 {y + dy}'); g.step(8); g.tap(ITEM + 3); want('CHOOSE' in g.message(), f'a tap after a fast one at the end: {g.rows()[0]}'); g.tap(ACCEPT); want(g.is_open() and 'CHOOSE' not in g.message(), 'CANCEL')
        i = [r[0] for r in g.rows()].index('RESTART PART'); g.tap(ITEM + i); want('CHOOSE' in g.message(), f'a tap asks: {g.message()}'); g.shot('touch_asks'); g.tap(DEFAULTS); want(g.rows()[i][1] == '', f'CLEAR: {g.rows()[i]}'); g.tap(ITEM + i); g.tap((200, 300)); want('CHOOSE' not in g.message() and g.is_open(), 'a tap beside it cancels')
        g.tap(PAGE); g.tap(PAGE); want(page().startswith('TOUCH'), f'the page for it: {page()}'); g.shot('touch_page'); r = g.rows(); size = r[1][1]; g.tap(ITEM); want(g.rows()[1][1] != size, f'another layout: {g.rows()[:2]}')
        while g.rows()[0][1] != 'STANDARD': g.tap(ITEM)
        while 'QUICK SAVE' not in [r[0] for r in g.rows()]: drag(-200)
        i = [r[0] for r in g.rows()].index('QUICK SAVE'); g.tap(ITEM + i); want(g.rows()[i][1] == 'EXTRA BUTTON', f'an extra button: {g.rows()[i]}'); g.tap(ACCEPT); g.step(20); want(not g.is_open(), 'ACCEPT leaves'); want(g.quit() == 0, 'it ends'); own = re.search(r'touch_button\d "(\S+) (\S+) \S+ quicksave"', g.config()); want(own is not None, 'kept in config.cfg')
    bad, count = g.bad, g.count
    with Controls(a, 'touch', TOUCH, keep=True, window='1280x720') as g:
        g.w, g.h = 1280, 720; want = g.want; g.level(); g.tap((640, 200)); g.look('level'); x, y = float(own[1]), float(own[2]); g.tap(((x + (1280 / 720 if x < 0 else 0)) * 720, ((1 if y > 0 else 0) - y) * 720)); g.seconds(0.5)
        want('name:dialog' in g.shown() or bool(g.game()['name']), f'the button saves: {g.shown()}'); g.shot('name'); v = next(v for w in g.ui() if w[1].startswith('name') for v in w[3] if v['id'] == 1); g.tap(((v['at'][0] + v['at'][2]) / 2 * g.w, (v['at'][1] + v['at'][3]) / 2 * g.h)); g.seconds(1); want(list(g.dir.rglob('*.sav')) != [], 'the game is there')
        t = lambda: float(g.game()['loc_time']); x, y = map(int, finger('menu').split()); g.say(f'touch 0 {x} {y}'); g.step(40); g.look('menu_list'); g.say(f'lift 0 {x} {y}'); g.step(20)
        want(g.game()['mode'] == '7' or 'menu_main:screen' in g.shown(), f'the menu button: {g.shown()}')
        button = (x, y); mode = lambda: g.game()['mode']; mode() == '10' or g.tap(button); g.seconds(0.5); want(mode() == '10' and 'menu_main:screen' in g.shown(), f'the menu over the game: {g.shown()}'); g.look('menu_over'); g.tap(button); g.seconds(0.5); want(mode() == '7' and 'menu_main:screen' not in g.shown(), f'the same button goes back to the game: {g.shown()}')
        g.tap(button); g.seconds(0.5); g.open(); g.tap(ITEM + 1); want('CHOOSE' in g.message(), 'a line asks'); g.tap(button); want(g.is_open() and 'CHOOSE' not in g.message(), 'the button is no answer to it'); g.look('menu_page'); g.tap(button); g.seconds(0.5); want(mode() == '10' and not g.is_open(), f'from a page to the menu: {g.shown()}'); g.tap(button); g.seconds(0.5); want(mode() == '7', 'and to the game')
        g.say('uset touch_mirror 1'); g.step(5); right = (g.w - x, y); g.tap(right); g.seconds(0.5); want(mode() == '10', 'mirrored: it opens'); g.look('menu_mirror'); g.tap(right); g.seconds(0.5); want(mode() == '7', 'mirrored: and closes'); g.quit()
    return bad + g.bad, count + g.count


@check
def switching(a):
    """Keys, fingers and a gamepad in turn: the controls on the screen come with a finger and go with a key or a button, what is held is let go"""
    with Controls(a, 'switching', {**TOUCH, **PAD}, window='1280x720') as g:
        g.w, g.h = 1280, 720; want = g.want; g.map('e01p01_a01'); g.film(); g.seconds(1); g.say('offers offers.txt')
        def shown():
            g.step(2); l = (g.dir / 'offers.txt').read_text().splitlines(); return bool(l[-1].split(':')[1].split('|')[0].strip())
        g.pad(X); want(not shown(), 'a gamepad: none'); g.tap((900, 300)); want(shown(), 'a finger: there they are'); g.key(0xcb); want(not shown(), 'a key: gone'); g.tap((900, 300)); want(shown(), 'a finger again'); g.pad(0, x=1); want(not shown(), 'the stick: gone')
        x = lambda: float(g.player()['pos'].split()[0]); g.say('keydown 0xcd'); g.step(10); g.say('pad 1 0 0'); g.step(10); g.say('keyup 0xcd'); a0 = x(); g.step(20); want(x() != a0, 'the stick goes on when the key is let go'); g.say('pad 0 0 0'); g.step(40); a0 = x(); g.step(20); want(abs(x() - a0) < 1, 'and all is let go'); g.quit()
    return g.bad, g.count


OLD = '''uset name "Player"\nuset touch_size "115"\nbind_cmd esc "escape" 1\nbind_cmd f5 "quicksave"\nbind_cmd k "quicksave"\nbind_imp j "jump"  \nbind_imp lctrl "attack"  \nbind_imp js_b1 "attack"  \nbind_imp js_b2 "jump"  \nbind_imp js_b7 "prev"  \nbind_imp js_b8 "next"  \nbind_imp js_left "left"  \nbind_imp js_right "right"  \nbind_imp js_up "up"  \nbind_imp js_down "down"  \n'''


@check
def old(a):
    """A config.cfg of a version before these pages: what the player had chosen stays, and the menu has a button"""
    d = run.ROOT / 'build/run/play/controls_old/duke/base'; d.mkdir(parents=True, exist_ok=True); (d / 'config.cfg').write_text(OLD)
    with Controls(a, 'old', PAD, keep=True) as g:
        want = g.want; r = {}; g.top()
        for n in range(4): r.update({x[0]: x[1:] for x in g.rows()}); g.key(0xd1)
        want('J' in r['JUMP'][0].split(', ') and r['JUMP'][1] == 'B', f'jump: {r["JUMP"]}'); want(r['ATTACK'][1] == 'A' and 'LEFT CTRL' in r['ATTACK'][0], f'attack: {r["ATTACK"]}'); want('K' in r['QUICK SAVE'][0], f'quick save: {r["QUICK SAVE"]}'); want(r['MENU / BACK'] == ('ESCAPE', 'START'), f'menu: {r["MENU / BACK"]}')
        want('RT' in r['NEXT WEAP'][1] and 'LT' in r['PREV WEAP'][1], f'weapons: {r["NEXT WEAP"]} {r["PREV WEAP"]}'); want('D-PAD' in r['LEFT'][1], f'left: {r["LEFT"]}'); g.quit(); want('touch_size "115"' in g.config(), 'other settings stay')
    return g.bad, g.count


@check
def sizes(a):
    """Every line and every text of the three pages is on the screen, whatever its shape"""
    bad = []; count = 0
    def one(size):
        with Controls(a, 'size_' + size, {**TOUCH, **PAD}, window=size) as g:
            pages = []
            for n in range(3):
                texts = {i: v for i, v in g.views().items() if v['text']}; pages.append(sorted(words(v) for v in texts.values()))
                for v in texts.values():
                    if v['text']: g.want(all(-0.001 <= c <= 1.001 for c in v['at']), f'{size}: {v["id"]} {words(v)} at {v["at"]}')
                g.shot(f'page{n}'); g.pad(RB)
            g.want(min(map(len, pages)) > 5 and pages[0] != pages[1] != pages[2] != pages[0], f'{size}: three pages: {pages}'); g.quit(); return g
    with ThreadPoolExecutor(3) as ex:
        for g in ex.map(one, ('640x480', '480x320', '2400x1080', '1024x1366')): bad += g.bad; count += g.count
    return bad, count


def main():
    p = argparse.ArgumentParser(); p.add_argument('names', nargs='*'); p.add_argument('--exe', type=Path, default=run.ROOT / 'build/run/pc/dukemp.exe'); p.add_argument('--data', type=Path, default=run.MAIN / 'assets/gog'); p.add_argument('--window', default='640x480'); a = p.parse_args(); a.exe, a.data = a.exe.resolve(), a.data.resolve(); fail = 0
    def go(n):
        try: return CHECKS[n](a)
        except Exception as e: return [f'line {traceback.extract_tb(e.__traceback__)[1].lineno}: {type(e).__name__}: {e}'], 0
    names = a.names or list(CHECKS)
    with ThreadPoolExecutor(6) as ex:
        for n, (bad, count) in zip(names, ex.map(go, names)): fail += bool(bad); print(f'{"FAILED" if bad else "ok    "} {n}: {count} answers' + ''.join('\n       ' + b for b in bad), flush=True)
    sys.exit(fail)


if __name__ == '__main__': main()
