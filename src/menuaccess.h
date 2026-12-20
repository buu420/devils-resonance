#pragma once
// Only observe the replay card being drawn and the cursor on the Player
// Information portrait grid. A texture slot is not a stage or character ID.
namespace menuaccess {
static void (*stage)(U, int, int);
static void (*face)(U, int, int, unsigned);
static void (*position)(U, const char*, double, double);
static void showStage(U menu, int panel, int id) {
    stage(menu, panel, id);
    if (unsigned(panel) > 3)
        return;
    U table = readAt<U>(base + 0x34ce998);
    auto row = table && unsigned(id) < 255
                   ? ((U(*)(U, unsigned char))(base + 0x32b860))(table, (unsigned char)id)
                   : 0;
    const char* label = row ? selectUI::localized(readAt<const char*>(row + 0x28)) : nullptr;
    char path[88];
    sprintf_s(path, "ListArea_mc.List_mc.Panel%d.ReplayStage", panel);
    emit('Z', base + 0x310ab0, readAt<U>(menu + 0x80), path, label ? label : "");
}
static void showFace(U menu, int panel, int side, unsigned id) {
    face(menu, panel, side, id);
    if (unsigned(panel) > 3 || unsigned(side) > 1)
        return;
    char path[88];
    sprintf_s(path, "ListArea_mc.List_mc.Panel%d.Fighter_%s_mc", panel, side ? "R" : "L");
    emit('Z', base + 0x30fd40, readAt<U>(menu + 0x80), path,
         id < size(selectUI::fighters) ? selectUI::fighters[id] : "");
}
static void moveTo(U movie, const char* path, double x, double y) {
    if ((U)_ReturnAddress() != base + 0x46e30f && path &&
        strcmp(path, "Character_Select_mc.Cursor_mc") == 0) {
        char v[80];
        sprintf_s(v, "%.2f %.2f", x, y);
        emit('Z', (U)_ReturnAddress(), movie, path, v);
    }
    position(movie, path, x, y);
}
// Use the same row and column sent to the movie. The character editor has
// eight columns, the slot list five, and the stat-page picker nine.
static U (*drawEditor)(U, U, int*);
static U editor(U menu, U arg, int* cmd) {
    int action = cmd[0] - 1;
    const char* path = (action == 5 || action == 4 || action == 0) ? "EditorFighter"
                       : action == 0x11                            ? "EditorSlot"
                       : action == 0x15                            ? "EditorCopy"
                       : action == 0x1e                            ? "EditorItem"
                       : action == 0x2c                            ? "Gradient"
                       : action == 0x2d                            ? "Swatch"
                       : action == 0x2f                            ? "SavedColor"
                                                                   : nullptr;
    if (path) {
        char value[96];
        int x = cmd[2], y = action == 0x2f ? 0 : cmd[3];
        const char* name = "";
        if (action == 0 || action == 4) {
            x = readAt<int>(menu + 0xb0);
            y = readAt<int>(menu + 0xb4);
            if (action == 0) {
                x = y = 0;
            }
        }
        if ((action == 5 || action == 4 || action == 0) && unsigned(x) < 8 && unsigned(y) < 8) {
            int i = y * 8 + x;
            auto ptr = readAt<U>(menu + 0x120);
            if (ptr && i < readAt<int>(menu + 0x128)) {
                auto id = readAt<unsigned>(ptr + i * 4);
                if (id < size(selectUI::fighters))
                    name = selectUI::fighters[id];
            }
        }
        sprintf_s(value, "%d %d %s", x, y, name);
        emit('Z', base + 0x46df20, readAt<U>(menu + 0x20), path, value);
    }
    return drawEditor(menu, arg, cmd);
}
template <bool art> static void (*galleryDraw)(U);
template <bool art> static void gallery(U m) {
    galleryDraw<art>(m);
    U view = m + (art ? 0x6c0 : 0x560);
    int index = readAt<int>(view), col = readAt<int>(view + 8), row = readAt<int>(view + 0x28);
    if (unsigned(col) < 5 && unsigned(row) < 6 && unsigned(index) < 10000) {
        char v[48];
        sprintf_s(v, "%d %d", 1 + col + row * 5, index + 1);
        emit('Z', base + (art ? 0x4b4cf0 : 0x4b61e0), readAt<U>(m + 0x438),
             art ? "ArtworkCursor" : "MovieCursor", v);
    }
}
static void (*playerMark)(U, int, int);
static void playerTile(U m, int slot, int item) {
    playerMark(m, slot, item);
    if (unsigned(slot) < 25 && unsigned(item) < 5000) {
        char v[48];
        sprintf_s(v, "%d %d", slot + 1, item + 1);
        emit('Z', base + 0x505770, readAt<U>(m + 0x20), "PlayerTile", v);
    }
}
// Each swatch is a one-pixel BGRA texture. Use the final painted value,
// since some items replace individual swatches on a part change.
template <int kind> static void (*texture)(U, int, unsigned);
template <int kind> static void color(U movie, int index, unsigned bgra) {
    texture<kind>(movie, index, bgra);
    constexpr unsigned count[] = {72, 10};
    constexpr const char* paths[] = {"SwatchColor", "SlotColor"};
    constexpr U sites[] = {0x472390, 0x471ec0};
    if (unsigned(index) >= count[kind])
        return;
    char value[32];
    sprintf_s(value, "%d %08x", index, bgra);
    emit('Z', base + sites[kind], readAt<U>(movie + 0x20), paths[kind], value);
}
static void (*clearSlot)(U, int);
static void clearColor(U movie, int index) {
    clearSlot(movie, index);
    if (unsigned(index) < 10) {
        char value[32];
        sprintf_s(value, "%d 00000000", index);
        emit('Z', base + 0x46dca0, readAt<U>(movie + 0x20), "SlotColor", value);
    }
}
// The part button retains the equipped color. Sample the preview that is
// painted on the model after each gradient update, paired with its cursor.
static void (*updatePreview)(U);
static void preview(U picker) {
    updatePreview(picker);
    if (!readAt<unsigned char>(picker + 0x154))
        return;
    const int x = readAt<int>(picker + 0x68), y = readAt<int>(picker + 0x6c);
    array<float, 3> channels{};
    if (unsigned(x) > 667 || unsigned(y) > 553 || !sample(picker + 0x16c, channels))
        return;
    unsigned rgb = 0;
    for (float c : channels) {
        if (!(c >= 0.f && c <= 1.0001f))
            return;
        rgb = rgb * 256 + unsigned(c * 255.f + 0.5f);
    }
    char value[48];
    sprintf_s(value, "%d %d %06x", x, y, rgb);
    emit('Z', base + 0x403b20, picker, "GradientPreview", value);
}
static bool attach() {
    return hook(0x472390, &color<0>, &texture<0>) && hook(0x403b20, &preview, &updatePreview) &&
           hook(0x46dca0, &clearColor, &clearSlot) && hook(0x471ec0, &color<1>, &texture<1>) &&
           hook(0x46df20, &editor, &drawEditor) && hook(0x505770, &playerTile, &playerMark) &&
           hook(0x4b61e0, &gallery<false>, &galleryDraw<false>) &&
           hook(0x4b4cf0, &gallery<true>, &galleryDraw<true>) && hook(0x310ab0, &showStage, &stage) &&
           hook(0x30fd40, &showFace, &face) && hook(0x458ea0, &moveTo, &position);
}
} // namespace menuaccess
struct ReplayView {
    struct Card {
        string mode, date, stage, name[2], fighter[2], score[2], mark;
        bool disabled = false;
        string who(int i) const {
            if (_stricmp(name[i].c_str(), fighter[i].c_str()) == 0)
                return fighter[i];
            return joined(name[i], fighter[i]);
        }
        string say() const {
            string line = joined(mode, joined(who(0) + " versus " + who(1), stage));
            if (!score[0].empty() && !score[1].empty())
                line = joined(line, score[0] + " to " + score[1]);
            line = joined(line, joined(date, mark));
            return disabled ? joined(line, "Unavailable") : line;
        }
    } card[4];
    string page, controls, status;
    int index = -1;
    bool observe(const Event& e, string_view p, string& line) {
        if (p == "HelpArea_mc.Help_mc.DT_Help_mc" && has(e.value, "Pause/Play"))
            controls = clean(e.value);
        if (p == "PlayBackState_mc.Icon_PlayBack_mc") {
            string next = e.value == "Play" ? "Playing" : e.value == "Pause" ? "Paused" : e.value;
            replaceAll(next, "_Unable", ", unavailable");
            replaceAll(next, "_", " ");
            if (status != next) {
                status = next;
                line = "Replay. " + status;
            }
            return true;
        }
        if (p == "ListArea_mc.List_mc.Index_mc.DT_PageCounter_mc") {
            page = clean(e.value);
            replaceAll(page, "/", " of ");
            return true;
        }
        if (!p.starts_with("ListArea_mc.List_mc.Panel"))
            return false;
        int n = indexAfter(p, ".Panel");
        if (unsigned(n) >= size(card))
            return false;
        auto& r = card[n];
        int side = p.ends_with("_R_mc");
        if (p.ends_with(".Icon_FavoriteMark_mc"))
            r.mark = e.value == "Marked" ? "Favorite" : "Not a favorite";
        else if (p.ends_with(".DT_Date_mc"))
            r.date = clean(e.value);
        else if (p.ends_with(".DT_ModeName_mc"))
            r.mode = clean(e.value);
        else if (p.ends_with(".ReplayStage"))
            r.stage = clean(e.value);
        else if (has(p, ".CounterNum_")) {
            int a = indexAfter(e.value, "Num_");
            r.score[side] = a >= 0 ? to_string(a) : "";
        } else if (has(p, ".Fighter_"))
            r.fighter[side] = clean(e.value);
        else if (has(p, ".DT_PlayerID_")) {
            string name = clean(e.value);
            if (name != r.name[side] && n == index) {
                r.name[side] = name;
                line = r.say();
            }
            r.name[side] = name;
        } else if (e.site == 0x310110 && e.value.ends_with("Select")) {
            index = n;
            r.disabled = has(e.value, "Disabled");
            line = joined("Replay " + to_string(n + 1), r.say());
            if (!page.empty())
                line = joined(line, "Page " + page);
        } else if (e.value == "Decide")
            index = -1;
        return true;
    }
};
// The input testers update lit buttons on every frame. Read rising edges only.
// A second button pressed while the first is held is part of the same chord.
struct ButtonCheck {
    int test = 0;
    map<string, string> held;
    string guide;
    static string direction(int d) {
        static const char* dirs[] = {"", "Down left", "Down",    "Down right", "Left",
                                     "", "Right",     "Up left", "Up",         "Up right"};
        return unsigned(d) < size(dirs) ? dirs[d] : "";
    }
    bool observe(const Event& e, string_view p, string& line) {
        if ((p == "ListArea1_mc.List1_mc" || p == "ListArea2_mc.List2_mc") &&
            (e.site == 0x497886 || test == 1)) {
            test = e.value == "Start" ? 1 : 0;
            held.clear();
            guide = test ? "Menu button to return" : "";
            line = test ? joined("Check button input", guide) : "Check button input";
            return true;
        }
        if (p == "HelpArea_mc.Help_mc.DT_Help_mc" &&
            (e.value == "<#view> + <#menu> Quit" || test == 2)) {
            bool inTest = e.value == "<#view> + <#menu> Quit";
            if (inTest && !test) {
                line = joined("Check button input", clean(e.value));
                guide = clean(e.value);
            }
            if (!inTest) {
                guide.clear();
                held.clear();
            }
            test = inTest ? 2 : 0;
            return inTest;
        }
        string k, v;
        if (test == 1 && has(p, ".BtnCheck_mc.")) {
            k = string(p.substr(p.rfind('.') + 1));
            if (has(k, "ArrowKey"))
                v = direction(indexAfter(e.value, "key"));
            else if (e.value == "on") {
                if (has(k, "_LP_"))
                    v = "Left punch";
                if (has(k, "_RP_"))
                    v = "Right punch";
                if (has(k, "_LK_"))
                    v = "Left kick";
                if (has(k, "_RK_"))
                    v = "Right kick";
                if (has(k, "_RA_"))
                    v = "Rage Art";
                if (has(k, "_AS_"))
                    v = "Assist";
            }
        } else if (test == 2 && has(p, ".BTN_")) {
            k = string(p.substr(p.rfind(".BTN_") + 5));
            replaceAll(k, "_mc", "");
            if (e.value == "Select") {
                if (k.starts_with("ARROW_")) {
                    v = direction(indexAfter(k, "_"));
                    if (!v.empty())
                        v = (has(k, "LS_")   ? "Left stick "
                             : has(k, "RS_") ? "Right stick "
                                             : "D pad ") +
                            v;
                } else {
                    string key = k;
                    for (auto& a : key)
                        a = char(tolower((unsigned char)a));
                    v = clean("<#" + key + ">");
                }
            }
        } else
            return false;
        if (held[k] != v) {
            held[k] = v;
            if (!v.empty())
                for (auto& b : held)
                    line = joined(line, b.second);
        }
        return true;
    }
};
