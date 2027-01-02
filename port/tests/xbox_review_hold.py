"""Host-only operator review hold for isolated, non-timing Xemu scenarios.

The caller must already own a private ordinary guest and must not have
any key held. Never changes source game state, emulation speed, or guest
memory. A successful hold forbids input until explicit verified resume.
Every used interval disqualifies the run for unpaused performance claims.
"""
import math
import time


class ReviewHold:
    def __init__(self, qmp, emit, clock=time.monotonic):
        self.qmp = qmp
        self.emit = emit
        self.clock = clock
        self.held_since = None
        self.last_stamp = None
        self.verified_pause_since = None
        self.verified_pause_seconds = 0.0
        self.used = False
        self.failed = False

    def _expect(self, running, status):
        value = self.qmp.command('query-status')
        if not isinstance(value, dict) or value.get('running') is not running or value.get('status') != status:
            raise RuntimeError('unexpected QMP review state')

    def _stamp(self):
        try:
            value = self.clock()
            if type(value) not in (int,float) or not math.isfinite(value) or (self.last_stamp is not None and value < self.last_stamp):
                raise RuntimeError('invalid or nonmonotonic review clock')
            self.last_stamp = value
            return value
        except Exception:
            self.failed = True
            raise

    def _record(self, event):
        try:self.emit(event)
        except Exception:
            self.failed = True
            raise

    def require_running(self):
        if self.failed or self.held_since is not None:
            raise RuntimeError('operator review hold: input is unavailable')
        try:self._expect(True, 'running')
        except Exception:
            self.failed = True
            raise

    def require_paused(self):
        if self.failed or self.held_since is None:
            raise RuntimeError('no verified operator review hold')
        try:self._expect(False, 'paused')
        except Exception:
            self.failed = True
            raise

    def begin(self, keys_held):
        if keys_held or self.held_since is not None or self.failed:
            raise RuntimeError('review hold requires an unheld and known running guest')
        self.require_running()
        start = self._stamp()
        self.used = True
        try:
            self.qmp.command('stop')
            self._expect(False, 'paused')
            self.verified_pause_since = self._stamp()
        except Exception:
            # An uncertain stop cannot be treated as either state. No input,
            # implicit continue, or retry; the owning runner must stop.
            self.failed = True
            self._record({'kind':'review_uncertain','start_host_monotonic':start,
                          'end_host_monotonic':self._stamp(),'timing_eligible':False})
            raise
        self.held_since = start
        self._record({'kind':'review_hold','start_host_monotonic':start,
                      'timing_eligible':False})

    def resume(self):
        if self.failed or self.held_since is None:
            raise RuntimeError('no verified operator review hold')
        start = self.held_since
        try:
            self.require_paused()
            paused_end = self._stamp()
            self.qmp.command('cont')
            self._expect(True, 'running')
            end = self._stamp()
            self._record({'kind':'review_resume','start_host_monotonic':start,
                          'end_host_monotonic':end,'excluded_host_seconds':end-start,
                          'timing_eligible':False})
        except Exception:
            self.failed = True
            raise
        self.verified_pause_seconds += paused_end - self.verified_pause_since
        self.verified_pause_since = None
        self.held_since = None

    def deadline_reason(self, started, active_limit=1800.0,
                        wall_limit=7200.0, review_limit=5400.0):
        """Host-only diagnostic limits; never a guest or FPS clock.

        Deduct only explicitly owned, verified review time. Both wall and
        review caps remain finite, even if the operator never resumes.
        A failed/unknown review cannot earn extra run time.
        """
        if self.failed:
            raise RuntimeError('failed review has no valid deadline')
        values = (started, active_limit, wall_limit, review_limit)
        if (any(type(x) not in (int, float) or not math.isfinite(x) for x in values)
                or not 0 < active_limit <= wall_limit
                or not 0 <= review_limit < wall_limit):
            raise ValueError('invalid host review budget')
        if self.held_since is not None:
            self.require_paused()
        now = self._stamp()
        wall = now - started
        excluded = self.verified_pause_seconds
        if self.held_since is not None:
            if self.verified_pause_since is None or self.verified_pause_since < started:
                self.failed = True
                raise RuntimeError('invalid owned review interval')
            excluded += now - self.verified_pause_since
        if wall < 0 or excluded < 0 or excluded > wall:
            self.failed = True
            raise RuntimeError('invalid elapsed host review budget')
        if wall >= wall_limit:
            return 'hard-wall'
        if excluded >= review_limit and self.used:
            return 'review-budget'
        if wall - excluded >= active_limit:
            return 'active-budget'
        return None

    def terminal(self):
        """Mark a stopped/abandoned hold; never resume just to shut down."""
        if self.held_since is not None:
            start = self.held_since
            self.failed = True
            self.held_since = None
            self.verified_pause_since = None
            self._record({'kind':'review_abandoned','start_host_monotonic':start,
                          'end_host_monotonic':self._stamp(),'timing_eligible':False})
