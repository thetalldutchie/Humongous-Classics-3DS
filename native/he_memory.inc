// ScummVM 3DS heap split for HE Classics, invoked by libctru BEFORE main().
// Keep this independent of newlib, the C++ runtime, I/O and heap allocations.
namespace {
constexpr u32 heMiB=1u<<20;
constexpr u32 heVaSpan=OS_HEAP_AREA_END-OS_HEAP_AREA_BEGIN;
constexpr u32 heNormalMax=80u*heMiB;
static_assert(heNormalMax<heVaSpan,"HE heap must fit the hardware address window");
constexpr u32 heSlack=2u*heMiB;
constexpr u32 heNormalMin=24u*heMiB;
static bool heGetBudget(u32 &available){
    Handle limits=0;
    if(R_FAILED(svcGetResourceLimit(&limits,CUR_PROCESS_HANDLE)))return false;
    s64 maximum=0,used=0;
    ResourceLimitType type=RESLIMIT_COMMIT;
    Result a=svcGetResourceLimitLimitValues(&maximum,limits,&type,1);
    Result b=svcGetResourceLimitCurrentValues(&used,limits,&type,1);
    svcCloseHandle(limits);
    if(R_FAILED(a)||R_FAILED(b)||used<0||used>=maximum||maximum>0xffffffffLL)return false;
    available=static_cast<u32>(maximum-used)&~0xfffu;
    return true;
}
static bool heReserve(u32 available,bool enhanced,u32 &base,u32 &bytes,u32 &linearBase,u32 &linearBytes){
    constexpr MemPerm rw=static_cast<MemPerm>(MEMPERM_READ|MEMPERM_WRITE);
    // Linear memory needs contiguous physical space. Request it before the
    // normal heap and leave room for runtime services, even on a 64 MiB unit.
    const u32 high=enhanced?20:10;
    const u32 low=enhanced?12:8;
    const u32 step=enhanced?4:2;
    for(u32 mb=high;mb>=low;mb-=step){
        const u32 lin=mb*heMiB;
        if(available < heSlack+lin+heNormalMin)continue;
        u32 l=0;
        if(R_FAILED(svcControlMemory(&l,0,0,lin,MEMOP_ALLOC_LINEAR,rw)))continue;
        const u32 rest=available-lin-heSlack;
        u32 normal=rest>heNormalMax?heNormalMax:rest;
        // RESLIMIT_COMMIT counts both regions. It does NOT mean that the whole
        // remainder can be mapped to [0x08000000, 0x0e000000).
        for(;;){
            u32 addr=0;
            if(R_SUCCEEDED(svcControlMemory(&addr,OS_HEAP_AREA_BEGIN,0,normal,MEMOP_ALLOC,rw))){
                base=addr;bytes=normal;linearBase=l;linearBytes=lin;return true;
            }
            if(normal==heNormalMin)break;
            normal=(normal-heNormalMin>4*heMiB)?normal-4*heMiB:heNormalMin;
        }
        u32 unused=0;
        if(R_FAILED(svcControlMemory(&unused,l,0,lin,MEMOP_FREE,MEMPERM_DONTCARE)))return false;
    }
    return false;
}
}
extern "C" void __system_allocateHeaps(void) {
    extern char *fake_heap_start,*fake_heap_end;
    extern u32 __ctru_heap,__ctru_heap_size,__ctru_linear_heap,__ctru_linear_heap_size;
    u32 available=0;
    if(!heGetBudget(available) || !heReserve(available,APPMEMTYPE>=6,__ctru_heap,__ctru_heap_size,
                                             __ctru_linear_heap,__ctru_linear_heap_size)){
        // There is no safe way to run constructors without both arenas.
        svcBreak(USERBREAK_PANIC);
        return;
    }
    mappableInit(OS_MAP_AREA_BEGIN,OS_MAP_AREA_END);
    fake_heap_start=reinterpret_cast<char *>(__ctru_heap);
    fake_heap_end=reinterpret_cast<char *>(__ctru_heap+__ctru_heap_size);
}
