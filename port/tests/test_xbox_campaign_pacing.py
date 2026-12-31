import unittest
import xbox_campaign_pacing as m
from xbox_campaign_collect import DIS
from test_xbox_campaign_collect import keyboard, same, log_payload, MENU


def disp(seq=8, presents=100, status=3, opens=1, attempts=None):
    w = list(DIS) + [0]*24
    w[6] = seq; w[7] = status; w[8] = w[9] = opens
    w[12:17] = [640, 480, 2560, 0x1234 if status == 3 else 0, 0x5678]
    w[17] = presents + (status == 6) if attempts is None else attempts
    w[18] = presents; w[28] = 100
    return same(w)


class Test(unittest.TestCase):
    def gate(self):
        return m.FramePacing(same(keyboard()), same(keyboard(8,4,1,1,0xcd,1)),
                             disp(), log_payload([MENU]), 0xcd, (1,2,3,4))
    def ob(self,g,d=None,log=None,k=None,reset=False):
        return g.observe(k or same(keyboard(8,4,1,1,0xcd,1)), d or disp(),
                         log or log_payload([MENU]), (g.serial+1,g.serial+2,g.serial+3),
                         stopped_or_reset=reset)['status']
    def test_no_wall_time_progress(self):
        g=self.gate()
        for _ in range(100):
            self.assertEqual(self.ob(g),'waiting_for_guest_frames')
        self.assertEqual(g.samples,0)
    def test_two_distinct_samples(self):
        g=self.gate()
        self.assertEqual(self.ob(g,disp(12,103)),'waiting_for_guest_frames')
        self.assertEqual(self.ob(g,disp(12,103)),'waiting_for_guest_frames')
        self.assertEqual(self.ob(g,disp(16,104)),'ready_for_visual_review')
        self.assertEqual(g.result()['distinct_later_samples'],2)
        self.assertEqual(g.result()['last_completed_present'],104)
    def test_inflight_does_not_count(self):
        g=self.gate()
        self.assertEqual(self.ob(g,disp(10,100,6)),'waiting_for_guest_frames')
        self.assertEqual(self.ob(g,disp(12,101)),'waiting_for_guest_frames')
        self.assertEqual(self.ob(g,disp(14,101,6)),'waiting_for_guest_frames')
        self.assertEqual(self.ob(g,disp(16,102)),'ready_for_visual_review')
        self.assertEqual(self.ob(g,disp(18,102,6)),'waiting_for_guest_frames')
    def test_reopen_requires_reanchor(self):
        g=self.gate()
        self.assertEqual(self.ob(g,disp(12,101,opens=2)),'reanchor_required')
        self.assertEqual(self.ob(g,disp(16,102,opens=2)),'reanchor_required')
    def test_transition_latches_even_when_presents_advance(self):
        g=self.gate();s=MENU
        self.assertEqual(self.ob(g,disp(12,101)),'waiting_for_guest_frames')
        self.assertEqual(self.ob(g,disp(16,102),log_payload([s,"00:00:02 : <game_base_proc> world_alloc('fixture_map') : begin"])),'reanchor_required')
        self.assertEqual(self.ob(g,disp(20,103),log_payload([s,"00:00:02 : <game_base_proc> world_alloc('fixture_map') : begin","fixture load complete"])),'reanchor_required')
    def test_log_reset_gap_and_changed_latch(self):
        for p in (log_payload([]),log_payload(['fixture %d'%i for i in range(20)]),log_payload(['not previous'])):
            self.assertEqual(self.ob(self.gate(),log=p),'reanchor_required')
    def test_truncated_and_error_latch(self):
        for p in (log_payload([MENU,('truncated fixture',1)]),log_payload([MENU,'00:00:02 : *** ERROR *** fixture'])):
            self.assertEqual(self.ob(self.gate(),log=p),'reanchor_required')
    def test_keyboard_unexpected_event_owner_reset_latch(self):
        for k in (keyboard(12,6,2,2,0xcd,1),keyboard(10,4,1,1,0xcd,1,uid=2),keyboard(4,2,0,0),keyboard(8,5,1,1,0xcd,1)):
            self.assertEqual(self.ob(self.gate(),k=same(k)),'reanchor_required')
    def test_stop_and_display_failure_latch(self):
        self.assertEqual(self.ob(self.gate(),reset=True),'reanchor_required')
        self.assertEqual(self.ob(self.gate(),disp(10,100,4)),'reanchor_required')
    def test_bad_order_and_unstable_pair_rejected(self):
        g=self.gate()
        with self.assertRaises(ValueError):
            g.observe(same(keyboard(8,4,1,1,0xcd,1)),disp(),log_payload([MENU]),(4,5,6))
        x=disp(12,101);x['after'][6]+=2
        with self.assertRaises(ValueError):self.ob(g,x)
        self.assertEqual(g.samples,0)
    def test_release_anchor_required(self):
        for k in (keyboard(8,4,1,1,0xcb,1),keyboard(8,4,1,0,0xcd,0),keyboard(8,4,1,1,0xcd,1,uid=2)):
            with self.assertRaises(ValueError):
                m.FramePacing(same(keyboard()),same(k),disp(),log_payload([MENU]),0xcd,(1,2,3,4))
    def test_quiet_logs_and_frames_are_review_only(self):
        g=self.gate()
        self.ob(g,disp(12,101));self.ob(g,disp(16,102))
        self.assertEqual(g.result()['status'],'ready_for_visual_review')
        self.assertNotIn('alive',g.result());self.assertNotIn('permission',g.result())
    def test_aliased_buffer_is_invalid(self):
        x=disp(12,101)
        for w in x.values():w[15]=w[16]
        self.assertEqual(self.ob(self.gate(),x),'reanchor_required')

if __name__=='__main__':unittest.main()
