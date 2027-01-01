#undef rend_sphere_visible_dist
#undef rend_sphere_visible
extern "C" bool DUKEMP_DIST_SET(const vec4_t *p,const vec4_t *q,unsigned n,bool refresh){
    if(!p||!q||n>6)return false;
    memcpy(planes,p,sizeof(planes));memcpy(pending,q,sizeof(pending));
    num_planes=n;dirty=refresh;refreshes=0;port_frustum=marker;
    return true;
}
extern "C" bool DUKEMP_DIST_CHECK(const vec4_t *p,const vec4_t *q,unsigned n,unsigned changed){
    return p&&q&&!dirty&&num_planes==n&&refreshes==changed&&port_frustum==marker&&
           !memcmp(planes,p,sizeof(planes))&&!memcmp(pending,q,sizeof(pending));
}
