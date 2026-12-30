#include <xinput.h>

#include "menu_gamepads.inc"
typedef __attribute__((sysv_abi)) void (*MenuLuaNumberFn)(void *,double);
static const MenuLuaNumberFn menu_lua_number=(MenuLuaNumberFn)0x8009ea830;

static int menu_ports[2]={-1,-1};
static int menu_device_choice,menu_keyboard_layout;
static unsigned menu_input_sequence,menu_hud_down;

typedef struct {
    float gas,brake,steer,look_x,look_y;
    int handbrake,cycle,rear,hud,up,down;
} MenuControls;

#include "menu_bindings.inc"
#include "menu_gearbox.inc"

static void menu_input_begin(void) {
    if(!menu_original_keyboard) menu_qa_keyboard_install();
    menu_scan_pads();
    int ports[2]={MENU_PADS,MENU_PADS},count=0;
    for(int i=0;i<MENU_PADS && count<2;i++) if(menu_pads[i].handle) ports[count++]=i;
    menu_ports[0]=count==2?ports[0]:-1;
    menu_ports[1]=count?ports[count-1]:-1;
    const int first=ports[0];
    switch(menu_device_choice) {
    case 1: menu_ports[0]=-1; menu_ports[1]=first; break;
    case 2: menu_ports[0]=first; menu_ports[1]=-1; break;
    case 3: menu_ports[0]=first; menu_ports[1]=ports[1]; break;
    case 4: menu_ports[0]=menu_ports[1]=-1; break;
    }
    for(int i=0;i<2;i++) {
        const char *key=menu_preferred[i][0]?menu_preferred[i]:menu_slot_key(menu_ports[i]);
        snprintf(menu_race_keys[i],sizeof menu_race_keys[i],"%s",key);
        menu_ports[i]=menu_pad_slot(key);
    }
    InterlockedExchangePointer(&menu_primary_handle,menu_ports[0]>=0 && menu_ports[0]<MENU_PADS?menu_pads[menu_ports[0]].handle:NULL);
    menu_hud_down=0;
    menu_collect_owned_keys();
    printf("Split input: native ports P1=%d P2=%d (-1 keyboard)\n",menu_ports[0],menu_ports[1]);
}

static float menu_axis(SHORT value,int deadzone) {
    const float magnitude=(float)(abs(value)-deadzone)/(32768-deadzone);
    return magnitude<=0?0:value<0?-magnitude:magnitude;
}

/* SDL identifies face buttons by position across controller families. */
enum { MenuPadWest=2, MenuPadNorth=3, MenuPadRightShoulder=10 };

static MenuControls menu_sample_controls(int seat) {
    if(menu_ports[seat]>=0) {
        if(menu_ports[seat]>=MENU_PADS) return (MenuControls){0};
        void *pad=menu_pads[menu_ports[seat]].handle;
        if(!pad || !pads_api.connected(pad)) return (MenuControls){0};
        const int north=pads_api.button(pad,MenuPadNorth);
        const int manual=menu_manual[seat];
        return (MenuControls){
            .gas=fmaxf(0,pads_api.axis(pad,5)-3855)/28912,
            .brake=fmaxf(0,pads_api.axis(pad,4)-3855)/28912,
            .steer=menu_axis(pads_api.axis(pad,0),7849),
            .look_x=menu_axis(pads_api.axis(pad,2),8689),
            .look_y=menu_axis(pads_api.axis(pad,3),8689),
            .handbrake=pads_api.button(pad,0),
            .cycle=pads_api.button(pad,MenuPadRightShoulder) || (!manual && north),
            .rear=pads_api.button(pad,8),
            .hud=pads_api.button(pad,14),
            .up=manual && north, .down=manual && pads_api.button(pad,MenuPadWest),
        };
    }
    return menu_sample_keyboard(seat);
}

