/* The retail racer's gearbox setting and its shift buttons are per drivetrain.
 * Resolve the same vehicle as the race HUD. Consume button edges on the physics
 * thread immediately before the game's sequential-shift routine. */
static int menu_manual[2];
static struct {
    void *drive;
    int manual, held, pending;
} menu_gear_seats[2];
static SRWLOCK menu_gear_lock=SRWLOCK_INIT;

static void menu_gear_reset(void) {
    AcquireSRWLockExclusive(&menu_gear_lock);
    memset(menu_gear_seats,0,sizeof menu_gear_seats);
    ReleaseSRWLockExclusive(&menu_gear_lock);
}

/* The race update copies the global driving aid into every car on every tick.
 * Replace that decision for local actors before the physics assists run. */
static __attribute__((sysv_abi)) void menu_gear_racer(void *racer,float dt) {
    typedef __attribute__((sysv_abi)) void (*Update)(void *,float);
    typedef __attribute__((sysv_abi)) int (*ActorId)(void *);
    typedef __attribute__((sysv_abi)) unsigned char *(*Get)(void *);
    ((Update)0x800d5b870)(racer,dt);
    if(!menu_race_active) return;
    int id=((ActorId)0x800d606e0)(racer);
    if(id<=0) return;
    int seat=id==camera_race_actors[0]?0:id==camera_race_actors[1]?1:-1;
    if(seat<0) return;
    void *actor=((Get)0x800d60700)(racer);
    unsigned char *physics=actor?((Get)(*(void ***)actor)[0x350/8])(actor):NULL;
    unsigned char *setup=physics?*(unsigned char **)(physics+0x20):NULL;
    unsigned char *drive=setup?*(unsigned char **)(setup+8):NULL;
    AcquireSRWLockExclusive(&menu_gear_lock);
    if(menu_gear_seats[seat].drive!=drive) menu_gear_seats[seat].pending=0;
    menu_gear_seats[seat].drive=drive;
    menu_gear_seats[seat].manual=menu_manual[seat];
    if(drive) drive[0x21ec]=!menu_manual[seat];
    ReleaseSRWLockExclusive(&menu_gear_lock);
}

static void menu_gear_sample(const MenuControls controls[2]) {
    AcquireSRWLockExclusive(&menu_gear_lock);
    for(int i=0;i<2;i++) {
        int held=(!!controls[i].up) | ((!!controls[i].down)<<1);
        int edge=held & ~menu_gear_seats[i].held;
        if(menu_manual[i] && held!=3 && edge) menu_gear_seats[i].pending=edge;
        menu_gear_seats[i].held=held;
    }
    ReleaseSRWLockExclusive(&menu_gear_lock);
}

static __attribute__((sysv_abi)) void menu_gear_step(unsigned char *drive) {
    typedef __attribute__((sysv_abi)) void (*Step)(void *);
    if(menu_race_active) {
        AcquireSRWLockExclusive(&menu_gear_lock);
        for(int i=0;i<2;i++) if(menu_gear_seats[i].drive==drive) {
#ifdef DC_FEEDBACK_QA
            static unsigned visits[2];
            if((++visits[i]%120==1 || menu_gear_seats[i].pending) && getenv("DC_QA_GEARBOX"))
                printf("Gear physics P%d mode=%d native=%d gear=%d edge=%d\n",i+1,menu_gear_seats[i].manual,drive[0x21ec],*(int *)(drive+0x2248),menu_gear_seats[i].pending);
#endif
            drive[0x21ec]=!menu_gear_seats[i].manual;
            if(menu_gear_seats[i].manual) {
                drive[0x2948]=menu_gear_seats[i].pending==1;
                drive[0x2949]=menu_gear_seats[i].pending==2;
                *(int *)(drive+0x294c)=0;
                drive[0x2950]=0;
                drive[0x2951]=0; /* Scripted drivers otherwise force automatic shifts. */
            }
            menu_gear_seats[i].pending=0;
            break;
        }
        ReleaseSRWLockExclusive(&menu_gear_lock);
    }
    ((Step)0x8007c4cc0)(drive);
}

static int menu_gear_install(void) {
    static int step_ready,racer_ready;
    unsigned char *step=(unsigned char *)0x8007c4a6d;
    unsigned char *racer=(unsigned char *)0x800df2f3b;
    const unsigned char expected_step[]={0xe8,0x4e,0x02,0,0};
    const unsigned char expected_racer[]={0xe8,0x30,0x89,0xf6,0xff};
    if(step_ready && racer_ready) return 1;
    if(camera_code_used+128>CAMERA_CODE_CAPACITY ||
       (!step_ready && memcmp(step,expected_step,5)) ||
       (!racer_ready && memcmp(racer,expected_racer,5))) return 0;
    if(!step_ready) step_ready=env_redirect_call(step,menu_gear_step);
    if(step_ready && !racer_ready) racer_ready=env_redirect_call(racer,menu_gear_racer);
    return step_ready && racer_ready;
}
