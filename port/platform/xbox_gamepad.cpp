// The pinned nxdk SDL2 Xbox XID driver owns actual USB controllers. No SDL
// video context: PBGL owns display. Only actual devices send engine input.
#include <SDL.h>
#include "port.h"
#include "xbox_gamepad.h"
#if defined(DUKEMP_XBOX_USB_KEYBOARD)
#include "xbox_keyboard.h"
#endif
#include <stdio.h>
#include <string.h>

namespace {
struct pad_t { SDL_GameController *handle; bool rumble; };
pad_t pads[PORT_PADS];
int count;
bool started;

void update_devices()
{
    if (!started) return;
    SDL_GameControllerUpdate();
    // Detection is performed by SDL's real controller update; drain the
    // controller queue because this port samples current states every frame.
    SDL_Event events[32];
    while (SDL_PeepEvents(events,32,SDL_GETEVENT,SDL_CONTROLLERAXISMOTION,SDL_CONTROLLERDEVICEREMAPPED)>0) {}
    while (SDL_PeepEvents(events,32,SDL_GETEVENT,SDL_JOYAXISMOTION,SDL_JOYDEVICEREMOVED)>0) {}
    int n=0;
    for (int i=0;i<count;++i) {
        if (SDL_GameControllerGetAttached(pads[i].handle)) pads[n++]=pads[i];
        else SDL_GameControllerClose(pads[i].handle);
    }
    count=n;
    int devices=SDL_NumJoysticks();
    for (int i=0;i<devices && count<PORT_PADS;++i) {
        if (!SDL_IsGameController(i)) continue;
        SDL_JoystickID id=SDL_JoystickGetDeviceInstanceID(i);
        if (id<0 || SDL_GameControllerFromInstanceID(id)) continue;
        SDL_GameController *pad=SDL_GameControllerOpen(i);
        if (!pad) continue;
        // SDL2 revision has no HasRumble; real zero-strength call queries
        // actual driver support without running either motor.
        const bool rumble=SDL_GameControllerRumble(pad,0,0,0)==0;
        pads[count++]={pad,rumble};
    }
}
bool valid(int i) { return started && i>=0 && i<count && pads[i].handle; }
float axis(Sint16 v) { return v<0?(float)v/32768.f:(float)v/32767.f; }
float trigger(Sint16 v) { return v>0?(float)v/32767.f:0.f; }
}
bool port_xbox_pads_started() { return started; }
void port_pads_open()
{
    port_pads_close();
#if defined(DUKEMP_XBOX_USB_KEYBOARD)
    port_xbox_keyboard_start();
#endif
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)!=0) {
        printf("DukeMP Xbox controller init failed: %s\n",SDL_GetError());
        return;
    }
    started=true;
    update_devices();
}
int port_pads_count() { update_devices(); return count; }
void port_pads_close()
{
#if defined(DUKEMP_XBOX_USB_KEYBOARD)
    port_xbox_keyboard_stop();
#endif
    while (count) {
        pad_t &p=pads[--count];
        if (p.rumble) SDL_GameControllerRumble(p.handle,0,0,0);
        SDL_GameControllerClose(p.handle);
        p={};
    }
    if (started) SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    started=false;
}
const char *port_pad_name(int i)
{
    if (!valid(i)) return "";
    const char *name=SDL_GameControllerName(pads[i].handle);
    return name?name:"Xbox controller";
}
void port_pad_read(int i,port_pad_t *p)
{
    if (!p) return;
    memset(p,0,sizeof(*p));
    if (!valid(i) || !SDL_GameControllerGetAttached(pads[i].handle)) return;
    SDL_GameController *g=pads[i].handle;
    static const SDL_GameControllerButton order[]={
        SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,SDL_CONTROLLER_BUTTON_BACK,
        SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK
    };
    for (unsigned b=0;b<sizeof(order)/sizeof(order[0]);++b)
        p->buttons|=(unsigned)(SDL_GameControllerGetButton(g,order[b])!=0)<<b;
    p->x=axis(SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_LEFTX));
    p->y=axis(SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_LEFTY));
    p->rx=axis(SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_RIGHTX));
    p->ry=axis(SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_RIGHTY));
    p->triggers[0]=trigger(SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_TRIGGERLEFT));
    p->triggers[1]=trigger(SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
    p->z=p->triggers[0]-p->triggers[1];
    p->right=(int)SDL_GameControllerGetButton(g,SDL_CONTROLLER_BUTTON_DPAD_RIGHT)-
             (int)SDL_GameControllerGetButton(g,SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    p->down=(int)SDL_GameControllerGetButton(g,SDL_CONTROLLER_BUTTON_DPAD_DOWN)-
            (int)SDL_GameControllerGetButton(g,SDL_CONTROLLER_BUTTON_DPAD_UP);
}
bool port_pad_can_rumble(int i) { return valid(i)&&pads[i].rumble; }
void port_pad_rumble(int i,float strength)
{
    if (!port_pad_can_rumble(i)) return;
    if (!(strength>0.f)) strength=0.f;
    if (strength>1.f) strength=1.f;
    Uint16 v=(Uint16)(strength*65535.f);
    if (SDL_GameControllerRumble(pads[i].handle,v,v,v?60000:0)!=0) {
        pads[i].rumble=false;
        printf("DukeMP Xbox controller rumble failed: %s\n",SDL_GetError());
    }
}
void port_pad_title(int,int control,char *text,int size)
{
    static const char *const labels[]={
        "A","B","X","Y","WHITE","BLACK","BACK","START","L3","R3",
        "STICK LEFT","STICK RIGHT","STICK UP","STICK DOWN","LT","RT",
        "D-PAD LEFT","D-PAD RIGHT","D-PAD UP","D-PAD DOWN",
        "R-STICK LEFT","R-STICK RIGHT","R-STICK UP","R-STICK DOWN"
    };
    if (!text || size<=0) return;
    const char *label=control>=0&&control<(int)(sizeof(labels)/sizeof(labels[0]))?labels[control]:"";
    snprintf(text,(size_t)size,"%s",label);
}
// Deliberately no virtual/test pad: original console input needs actual
// connected controllers; no acceptance, menu selection or input generated.
void port_pad_test(float,float,float,float,int) {}
