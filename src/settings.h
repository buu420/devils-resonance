#pragma once
#include <atomic>
struct Settings {
    enum Row {
        Sound,
        DistanceVolume,
        Health,
        HealthVolume,
        Side,
        Seat,
        Menus,
        Captions,
        Description,
        FighterPan,
        Count
    };
    static constexpr const char* keys[Count] = {"DistanceSound", "DistanceVolume", "HealthSounds",
                                                "HealthVolume",  "SideChanges",    "Player",
                                                "MenuSpeech",    "Subtitles",      "Descriptions",
                                                "FighterPan"};
    static constexpr const char* labels[Count] = {
        "Distance", "Distance volume", "Health tones", "Health volume",     "Side changes",
        "Player",   "Menu speech",     "Subtitles",    "Scene descriptions", "Fighter panning"};
    static constexpr int defaults[Count] = {0, 90, 1, 100, 1, 0, 1, 1, 1, 100};
    static constexpr int upper[Count] = {4, 100, 1, 100, 1, 1, 1, 1, 2, 100};
    atomic<int> values[Count]{};
    atomic_bool dirty{};
    fs::path path;
    Settings() {
        for (int i = 0; i < Count; i++)
            values[i] = defaults[i];
    }
    void load() {
        path = home / L"settings.ini";
        for (int i = 0; i < Count; i++) {
            string key = keys[i];
            wstring name(key.begin(), key.end());
            int v =
                int(GetPrivateProfileIntW(L"Accessibility", name.c_str(), defaults[i], path.c_str()));
            values[i] = v < 0 || v > upper[i] ? defaults[i] : v;
        }
    }
    bool save() {
        for (int i = 0; i < Count; i++) {
            string key = keys[i];
            wstring name(key.begin(), key.end());
            if (!WritePrivateProfileStringW(L"Accessibility", name.c_str(), to_wstring(get(i)).c_str(),
                                            path.c_str()))
                return false;
        }
        return true;
    }
    int get(int i) const { return values[i].load(); }
    string name(int i) const {
        int v = get(i);
        if (i == Description)
            return v == 1 ? "Narrator" : v == 2 ? "Prism" : "Off";
        if (i == Sound)
            return cues::names[v];
        if (i == FighterPan && !v)
            return "Off";
        if (i == HealthVolume || i == DistanceVolume || i == FighterPan)
            return to_string(v) + " percent";
        if (i == Seat)
            return to_string(v + 1);
        return v ? "On" : "Off";
    }
    string line(int i) const { return string(labels[i]) + ", " + name(i); }
    void change(int i, int dir) {
        int v = get(i);
        values[i] =
            upper[i] == 100 ? clamp(v + 10 * dir, 0, 100) : (v + dir + upper[i] + 1) % (upper[i] + 1);
        dirty = true;
    }
};
static Settings cfg;

