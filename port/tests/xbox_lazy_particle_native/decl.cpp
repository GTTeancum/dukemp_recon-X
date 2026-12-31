struct PCLS {
    vec3_t gravity,origin,center,debris_center;
    float radius_squared,sprite_width,sprite_height;
    unsigned long color;
    bool oriented,sort;
    psys_debris_t *first_debris,*debris,*unused_debris;
    psys_particle_t *first,*particles,*unused,**sorted;
    int max_debris,used_debris,debris_count,debris_type,max_particles,used,count;
    psys_mesh_t meshes[6];sounds_t sounds;model_stub electric;
    c_item_t *shader;entity_proc_t *server;float frame_time;
    PCLS();~PCLS();
    void release();
    void alloc(int,int);void update(entity_proc_t*);
    void draw_particles();psys_particle_t *add_particle();void remove_particle(psys_particle_t*);
    void move_particles();void apply_gravity(vec3_t*);void add_to_bounds(const vec3_t&);
    bool active();psys_debris_t *add_debris();void remove_debris(psys_debris_t*);
    void move_debris();void move_debris_1();
    double get_tdelta()const{return server->loc_tdelta;}
    void add_trail(psys_particle_t *){check(false);}void add_ghosts(psys_particle_t *){check(false);}
    void collide_stop(psys_particle_t *){check(false);}void collide_bounce(psys_particle_t *){check(false);}
    void collide_ground(psys_particle_t *){check(false);}void collide_splash(psys_particle_t *){check(false);}
    void debris_stop(psys_debris_t *){check(false);}void debris_bounce(psys_debris_t *){check(false);}
    void debris_rest(psys_debris_t *){check(false);}void debris_splash(psys_debris_t *){check(false);}
};
