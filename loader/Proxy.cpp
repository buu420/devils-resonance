#include <windows.h>
#include <filesystem>
#include <string>
#include <fstream>
using namespace std;
// The proxy has no gameplay or speech code. Only start the local Reloaded host.
static DWORD WINAPI worker(void*) {
    try{
        wchar_t exe[32768]{};
        if(!GetModuleFileNameW(nullptr,exe,32768))return 1;
        filesystem::path file(exe);
        if(_wcsicmp(file.filename().c_str(),L"TekkenGame-Win64-Shipping.exe"))return 0;
        auto root=file.parent_path().parent_path().parent_path().parent_path()/L"Tekken7Access"/L"Reloaded-II";
        auto host=root/L"Loader"/L"X64"/L"Tekken7ReloadedHost.dll";
        auto dll=LoadLibraryExW(host.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto start=dll?(LPTHREAD_START_ROUTINE)GetProcAddress(dll,"StartTekken7Reloaded"):nullptr;
        if(start)return start(nullptr);
        ofstream(root/L"Tekken7Reloaded.log",ios::app)<<"Cannot start local Reloaded host "<<GetLastError()<<'\n';
    }catch(...){}
    return 1;
}
static FARPROC real(const char* name) {
    static HMODULE sys = []() {
        wchar_t folder[MAX_PATH]{};
        GetSystemDirectoryW(folder, MAX_PATH);
        return LoadLibraryW((wstring(folder) + L"\\dinput8.dll").c_str());
    }();
    return sys ? GetProcAddress(sys, name) : nullptr;
}
extern "C" HRESULT WINAPI DirectInput8Create(HINSTANCE a, DWORD b, REFIID c, LPVOID* d, LPUNKNOWN e) {
    static auto fn = (decltype(&DirectInput8Create))real("DirectInput8Create");
    return fn ? fn(a, b, c, d, e) : E_FAIL;
}
extern "C" HRESULT WINAPI DllCanUnloadNow() { return S_FALSE; }
extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID a, REFIID b, LPVOID* c) {
    static auto fn = (decltype(&DllGetClassObject))real("DllGetClassObject");
    return fn ? fn(a, b, c) : E_FAIL;
}
extern "C" HRESULT WINAPI DllRegisterServer() {
    auto fn = (HRESULT(WINAPI*)())real("DllRegisterServer");
    return fn ? fn() : E_FAIL;
}
extern "C" HRESULT WINAPI DllUnregisterServer() {
    auto fn = (HRESULT(WINAPI*)())real("DllUnregisterServer");
    return fn ? fn() : E_FAIL;
}
extern "C" const void* WINAPI GetdfDIJoystick() {
    auto fn = (const void*(WINAPI*)())real("GetdfDIJoystick");
    return fn ? fn() : nullptr;
}
BOOL WINAPI DllMain(HMODULE mod, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(mod);
        if (HANDLE th = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr))
            CloseHandle(th);
    }
    return TRUE;
}
