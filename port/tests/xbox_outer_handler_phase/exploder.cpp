
static unsigned init_calls,damage_calls,sound_remove,reset_calls;
static void expect(unsigned p){
#if DUKEMP_XBOX_EXPLODER_HANDLER_PHASE_MEASURE
 ck(duke_exploder_handler_phase_receipt.depth==2&&duke_exploder_handler_phase_receipt.top==p);
#else
 (void)p;
#endif
}
struct sounds_t {void remove(int){expect(3);++sound_remove;}};
struct ai_server_t {sounds_t *sounds;};
static sounds_t sounds;
struct module_t {ai_server_t ai;ai_server_t *get_ai_server(int){expect(3);ai.sounds=&sounds;return &ai;}};
static module_t module,*game_module=&module;
struct pin_t {bool changed;void reset(){changed=false;++reset_calls;}};
struct actor_exploder_e:actor_game_fielder_e {
 bool ambient;int break_sound,break_sound_path;void*contents_spawner;float break_health;pin_t explode;
 void c_handler();
 void init_contents_spawner(){expect(4);contents_spawner=this;++init_calls;}
 void take_damage(int,float,const vec3_t&,int,int){expect(5);++damage_calls;}
};