// Native main menu's submenu input routine. Only the eight stock indices are ever
// handed to Tekken. Focus for Accessibility is local, with the same game controls.
namespace options {
using Poll = void (*)(U, U);
using ReadButtons = unsigned* (*)(U, unsigned*, unsigned);
using Match = unsigned (*)(unsigned*, bool);
using Draw = void (*)(U);
static Poll original;
static Draw fill;
static U owner = 0;
static int row = -1;
static bool slot = false, shortcut = false;
static int index() { return readAt<int>(base + 0x34d67b0); }
static void label(U menu, int i, const string& value) {
    U movie = readAt<U>(menu + 0x20);
    if (!movie)
        return;
    for (int o : {0x390, 0x3e0}) {
        const char* path = readAt<const char*>(menu + o + 8 * i);
        if (!path)
            continue;
        string full = string("_root.") + path + (o == 0x390 ? ".DT_Button_Sub" : ".DT_Button_Glow_Sub") +
                      to_string(i) + "_mc";
        setText<'T'>(movie, full.c_str(), value.c_str(), "us", 0, 0, 1024, 1, 0);
    }
}
static void state(U menu, int i, const char* next) {
    U movie = readAt<U>(menu + 0x20);
    auto path = readAt<const char*>(menu + 0x2f0 + 8 * i);
    if (movie && path)
        go<'P'>(movie, path, (U)next);
}
static void refresh(U menu) {
    fill(menu);
    owner = menu;
    row = -1;
    slot = false;
    if (readAt<int>(menu + 0x4b4) == 7 && readAt<int>(menu + 0x4c0) == 8) {
        state(menu, 8, "Normal");
        label(menu, 8, "Accessibility");
    }
}
static void speak(U menu, const string& value, bool preview = false) {
    U manager = readAt<U>(base + 0x34d6780);
    U movie = manager ? readAt<U>(manager + 0x20) : 0;
    if (movie) {
        const char* hint =
            row < 0
                ? "Open accessibility settings."
                : "Up or down to select. Left or right to change. Confirm to preview. Back to close.";
        setText<'T'>(movie,
                     "_root.InfoArea_mc.Info_Text_mc.Info_Text_L_mc.Info_Text_L0_mc.DT_Info_L0_mc", hint,
                     "us", 0, 0, 1024, 1, 0);
        ((void (*)(U, const char*))(base + 0x450c50))(movie, "_root.RefreshScroll");
    }
    emit(preview ? 'V' : 'A', base + (row < 0 ? 8 : row), menu, "Accessibility", value.c_str());
}
// Tekken has nine physical rows, including the extra Accessibility slot.
static constexpr int visibleRows = 9;
static int firstRow(int selected) { return max(0, selected - visibleRows + 1); }
static void render(U menu) {
    int first = firstRow(row);
    for (int i = 0; i < visibleRows && first + i < Settings::Count; i++) {
        state(menu, i, row == first + i ? "Select" : "Normal");
        label(menu, i, cfg.line(first + i));
    }
}
static void navigate(U menu, U task, int native, unsigned pressed, bool ok, bool back, bool toggle) {
    bool up = (pressed & 1) != 0, down = (pressed & 2) != 0;
    if (row >= 0) {
        if (back || toggle) {
            refresh(menu);
            if (native != 0 && native != 7) {
                state(menu, native, "Select");
                ((Draw)(base + 0x4d27a0))(menu);
                emit('R', base + native, menu, "Sub", "Return");
                return;
            }
            slot = true;
            state(menu, native, "Normal");
            state(menu, 8, "Select");
            speak(menu, "Options. Accessibility");
            return;
        }
        if (up || down) {
            int prev = row;
            row = (row + (up ? Settings::Count - 1 : 1)) % Settings::Count;
            int first = firstRow(row);
            if (first != firstRow(prev)) {
                render(menu);
            } else {
                state(menu, prev - first, "Normal");
                state(menu, row - first, "Select");
            }
            speak(menu, cfg.line(row));
            return;
        }
        if (pressed & 12) {
            cfg.change(row, (pressed & 4) ? -1 : 1);
            label(menu, row - firstRow(row), cfg.line(row));
            speak(menu, cfg.line(row), row <= Settings::HealthVolume);
            return;
        }
        if (ok)
            speak(menu, cfg.line(row), row <= Settings::HealthVolume || row == Settings::FighterPan);
        return;
    }
    if (toggle || (slot && ok)) {
        row = 0;
        slot = false;
        render(menu);
        speak(menu, joined("Accessibility. Use up and down to choose, left and right to change, confirm "
                           "to preview, or back to close",
                           cfg.line(row)));
        return;
    }
    if (slot) {
        if (back) {
            slot = false;
            state(menu, 8, "Normal");
            state(menu, native, "Select");
            original(menu, task);
        } else if (up || down) {
            slot = false;
            state(menu, 8, "Normal");
            int target = up ? 7 : 0;
            if (native != target)
                original(menu, task);
            else {
                state(menu, native, "Select");
                ((Draw)(base + 0x4d27a0))(menu);
                emit('R', base + native, menu, "Sub", "Return");
            }
        }
        return;
    }
    if ((up && native == 0) || (down && native == 7)) {
        slot = true;
        state(menu, native, "Normal");
        state(menu, 8, "Select");
        speak(menu, "Accessibility. Confirm to open");
        return;
    }
    original(menu, task);
}
static void doInput(U menu, U task) {
    if (readAt<int>(menu + 0x4b4) != 7 || readAt<int>(menu + 0x4c0) != 8 ||
        readAt<unsigned char>(menu + 0x4b0) != 0) {
        slot = false;
        row = -1;
        owner = 0;
        original(menu, task);
        return;
    }
    if (owner != menu) {
        owner = menu;
        row = -1;
        slot = false;
    }
    U controls = readAt<U>(base + 0x34d5b78);
    int native = index();
    if (!controls || native < 0 || native > 7) {
        original(menu, task);
        return;
    }
    unsigned pressed = 0;
    ((ReadButtons)(base + 0x3ed5f0))(controls, &pressed, 2);
    bool ok = (pressed & 0x3000) && ((Match)(base + 0x2c3ed0))(&pressed, false);
    bool back = (pressed & 0x3000) && ((Match)(base + 0x2c3e90))(&pressed, false);
    DWORD active = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &active);
    bool key =
        active == GetCurrentProcessId() && GetAsyncKeyState(VK_F4) < 0 && GetAsyncKeyState(VK_MENU) >= 0;
    bool toggle = key && !shortcut;
    shortcut = key;
    navigate(menu, task, native, pressed, ok, back, toggle);
}
static bool attach() { return hook(0x4ce740, &refresh, &fill) && hook(0x4d0d40, &doInput, &original); }
} // namespace options