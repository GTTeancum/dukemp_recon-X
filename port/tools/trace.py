#!/usr/bin/env python3
"""What the timelines of DUKEMP_TRACE (port/platform/trace.cpp) say: how even the frames are, what each thread does, how much of it at the same time, and which work the
length of a frame hangs on.

  python -I port/tools/trace.py FILE... [--game 7,48.5] [--short]

--game: only frames between these seconds of the clock of the game. Times are milliseconds for one frame unless something else is said."""
import argparse, bisect, collections, json, sys
from pathlib import Path


class Track:
    """Pieces that follow each other without a gap: from, to, name, kind, share of the processor; of spans that lie in each other the inner one counts"""
    def __init__(self, name, spans, start, end):
        self.name = name; self.pieces = []; stack = []; self.at = start; self.work = collections.Counter(); self.length = collections.Counter()
        spans.sort(key=lambda s: (s[0], -s[1]))
        inner = [0.0] * len(spans); own = []; open_ = []
        for i, s in enumerate(spans):  # what the inner ones take from the outer one
            while open_ and spans[open_[-1]][1] <= s[0]: open_.pop()
            if open_: inner[open_[-1]] += s[4]; own.append(s[1] - s[0]); spans[open_[-1]][5] += s[1] - s[0]
            open_.append(i)
        for i, s in enumerate(spans):
            alone = s[1] - s[0] - s[5]; s[4] = max(0.0, s[4] - inner[i]); s[5] = min(1.0, s[4] / alone) if alone > 0 else 0.0
            if start <= s[0] < end: self.work[s[2]] += s[4]; self.length[s[2]] += max(alone, 0.0)
        for s in spans:
            while stack and stack[-1][1] <= s[0]: self.put(stack[-1][1], stack.pop())
            self.put(s[0], stack[-1] if stack else None); stack.append(s)
        while stack: self.put(stack[-1][1], stack.pop())
        self.starts = [p[0] for p in self.pieces]

    def put(self, to, s):
        if to > self.at: self.pieces.append((self.at, to, *((s[2], s[3], s[5]) if s else ('outside', 'idle', 0.0)))); self.at = to

    def before(self, t):
        i = bisect.bisect_left(self.starts, t) - 1; return self.pieces[i] if i >= 0 else None


def waits(p): return p[3] in ('wait', 'idle')


def quantile(v, p): v = sorted(v); return v[min(len(v) - 1, int(len(v) * p))]


# Whom a wait is for; the first of them that works then
WAITS_FOR = {'models': ['models', 'opengl'], 'picture before': ['opengl', 'models'], 'all blocks full': ['opengl'], 'no job': ['engine'], 'no block': ['models', 'engine']}


def critical(tracks, start, end):
    """From the end back: the work that ran last; where a thread waited, the way goes on in the one that it waited for"""
    path = collections.Counter(); t = end; here = tracks['engine']
    while t > start:
        p = here.before(t)
        if not p: break
        if waits(p):
            others = [(tracks[k], tracks[k].before(t)) for k in WAITS_FOR.get(p[2], ['engine', 'models', 'opengl']) if k in tracks and tracks[k] is not here]
            busy = next((o for o, q in others if q and not waits(q)), None)
            if busy: here = busy; continue
            begin = max([p[0], start] + [q[0] for _, q in others if q]); path['nobody works: ' + p[2]] += t - begin; t = begin
            continue
        begin = max(p[0], start); path[f'{here.name}: {p[2]}'] += t - begin; t = begin
    return path


