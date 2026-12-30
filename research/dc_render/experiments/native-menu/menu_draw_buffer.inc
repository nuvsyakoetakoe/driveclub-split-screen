/* DRIVECLUB 1.28. A nonzero stream index can select a descriptor with
 * no backing buffer during a pause transition (#2). Use the renderer's
 * existing empty-stream branch before binding or drawing that entry. */
static volatile LONG __attribute__((used)) menu_missing_buffers;
static __attribute__((naked,used)) void menu_draw_stream(void) {
    __asm__ volatile(
        "mov -0x90(%rbp),%r13\n"
        "mov 0x14(%r13),%esi\n"
        "add 0x10(%r13),%esi\n"
        "mov (%r13),%rcx\n"
        "test %rcx,%rcx\n jnz 1f\n"
        "cmpl $0,menu_race_active(%rip)\n je 1f\n"
        "lock incl menu_missing_buffers(%rip)\n"
        "movabs $0x8006237ac,%rax\n jmp *%rax\n"
        "1: movabs $0x8006237e8,%rax\n jmp *%rax\n");
}

static void menu_prepare_draw_buffer(void) {
    /* Install before the guest starts, never while a draw is in flight. */
    unsigned char *site=(unsigned char *)(uintptr_t)0x8006237d2;
    static const unsigned char expected[]={
        0x48,0x8b,0x85,0x70,0xff,0xff,0xff,0x49,0x89,0xc5,0x41,0x8b,0x75,0x14,
        0x41,0x03,0x75,0x10,0x49,0x8b,0x4d,0x00,0x48,0x8b,0x5d,0x98,0x48,0x89,
        0xdf,0xe8,0x4c,0x2a,0x11,0x00};
    static const unsigned char empty[]={
        0x31,0xc0,0x48,0x89,0x45,0xa8,0x4c,0x8b,0x6d,0x98,0xe9,0xaa,0,0,0};
    MEMORY_BASIC_INFORMATION region;
    if(!getenv("DC_NATIVE_ROOT") || !getenv("DC_SPLIT_CAMERA") ||
       !VirtualQuery(site,&region,sizeof(region)) || region.State!=MEM_COMMIT ||
       region.Protect!=PAGE_READWRITE || (uintptr_t)region.AllocationBase!=0x800000000 ||
       (uintptr_t)region.BaseAddress>0x8006237ac ||
       (uintptr_t)region.BaseAddress+region.RegionSize<(uintptr_t)site+sizeof(expected) ||
       memcmp(site,expected,sizeof(expected)) ||
       memcmp((const void *)0x8006237ac,empty,sizeof(empty))) return;
    camera_jump(site,menu_draw_stream);
    FlushInstructionCache(GetCurrentProcess(),site,12);
    puts("Split draw: empty buffer guard ready");
}
