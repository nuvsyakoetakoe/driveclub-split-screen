/* Native controller catalog. Hold one SDL reference per connected pad.
 * The menu stores a hardware key; SDL instance IDs only live for one connection. */
#include <stdbool.h>
#define MENU_PADS 8
static struct {
    unsigned *(*list)(int *);
    void (*release)(void *);
    void *(*open)(unsigned);
    void (*close)(void *);
    const char *(*name)(void *);
    const char *(*path)(void *);
    const char *(*serial)(void *);
    bool (*connected)(void *);
    short (*axis)(void *,int);
    bool (*button)(void *,int);
    bool (*rumble)(void *,unsigned short,unsigned short,unsigned);
    void (*update)(void);
} pads_api;
typedef struct { void *handle; unsigned instance; char key[40],name[128]; } MenuPad;
static MenuPad menu_pads[MENU_PADS];
static SRWLOCK menu_pad_lock=SRWLOCK_INIT;
static char menu_preferred[2][40],menu_race_keys[2][40];

static int menu_load_pads(void) {
    static int ready;
    if(ready) return 1;
    HMODULE s=GetModuleHandleW(L"SDL3.dll");
    if(!s) return 0;
#define PAD_API(field,symbol) if(!(pads_api.field=(void *)GetProcAddress(s,"SDL_" #symbol))) return 0
    PAD_API(list,GetGamepads); PAD_API(release,free); PAD_API(open,OpenGamepad);
    PAD_API(close,CloseGamepad); PAD_API(name,GetGamepadName); PAD_API(path,GetGamepadPath);
    PAD_API(serial,GetGamepadSerial); PAD_API(connected,GamepadConnected);
    PAD_API(axis,GetGamepadAxis); PAD_API(button,GetGamepadButton); PAD_API(rumble,RumbleGamepad);
    PAD_API(update,UpdateGamepads);
#undef PAD_API
    return ready=1;
}
static void menu_scan_pads(void) {
    if(!menu_load_pads()) return;
    int count=0;
    unsigned *ids=pads_api.list(&count);
    AcquireSRWLockExclusive(&menu_pad_lock);
    for(int i=0;i<MENU_PADS;i++) {
        MenuPad *p=&menu_pads[i];
        if(p->handle && !pads_api.connected(p->handle)) {
            pads_api.close(p->handle);
            *p=(MenuPad){0};
        }
    }
    for(int j=0;ids && j<count;j++) {
        int slot=-1,found=0;
        for(int i=0;i<MENU_PADS;i++) {
            if(menu_pads[i].instance==ids[j]) found=1;
            if(!menu_pads[i].handle && slot<0) slot=i;
        }
        if(found || slot<0) continue;
        void *h=pads_api.open(ids[j]);
        if(!h) continue;
        const char *name=pads_api.name(h),*serial=pads_api.serial(h),*path=pads_api.path(h);
        const char *identity=serial && *serial?serial:path && *path?path:name;
        uint64_t hash=14695981039346656037ULL;
        for(const unsigned char *c=(const unsigned char *)(identity?identity:"Gamepad");*c;c++) hash=(hash^*c)*1099511628211ULL;
        MenuPad pad={.handle=h,.instance=ids[j]};
        int ordinal=0,used;
        do {
            snprintf(pad.key,sizeof pad.key,"pad-%016llx-%d",(unsigned long long)hash,++ordinal);
            used=0;
            for(int i=0;i<MENU_PADS;i++) if(!strcmp(pad.key,menu_pads[i].key)) used=1;
        } while(used);
        snprintf(pad.name,sizeof pad.name,"%s",name?name:"Gamepad");
        menu_pads[slot]=pad;
        printf("Split input: SDL device %d: %s\n",slot+1,pad.name);
    }
    ReleaseSRWLockExclusive(&menu_pad_lock);
    pads_api.release(ids);
}
static int menu_pad_slot(const char *key) {
    if(!strcmp(key,"keyboard")) return -1;
    for(int i=0;i<MENU_PADS;i++)
        if(menu_pads[i].handle && !strcmp(menu_pads[i].key,key)) return i;
    return MENU_PADS;
}
static const char *menu_slot_key(int slot) {
    return slot<0?"keyboard":slot<MENU_PADS?menu_pads[slot].key:"missing";
}
static void menu_pad_vibrate(int instance,WORD low,WORD high) {
    AcquireSRWLockShared(&menu_pad_lock);
    for(int slot=0;slot<MENU_PADS;slot++) if(menu_pads[slot].handle && menu_pads[slot].instance==(unsigned)instance)
        pads_api.rumble(menu_pads[slot].handle,low,high,150);
    ReleaseSRWLockShared(&menu_pad_lock);
}
