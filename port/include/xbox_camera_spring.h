#ifndef DUKEMP_XBOX_CAMERA_SPRING_H
#define DUKEMP_XBOX_CAMERA_SPRING_H

// Explicit opt-in numerical stabilization only at slow, admitted camera steps.
// Keep the source target, slack and full-frame target displacement/damping.
static bool port_xbox_camera_finite(const vec3_t &v){
    const float *x=v.dp();
    return __builtin_isfinite(x[0])&&__builtin_isfinite(x[1])&&__builtin_isfinite(x[2]);
}
static bool port_xbox_camera_spring_slow(vec3_t *result,const vec3_t &pos,
        const vec3_t &target,const vec3_t &old_target,float spring,float damp,
        float min_distance,float dt){
    if(!(dt>0.2f&&dt<=0.5f)||!result||result==&target||result==&old_target||
       !((spring==2.5f&&damp==0.1f)||(spring==5.0f&&(damp==0.1f||damp==0.3f)))||
       !(min_distance>0.0f)||!__builtin_isfinite(min_distance)||
       !port_xbox_camera_finite(pos)||!port_xbox_camera_finite(target)||
       !port_xbox_camera_finite(old_target))return false;
    const unsigned steps=dt<=0.4f?2u:3u;
    const float step=dt/(float)steps;
    const vec3_t velocity=(old_target-target)*dt;
    if(!port_xbox_camera_finite(velocity))return false;
    vec3_t current=pos;
    for(unsigned n=0;n<steps;++n){
        vec3_t delta=current-target;
        const float length=delta.length();
        if(!__builtin_isfinite(length))return false;
        if(length>=min_distance){
            const float force=(velocity^delta)/length*damp+(min_distance-length)*spring;
            if(!__builtin_isfinite(force))return false;
            delta.normalize();
            delta*=force*step;
            current=current+delta;
            if(!port_xbox_camera_finite(current))return false;
        }
    }
    *result=current;
    return true;
}
#endif
