"""Host-only operator review hold for isolated, non-timing Xemu scenarios.

The caller must already own a private ordinary guest and must not have
any key held. Never changes source game state, emulation speed, or guest
memory. A successful hold forbids input until explicit verified resume.
Every used interval disqualifies the run for unpaused performance claims.
"""
import time


class ReviewHold:
    def __init__(self, qmp, emit, clock=time.monotonic):
        self.qmp = qmp
        self.emit = emit
        self.clock = clock
        self.held_since = None
        self.used = False
        self.failed = False

    def _expect(self, running, status):
        value = self.qmp.command('query-status')
        if value.get('running') is not running or value.get('status') != status:
            raise RuntimeError('unexpected QMP review state')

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
        self._expect(True, 'running')
        self.used = True
        start = self.clock()
        try:
            self.qmp.command('stop')
            self._expect(False, 'paused')
        except Exception:
            # An uncertain stop cannot be treated as either state. No input,
            # implicit continue, or retry; the owning runner must stop.
            self.failed = True
            self.emit({'kind':'review_uncertain','start_host_monotonic':start,
                       'end_host_monotonic':self.clock(),'timing_eligible':False})
            raise
        self.held_since = start
        self.emit({'kind':'review_hold','start_host_monotonic':self.held_since,
                   'timing_eligible':False})

    def resume(self):
        if self.failed or self.held_since is None:
            raise RuntimeError('no verified operator review hold')
        start = self.held_since
        try:
            self._expect(False, 'paused')
            self.qmp.command('cont')
            self._expect(True, 'running')
        except Exception:
            self.failed = True
            raise
        end = self.clock()
        if end < start:
            self.failed = True
            raise RuntimeError('review clock regressed')
        self.held_since = None
        self.emit({'kind':'review_resume','start_host_monotonic':start,
                   'end_host_monotonic':end,'excluded_host_seconds':end-start,
                   'timing_eligible':False})

    def terminal(self):
        """Mark a stopped/abandoned hold; never resume just to shut down."""
        if self.held_since is not None:
            start, end = self.held_since, self.clock()
            self.emit({'kind':'review_abandoned','start_host_monotonic':start,
                       'end_host_monotonic':end,'timing_eligible':False})
            self.failed = True
            self.held_since = None
