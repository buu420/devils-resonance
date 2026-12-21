#include <windows.h>
#include <objbase.h>
#include <bcrypt.h>
#include <intrin.h>
#include <MinHook.h>
#include <string>
#include <filesystem>
#include <algorithm>
#include <array>
#include <mutex>
#include <deque>
#include <fstream>
#include <vector>
#include <cstdint>
#include <cstdio>
#include <utility>
namespace fs = std::filesystem;
using namespace std;
using U = uintptr_t;
static HMODULE self;
static U base;
static fs::path home;
static FILE* report;
static bool tracing;
static void logmsg(const char* fmt, ...) {
    if (!report)
        return;
    static mutex writeLock;
    lock_guard guard(writeLock);
    va_list a;
    va_start(a, fmt);
    fprintf(report, "%llu ", GetTickCount64());
    vfprintf(report, fmt, a);
    fputc('\n', report);
    fflush(report);
    va_end(a);
}
static string hashFile(const fs::path& p) {
    ifstream f(p, ios::binary);
    if (!f)
        return {};
    vector<char> bytes(1024 * 1024);
    BCRYPT_ALG_HANDLE alg{};
    BCRYPT_HASH_HANDLE h{};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        return {};
    bool ok = BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) >= 0;
    while (ok && f) {
        f.read(bytes.data(), bytes.size());
        if (f.gcount())
            ok = BCryptHashData(h, (PUCHAR)bytes.data(), (ULONG)f.gcount(), 0) >= 0;
    }
    unsigned char digest[32]{};
    if (ok)
        ok = f.eof() && BCryptFinishHash(h, digest, 32, 0) >= 0;
    if (h)
        BCryptDestroyHash(h);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!ok)
        return {};
    char hex[65];
    for (int i = 0; i < 32; i++)
        sprintf_s(hex + 2 * i, 65 - 2 * i, "%02x", digest[i]);
    return hex;
}
struct Event {
    ULONGLONG when;
    U site, player;
    char type;
    string path, value;
};
static mutex gate;
static deque<Event> pending;
static void emit(char type, U ret, U player, const char* path, const char* value) noexcept {
    if (!path || !value)
        return;
    try {
        Event e{GetTickCount64(),
                ret - base,
                player,
                type,
                string(path, strnlen(path, 350)),
                string(value, strnlen(value, 4096))};
        lock_guard lock(gate);
        if (pending.size() < 8192)
            pending.emplace_back(move(e));
    } catch (...) {
    }
}
namespace selectUI {
static void movieCard(U site, U player);
}
using Go = void (*)(U, const char*, U);
template <char kind> static Go go;
template <char kind> static void onGo(U p, const char* path, U label) {
    U ret = (U)_ReturnAddress();
    if constexpr (kind == 'P') {
        if (ret == base + 0x52fdd4 && label && strcmp((const char*)label, "Start") == 0)
            selectUI::movieCard(ret, p);
    }
    if constexpr (kind == 'F' || kind == 'N' || kind == 'I') {
        char v[24];
        sprintf_s(v, "%d", (int)label);
        emit(kind, ret, p, path, v);
    } else
        emit(kind, ret, p, path, (const char*)label);
    return go<kind>(p, path, label);
}
using Text = U (*)(U, const char*, const char*, const char*, char, char, int, char, char);
template <char kind> static Text setText;
static U onText(U p, const char* path, const char* value, const char* lang, char a, char b, int c,
                char d, char e) {
    emit('T', (U)_ReturnAddress(), p, path, value);
    return setText<'T'>(p, path, value, lang, a, b, c, d, e);
}
using Html = U (*)(U, const char*, const char*, const char*, char, char, int);
static Html html;
static U onHtml(U p, const char* path, const char* value, const char* lang, char a, char b, int c) {
    emit('H', (U)_ReturnAddress(), p, path, value);
    return html(p, path, value, lang, a, b, c);
}
template <typename T> static bool hook(U rva, T fn, T* old) {
    auto status = MH_CreateHook((void*)(base + rva), (void*)fn, (void**)old);
    if (status != MH_OK)
        logmsg("Hook %zx unavailable %d", rva, status);
    return status == MH_OK;
}
#include "visible.h"
#include "audio.h"
#include "commands.h"
#include "ui.h"
#include "speech.h"
#include "settings.h"
#include "combat.h"
#include "fighter_pan.h"
#include "movie.h"
#include "selection.h"
#include "lists.h"
#include "bowl.h"
#include "menus.h"
#include "reader.h"
static bool attachCore() {
    return MH_Initialize() == MH_OK &&
           hook(0x453d70, &onGo<'I'>, &go<'I'>) && hook(0x453c70, &onGo<'Q'>, &go<'Q'>) &&
           hook(0x454190, &onGo<'D'>, &go<'D'>) && hook(0x453950, &onGo<'P'>, &go<'P'>) &&
           hook(0x453e70, &onGo<'S'>, &go<'S'>) && hook(0x453ae0, &onGo<'N'>, &go<'N'>) &&
           hook(0x454000, &onGo<'F'>, &go<'F'>) && hook(0x457360, &onText, &setText<'T'>) &&
           hook(0x4577e0, &onHtml, &html) && Bowl::attach() && options::attach() && selectUI::attach() &&
           menuaccess::attach() && leaderboard::attach() && commands::attach() && combat::attach() &&
           movies::attach();
}
static bool setup() {
    if (!attachCore())
        return false;
    // An unavailable audio hook must not prevent the reader from starting.
    if (!fighterPan::attach())
        logmsg("Fighter panning unavailable");
    return MH_EnableHook(MH_ALL_HOOKS) == MH_OK;
}
static DWORD WINAPI worker(void*) {
    wchar_t file[MAX_PATH]{}, mod[MAX_PATH]{};
    GetModuleFileNameW(nullptr, file, MAX_PATH);
    GetModuleFileNameW(self, mod, MAX_PATH);
    if (_wcsicmp(fs::path(file).filename().c_str(), L"TekkenGame-Win64-Shipping.exe"))
        return 0;
    home = fs::path(mod).parent_path();
    base = (U)GetModuleHandleW(nullptr);
    report = _wfsopen((home / L"access.log").c_str(), L"w", _SH_DENYWR);
    if (hashFile(file) != "7f2b68727023ce9f4554b47f5442dad9dfb38c8a9b778f2aa758469e2c2d60ed") {
        logmsg("Unsupported Tekken build");
        return 0;
    }
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    cfg.load();
    if (!setup()) {
        logmsg("UI adapter unavailable");
        return 0;
    }
    logmsg("Tekken 7 build 10546199 UI adapter running");
    Reader reader;
    reader.init();
    for (;;) {
        deque<Event> batch;
        {
            lock_guard lock(gate);
            batch.swap(pending);
        }
        for (auto& e : batch) {
            if (tracing)
                logmsg("%llu %zx %c %zx %s = %s", e.when, e.site, e.type, e.player, e.path.c_str(),
                       e.value.c_str());
        }
        reader.tick(batch);
        Sleep(12);
    }
}
extern "C" __declspec(dllexport) void ReloadedStart() {
    static atomic_bool launched;
    if (!launched.exchange(true)) {
        if (HANDLE th = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr))
            CloseHandle(th);
    }
}
BOOL WINAPI DllMain(HMODULE mod, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        self = mod;
        DisableThreadLibraryCalls(mod);
    }
    return TRUE;
}
