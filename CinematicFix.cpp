// LMB 16:10 Cinematic Fix | experimental x64
// See LMB v0.8.1 apps/larp/src/letterbox.rs and crates/larp-game/src/hooks.rs.
// Use only as a deferred mod, before the title thread starts.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static const char build[] = "build          Xbox Series master (b99f876b74d4a77f03af5f878223b27bd647b5c35a79d5decd9f716504239e93)";
static const char mode[] = "resolution     native SDR display mode 1920x1200";
static const char mapped[] = "mapped at      0x";
static const BYTE windowBytes[] = {
  0xc5,0xfb,0x10,0x15,0x92,0xcd,0xfa,0x07,0xc5,0xf0,0x59,0xcb,0xc5,0xf8,0x54,0xc1,
  0xc5,0xe8,0x59,0xc0,0xc5,0xf8,0x13,0x05,0x8a,0xcd,0xfa,0x07
};
static const BYTE zeroHeight[] = {0xc5,0xe8,0x57,0xc2};
static constexpr uintptr_t offset = 0x1914932;
static char session[65537];

static bool host081(DWORD stamp,DWORD size){
    return (stamp==0x6B28D0D3 && size==0x4F7C000) ||
           (stamp==0x6B28CEED && size==0x4FA0000);
}
static bool host(){
    auto base=(BYTE*)GetModuleHandleW(nullptr);
    auto nt=(IMAGE_NT_HEADERS64*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);
    return host081(nt->FileHeader.TimeDateStamp,nt->OptionalHeader.SizeOfImage);
}
// Reopen only this process's redirected stdout. Never use a previous play.log.
static bool readSession(){
    HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);
    if(GetFileType(out)!=FILE_TYPE_DISK) return false;
    HANDLE h=ReOpenFile(out,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0);
    if(h==INVALID_HANDLE_VALUE) return false;
    DWORD n=0;
    bool ok=ReadFile(h,session,sizeof(session)-1,&n,nullptr) && n && n<sizeof(session)-1;
    CloseHandle(h);
    session[n]=0;
    return ok && strlen(session)==n;
}
static const char* applyHeight(uintptr_t base,bool enable){
    if(!base || (base&0xffff) || base>0x7fffffffffffULL-0xb06d000) return "SKIP address";
    BYTE* p=(BYTE*)(base+offset);
    MEMORY_BASIC_INFORMATION info{};
    if(!VirtualQuery(p,&info,sizeof(info)) || info.AllocationBase!=(void*)base ||
       info.State!=MEM_COMMIT || (info.Protect & PAGE_GUARD)) return "SKIP mapping";
    bool cow=info.Protect==PAGE_EXECUTE_WRITECOPY;
#ifdef FIX_TEST
    if(info.Type!=MEM_PRIVATE && info.Type!=MEM_IMAGE) return "SKIP mapping type";
#else
    if(info.Type!=MEM_IMAGE || (uintptr_t)GetModuleHandleW(L"larp-image-b99f876b74d4a77f.dll")!=base)
        return "SKIP module";
#endif
    if(!cow && info.Protect!=PAGE_EXECUTE_READ && info.Protect!=PAGE_EXECUTE_READWRITE)
        return "SKIP protection";
    if(memcmp(p,windowBytes,16) || memcmp(p+20,windowBytes+20,8)) return "SKIP context";
    p+=16;
    if(!memcmp(p,zeroHeight,4)) return "SKIP already active";
    if(memcmp(p,windowBytes+16,4)) return "SKIP conflict";
    if(!enable) return "PROBE 1920x1200 signature OK, no changes";
    DWORD old=0,temp=0;
    if(!VirtualProtect(p,4,cow?PAGE_EXECUTE_WRITECOPY:PAGE_EXECUTE_READWRITE,&old))
        return "SKIP VirtualProtect";
    // Only the two differing bytes of the four-byte instruction are written.
    WORD prior=InterlockedCompareExchange16((volatile SHORT*)(p+2),-15785,-16295);
    bool changed=prior==0xc059;
    bool flushed=!changed || FlushInstructionCache(GetCurrentProcess(),p,4);
    if(!VirtualProtect(p,4,old,&temp)) return "ERROR restoring protection, exit game";
    if(!flushed) return "ERROR instruction cache, exit game";
    return changed?"ACTIVE 1920x1200 bar height zero, visual result unverified":"SKIP concurrent change";
}
static const char* inspect(char* data,bool enable){
    uintptr_t base=0;
    int stage=0;
    for(char* line=data; *line;){
        char* end=strchr(line,'\n');
        if(!end) return "SKIP incomplete log";
        *end=0;
        if(end>line && end[-1]=='\r') end[-1]=0;
        if(!strncmp(line,"build ",6)){
            if(stage || strcmp(line,build)) return "SKIP title";
            stage=1;
        } else if(!strncmp(line,mapped,sizeof(mapped)-1)){
            char* tail=nullptr;
            base=_strtoui64(line+sizeof(mapped)-1,&tail,16);
            if(stage!=1 || strcmp(tail," (preferred 0x140000000)")) return "SKIP mapping line";
            stage=2;
        } else if(!strncmp(line,"resolution     native SDR",25)){
            if(stage!=2 || strcmp(line,mode)) return "SKIP resolution";
            stage=3;
        }
        line=end+1;
    }
    return stage==3?applyHeight(base,enable):"SKIP no confirmed 1920x1200 session";
}
static bool localDxgi(){
    HMODULE dx=GetModuleHandleW(L"dxgi.dll");
    if(!dx) return false;
    wchar_t path[MAX_PATH],system[MAX_PATH];
    UINT n=GetSystemDirectoryW(system,MAX_PATH);
    DWORD m=GetModuleFileNameW(dx,path,MAX_PATH);
    if(!n || n>=MAX_PATH-10 || !m || m>=MAX_PATH) return true;
    wcscat_s(system,L"\\dxgi.dll");
    return _wcsicmp(path,system)!=0;
}
static void start(HMODULE mod){
    if(!host()) return;
    wchar_t path[MAX_PATH];
    DWORD n=GetModuleFileNameW(mod,path,MAX_PATH);
    if(!n || n>=MAX_PATH-10) return;
    wcscpy_s(path+n,MAX_PATH-n,L".enable");
    DWORD attr=GetFileAttributesW(path);
    bool enable=attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY);
    wcscpy_s(path+n,MAX_PATH-n,L".log");
    HANDLE log=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,
                            FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(log==INVALID_HANDLE_VALUE) return;
    BY_HANDLE_FILE_INFORMATION fi{};
    if(!GetFileInformationByHandle(log,&fi) || fi.nNumberOfLinks!=1 ||
       fi.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT){ CloseHandle(log); return; }
    wchar_t value[64];
    const char* msg;
    if(GetEnvironmentVariableW(L"LARP_NO_LETTERBOX",value,64) ||
       GetEnvironmentVariableW(L"LARP_ULTRAWIDE_LETTERBOX",value,64))
        msg="SKIP native override";
    else if(localDxgi() || GetModuleHandleW(L"VI-Ultrawide.dll") || GetModuleHandleW(L"VI-Ultrawide.asi"))
        msg="SKIP DXGI proxy or VI-Ultrawide";
    else msg=readSession()?inspect(session,enable):"SKIP stdout unavailable";
    SYSTEMTIME t; GetSystemTime(&t);
    char line[256];
    int len=sprintf_s(line,"%04u-%02u-%02uT%02u:%02u:%02uZ pid=%lu LMB 0.8.1 %s\r\n",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId(),msg);
    DWORD written;
    if(len>0) WriteFile(log,line,len,&written,nullptr);
    CloseHandle(log);
}
BOOL WINAPI DllMain(HINSTANCE mod,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH) start(mod);
    return TRUE;
}
