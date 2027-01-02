"""Host-only synthetic test; no emulator, input, or game state."""
import unittest
from xbox_review_hold import ReviewHold


class FakeQMP:
    def __init__(self):
        self.status='running';self.calls=[];self.fail=None;self.nochange=None
    def command(self,name):
        self.calls.append(name)
        if name==self.fail:raise RuntimeError('synthetic QMP failure')
        if name=='query-status':return {'running':self.status=='running','status':self.status}
        if name not in ('stop','cont'):raise AssertionError('unexpected command')
        if name!=self.nochange:self.status='paused' if name=='stop' else 'running'
        return {}


class ReviewTests(unittest.TestCase):
    def setUp(self):
        self.q=FakeQMP();self.events=[];self.t=100.0
        self.h=ReviewHold(self.q,self.events.append,lambda:self.t)
    def test_hold_resume(self):
        self.h.require_running();self.h.begin(set())
        self.assertTrue(self.h.used);self.assertEqual(self.q.status,'paused')
        with self.assertRaises(RuntimeError):self.h.require_running()
        with self.assertRaises(RuntimeError):self.h.begin(set())
        self.t=107.5;self.h.resume();self.h.require_running()
        self.assertEqual(self.events[1]['excluded_host_seconds'],7.5)
        self.assertTrue(all(not x['timing_eligible'] for x in self.events))
        self.assertEqual(self.q.calls,['query-status','query-status','stop','query-status',
                                       'query-status','cont','query-status','query-status'])
    def test_held_key_reject(self):
        with self.assertRaises(RuntimeError):self.h.begin({'left'})
        self.assertEqual(self.q.calls,[]);self.assertFalse(self.h.used)
    def test_already_paused_unowned(self):
        self.q.status='paused'
        with self.assertRaises(RuntimeError):self.h.begin(set())
        with self.assertRaises(RuntimeError):self.h.resume()
        self.assertNotIn('cont',self.q.calls);self.assertNotIn('stop',self.q.calls)
    def test_stop_error_or_wrong_state(self):
        for failure in ('error','unchanged'):
            with self.subTest(failure=failure):
                q=FakeQMP();h=ReviewHold(q,self.events.append,lambda:self.t)
                if failure=='error':q.fail='stop'
                else:q.nochange='stop'
                with self.assertRaises(RuntimeError):h.begin(set())
                self.assertTrue(h.failed)
                with self.assertRaises(RuntimeError):h.resume()
                with self.assertRaises(RuntimeError):h.require_running()
                self.assertNotIn('cont',q.calls)
    def test_resume_failure(self):
        self.h.begin(set());self.q.nochange='cont'
        with self.assertRaises(RuntimeError):self.h.resume()
        self.assertTrue(self.h.failed)
        with self.assertRaises(RuntimeError):self.h.require_running()
    def test_terminal_paused_does_not_resume(self):
        self.h.begin(set());self.t=111;self.h.terminal()
        self.assertEqual(self.q.status,'paused');self.assertNotIn('cont',self.q.calls)
        self.assertEqual(self.events[-1]['kind'],'review_abandoned')
        with self.assertRaises(RuntimeError):self.h.require_running()
    def test_paused_verification_failure(self):
        self.h.begin(set());self.h.require_paused()
        self.q.status='running'
        with self.assertRaises(RuntimeError):self.h.require_paused()
        with self.assertRaises(RuntimeError):self.h.require_running()
        self.assertTrue(self.h.failed)
    def test_bad_initial_state_latches(self):
        self.q.status='paused'
        with self.assertRaises(RuntimeError):self.h.begin(set())
        self.q.status='running'
        with self.assertRaises(RuntimeError):self.h.require_running()
        with self.assertRaises(RuntimeError):self.h.begin(set())
        self.assertNotIn('stop',self.q.calls)
    def test_emit_failure_at_each_boundary(self):
        for boundary in ('review_hold','review_resume','review_abandoned'):
            with self.subTest(boundary=boundary):
                q=FakeQMP()
                def emit(event):
                    if event['kind']==boundary:raise OSError('synthetic audit failure')
                h=ReviewHold(q,emit,lambda:self.t)
                if boundary=='review_hold':
                    with self.assertRaises(OSError):h.begin(set())
                else:
                    h.begin(set())
                    if boundary=='review_resume':
                        with self.assertRaises(OSError):h.resume()
                    else:
                        with self.assertRaises(OSError):h.terminal()
                        h.terminal() # latch persists and no second emission
                self.assertTrue(h.failed)
                with self.assertRaises(RuntimeError):h.require_running()
                if boundary!='review_resume':self.assertNotIn('cont',q.calls)
    def test_invalid_clock_before_stop_and_after_cont(self):
        self.t=float('nan')
        with self.assertRaises(RuntimeError):self.h.begin(set())
        self.assertNotIn('stop',self.q.calls);self.assertTrue(self.h.failed)
        self.t=100; q=FakeQMP(); h=ReviewHold(q,self.events.append,lambda:self.t)
        h.begin(set());self.t=99
        with self.assertRaises(RuntimeError):h.resume()
        self.assertTrue(h.failed)
        with self.assertRaises(RuntimeError):h.require_running()
    def test_no_implicit_resume(self):
        with self.assertRaises(RuntimeError):self.h.resume()
        self.assertEqual(self.q.calls,[])

if __name__=='__main__':unittest.main()
