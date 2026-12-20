#pragma once
// The pictures used by character select and stage select do not have text children.
// Observe only the final nameplate and the stage preview. Never read a random result.
namespace selectUI {
constexpr const char* fighters[] = {"Paul",
                                    "Law",
                                    "King",
                                    "Yoshimitsu",
                                    "Hwoarang",
                                    "Xiaoyu",
                                    "Jin",
                                    "Bryan",
                                    "Heihachi",
                                    "Kazuya",
                                    "Steve",
                                    "Jack 7",
                                    "Asuka",
                                    "Devil Jin",
                                    "Feng",
                                    "Lili",
                                    "Dragunov",
                                    "Leo",
                                    "Lars",
                                    "Alisa",
                                    "Claudio",
                                    "Katarina",
                                    "Lucky Chloe",
                                    "Shaheen",
                                    "Josie",
                                    "Gigas",
                                    "Kazumi",
                                    "Devil Kazumi",
                                    "Nina",
                                    "Master Raven",
                                    "Lee",
                                    "Bob",
                                    "Akuma",
                                    "Kuma",
                                    "Panda",
                                    "Eddy",
                                    "Eliza",
                                    "Miguel",
                                    "Tekken Force Soldier",
                                    "Young Kazuya",
                                    "Jack 4",
                                    "Young Heihachi",
                                    "Training dummy",
                                    "Geese",
                                    "Noctis",
                                    "Anna",
                                    "Lei",
                                    "Marduk",
                                    "Armor King",
                                    "Julia",
                                    "Negan",
                                    "Zafina",
                                    "Ganryu",
                                    "Leroy",
                                    "Fahkumram",
                                    "Kunimitsu",
                                    "Lidia"};
using Name = U (*)(U, unsigned, int, char);
using Preview = void (*)(U, U);
static Name original;
static Preview stage;
static U showName(U menu, unsigned side, int costume, char force) {
    U result = original(menu, side, costume, force);
    if (!(result & 255) || side > 1)
        return result;
    U at = menu + side * 0x440;
    bool random = readAt<unsigned char>(at + 0x500) != 0;
    int id = readAt<int>(at + 0x50c);
    if (random || unsigned(id) < std::size(fighters)) {
        auto text = random ? "Random" : id == 30 && costume == 1 ? "Violet" : fighters[id];
        emit('C', base + unsigned(random ? 254 : id), readAt<U>(menu + 0x40),
             side ? "CharacterRight" : "CharacterLeft", text);
    }
    return result;
}
static void showStage(U menu, U context) {
    stage(menu, context);
    auto movie = readAt<U>(menu + 0x20);
    if (readAt<unsigned char>(menu + 0x21d)) {
        emit('G', base + 254, movie, "Stage", "Random");
        return;
    }
    // Follow the entry which just supplied the highlighted preview and name textures.
    U start = readAt<U>(menu + 0x28), end = readAt<U>(menu + 0x30);
    int i = readAt<int>(menu + 0x190);
    if (i < 0 || !start || end <= start || end - start > 1024 || U(i) >= (end - start) / 8)
        return;
    U entry = readAt<U>(start + i * 8);
    int id = readAt<int>(menu + 0x188);
    if (!entry || id != readAt<int>(entry + 8))
        return;
    const char* key = readAt<const char*>(entry + 0x48);
    U language = readAt<U>(base + 0x34ce9e0);
    if (!key || !language)
        return;
    auto text = ((const char* (*)(U, const char*))(base + 0x333d90))(language, key);
    if (text && *text)
        emit('G', base + id, movie, "Stage", text);
}
// This call site follows Start_PanelMove on the versus screen. Character
// select can still show Random, so never publish anything before this point.
// Textures use separate keys. Cache their labels while the movie is being
// prepared, then issue the event only when the title/panel becomes visible.
using Table = U (*)(U, const char*, int);
using StageKey = const char* (*)(U, unsigned char);
static Table lookup;
static StageKey stageId;
static char arena[160]{};
static const char* localized(const char* key) {
    U language = readAt<U>(base + 0x34ce9e0);
    if (!key || !language)
        return nullptr;
    return ((const char* (*)(U, const char*))(base + 0x333d90))(language, key);
}
// The final chapter cards use a separate movie task and a blank <#invsub>
// text field. Use the localized name only when that movie shows its card.
static int movieChapter(string_view clip) {
    if (clip == "CH13_00")
        return 13;
    if (clip == "CH14_00")
        return 14;
    if (clip == "CH15_00")
        return 15;
    return 0;
}
static void movieCard(U site, U player) {
    const auto active = movies::latest();
    int number = movieChapter(active.clip);
    if (!number || active.ms >= 8000 || GetTickCount64() - active.updated > 500)
        return;
    if (number == 15) {
        const auto text = localized("story_subtitle_016");
        string title = "Special Chapter. ";
        title += text && *text ? text : "Instant Carnage";
        emit('J', site, player, "TitleLabel", title.c_str());
        return;
    }
    auto label = localized(number == 13 ? "story_subtitle_014" : "story_subtitle_015");
    string line = "Chapter " + to_string(number) + ". ";
    line += label && *label ? label : number == 13 ? "Truth" : "The Purpose of Battle";
    emit('J', site, player, "TitleLabel", line.c_str());
}
static U chapterKey(U table, const char* name, int index) {
    auto entry = lookup(table, name, index);
    if (U(_ReturnAddress()) == base + 0x4f75b7 && entry) {
        auto key = readAt<const char*>(entry + 0x28);
        if (key && strncmp(key, "story_subtitle_", 15) == 0) {
            int raw = indexAfter(key, "story_subtitle_");
            if (raw >= 19 && raw <= 35) {
                char title[40];
                sprintf_s(title, "story_subtitle_%03d", raw - 18);
                const char* text = localized(title);
                if (text && *text) {
                    char line[512];
                    if (raw == 19)
                        sprintf_s(line, "Prologue. %.440s", text);
                    else if (raw == 35)
                        sprintf_s(line, "%.440s", text);
                    else
                        sprintf_s(line, "Chapter %d. %.440s", raw - 19, text);
                    emit('J', base + 0x4f75b7, 0, "TitleLabel", line);
                }
            }
        }
    }
    return entry;
}
static const char* arenaKey(U table, unsigned char id) {
    auto resource = stageId(table, id);
    if (U(_ReturnAddress()) == base + 0x4d567c) {
        arena[0] = 0;
        if (id != 255 && resource && *resource) {
            auto row = ((U(*)(U, unsigned char))(base + 0x32b860))(table, id);
            const char* label = row ? localized(readAt<const char*>(row + 0x28)) : nullptr;
            if (label)
                strncpy_s(arena, label, _TRUNCATE);
        }
    }
    return resource;
}
// The versus screen draws its commands with a row of glyph textures.
using Rage = void (*)(U, const char*, unsigned, unsigned);
static Rage rage;
static void command(U screen, const char* raw, unsigned slot, unsigned which) {
    if (slot < 2 && which < 2 && raw && *raw && readAt<unsigned char>(screen + 0x114 + slot * 200)) {
        unsigned side = slot ^ unsigned(readAt<unsigned char>(screen + 0x48) != 0);
        emit('R', base + 0x4d7290, readAt<U>(screen + 0x38),
             side ? (which ? "DriveR" : "ArtR") : (which ? "DriveL" : "ArtL"), raw);
    }
    rage(screen, raw, slot, which);
}
using Panel = void (*)(U);
static Panel showPanel;
static void matchup(U screen) {
    if (U(_ReturnAddress()) == base + 0x4d52e7) {
        unsigned flip = readAt<unsigned char>(screen + 0x48) ? 1 : 0;
        U owner = readAt<U>(screen + 0x38);
        int left = -1, right = -1;
        if (sample(screen + 0x110 + flip * 200, left) &&
            sample(screen + 0x110 + (1 - flip) * 200, right) && unsigned(left) < std::size(fighters) &&
            unsigned(right) < std::size(fighters)) {
            char line[288];
            sprintf_s(line, "%s versus %s%s%s", fighters[left], fighters[right], arena[0] ? ". " : "",
                      arena);
            arena[0] = 0;
            emit('V', base + 0x4d52e7, owner, "Matchup", line);
        }
    }
    showPanel(screen);
}
static bool attach() {
    return hook(0x4d7290, &command, &rage) && hook(0x329880, &chapterKey, &lookup) &&
           hook(0x32b8f0, &arenaKey, &stageId) && hook(0x4d3e70, &matchup, &showPanel) &&
           hook(0x4867c0, &showName, &original) && hook(0x52f060, &showStage, &stage);
}
} // namespace selectUI