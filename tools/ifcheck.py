"""The run-time C interface (P3_IF in src/include/p3, src/include/game and src/duke_base): is every function declared to its callers with the types it is defined with?

  python -I tools/ifcheck.py [-v]      exit 1 if a declaration differs and config/interfaces.json does not explain it (classes derived from the declared one; single names with the reason)

The names are exported undecorated, so neither the linker nor the original names can tell. Visual C++ says the type of both sides: the declarations and the units that define
the functions are compiled with a use of a template for each name, and the decorated names of the uses are compared. PROVEN: the declaration is in the CodeView data of pmd.dll
(db/headers); then the definition is the one to look at. Changes nothing.
"""
import json, re, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc
from coff import Obj
from match import PROFILES
from pelib import ROOT

OWN = '-YX', '-Yc', '-Yu'                                                           # precompiled headers: the text is not the file
DECL = re.compile(r'^P3_IF\((?:.*?), (\w+), \(.*\)\);', re.M)
HEADERS = [*sorted((ROOT / 'src/include/p3').glob('if_*.h')), *sorted((ROOT / 'src/include/game').rglob('*.h'))]


def types(text, names, flags, folder):
    """{name: decorated type}; T *const and T[] as a parameter are T * to the caller"""
    use = 'template<class T> void if_show(T, int);\nvoid if_probe() {\n' + ''.join(f'\tif_show({n}, {i});\n' for i, n in enumerate(names)) + '}\n'
    o = Obj(cc.build(text + '\n' + use, flags, include=(folder, ROOT / 'src', ROOT / 'src/include')))
    sec = next(s for s in o.sections if any(y.name.startswith('?if_probe@') and y.section == s.index for y in o.symbols.values()))
    calls = [o.symbols[r.sym].name for r in sorted(sec.relocs, key=lambda r: r.off) if o.symbols[r.sym].name.startswith('?if_show@')]
    if len(calls) != len(names): raise SystemExit(f'{folder}: {len(calls)} calls for {len(names)} names')
    return dict(zip(names, (re.sub(r'Q(?=[AB][UV])', 'P', re.search(r'@@YAX(.*)H@Z$', c)[1]) for c in calls)))


def main(a):
    units = [u for p in sorted((ROOT / 'config').glob('units*.json')) for u in json.loads(p.read_text())['units'] if u['src'].endswith('.cpp') and u['module'] not in ('duke_base', 'granny', 'ogg', 'vorbis', 'vorbisfile')]
    game = {u['src']: PROFILES[u.get('profile', 'dll')] + u.get('flags', []) for u in json.loads((ROOT / 'config/units_game.json').read_text())['units'] if u['module'] == 'duke_base'}
    decl = {}
    for f in HEADERS + sorted((ROOT / 'src/duke_base').rglob('*.cpp')):              # some sources repeat a declaration instead of including the header
        names = DECL.findall(f.read_text('latin1'))
        if names: decl[f.relative_to(ROOT).as_posix()] = names
    wanted = {n for v in decl.values() for n in v}
    def client(f):
        if f in game: return f, types((ROOT / f).read_text('latin1'), decl[f], [x for x in game[f] if x[:3] not in OWN], (ROOT / f).parent)
        return f, types(f'#include "{f.split("include/")[1]}"\n', decl[f], ['-O2', '-GX'], ROOT / 'src/include')
    def provider(u):
        flags = PROFILES[u.get('profile', 'dll')] + u.get('flags', []); s = ROOT / u['src']; o = Obj(cc.build(s, flags)); text = {c.index: c.name.startswith('.text') for c in o.sections}
        names = [y.name[1:] for y in o.symbols.values() if y.name[:1] == '_' and y.section > 0 and y.name[1:] in wanted and text[y.section]]
        return u, types(s.read_text('latin1'), names, [x for x in flags if x[:3] not in OWN], s.parent) if names else {}
    with ThreadPoolExecutor(8) as ex: C = dict(ex.map(client, decl)); P = [x for x in ex.map(provider, units)]
    have = {}
    for u, t in P:
        for n, y in t.items(): have.setdefault(n, []).append((u['src'], y))
    proven = {n for f in (ROOT / 'db/headers').glob('if_*.h') for n in DECL.findall(f.read_text('latin1'))}
    known = json.loads((ROOT / 'config/interfaces.json').read_text()); ok = {x['name']: (x['declared'], x['defined']) for x in known['other']}; used = set()
    def base(y):                                                                                                     # a class derived from the declared one, at the same address
        for d in known['derived']: y = y.replace('V' + d['class'] + '@@', 'V' + d['base'] + '@@')
        return y
    same = bad = known_n = 0; none = set()
    for f, t in C.items():
        for n, y in t.items():
            if n not in have: none.add(n); continue
            for s, z in have[n]:
                if base(y) == base(z): same += 1; continue
                if ok.get(n) == (y, z): known_n += 1; used.add(n); continue
                bad += 1; print('PROVEN' if n in proven else 'ours  ', n, '|', f[4:], y, '|', s, z)
    for n in ok.keys() - used: bad += 1; print('config/interfaces.json explains', n, 'but it does not differ that way')
    print(f'{same} declarations agree with the definition, {known_n} differ for a known reason, {bad} differ; {len(none)} names are defined nowhere' + (': ' + ' '.join(sorted(none)) if '-v' in a else ''))
    return bad == 0


if __name__ == '__main__': sys.exit(0 if main(sys.argv[1:]) else 1)
