
static unsigned called[4];
static void expect(unsigned phase){
#if DUKEMP_XBOX_FIELDER_HANDLER_PHASE_MEASURE
 ck(duke_fielder_handler_phase_receipt.depth==2&&duke_fielder_handler_phase_receipt.top==phase);
#else
 (void)phase;
#endif
}
struct actor_mover_e {void c_handler(){expect(2);++called[0];}};
struct actor_game_fielder_e:actor_mover_e {
 void c_handler();
 void clear_shadow_decals(){expect(3);++called[1];}
 void check_ground(){expect(4);++called[2];}
 void update_track(){expect(5);++called[3];}
};
