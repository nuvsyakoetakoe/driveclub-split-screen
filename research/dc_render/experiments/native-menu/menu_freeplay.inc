/* Keep the retail Free Play wizard and vehicle showroom. Only its final grid
 * gains another locally controlled vehicle when entered from the split tile. */
typedef __attribute__((sysv_abi)) uintptr_t (*MenuPagePush)(void *,const char *,void *,int);
typedef __attribute__((sysv_abi)) int (*MenuGarageAccept)(unsigned char *);
typedef __attribute__((sysv_abi)) int (*MenuAddDriver)(void *,int,const char *,int,void *,int,float,
        int,int64_t,int,int,const char *,uintptr_t,uintptr_t);
static MenuPagePush menu_push_page;
static MenuGarageAccept menu_garage_accept;
static MenuAddDriver menu_add_driver;
static int menu_flow_active,menu_garage_seat,menu_grid_armed;
static int menu_return_to_split;
static struct {
    char name[64];
    int model;
    char *livery;
} menu_cars[2];

typedef __attribute__((sysv_abi)) void (*MenuSetVehicle)(void *,const char *);
typedef __attribute__((sysv_abi)) const char *(*MenuGetLivery)(void *,const char *);

static unsigned char *menu_freeplay(void) {
    unsigned char *game=*(unsigned char **)0x801911100;
    unsigned char *mode=game?*(unsigned char **)(game+0x970):NULL;
    return mode?*(unsigned char **)(mode+0x8e8):NULL;
}

static __attribute__((sysv_abi)) uintptr_t menu_flow_push(void *selector,const char *key,void *args,int animate) {
    if(key && menu_return_to_split && !strcmp(key,"x_freeplay.main")) {
        menu_return_to_split=0;
        key="x_split_screen.setup";
    }
    if(key && menu_flow_active && !strcmp(key,"vehicleselect.freeplay")) key="x_split_screen.garage1";
    if(key && menu_flow_active && !strcmp(key,"vehicleselect.freeplay.livery")) {
        if(menu_garage_seat==1) key="x_split_screen.paint1";
        if(menu_garage_seat==2) key="x_split_screen.paint2";
    }
    if(key && (!strcmp(key,"x_freeplay.main") || !strcmp(key,"x_drive.main") || !strcmp(key,"x_main.frontend"))) {
        menu_flow_active=0;
        menu_garage_seat=0;
    }
    return menu_push_page(selector,key,args,animate);
}

static __attribute__((sysv_abi)) int menu_choose_car(unsigned char *page) {
    if(!menu_flow_active || (menu_garage_seat!=1 && menu_garage_seat!=2)) return menu_garage_accept(page);
    unsigned char *record=*(unsigned char **)(page+0x330);
    if(!record) return 0;
    int seat=menu_garage_seat-1;
    const char *name=*(size_t *)(record+0x20)<16?(char *)record+8:*(char **)(record+8);
    int model=*(int *)(record+0x50);
#ifdef DC_FEEDBACK_QA
    int audio_pair=getenv("DC_QA_MERCEDES_FERRARI")!=NULL;
    if(audio_pair) { name=seat==0?"me_sl_am_ca":"fe_599"; if(seat==1) model=24; }
    int bmw_test=getenv("DC_QA_BMW_IMPACT")!=NULL;
    if(bmw_test) { name=seat==0?"ren_dez":"bm_m2"; if(seat==1) model=16; }
#endif
    if(strlen(name)>=sizeof menu_cars[seat].name) return 0;
    strcpy(menu_cars[seat].name,name);
    menu_cars[seat].model=model;
    printf("Split menu: P%d selected %s\n",seat+1,name);
    return menu_garage_accept(page);
}

typedef __attribute__((sysv_abi)) int (*MenuGarageInput)(void *,const unsigned char *);
static MenuGarageInput menu_original_garage_input;
static __attribute__((sysv_abi)) int menu_garage_input(void *page,const unsigned char *event) {
    // The showroom's Cancel action normally tears down the single-player session.
    // Reopen the first garage through our own page stack for a second-seat cancel.
    if(menu_flow_active && menu_garage_seat==2 && event && (*(const uint32_t *)(event+12)&0x2000)) {
        void *selector=*(void **)0x80189f8c8;
        if(!selector) return 0;
        menu_garage_seat=0;
        menu_push_page(selector,"x_split_screen.reselect",NULL,1);
        return 1;
    }
    return menu_original_garage_input(page,event);
}