def report(file, first, last, short):
    events = json.loads(Path(file).read_text())['traceEvents']; names = {}; spans = collections.defaultdict(list); numbers = collections.defaultdict(list)
    for e in events:
        if e['ph'] == 'M' and 'tid' in e: names[e['tid']] = e['args']['name']
        elif e['ph'] == 'X': spans[e['tid']].append([e['ts'] / 1e3, (e['ts'] + e['dur']) / 1e3, e['name'], e['cat'], e['tdur'] / 1e3, 0.0, e['args']['n']])
        elif e['ph'] == 'C': numbers[e['tid'], e['name']].append((e['ts'] / 1e3, e['args']['n']))
    by = {n: k for k, n in names.items()}; frames = [s for s in spans[by['engine']] if s[2] == 'frame' and first * 1000 <= s[6] < last * 1000]
    if len(frames) < 10: sys.exit(f'{file}: only {len(frames)} frames in this part of the game')
    start, end = frames[0][0], frames[-1][0]; n = len(frames) - 1; length = [b[0] - a[0] for a, b in zip(frames, frames[1:])]; wall = end - start
    tracks = {names[k]: Track(names[k], s, start, end) for k, s in spans.items()}; engine = tracks['engine']; gl = tracks.get('opengl')
    cpu = {k: sum(t.work.values()) / n for k, t in tracks.items()}
    print(f'{Path(file).name}: {n} frames, {1000 * n / wall:.1f} fps; median {quantile(length, .5):.2f}, 95% {quantile(length, .95):.2f}, 99% {quantile(length, .99):.2f}, longest {max(length):.1f}; processor '
          + ', '.join(f'{k} {v:.2f}' for k, v in cpu.items()) + f'; on average {sum(cpu.values()) * n / wall:.2f} cores')
    pictures = [t for k in ('engine', 'models', 'opengl') if (t := tracks.get(k))]  # what makes a picture; the sound has its own time
    if len(pictures) > 1:
        cuts = sorted({c for t in pictures for p in t.pieces for c in p[:2] if start <= c <= end} | {start, end}); kinds = collections.Counter()
        for a, b in zip(cuts, cuts[1:]): kinds[' + '.join(t.name for t in pictures if (p := t.before(b)) and not waits(p) and p[3] != 'show') or 'nobody'] += b - a
        print('  at the same time: ' + ', '.join(f'{k} {v / n:.2f} ({100 * v / wall:.0f}%)' for k, v in kinds.most_common()))
    path = critical(tracks, start, end)
    print('  a frame hangs on: ' + ', '.join(f'{k} {v / n:.2f}' for k, v in path.most_common(5 if short else 12)))
    lost = {}
    for k, t in tracks.items():
        waiting = sum(v for p, v in t.length.items() if any(s[2] == p and s[3] in ('wait', 'idle') for s in spans[by[k]]))
        r = [v for ts, v in numbers[by[k], 'ready'] if start <= ts < end]
        lost[k] = f'{k}: waits {waiting / n:.2f}' + (f', ready without a core {(r[-1] - r[0]) / 1000 / n:.2f}' if len(r) > 1 else '')
    print('  ' + '; '.join(lost.values()))
    asked = sorted(numbers[by['engine'], 'jobs'])
    if asked:  # the n-th job that is given is the n-th that is done
        jobs = []
        for s in sorted(spans[by['models']], key=lambda s: (s[0], -s[1])):
            if s[2] != 'no job' and (not jobs or s[0] >= jobs[-1][1]): jobs.append(s)
        wait = []; line = 0
        for k, ((ts, _), s) in enumerate(zip(asked, jobs)):
            if start <= ts < end:
                if k and jobs[k - 1][1] > ts: line += 1
                else: wait.append(1000 * (s[0] - ts))
        if wait: print(f'  jobs for the other thread: {(len(wait) + line) / n:.1f} a frame; {100 * line / (len(wait) + line):.0f}% find it at work and wait in line, the others begin after {quantile(wait, .5):.0f} microseconds, 95% {quantile(wait, .95):.0f}')
    if gl:
        blocks = sorted(numbers[by['engine'], 'blocks'] + (numbers[by['models'], 'blocks'] if 'models' in by else [])); sent = [ts for ts, _ in blocks]; draws = [s for s in sorted(spans[by['opengl']]) if s[2] == 'draw']; begun = [s[0] for s in draws]; a = []; b = []
        for f in frames[:-1]:
            i = bisect.bisect_left(sent, f[0])
            if i < len(sent) and sent[i] < f[1]: a.append(sent[i] - f[0]); k = bisect.bisect_left(begun, sent[i] - 0.05); b += [begun[k] - f[0]] if k < len(begun) else []
        fill = collections.Counter(v for ts, v in blocks if start <= ts < end); total = sum(fill.values()) or 1
        inside = [s for s in draws if start <= s[0] < end]
        if a: print(f'  first block handed over after {quantile(a, .5):.2f}, begun after {quantile(b, .5):.2f}; {len(inside) / n:.1f} blocks a frame of {sum(s[6] for s in inside) / max(len(inside), 1):.0f} vertices; waiting in the queue: '
              + ', '.join(f'{k}: {100 * v / total:.0f}%' for k, v in sorted(fill.items())))
        shown = [s[1] for s in sorted(spans[by['opengl']]) if s[2] == 'swap']; asked = numbers[by['engine'], 'ahead'] or [(s[0], 1) for s in sorted(spans[by['engine']]) if s[2] == 'picture before']; late = []
        heads = [s[0] for s in sorted(spans[by['engine']]) if s[2] == 'frame']
        for (ts, _), done in zip(asked, shown):  # the n-th picture that is asked for is the n-th that is shown
            if start <= ts < end: late.append(done - heads[bisect.bisect_right(heads, ts) - 1])
        if late: print(f'  from the start of a frame (the keys are read) until its picture is given to the screen: median {quantile(late, .5):.2f}, 95% {quantile(late, .95):.2f}; the engine was a picture ahead in {100 * sum(v for ts, v in asked if start <= ts < end) / len(late):.0f}% of the frames')
    if not short:
        for k, t in tracks.items():
            print(f'  {k:8}' + ', '.join(f'{p} {v / n:.2f} (processor {t.work[p] / n:.2f})' for p, v in t.length.most_common(14)))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('files', nargs='+'); p.add_argument('--game', default='7,48.5'); p.add_argument('--short', action='store_true'); a = p.parse_args()
    first, last = map(float, a.game.split(','))
    for f in a.files: report(f, first, last, a.short)


if __name__ == '__main__': main()
