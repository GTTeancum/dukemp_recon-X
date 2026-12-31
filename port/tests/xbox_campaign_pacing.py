"""Host-only next-input pacing advisory. Never sends keys or grants campaign acceptance."""
from xbox_campaign_collect import (KEY, DIS, pair, source_log, good_keyboard,
                                   good_display, TIME)
from xbox_campaign_validate import exactint, req


def _present(w):
    return (good_display(w) and w[10] == w[11] == 0 and w[15] > 0 and w[16] > 0
            and w[15] != w[16] and w[17] >= w[18])


def _mode(w):
    return tuple(w[i] for i in (8, 9, 12, 13, 14))


def _ordered(order, n, prior):
    req(isinstance(order, (tuple, list)) and len(order) == n
        and all(exactint(x) and x > 0 for x in order)
        and all(a < b for a, b in zip((prior, *order), order)),
        'capture order must be strictly increasing')
    return order[-1]


def _transition(body):
    # Standard source messages only. They invalidate the old visual anchor;
    # this is not a classification of death, failure, or successful loading.
    return (body.startswith(('<game_base_proc> world_alloc(',
                             '<game_base_proc> server_load(',
                             '<game_base_proc> requesting disconnect from [',
                             '<game_base_proc> requesting connection to ['))
            or body.startswith('*** ERROR ***')
            or body in ('quickload', 'restart', 'quit'))


class FramePacing:
    """All pairs are existing validated stable native captures in one real run.

    Supply increasing capture serials in order: before-key, released-key,
    post-release display, post-release source log. For observe: keyboard,
    display, source log. The caller owns lifecycle facts/real matched QMP
    request, and never issues another key while using this instance. Create
    a new anchor after any intervening UI/scene/epoch change only after
    actually inspecting the current intended UI/pose.
    """
    def __init__(self, before_key, released_key, display, log, code, order):
        self.serial = _ordered(order, 4, 0)
        a = pair(before_key, 20, KEY)
        b = pair(released_key, 20, KEY)
        req(exactint(code) and 0 < code < 256 and good_keyboard(a) and good_keyboard(b)
            and b[6] > a[6] and a[8:12] == b[8:12]
            and b[13]-a[13] == b[14]-a[14] == 1 and b[12]-a[12] >= 2
            and b[17:19] == [code, 1], 'actual matched key release required')
        d = pair(display, 30, DIS)
        req(_present(d), 'post-release completed display required')
        self.total, self.lines = source_log(log)
        self.key = b
        self.display = d
        self.mode = _mode(d)
        self.anchor_present = self.last_present = d[18]
        self.samples = 0
        self.hold = None

    def observe(self, keyboard, display, log, order, *, stopped_or_reset=False):
        end = _ordered(order, 3, self.serial)
        k = pair(keyboard, 20, KEY)
        d = pair(display, 30, DIS)
        total, lines = source_log(log)
        self.serial = end
        if self.hold is not None:
            return self.result()
        if stopped_or_reset:
            self.hold = 'native lifecycle stopped/reset'
        elif (not good_keyboard(k) or k[8:12] != self.key[8:12]
              or k[6] < self.key[6] or k[12] < self.key[12]
              or (k[6] == self.key[6] and k != self.key)
              or k[13:15] != self.key[13:15] or k[17:19] != self.key[17:19]):
            self.hold = 'keyboard owner or input changed'
        elif (_mode(d) != self.mode or d[6] < self.display[6]
              or d[17] < self.display[17] or d[18] < self.display[18]
              or (d[6] == self.display[6] and d != self.display)
              or d[7] not in (3, 6) or d[10] != 0 or d[11] != 0
              or (d[7] == 3 and not _present(d))
              or (d[7] == 6 and (d[17] <= d[18] or d[15] != 0 or d[16] == 0))):
            self.hold = 'display lifecycle changed or invalid'
        elif total < self.total or min(lines, default=total+1) > self.total+1:
            self.hold = 'source log reset/gap'
        elif any(self.lines[s] != lines[s] for s in self.lines.keys() & lines.keys()):
            self.hold = 'changed source log serial'
        else:
            for s, x in sorted(lines.items()):
                if s <= self.total:
                    continue
                try:
                    body = TIME.sub('', x['raw'].decode('ascii'), count=1)
                except UnicodeDecodeError:
                    self.hold = 'unclassified new source log'
                    break
                if x['truncated'] or _transition(body):
                    self.hold = 'new source transition/error/unclassified message'
                    break
        self.key, self.display, self.total, self.lines = k, d, total, lines
        if self.hold is None and d[7] == 3 and d[18] > self.last_present:
            self.samples += 1
            self.last_present = d[18]
        return self.result()

    def result(self):
        state = ('reanchor_required' if self.hold else
                 'ready_for_visual_review' if self.samples >= 2 and self.display[7] == 3 else
                 'waiting_for_guest_frames')
        return {'status': state, 'hold': self.hold,
                'anchor_present': self.anchor_present,
                'last_completed_present': self.last_present,
                'distinct_later_samples': self.samples,
                'latest_display_sequence': self.display[6]}