// Retail has already saved the paint by this callback. It would now dismiss
// the showroom and play the get-in-car animation for the single-player race.
static MenuGarageAccept menu_paint_accept;
static __attribute__((sysv_abi)) int menu_confirm_paint(unsigned char *page) {
    if(!menu_flow_active || (menu_garage_seat!=1 && menu_garage_seat!=2))
        return menu_paint_accept(page);
    int seat=menu_garage_seat-1;
    unsigned char *flow=menu_freeplay();
    void *selector=*(void **)0x80189f8c8;
    if(!flow || !selector) return 0;
    unsigned char *game=*(unsigned char **)0x801911100;
    unsigned char *mode=*(unsigned char **)(game+0x970);
    const char *paint=((MenuGetLivery)0x800dceb80)(*(void **)(mode+0x568),menu_cars[seat].name);
    char *copy=paint?_strdup(paint):NULL;
    if(paint && !copy) return 0;
    free(menu_cars[seat].livery);
    menu_cars[seat].livery=copy;
    printf("Split menu: P%d confirmed paint %s for %s\n",seat+1,paint?paint:"(default)",menu_cars[seat].name);
    if(seat==0) menu_push_page(selector,"x_split_screen.garage2",NULL,1);
    else {
        ((MenuSetVehicle)0x80004e3e0)(flow,menu_cars[0].name);
        menu_push_page(selector,"x_split_screen.start",NULL,1);
    }
    return 1;
}

static __attribute__((sysv_abi)) int menu_freeplay_driver(void *config,int group,const char *role,int model,
    void *appearance,int type,float speed,int active,int64_t profile,int opponent,int controller,
    const char *livery,uintptr_t a,uintptr_t b) {
    const uintptr_t caller=(uintptr_t)__builtin_return_address(0);
    if(menu_grid_armed && caller==0x800191fd3) {
        // Twelve is the retail grid limit. Reserve two places for the local cars.
        const unsigned char *base=config;
        if((*(uintptr_t *)(base+0x10)-*(uintptr_t *)(base+8))/0x230>=10) return 0;
    }
    if(menu_grid_armed && caller==0x800192269) {
        menu_add_driver(config,group,role,menu_cars[1].model,appearance,type,speed,active,-1,-1,0,menu_cars[1].livery,0,0);
        livery=menu_cars[0].livery;
        controller=1;
        printf("Split menu: local grid models %d / %d\n",model,menu_cars[1].model);
    }
    return menu_add_driver(config,group,role,model,appearance,type,speed,active,profile,opponent,controller,livery,a,b);
}

static int menu_flow_install(void) {
    static const unsigned char push[]={0x48,0x89,0xd0,0x48,0x89,0xf2,0x44,0x0f,0xb6,0xc1,0x31,0xf6};
    static const unsigned char accept[]={0x55,0x48,0x89,0xe5,0x41,0x56,0x53,0x48,0x83,0xec,0x60,0x48,0x89,0xfb};
    static const unsigned char paint[]={0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56,0x41,0x54,0x53,0x48,0x81,0xe4,0xc0,0xff,0xff,0xff};
    static const unsigned char add[]={0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53};
    if(menu_push_page && menu_garage_accept && menu_original_garage_input && menu_paint_accept && menu_add_driver) return 1;
    if(!camera_code || camera_code_used+320>CAMERA_CODE_CAPACITY || memcmp((void *)0x800283e50,push,sizeof(push)) ||
       memcmp((void *)0x8002fa050,accept,sizeof(accept)) || memcmp((void *)0x8002f7140,add,sizeof(add)) ||
       memcmp((void *)0x80042ac30,paint,sizeof(paint)) ||
       memcmp((void *)0x800003ff0,add,sizeof(add))) return 0;
    menu_push_page=(MenuPagePush)camera_detour(0x800283e50,(void *)menu_flow_push,sizeof(push),0);
    menu_garage_accept=(MenuGarageAccept)camera_detour(0x8002fa050,(void *)menu_choose_car,sizeof(accept),0);
    menu_original_garage_input=(MenuGarageInput)camera_detour(0x8002f7140,(void *)menu_garage_input,sizeof(add),0);
    menu_paint_accept=(MenuGarageAccept)camera_detour(0x80042ac30,(void *)menu_confirm_paint,sizeof(paint),0);
    menu_add_driver=(MenuAddDriver)camera_detour(0x800003ff0,(void *)menu_freeplay_driver,sizeof(add),0);
    return menu_push_page && menu_garage_accept && menu_original_garage_input && menu_paint_accept && menu_add_driver;
}
