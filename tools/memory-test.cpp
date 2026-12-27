// The same entry point as in the ELF. Only OS service calls are simulated.
#include <cstdint>
#include <cstdio>
#include <cassert>
#include <initializer_list>
using u32=uint32_t;
using s64=int64_t;
using Handle=u32;
using Result=int;
using ResourceLimitType=int;
enum MemPerm{MEMPERM_READ=1,MEMPERM_WRITE=2,MEMPERM_RW=3,MEMPERM_DONTCARE=0x10000000};
enum {RESLIMIT_COMMIT=1,CUR_PROCESS_HANDLE=2,MEMOP_ALLOC=3,MEMOP_ALLOC_LINEAR=0x10003,MEMOP_FREE=1,USERBREAK_PANIC=0};
constexpr u32 OS_HEAP_AREA_BEGIN=0x08000000,OS_HEAP_AREA_END=0x0e000000;
constexpr u32 OS_MAP_AREA_BEGIN=0x10000000,OS_MAP_AREA_END=0x14000000;
#define R_FAILED(a) ((a)<0)
#define R_SUCCEEDED(a) ((a)>=0)
static int APPMEMTYPE=6;
static s64 maxCommit=0x7c00000,usedCommit=0x67e000;
static bool panicked=false;
static u32 mapped=0,linearMax=0x2000000,normalMax=0x6000000;
static int queryError=0;
extern "C" {
char *fake_heap_start,*fake_heap_end;
u32 __ctru_heap,__ctru_heap_size,__ctru_linear_heap,__ctru_linear_heap_size;
}
Result svcGetResourceLimit(Handle *h,int){*h=22;return queryError==1?-1:0;}
Result svcGetResourceLimitLimitValues(s64 *out,Handle,ResourceLimitType*,int){*out=maxCommit;return queryError==2?-1:0;}
Result svcGetResourceLimitCurrentValues(s64 *out,Handle,ResourceLimitType*,int){*out=usedCommit;return queryError==3?-1:0;}
Result svcCloseHandle(Handle){return 0;}
Result svcControlMemory(u32 *out,u32 addr,int,u32 len,int mode,MemPerm){
    assert(len && !(len&0xfff));
    if(mode==MEMOP_FREE){assert(addr==0x30000000 && mapped==len);mapped=0;return 0;}
    assert(s64(mapped)+len+usedCommit<=maxCommit);
    if(mode==MEMOP_ALLOC_LINEAR){
        assert(!mapped && !addr);
        if(len>linearMax)return -1;
        *out=0x30000000;mapped=len;return 0;
    }
    assert(mapped && addr==OS_HEAP_AREA_BEGIN && mode==MEMOP_ALLOC && len<=OS_HEAP_AREA_END-addr);
    if(len>normalMax)return -1;
    *out=addr;mapped+=len;return 0;
}
void svcBreak(int){panicked=true;}
void mappableInit(u32 a,u32 b){assert(a==OS_MAP_AREA_BEGIN && b==OS_MAP_AREA_END);}
#include "../native/he_memory.inc"
static void check(bool expect=true){
    mapped=0;panicked=false;__system_allocateHeaps();
    assert(panicked!=expect);
    if(!expect){assert(!mapped);return;}
    assert((uintptr_t)fake_heap_start==OS_HEAP_AREA_BEGIN);
    assert((uintptr_t)fake_heap_end<=OS_HEAP_AREA_END);
    assert((uintptr_t)fake_heap_end-(uintptr_t)fake_heap_start==__ctru_heap_size);
    assert(mapped==__ctru_heap_size+__ctru_linear_heap_size);
    assert((s64)mapped+heSlack+usedCommit<=maxCommit);
}
int main(){
    check();
    assert(__ctru_heap_size==80*heMiB && __ctru_linear_heap_size==20*heMiB && (maxCommit-usedCommit-__ctru_linear_heap_size)==0x06182000);
    printf("0x7C00000 / 0x67E000 -> normal 0x%08x end 0x%08x, graphics 0x%08x\n",__ctru_heap_size,__ctru_heap+__ctru_heap_size,__ctru_linear_heap_size);
    linearMax=16*heMiB;normalMax=55*heMiB;check();
    assert(__ctru_linear_heap_size==16*heMiB && __ctru_heap_size==52*heMiB);
    linearMax=7*heMiB;check(false);linearMax=32*heMiB;normalMax=21*heMiB;check(false);normalMax=96*heMiB;
    for(int q=1;q<=3;q++){queryError=q;check(false);}queryError=0;
    usedCommit=-1;check(false);usedCommit=0x7c00000;check(false);
    for(int arch:{0,1,5,6,7,8}){
        APPMEMTYPE=arch;
        for(int mem:{64,80,96,124,178}){
            maxCommit=mem*heMiB;
            for(usedCommit=0;usedCommit<12*heMiB;usedCommit+=4096)check();
        }
    }
    puts("92160 budget cases, 2 constrained-heap paths, failed query, invalid budget and cleanup passed.");
}
