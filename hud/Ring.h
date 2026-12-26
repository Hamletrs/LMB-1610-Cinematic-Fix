// GPL-3.0-or-later. Based on LMB 0.8.1 mapmouse.rs and our 16:10 HUD.
extern "C" BYTE RingStart[],RingBind[],RingData[];
constexpr DWORD yCall=0x2324720, bindCall=0x592e7e;
constexpr DWORD setter=0x23247b0,binder=0xa2deb0,table=0x61bae50;
struct State{uintptr_t set,bind,vt,last;float gap,result;};
static_assert(sizeof(State)==40);
static const BYTE setterSite[]={0xc5,0xfa,0x10,0x4b,4,0x48,0x8d,0x8f,0x44,1,0,0,0xe8,0x8b,0,0,0,0x48,0x8b,0x4f,0x30};
static const BYTE bindSite[]={0x48,0x83,0xec,0x30,0x48,0x89,0x54,0x24,0x20,0x48,0x89,0xf9,0x4c,0x89,0xda,0xe8,0x2d,0xb0,0x49,0,0xe9,9,1,0,0};
static const BYTE setCode[]={0x45,0x31,0xc0,0xe9,0xe8,0x47,6,0xfe};
static const BYTE bindCode[]={0x56,0x57,0x48,0x83,0xec,0x48,0xc5,0xf8,0x29,0x74,0x24,0x30,0xc4,0xc1,0x7a,0x10,0x31,0x48,0x8b,0xbc,0x24,0x80,0,0,0,0x4c,0x89,0xce,0x41,0x80,0xf8,7};
static const BYTE stageBytes[]={0x48,0xb8,0,15,0,0,0x60,9,0,0,0x48,0x89,0x86,0x3c,6,0,0,0x48,0xb8,0x80,7,0,0,0xb0,4,0,0};
static const BYTE writerCode[]={0x48,0x8d,0x35,0x82,0xb1,0x81,3};
static const BYTE activePool[]={0xb8,0,0,0xa0,5};
static bool same(BYTE* b,DWORD r,const BYTE* sig,size_t n){
    MEMORY_BASIC_INFORMATION i{};
    BYTE* a=b+r;
    return VirtualQuery(a,&i,sizeof i) && i.AllocationBase==b && i.Type==MEM_IMAGE &&
        i.State==MEM_COMMIT && (i.Protect==PAGE_EXECUTE_READ || i.Protect==PAGE_EXECUTE_WRITECOPY ||
        i.Protect==PAGE_EXECUTE_READWRITE) && (BYTE*)i.BaseAddress+i.RegionSize>=a+n && !memcmp(a,sig,n);
}
// One RX page and one RW page. No writes after setup to executable memory.
static BYTE* makeRing(uintptr_t base,uintptr_t s,uintptr_t f,uintptr_t vt){
    if((uintptr_t)RingData-(uintptr_t)RingStart!=4096 ||
        (uintptr_t)RingBind-(uintptr_t)RingStart>=4096) return nullptr;
    uintptr_t a=base>0x60000000?base-0x60000000:65536;
    for(;a<base+0x60000000;){
        MEMORY_BASIC_INFORMATION m{};
        if(!VirtualQuery((void*)a,&m,sizeof m)) break;
        auto end=(uintptr_t)m.BaseAddress+m.RegionSize;
        if(end<=a) break;
        if(m.State==MEM_FREE && end-a>=8192){
            BYTE* mem=(BYTE*)VirtualAlloc((void*)a,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
            if(mem){
                memcpy(mem,RingStart,4096);
                State state{s,f,vt,0,(2400.f-2160.f)*0.5f,0};
                memcpy(mem+4096,&state,sizeof state);
                DWORD prev;
                if(VirtualProtect(mem,4096,PAGE_EXECUTE_READ,&prev) &&
                   FlushInstructionCache(GetCurrentProcess(),mem,4096)) return mem;
                VirtualFree(mem,0,MEM_RELEASE);
                return nullptr;
            }
        }
        a=(end+65535)&~uintptr_t(65535);
    }
    return nullptr;
}
#ifdef HUD_TEST
static bool forceRollback=false;
#endif
static const char* applyRing(uintptr_t base,bool enable){
    if(!base || (base&65535) || base>0x7fffffffffffULL-0xb06d000) return "SKIP address";
    auto b=(BYTE*)base;
#ifndef HUD_TEST
    if((uintptr_t)GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll")!=base) return "SKIP missing title";
#endif
    if(!same(b,0x55ff285+15,stageBytes,sizeof stageBytes) || !same(b,0x1de4111,writerCode,sizeof writerCode)
       || !same(b,0x247ad45,activePool,sizeof activePool)) return "SKIP HUD 3840x2400 not active";
    if(!same(b,yCall-12,setterSite,sizeof setterSite) || !same(b,bindCall-15,bindSite,sizeof bindSite) ||
       !same(b,setter,setCode,sizeof setCode) || !same(b,binder,bindCode,sizeof bindCode)) return "SKIP reticle conflict";
    if(!enable) return "PROBE map reticle signatures OK";
    BYTE* mem=makeRing(base,base+setter,base+binder,base+table);
    if(!mem) return "SKIP ring memory";
    const DWORD sites[]={yCall,bindCall};
    const DWORD old[]={setter-yCall-5,binder-bindCall-5};
    const DWORD rel[]={DWORD((uintptr_t)mem-base-yCall-5),
        DWORD((uintptr_t)mem+((uintptr_t)RingBind-(uintptr_t)RingStart)-base-bindCall-5)};
    DWORD prev[2]={};
    int ready=0,done=0;
    bool restored=true;
    for(int k=0;k<2;k++){
        auto a=b+sites[k]+1;
        if(memcmp(a,&old[k],4) || !VirtualProtect(a,4,PAGE_EXECUTE_READWRITE,&prev[k])) break;
        ready++;
    }
    bool ok=ready==2;
    if(ok) for(int k=0;k<2;k++){
        auto a=b+sites[k]+1;
#ifdef HUD_TEST
        if(k==1 && forceRollback){ok=false;break;}
#endif
        if(memcmp(a,&old[k],4)){ok=false;break;}
        memcpy(a,&rel[k],4);
        done++;
        if(!FlushInstructionCache(GetCurrentProcess(),a,4) || memcmp(a,&rel[k],4)){ok=false;break;}
    }
    if(!ok)while(done){
        int k=--done;
        auto a=b+sites[k]+1;
        memcpy(a,&old[k],4);
        if(!FlushInstructionCache(GetCurrentProcess(),a,4) || memcmp(a,&old[k],4))restored=false;
    }
    while(ready){
        int k=--ready; DWORD unused;
        if(!VirtualProtect(b+sites[k]+1,4,prev[k],&unused))restored=false;
    }
    if(!ok && restored)VirtualFree(mem,0,MEM_RELEASE);
    if(!restored)return "ERROR restoring map hooks; close game";
    return ok?"ACTIVE map reticle Y -120 UI units (-60 px)":"SKIP transaction";
}
