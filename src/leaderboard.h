#pragma once
// These calls are used by the leaderboard to paint portraits and rank badges.
// Do not retain the account record or read names from network data. Use the
// game's displayed name field, including its replacement text for hidden names.
namespace leaderboard {
static const char* rankLabel(unsigned id) {
    U table = readAt<U>(base + 0x34ce948);
    if (!table || id >= 47)
        return "";
    auto key = ((const char* (*)(U, unsigned))(base + 0x329f00))(table, id);
    auto label = selectUI::localized(key);
    return label ? label : "";
}
static const char* name(unsigned id) {
    return id < size(selectUI::fighters) ? selectUI::fighters[id] : "";
}
template <bool badge> static void (*draw)(U, int, unsigned);
template <bool badge> static void item(U view, int panel, unsigned id) {
    draw<badge>(view, panel, id);
    if (unsigned(panel) >= 13)
        return;
    auto table = badge ? view + 0x70 : view + 0x88;
    auto start = readAt<U>(table), end = readAt<U>(table + 8);
    auto label =
        start && end > start && id < (end - start) / 8 ? (badge ? rankLabel(id) : name(id)) : "";
    char path[80];
    sprintf_s(path, "ListArea_mc.List_mc.Panel%d.%s", panel, badge ? "Badge" : "Portrait");
    emit('Z', base + (badge ? 0x4db770 : 0x4db3b0), readAt<U>(view + 0x20), path, label);
}
static void (*showDetails)(U, U, char);
static void details(U view, U row, char kind) {
    showDetails(view, row, kind);
    if (!row || kind)
        return;
    U movie = readAt<U>(view + 0x20);
    emit('Z', base + 0x4dd6a0, movie, "Stats_mc.Character", name(readAt<unsigned char>(row + 0xa5)));
    emit('Z', base + 0x4dd6a0, movie, "Stats_mc.Rank", rankLabel(readAt<unsigned char>(row + 0xa4)));
    emit('Z', base + 0x4dd6a0, movie, "Stats_mc.HighestCharacter",
         name(readAt<unsigned char>(row + 0xa7)));
    emit('Z', base + 0x4dd6a0, movie, "Stats_mc.HighestRank",
         rankLabel(readAt<unsigned char>(row + 0xa6)));
}
// The character ranking page uses a texture from the same row as Character
// Information. Resolve just the selected row's displayed rank.
static void (*profileTable)(U, unsigned, U, int, int);
static void ranking(U view, unsigned index, U scroll, int motion, int previous) {
    profileTable(view, index, scroll, motion, previous);
    U start = readAt<U>(view + 0x48), end = readAt<U>(view + 0x50);
    unsigned side = readAt<unsigned>(view + 0x130);
    if (!start || end <= start || index > 62 || index >= (end - start) / 8 || side > 1)
        return;
    U entry = readAt<U>(start + index * 8);
    if (entry)
        emit('Z', base + 0x51e8a0, readAt<U>(view + 0x20), "RankingBadge",
             rankLabel(readAt<unsigned>(entry + 0x10 + 4 * side)));
}
static bool attach() {
    return hook(0x4db770, &item<true>, &draw<true>) && hook(0x4db3b0, &item<false>, &draw<false>) &&
           hook(0x4dd6a0, &details, &showDetails) && hook(0x51e8a0, &ranking, &profileTable);
}
} // namespace leaderboard
struct Board {
    struct Record {
        string number, name, score, rank, portrait;
        bool operator==(const Record&) const = default;
    };
    Record rows[13], announced;
    string titles[12], values[12], results[10], player, fighter, highest, category, filter, scope;
    string portraits[64];
    int selected = -1, icon = -1, detailRow = 0;
    bool details = false, visible = false, gridOpen = false, changingFilter = false;
    string resultsLine() const {
        // Icons run from 9 on the left to 0 on the right. Group identical runs
        // explicitly so that a pair of wins cannot disappear as duplicate text.
        string text;
        for (int j = 9; j >= 0;) {
            const auto& result = results[j];
            int first = j--;
            while (j >= 0 && results[j] == result)
                --j;
            if (result.empty())
                continue;
            const int count = first - j;
            if (count == 1)
                text = joined(text, result);
            else
                text = joined(text, to_string(count) + " " + result + (result == "Loss" ? "es" : "s"));
        }
        return text;
    }
    string read(int delta = 0) {
        vector<string> lines;
        for (int i = 1; i < 12; ++i) {
            string v = values[i];
            if (i == 2)
                v = resultsLine();
            if (i == 5)
                v = joined(highest, v);
            if (!v.empty())
                lines.push_back(joined(titles[i], v));
        }
        int count = int(lines.size());
        if (delta && count) {
            detailRow = (detailRow + count + delta) % count;
            return joined(to_string(detailRow + 1) + " of " + to_string(count), lines[detailRow]);
        }
        string out = joined("Details", joined(player, fighter));
        for (const auto& v : lines)
            out = joined(out, v);
        return out;
    }
    string line() {
        if (gridOpen && unsigned(icon) < size(portraits))
            return joined("Change character", portraits[icon]);
        if (changingFilter || !visible || unsigned(selected) >= size(rows))
            return {};
        if (details)
            return read();
        auto& r = rows[selected];
        if (r.number.empty() && r.name.empty())
            return {};
        auto top = joined(category, joined(filter, scope));
        auto line = joined("Position " + r.number, r.name);
        if (_stricmp(filter.c_str(), r.portrait.c_str()) != 0)
            line = joined(line, r.portrait);
        return joined(top, joined(line, category == "Rank" ? r.rank : r.score));
    }
    bool observe(const Event& e, string_view p, bool& trigger) {
        auto& v = e.value;
        if (p == "ListArea_mc.List_mc.OptionMenu_mc.OptionName_mc") {
            category = clean(v);
            changingFilter = false;
            selected = -1;
            visible = true;
            details = false;
            return true;
        }
        if (p.starts_with("Stats_mc.")) {
            int i = indexAfter(p, ".DT_MENU_"), j = indexAfter(p, ".DT_VALUE_"),
                k = indexAfter(p, ".Icon_");
            if (unsigned(i) < 12)
                titles[i] = clean(v);
            if (unsigned(j) < 12)
                values[j] = clean(v);
            if (unsigned(k) < 10)
                results[k] = v == "Win" ? "Win" : v == "Lose" ? "Loss" : v == "Draw" ? "Draw" : "";
            if (p.ends_with(".DT_PL_NAME_mc")) {
                player = clean(v);
                highest.clear();
                fighter.clear();
                values[3].clear();
                values[5].clear();
            }
            if (p == "Stats_mc.Character")
                fighter = clean(v);
            if (p == "Stats_mc.Rank")
                values[3] = clean(v);
            if (p == "Stats_mc.HighestCharacter")
                highest = clean(v);
            if (p == "Stats_mc.HighestRank")
                values[5] = clean(v);
            return true;
        }
        if (!visible)
            return false;
        // Unlike the Player Information grid, this movie prepares all names
        // and positions the cursor on the current filter BEFORE starting.
        if (p.starts_with("Character_Select_mc.")) {
            int i = indexAfter(p, "Icon_Chara_");
            if (unsigned(i) < size(portraits) && p.ends_with(".DT_CH_NAME_mc"))
                portraits[i] = clean(v);
            if (p == "Character_Select_mc.Cursor_mc" && e.type == 'Z') {
                double x, y;
                if (sscanf_s(v.c_str(), "%lf %lf", &x, &y) == 2) {
                    int col = int(lround((x + 922) / 152)), row = int(lround((y + 330) / 104));
                    if (unsigned(col) < 9 && unsigned(row) < 7) {
                        icon = 1 + col + 9 * row;
                        trigger = gridOpen;
                    }
                }
            }
            return true;
        }
        if (p == "Character_Select_mc") {
            gridOpen = v == "Start";
            trigger = true;
            return true;
        }
        if (p == "Stats_mc") {
            details = v == "Start";
            detailRow = 0;
            trigger = true;
            return true;
        }
        if (p.starts_with("ListArea_mc.List_mc.OptionMenu_mc.")) {
            if (p.ends_with(".DT_CharaName_mc")) {
                // Confirm updates the heading while the previous results are
                // still visible. Cancel leaves it untouched and restores focus.
                if (gridOpen)
                    changingFilter = true;
                filter = clean(v);
            }
            if (p.ends_with(".All_mc"))
                scope = v == "Friends" ? "" : "Friends";
            return true;
        }
        if (!p.starts_with("ListArea_mc.List_mc.Panel"))
            return false;
        int n = indexAfter(p, ".Panel");
        if (unsigned(n) >= size(rows))
            return true;
        auto& r = rows[n];
        if (p.ends_with(".DT_Ranking_mc"))
            r.number = clean(v);
        if (p.ends_with(".DT_PL_NAME_mc"))
            r.name = clean(v);
        if (p.ends_with(".DT_Point_mc"))
            r.score = clean(v);
        if (p.ends_with(".Portrait"))
            r.portrait = clean(v);
        if (p.ends_with(".Badge"))
            r.rank = clean(v);
        // The focused clip can stay in place as the rows scroll beneath it.
        // Tekken replays Select1 every frame, including when nothing changed.
        if (e.site == 0x4db364 && v == "Select1" && !details && !gridOpen &&
            (selected != n || announced != r)) {
            selected = n;
            announced = r;
            trigger = !line().empty();
        }
        return true;
    }
};
