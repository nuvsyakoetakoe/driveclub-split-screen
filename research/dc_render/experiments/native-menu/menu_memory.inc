/* At vkCreateInstance the port has loaded the 1.28 image as writable data.
 * The port applies its selected patches and starts guest code afterwards.
 * Reserve the 1440p mirror budget without changing the display, VideoPrivate,
 * the user's patch list or the game files. Both seats can need mirrors. */
static int menu_default_memory_profile(const wchar_t *root) {
    wchar_t file[MAX_PATH];
    if(swprintf(file,MAX_PATH,L"%ls\\data\\user\\patches_enabled.txt",root)<0) return 0;
    FILE *f=_wfopen(file,L"rb");
    if(!f) return 0;
    char line[512];
    int ok=1;
    while(fgets(line,sizeof(line),f)) {
        if(strstr(line,"Memory for up to") || strstr(line,"resolution") ||
           strstr(line,"Resolution") || strstr(line,"memory allocation")) {
            ok=0;
            break;
        }
    }
    if(ferror(f)) ok=0;
    fclose(f);
    return ok;
}

static void menu_prepare_memory(const wchar_t *root) {
    if(!getenv("DC_SPLIT_MIRRORS") || !menu_default_memory_profile(root)) return;
    /* The game uses UCRT. The layer can be built with a different CRT. */
    HMODULE crt=GetModuleHandleW(L"ucrtbase.dll");
    if(!crt) return;
    typedef char *(__cdecl *ReadEnv)(const char *);
    typedef int (__cdecl *WriteEnv)(const char *,const char *);
    ReadEnv read_env=(ReadEnv)GetProcAddress(crt,"getenv");
    WriteEnv write_env=(WriteEnv)GetProcAddress(crt,"_putenv_s");
    if(!read_env || !write_env) return;
    const char *vr=read_env("DC_VR"), *size=read_env("DC_DMEM_MB");
    if((vr && strcmp(vr,"0")) || !size || strcmp(size,"5056")) return;

    /* Only the VideoShared lookup between VideoPrivate and SystemShared. */
    static const unsigned char expected[]={
        0x48,0x8d,0x35,0x39,0x4a,0x16,0x01,0xe8,0xea,0xea,0x41,0x00,
        0x48,0x89,0x85,0x50,0xff,0xff,0xff};
    unsigned char *site=(unsigned char *)(uintptr_t)0x800149f2a;
    MEMORY_BASIC_INFORMATION region;
    if(!VirtualQuery(site,&region,sizeof(region)) || region.State!=MEM_COMMIT ||
       region.Protect!=PAGE_READWRITE || (uintptr_t)region.AllocationBase!=0x800000000 ||
       (uintptr_t)region.BaseAddress+region.RegionSize<0x8012ae976 ||
       memcmp(site,expected,sizeof(expected)) ||
       memcmp((const void *)(uintptr_t)0x8012ae96a,"VideoShared",12)) {
        puts("Split memory: unsupported image or too late for heap setup");
        return;
    }
    /* 5056 + (512 - 176) MiB. Set the backing budget before the first
     * runtime direct-memory allocation. No other process inherits a change
     * from the launcher. */
    if(write_env("DC_DMEM_MB","5392")) return;
    static const unsigned char shared_size[]={0xb8,0x00,0x00,0x00,0x20}; /* mov eax,512 MiB */
    memcpy(site+7,shared_size,sizeof(shared_size));
    puts("Split memory: Default, VideoShared 176 -> 512 MiB, direct memory 5392 MiB");
}
