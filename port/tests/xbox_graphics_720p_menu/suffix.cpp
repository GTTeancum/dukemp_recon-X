
#if DUKEMP_XBOX_GRAPHICS_720P_MENU
static constexpr bool enabled=true;
#else
static constexpr bool enabled=false;
#endif
static unsigned checks;
static void ck(bool c){if(!c){std::fprintf(stderr,"HOLD %u\n",checks+1);std::abort();}++checks;}
int main(){
 r_renderer_t r;
 // Actual source add_mode sorts and keeps genuine same-format highest refresh.
 r.add_mode(1280,720,32,16,0,0,60,nullptr);
 r.add_mode(640,480,32,24,8,0,60,nullptr);
 r.add_mode(720,480,32,24,8,0,60,nullptr);
 r.add_mode(800,600,32,24,8,0,60,nullptr);
 r.add_mode(1280,720,32,16,0,0,50,nullptr);
 ck(r.mode_count==4&&r.mode_table[0].x_res==640&&r.mode_table[1].x_res==720&&r.mode_table[2].x_res==800&&r.mode_table[3].refresh==60);
 ui_hdl_options_graphics_e h(&r);h.build();ck(h.mode_count==(enabled?3:2));ck(h.has_mode(0)&&!h.has_mode(1)&&h.has_mode(2)&&h.has_mode(3)==enabled);
 h.settings.set_mode(&r,"640x480x32");ck(h.settings.mode==0);h.cycle();ck(h.settings.mode==2);
 h.cycle();ck(h.settings.mode==(enabled?3:0));ck(h.updated==2&&h.presets==2);
 const int old_quality=h.settings.tex_quality,old_detail=h.settings.tex_detail,old_filter=h.settings.tex_filter,old_effects=h.settings.effects;
 mode_cvar.set("640x480x32");h.accept_mode_string();ck(!std::strcmp(mode_cvar.get_value(),enabled?"1280x720x32":"640x480x32"));
 ck(rend_eval_modestring(&r,mode_cvar.get_value())==&r.mode_table[enabled?3:0]);
 ck(h.settings.tex_quality==old_quality&&h.settings.tex_detail==old_detail&&h.settings.tex_filter==old_filter&&h.settings.effects==old_effects);
 h.cycle();ck(h.settings.mode==(enabled?0:2));
 h.settings.set_mode(&r,"1280x720x32");ck(h.settings.mode==3); // original config parser already accepted
 h.settings.set_mode(&r,"320x240x32");ck(h.settings.mode==0); // original fallback unchanged
 r_mode_t good={1280,720,32,16,0,0,60,nullptr};
 ck(h.is_mode_shown(&good)==enabled);
 for(int field=0;field<7;++field){r_mode_t bad=good;switch(field){case 0:bad.x_res=1279;break;case 1:bad.y_res=719;break;case 2:bad.color_bits=16;break;case 3:bad.depth_bits=24;break;case 4:bad.stencil_bits=8;break;case 5:bad.alpha_bits=8;break;case 6:bad.refresh=50;break;}ck(!h.is_mode_shown(&bad));}
 r_mode_t legacy={640,480,16,16,0,0,50,nullptr};ck(h.is_mode_shown(&legacy));legacy.x_res=800;legacy.y_res=600;ck(h.is_mode_shown(&legacy));legacy.x_res=320;legacy.y_res=240;ck(!h.is_mode_shown(&legacy));
 r_renderer_t absent;absent.add_mode(640,480,32,24,8,0,60,nullptr);absent.add_mode(720,480,32,24,8,0,60,nullptr);
 ui_hdl_options_graphics_e q(&absent);q.build();ck(q.mode_count==1);q.settings.set_mode(&absent,"640x480x32");q.cycle();ck(q.settings.mode==0);q.accept_mode_string();ck(!std::strcmp(mode_cvar.get_value(),"640x480x32"));
 std::printf("PASS %u exact-source menu filtering, string and ID9 cycle checks arm=%u\n",checks,unsigned(enabled));
}
