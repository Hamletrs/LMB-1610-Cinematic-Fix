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
    check(!strncmp(run(true),"ACTIVE",6),"1920x1200 transaction");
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
    UnmapViewOfFile(b);CloseHandle(image);CloseHandle(f);
}
