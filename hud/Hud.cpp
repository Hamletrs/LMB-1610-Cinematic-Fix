// LMB 16:10 HUD companion | v1.1.1 | GPL-3.0-or-later | deferred startup only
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
#include "Layout.h"
#include "Ring.h"

static const char* installHud(uintptr_t base,bool enable){
    const char* layout=applyLayout(base,enable);
    if(strncmp(layout,"ACTIVE",6)) return layout;
    // Only touch the reticle once the full-height plane is known to be live.
    // On a conflict keep the verified v1.1.0 layout and report both outcomes.
    const char* ring=applyRing(base,true);
    static char result[192];
    sprintf_s(result,"%s | %s",layout,ring);
    return result;
}
static const char* inspect(char* data,bool enable){
    uintptr_t base=0;
    int stage=0; bool seriesS=false;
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
        } else if(!strncmp(line,"console ",8)){
            if(stage!=2 || seriesS || strcmp(line,"console        Xbox Series S")) return "SKIP console";
            seriesS=true;
        } else if(!strncmp(line,"hud ",4) && strstr(line,"virtual stage")){
            return "SKIP virtual HUD";
        } else if(!strncmp(line,"resolution     native SDR",25)){
            if(stage!=2 || strcmp(line,mode)) return "SKIP resolution";
            stage=3;
        }
        line=end+1;
    }
    return stage==3 && seriesS?installHud(base,enable):"SKIP no confirmed 1920x1200 session";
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
    if(GetEnvironmentVariableW(L"LARP_EXPERIMENTAL_VIRTUAL_HUD",value,64) ||
       GetEnvironmentVariableW(L"LARP_HUD_PLACEMENT",value,64))
        msg="SKIP native HUD override";
    else if(GetEnvironmentVariableW(L"LARP_HUD_SCALE",value,64)) msg="SKIP HUD scale override";
    else if(localDxgi() || GetModuleHandleW(L"VI-Ultrawide.dll") || GetModuleHandleW(L"VI-Ultrawide.asi"))
        msg="SKIP DXGI proxy or VI-Ultrawide";
    else msg=readSession()?inspect(session,enable):"SKIP stdout unavailable";
    SYSTEMTIME t; GetSystemTime(&t);
    char line[256];
    int len=sprintf_s(line,"%04u-%02u-%02uT%02u:%02u:%02uZ pid=%lu HUD-v1.1.1 LMB 0.8.1 %s\r\n",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId(),msg);
    DWORD written;
    if(len>0) WriteFile(log,line,len,&written,nullptr);
    CloseHandle(log);
}
BOOL WINAPI DllMain(HINSTANCE mod,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH) start(mod);
    return TRUE;
}
