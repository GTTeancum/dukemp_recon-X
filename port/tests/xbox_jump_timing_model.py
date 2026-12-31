"""Detached arithmetic checks for the original jump gate and clock smoothing.
No game objects, input, observer, geometry, emulator, or state modifications.
The ballistic rows assume source defaults, unit weight, gravity scale 100%,
one accepted jump at y=0, no collisions, and constant process frame delta.
They model constraints, not actual campaign movement.
"""
import math
import struct


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def add(a, b):
    return f32(a+b)


def sub(a, b):
    return f32(a-b)


def mul(a, b):
    return f32(a*b)


def step(y, velocity, impulse, dt):
    # actor_player_e::physics inserts cancel and -600 impulses when falling
    # at/below the default fall limit. This model has no concurrent jump
    # impulse in that state and only uses frame deltas greater than 1ms.
    short_force = f32(600000.0) if impulse > 0.0 else f32(0.0)
    if velocity <= -600.0:
        assert impulse == 0.0
        short_force = add(mul(-velocity,1000.0),mul(-600.0,1000.0))
        impulse = f32(0.001)
    # object_e::force_process: short forces and frame gravity are combined
    # until the shorter duration expires; then gravity alone.
    t = f32(dt)
    delta = f32(0.0)
    while t > 0.0:
        span = min(impulse, t) if impulse > 0.0 else t
        acceleration = add(short_force,-1800.0) if impulse > 0.0 else f32(-1800.0)
        delta = add(delta, add(mul(velocity, span),
                               mul(mul(mul(acceleration, 0.5), span), span)))
        velocity = add(velocity, mul(acceleration, span))
        if impulse > 0.0:
            impulse = sub(impulse, span)
        t = sub(t, span)
    return add(y, delta), velocity, impulse


def boost_gate(now, start, blocked, origin, y):
    return (sub(f32(now), start) > f32(0.2) and blocked < start
            and sub(origin, 50.0) <= y)


def sample(raw_delta, ticks, blocked=False):
    dt = min(raw_delta, 0.5)  # vprocess_t::update, ordinary positive delta
    now = 10.0
    start = f32(now)
    y = velocity = f32(0.0)
    impulse = f32(0.001)
    for _ in range(ticks):
        y, velocity, impulse = step(y, velocity, impulse, dt)
        now += dt
    return boost_gate(now, start, start if blocked else f32(0), 0.0, y), y, velocity


class Smoother:
    """Existing port_frame_us arithmetic only, synthetic raw counter samples."""
    def __init__(self):
        self.shown = 0.0
        self.good = 0

    def update(self, now, rate):
        period = 1e6/rate if rate > 0 else 0.0
        q = (now-self.shown)/period if period > 0 else 0.0
        n = math.floor(q+0.5) if q >= 0 else math.ceil(q-0.5)
        if 1 <= n <= 4 and abs(now-self.shown-n*period) < 0.25*period:
            self.good = min(self.good+1, 64)
        else:
            self.good = max(self.good-4, 0) if n <= 4 and period > 0 else 0
        n = max(n, 1)
        if self.good > 8:
            self.shown = self.shown + n*period+0.1*(now-self.shown-n*period)
        else:
            self.shown = max(now,self.shown)
        return int(self.shown)


def main():
    checks = 0
    # Gate's strict elapsed time, inclusive height, and strict touch block.
    for now, start, blocked, y, want in [
        (0.2, 0.0, -1.0, 0.0, False),
        (0.2001, 0.0, -1.0, -50.0, True),
        (0.2001, 0.0, -1.0, -50.01, False),
        (0.2001, 0.0, 0.0, 0.0, False),
        (0.2001, 0.0, 0.1, 0.0, False),
    ]:
        assert boost_gate(now,start,blocked,0.0,y) == want
        checks += 1

    # Earliest distinct down/up/down requires at least two source ticks.
    for dt, ticks, want in [
        (1/60, 2, False), (1/60, 20, True),
        (0.15, 2, True), (0.15, 4, True), (0.15, 5, False),
        (0.2, 2, True), (0.2, 4, False),
        (0.25, 2, True), (0.3, 2, True),
        (0.35, 2, True), (0.37, 2, True), (0.38, 2, False),
        (0.4, 2, False), (0.5, 2, False), (0.7, 2, False),
        (0.3, 4, False), (0.3, 5, False),
    ]:
        actual,y,v = sample(dt,ticks)
        assert actual == want, (dt,ticks,actual,y,v)
        print(f'delta={dt:.4f} ticks={ticks:2} height={y:8.3f} velocity={v:8.3f} gate={int(actual)}')
        checks += 1
    assert not sample(0.3,2,blocked=True)[0]
    checks += 1
    assert not boost_gate(10.1,10.0,0.0,0.0,20.0)  # too-early edge
    checks += 1
    # Source consumes that early attempt, so even a later eligible height/time
    # cannot boost after block is set to its actual earlier source time.
    assert not boost_gate(10.3,10.0,f32(10.1),0.0,95.0)
    checks += 1
    assert sample(0.5,2) == sample(0.7,2)
    checks += 1

    # An original raw slow-frame interval is not scaled into vblank steps.
    s = Smoother()
    for i in range(1,33):
        x = s.update(round(i*1e6/60),60)
    assert s.good > 8
    checks += 1
    later = round(32*1e6/60)+333333
    assert s.update(later,60) == later and s.good == 0
    checks += 1
    later += 500000
    assert s.update(later,60) == later and s.good == 0
    checks += 1
    print('PASS', checks)


if __name__ == '__main__':
    main()