static int menu_controls(void *lua) {
    if(!InterlockedCompareExchange(&menu_race_active,0,0)) return 0;
    static ULONGLONG next_scan;
    if(GetTickCount64()>=next_scan) {
        next_scan=GetTickCount64()+1000;
        menu_scan_pads();
        for(int i=0;i<2;i++) menu_ports[i]=menu_pad_slot(menu_race_keys[i]);
        InterlockedExchangePointer(&menu_primary_handle,menu_ports[0]>=0 && menu_ports[0]<MENU_PADS?menu_pads[menu_ports[0]].handle:NULL);
    }
    if(pads_api.update) pads_api.update();
    DWORD foreground=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
    MenuControls controls[2]={0};
    if(foreground==GetCurrentProcessId()) {
        for(int seat=0;seat<2;seat++) controls[seat]=menu_sample_controls(seat);
    }
#ifdef DC_FEEDBACK_QA
    static int gear_test=-1;
    if(gear_test<0) gear_test=getenv("DC_QA_GEARBOX")!=NULL;
    if(gear_test) {
        unsigned frame=menu_input_sequence;
        for(int seat=0;seat<2;seat++) {
            int braking=menu_manual[seat] && frame>=615 && frame<1000;
            controls[seat].gas=!braking;
            controls[seat].brake=braking;
            controls[seat].up=frame>=480 && frame<540;
            controls[seat].down=(frame>=720 && frame<735) || (frame>=880 && frame<895) ||
                                (frame>=945 && frame<960);
        }
    }
    static int hud_test=-1;
    if(hud_test<0) hud_test=getenv("DC_QA_ROUTE_HUD")!=NULL;
    if(hud_test) {
        const unsigned frame=menu_input_sequence;
        for(unsigned seat=0;seat<2;seat++) {
            const unsigned begin=240+seat*1860;
            controls[seat]=(MenuControls){.gas=frame>=begin && frame<begin+600,
                .brake=frame>=begin+600 && frame<begin+1680};
        }
    }
    static int exercise_views=-1,exercise_mirrors=-1;
    static int surface_test=-1;
    if(surface_test<0) surface_test=getenv("DC_QA_SURFACE_TEST")!=NULL;
    if(surface_test) {
        unsigned frame=menu_input_sequence;
        for(unsigned seat=0;seat<2;seat++) {
            unsigned begin=240+(1-seat)*1050;
            unsigned t=frame-begin;
            controls[seat]=(MenuControls){.gas=t<900,.steer=t>=170 && t<420?0.8f:0,
                .handbrake=t>=205 && t<260,.cycle=t>=600 && t<843 && (t-600)%80<3};
        }
    }
    if(exercise_views<0) exercise_views=getenv("DC_QA_VIEW_TEST")!=NULL;
    if(exercise_mirrors<0) exercise_mirrors=getenv("DC_QA_MIRROR_TEST")!=NULL;
    if(exercise_mirrors) {
        /* From chase, reach dash on both seats, then stagger cockpit entry and exit. */
        const unsigned frame=menu_input_sequence;
        const int both=frame>=300 && frame<663 && (frame-300)%120<3;
        controls[0].cycle=both || frame-1020<3 || frame-1380<3;
        controls[1].cycle=both || frame-840<3 || frame-1200<3;
        controls[0].gas=controls[1].gas=frame>=300?0.7f:0;
    } else if(exercise_views) {
        const unsigned frame=menu_input_sequence;
        controls[0].cycle=frame>=180 && frame<=780 && (frame-180)%120<3;
        controls[1].cycle=frame>=900 && frame<=1500 && (frame-900)%120<3;
        if(frame>=260 && frame<780) controls[1].look_x=0.85f*sinf((float)frame*0.034f);
        if(frame>=850 && frame<1550) controls[1].gas=0.7f;
    }
    static int stress_cameras=-1;
    if(stress_cameras<0) stress_cameras=getenv("DC_QA_CAMERA_STRESS")!=NULL;
    if(stress_cameras) {
        unsigned frame=menu_input_sequence;
        controls[0].gas=frame>=120 && frame<3900?0.8f:0.0f;
        controls[0].cycle=frame>=180 && frame<3600 && frame%60<3;
        controls[1].cycle=frame>=1800 && frame<3000 && frame%120<3;
    }
    static int check_lighting=-1;
    if(check_lighting<0) check_lighting=getenv("DC_QA_LIGHT_DIR")!=NULL;
    if(check_lighting) {
        unsigned frame=menu_input_sequence;
        unsigned phase=frame<810?0:(frame-810)/150;
        controls[0]=(MenuControls){.look_x=(phase==5 || phase==7)?1.0f:0.0f};
        controls[1]=(MenuControls){.look_x=(phase==1 || phase==3)?1.0f:0.0f};
        static int drive_pair=-1;
        if(drive_pair<0) drive_pair=getenv("DC_QA_DRIVE_PAIR")!=NULL;
        if(drive_pair) {
            for(unsigned seat=0;seat<2;seat++) {
                controls[seat].gas=controls[seat].look_x;
                controls[seat].handbrake=controls[seat].gas==0;
            }
        }
    }
#endif
    menu_gear_sample(controls);
    menu_lua_number(lua,++menu_input_sequence);
    AcquireSRWLockExclusive(&camera_lock);
    camera_packet.active=1;
    camera_packet.keyboard_mask=0;
    camera_packet.rear_mask=0;
    for(int seat=0;seat<2;seat++) {
        const MenuControls *c=&controls[seat];
        const unsigned bit=1u<<seat;
        if(c->hud && !(menu_hud_down&bit)) camera_packet.hud_hidden_mask^=bit;
        if(c->hud) menu_hud_down|=bit; else menu_hud_down&=~bit;
        if(c->rear) camera_packet.rear_mask|=bit;
        if(menu_ports[seat]<0) camera_packet.keyboard_mask|=bit;
        camera_packet.gamepad_ports[seat]=menu_ports[seat]>=0 && menu_ports[seat]<MENU_PADS?(int)menu_pads[menu_ports[seat]].instance:-1;
        camera_packet.look[seat][0]=c->look_x;
        camera_packet.look[seat][1]=c->look_y;
        menu_lua_number(lua,c->gas);
        menu_lua_number(lua,c->brake);
        menu_lua_number(lua,c->steer);
        menu_lua_number(lua,c->handbrake);
        menu_lua_number(lua,c->cycle);
        menu_lua_number(lua,(camera_packet.hud_hidden_mask&bit)!=0);
    }
    ReleaseSRWLockExclusive(&camera_lock);
    return 13;
}

static void menu_set_actors(int first,int second) {
    if(first<=0 || second<=0 || first==second) return;
    InterlockedExchange(&env_stopped,0);
    AcquireSRWLockExclusive(&camera_lock);
    results_event_actors[0]=first;
    results_event_actors[1]=second;
    camera_packet.active=1;
    camera_packet.actors[0]=camera_race_actors[0]=first;
    camera_packet.actors[1]=camera_race_actors[1]=second;
    camera_fresh=GetTickCount64();
    ReleaseSRWLockExclusive(&camera_lock);
}
