#define FIX_TEST
#include "CinematicFix.cpp"
#include <assert.h>
static void check(bool pass,const char* name){
    printf("%s %s\n",pass?"OK":"FAIL",name);
    if(!pass) exit(1);
}
int wmain(int argc,wchar_t** argv){
    if(argc!=4) return 2;
    HMODULE m=LoadLibraryW(argv[1]);
    check(m && !host(),"DLL load in unsupported host (inert)");
    FreeLibrary(m);
    check(host081(0x6B28D0D3,0x4F7C000) && host081(0x6B28CEED,0x4FA0000)
        && !host081(0x6B28D0D4,0x4F7C000),"LMB host identifiers");
    BYTE* base=(BYTE*)VirtualAlloc(nullptr,0xb06d000,MEM_RESERVE,PAGE_NOACCESS);
    BYTE* p=base+offset;
    assert(base && VirtualAlloc(p,28,MEM_COMMIT,PAGE_READWRITE));
    FILE* f=nullptr;
    assert(!_wfopen_s(&f,argv[2],L"rb"));
    assert(!fseek(f,offset-0xc00,SEEK_SET) && fread(p,1,28,f)==28);
    fclose(f);
    check(!memcmp(p,windowBytes,28),"retail instruction window (file read only)");
    auto run=[&](const char* version,const char* res,bool on){
        char buf[1024];
        sprintf_s(buf,"%s\r\n%s%llx (preferred 0x140000000)\r\n%s\r\n",version,mapped,(uintptr_t)base,res);
        return inspect(buf,on);
    };
    check(!strcmp(run(build,mode,true),"SKIP protection"),"non-executable page");
    DWORD old;
    assert(VirtualProtect(p,28,PAGE_EXECUTE_READWRITE,&old));
    check(!strcmp(run("build unknown",mode,true),"SKIP title"),"unknown title");
    check(!strcmp(run(build,"resolution     native SDR display mode 1920x1080",true),"SKIP resolution"),"1080p excluded");
    check(!strcmp(run(build,"",true),"SKIP no confirmed 1920x1200 session"),"missing mode");
    p[5]^=1;
    check(!strcmp(run(build,mode,true),"SKIP context"),"context mismatch");
    p[5]^=1; p[18]^=1;
    check(!strcmp(run(build,mode,true),"SKIP conflict"),"conflicting mod");
    p[18]^=1;
    assert(VirtualProtect(p,28,PAGE_EXECUTE_READ,&old));
    check(!strncmp(run(build,mode,false),"PROBE",5) && !memcmp(p,windowBytes,28),"diagnostic mode leaves bytes intact");
    HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE tmp=CreateFileW(L"test-session.tmp",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
    assert(tmp!=INVALID_HANDLE_VALUE);
    char lines[1024]; DWORD n;
    sprintf_s(lines,"%s\n%s%llx (preferred 0x140000000)\n%s\n",build,mapped,(uintptr_t)base,mode);
    assert(WriteFile(tmp,lines,(DWORD)strlen(lines),&n,nullptr));
    SetStdHandle(STD_OUTPUT_HANDLE,tmp);
    bool ok=readSession();
    SetStdHandle(STD_OUTPUT_HANDLE,out);
    CloseHandle(tmp);
    check(ok && !strncmp(inspect(session,true),"ACTIVE",6),"redirected stdout and synthetic 1200p session");
    MEMORY_BASIC_INFORMATION info{};
    VirtualQuery(p,&info,sizeof(info));
    check(info.Protect==PAGE_EXECUTE_READ && !memcmp(p,windowBytes,16) &&
          !memcmp(p+16,zeroHeight,4) && !memcmp(p+20,windowBytes+20,8),"height instruction only and protection restored");
    check(!strcmp(run(build,mode,true),"SKIP already active"),"idempotence");
    VirtualFree(base,0,MEM_RELEASE);
    // Map the prepared PE as data with image layout. No entry point or title code runs.
    HANDLE file=CreateFileW(argv[3],GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,OPEN_EXISTING,0,nullptr);
    assert(file!=INVALID_HANDLE_VALUE);
    HANDLE image=CreateFileMappingW(file,nullptr,PAGE_READONLY|SEC_IMAGE,0,0,nullptr);
    assert(image);
    base=(BYTE*)MapViewOfFile(image,FILE_MAP_READ,0,0,0);
    assert(base);
    check(!strncmp(run(build,mode,false),"PROBE",5),"LMB prepared PE layout and signature");
    check(!strncmp(run(build,mode,true),"ACTIVE",6) && !memcmp(base+offset+16,zeroHeight,4),
          "private copy of mapped PE, no execution");
    UnmapViewOfFile(base);
    CloseHandle(image);
    CloseHandle(file);
    assert(!_wfopen_s(&f,argv[3],L"rb"));
    BYTE disk[28];
    assert(!fseek(f,offset-0xc00,SEEK_SET) && fread(disk,1,28,f)==28);
    fclose(f);
    check(!memcmp(disk,windowBytes,28),"prepared PE on disk unchanged at test site");
}
