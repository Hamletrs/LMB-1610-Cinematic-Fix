#define HUD_TEST
#include "Hud.cpp"
#include <assert.h>
void check(bool value,const char* name){
    printf("%s %s\n",value?"PASS":"FAIL",name);
    if(!value) exit(1);
}
template<class T>T get(BYTE* p){T x;memcpy(&x,p,sizeof x);return x;}
DWORD protection(BYTE* p){MEMORY_BASIC_INFORMATION m{};VirtualQuery(p,&m,sizeof(m));return m.Protect;}
void simulate(BYTE* p,const BYTE* data,size_t n){
    DWORD prev,tmp;
    assert(VirtualProtect(p,n,PAGE_EXECUTE_READWRITE,&prev));
    memcpy(p,data,n);
    assert(VirtualProtect(p,n,prev,&tmp));
}
static void setFloat(float* p,float f){*p=f;}
static float bindFloat(float* p,int second,int kind,int fourth,int fifth){
    assert(second==44 && (kind==7 || kind==1) && fourth==90 && fifth==64);
    return *p;
}
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 2;
    HMODULE dll=LoadLibraryW(argv[1]);
    check(dll && !host(),"DLL inert outside LMB");FreeLibrary(dll);
    HANDLE f=CreateFileW(argv[2],GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,OPEN_EXISTING,0,nullptr);
    assert(f!=INVALID_HANDLE_VALUE);
    HANDLE image=CreateFileMappingW(f,nullptr,PAGE_READONLY|SEC_IMAGE,0,0,nullptr);
    assert(image);
    BYTE* b=(BYTE*)MapViewOfFile(image,FILE_MAP_READ,0,0,0);
    assert(b);
    auto test=[&](bool enable,const char* version,const char* machine,const char* display){
        char text[1024];
        sprintf_s(text,"%s\r\n%s%llx (preferred 0x140000000)\r\nconsole        Xbox Series %s\r\n%s\r\n",
           version,mapped,(uintptr_t)b,machine,display);
        return inspect(text,enable);
    };
    check(!strncmp(test(true,build,"S",mode),"SKIP",4),"unprepared startup rejected");
    check(!memcmp(b+writer,uiCode,sizeof(uiCode)) && !memcmp(b+target,planeCode,sizeof(planeCode)),
       "Series S writer and plane signature");
    check(b[pool]==0xb8 && get<DWORD>(b+pool+1)==(82<<20) && b[cave]==0xcc && b[copySite]==0xc5,
       "original pool and settings sites");
    BYTE cinema[28];memcpy(cinema,b+0x1914932,28);
    // Reconstruct only the four startup changes needed by this test, in private memory.
    simulate(b+cave,stageCode,sizeof(stageCode));simulate(b+copySite,copyJump,sizeof(copyJump));
    simulate(b+modeSite,outputSize,sizeof(outputSize));simulate(b+pool,poolCode,5);
    check(copySite+5+get<int>(b+copySite+1)==cave &&
        cave+57+get<int>(b+cave+53)==copySite+11,"LMB jump targets");
    check(!strcmp(test(true,"build unknown","S",mode),"SKIP title"),"wrong title");
    check(!strcmp(test(true,build,"X",mode),"SKIP console"),"Series X excluded");
    check(!strcmp(test(true,build,"S","resolution     native SDR display mode 1920x1080"),"SKIP resolution"),"1080p excluded");
    check(!strcmp(test(true,build,"S","resolution     native SDR display mode 2560x1600"),"SKIP resolution"),"other 16:10 excluded");
    auto run=[&](bool enable){return test(enable,build,"S",mode);};
    check(!strncmp(run(false),"PROBE",5),"probe");
    BYTE bad=0;simulate(b+target,&bad,1);
    check(!strcmp(run(true),"SKIP plane conflict"),"other UI mod excluded");
    simulate(b+target,planeCode,1);
    DWORD flags[]={protection(b+cave),protection(b+pool),protection(b+writer)};
    for(int i=0;i<3;i++){
        failAt=i;
        check(!strncmp(run(true),"SKIP",4) && !strncmp(run(false),"PROBE",5),"transaction rollback");
    }
    failAt=-1;
    uintptr_t base=(uintptr_t)b;
    check(!strncmp(applyRing(base,true),"SKIP HUD",8),"reticle requires active HUD");
    simulate(b+bindCall,&bad,1);
    check(strstr(run(true),"| SKIP reticle conflict")!=nullptr,"foreign hook preserved");
    simulate(b+bindCall,bindSite+15,1);
    forceRollback=true;
    check(!strcmp(applyRing(base,true),"SKIP transaction") &&
          !strncmp(applyRing(base,false),"PROBE",5),"reticle rollback");
    forceRollback=false;
    simulate(b+cave,stageCode,sizeof(stageCode));simulate(b+pool,poolCode,5);
    simulate(b+writer,uiCode,sizeof(uiCode));
    check(strstr(run(true),"| ACTIVE map reticle")!=nullptr,"combined 1920x1200 activation");
    check(!strncmp(applyRing(base,true),"SKIP",4),"no duplicate map hook");
    check(flags[0]==protection(b+cave) && flags[1]==protection(b+pool) && flags[2]==protection(b+writer),
        "page protections restored");
    check(get<DWORD>(b+cave+17)==3840 && get<DWORD>(b+cave+21)==2400 &&
          writer+14+get<int>(b+writer+10)==cave+21 && get<DWORD>(b+pool+1)==(90<<20),
          "UI dimensions, writer target and pool");
    check(!memcmp(b+modeSite,outputSize,8) && !memcmp(b+cave+34,outputSize,8)
          && !memcmp(cinema,b+0x1914932,28),"output mode and Cinematic Fix site unchanged");
    check(!strncmp(run(true),"SKIP",4),"no double application");
    auto margin=[](int h){return 3840*9==h*16?(1200-1920*9/16)/2:0;};
    check(margin(2160)==60 && margin(2400)==0,"viewport model (not rendered)");
    int sy,by;memcpy(&sy,b+yCall+1,4);memcpy(&by,b+bindCall+1,4);
    auto start=base+yCall+5+sy;auto bind=base+bindCall+5+by;
    auto state=(State*)(start+4096);
    check(bind-start==(uintptr_t)RingBind-(uintptr_t)RingStart && state->set==base+setter &&
           state->bind==base+binder && state->vt==base+table,"original destinations and offsets");
    // Execute only the companion code with mock endpoints. No title code is called.
    state->set=(uintptr_t)&setFloat;state->bind=(uintptr_t)&bindFloat;
    auto set=(decltype(&setFloat))start;
    auto show=(decltype(&bindFloat))bind;
    struct Handler{uintptr_t vt;BYTE pad[0x138];float x,y;} h{base+table,{},1920.f,1200.f};
    static_assert(offsetof(Handler,y)==0x144);
    check(show(&h.y,44,7,90,64)==1200.f,"untracked value untouched");
    for(int py=0;py<=1200;py++){
        float real=py*2.f;set(&h.y,real);
        float drawn=show(&h.y,44,7,90,64);
        assert((drawn+120.f)/2.f==py && h.y==real && show(&h.x,44,7,90,64)==1920.f);
    }
    check(true,"1201 Y positions: visual alignment model, raw Y and X preserved");
    check(show(&h.y,44,1,90,64)==2400.f,"wrong type ignored");
    h.vt=0;check(show(&h.y,44,7,90,64)==2400.f,"other handler ignored");
    UnmapViewOfFile(b);CloseHandle(image);CloseHandle(f);VirtualFree((void*)start,0,MEM_RELEASE);
}
