// GPL-3.0-or-later. LMB v0.8.1 apps/larp/src/hooks.rs, static Series S layout.
// This companion never writes to files except its own diagnostic log.
constexpr DWORD cave=0x55ff285, pool=0x247ad45, writer=0x1de410a, copySite=0x1d70b98;
constexpr DWORD modeSite=0x615c100, target=0x5eb2614;
constexpr unsigned tiles(unsigned w,unsigned h){return ((w+127)/128)*((h+127)/128);}
constexpr unsigned poolMiB(unsigned h){return ((tiles(3840,h)+tiles(1920,1200))*2+31)/32*2;}
static_assert(poolMiB(2160)==84 && poolMiB(2400)==90);
static const BYTE stageCode[]={
 0xc5,0xfe,0x7f,0x86,0x38,6,0,0, 0xc6,0x86,0x38,6,0,0,1,
 0x48,0xb8,0,15,0,0,0x70,8,0,0, 0x48,0x89,0x86,0x3c,6,0,0,
 0x48,0xb8,0x80,7,0,0,0xb0,4,0,0, 0x48,0x89,0x86,0x54,6,0,0,
 0xc5,0xf8,0x77,0xe9,0xe5,0x18,0x77,0xfc
};
static const BYTE copyJump[]={0xe9,0xe8,0xe6,0x88,3,0x90,0x90,0x90,0x90,0x90,0x90};
static const BYTE poolCode[]={0xb8,0,0,0x40,5,0xb9,0,0,0,4};
static const BYTE outputSize[]={0x80,7,0,0,0xb0,4,0,0};
static const BYTE planeCode[]={0x44,0x8b,0x0d,0xd5,0x12,0xa9,4,0x44,0x8b,5,0xca,0x12,0xa9,4};
static const BYTE uiCode[]={
 0x48,0x8d,0x86,0x34,1,0,0,0x48,0x81,0xc6,0x38,1,0,0,
 0x80,0x3d,0xd5,0xf7,0xb5,8,0,0x49,0x0f,0x44,0xc7,0x49,0x0f,0x44,0xf6,
 0x8b,0,0x89,5,0xf5,0x37,0x4f,7,0x8b,6,0x89,5,0xf1,0x37,0x4f,7
};
// Read the same height constant for the legacy UI-size writer. Preserve
// the original conditional selection of the non-legacy output dimensions.
static const BYTE loadHeight[]={0x48,0x8d,0x35,0x82,0xb1,0x81,3};
static_assert(writer+14+0x381b182==cave+21 && sizeof(stageCode)==57);
static const BYTE newHeight[]={0x60,9};
static const BYTE newPool[]={0xa0};
struct Part {DWORD rva; const BYTE* original; const BYTE* changed; SIZE_T n; DWORD old;};
#ifdef HUD_TEST
static int failAt=-1;
#endif
static bool checkRegion(BYTE* base,DWORD rva,SIZE_T n,bool code){
    MEMORY_BASIC_INFORMATION info{};
    BYTE* p=base+rva;
    if(!VirtualQuery(p,&info,sizeof(info)) || info.State!=MEM_COMMIT ||
       info.Type!=MEM_IMAGE || info.AllocationBase!=base ||
       (BYTE*)info.BaseAddress+info.RegionSize<p+n || (info.Protect&PAGE_GUARD)) return false;
    DWORD a=info.Protect;
    return a==PAGE_EXECUTE_READ || a==PAGE_EXECUTE_WRITECOPY || a==PAGE_EXECUTE_READWRITE ||
       (!code && (a==PAGE_READONLY || a==PAGE_WRITECOPY || a==PAGE_READWRITE));
}
static const char* applyLayout(uintptr_t addr,bool enable){
    if(!addr || (addr&65535) || addr>0x7fffffffffffULL-0xb06d000) return "SKIP address";
    auto b=(BYTE*)addr;
#ifndef HUD_TEST
    if((uintptr_t)GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll")!=addr) return "SKIP module";
#endif
    struct Guard{DWORD at; const BYTE* bytes; SIZE_T n; const char* reason;};
    const Guard guards[]={
        {modeSite,outputSize,sizeof(outputSize),"SKIP output"},
        {copySite,copyJump,sizeof(copyJump),"SKIP settings path"},
        {cave,stageCode,sizeof(stageCode),"SKIP legacy layout"},
        {pool,poolCode,sizeof(poolCode),"SKIP UI pool"},
        {writer,uiCode,sizeof(uiCode),"SKIP UI writer"},
        {target,planeCode,sizeof(planeCode),"SKIP plane conflict"}
    };
    for(const auto& g:guards)
        if(!checkRegion(b,g.at,g.n,g.at!=modeSite) || memcmp(b+g.at,g.bytes,g.n)) return g.reason;
    if(!enable) return "PROBE Series S 1920x1200 layout matched; no changes";
    Part edits[]={
        {pool+3,poolCode+3,newPool,1,0},
        {cave+21,stageCode+21,newHeight,2,0},
        {writer+7,uiCode+7,loadHeight,7,0}
    };
    // All three pages must be writable before changing a single byte.
    int ready=0,done=0;
    for(auto& e:edits){
        if(!VirtualProtect(b+e.rva,e.n,PAGE_EXECUTE_READWRITE,&e.old)) break;
        ++ready;
    }
    bool ok=ready==3, restored=true;
    if(ok) for(auto& e:edits){
#ifdef HUD_TEST
        if(done==failAt){ok=false; break;}
#endif
        if(memcmp(b+e.rva,e.original,e.n)){ok=false; break;}
        memcpy(b+e.rva,e.changed,e.n);
        ++done;
        if(memcmp(b+e.rva,e.changed,e.n) || !FlushInstructionCache(GetCurrentProcess(),b+e.rva,e.n)){
            ok=false; break;
        }
    }
    if(!ok) while(done){
        auto& e=edits[--done];
        memcpy(b+e.rva,e.original,e.n);
        if(!FlushInstructionCache(GetCurrentProcess(),b+e.rva,e.n) ||
           memcmp(b+e.rva,e.original,e.n)) restored=false;
    }
    while(ready){
        auto& e=edits[--ready]; DWORD unused;
        if(!VirtualProtect(b+e.rva,e.n,e.old,&unused)) restored=false;
    }
    if(!restored) return "ERROR rollback or protection; close game";
    return ok?"ACTIVE Series S 1920x1200 UI 3840x2400 pool 90 MiB; verify HUD and pause":
              "SKIP layout transaction cancelled";
}
