#pragma once
// Several pages are prefilled behind the current one. Only Start, Change and
// the destination of Slide select a page. The clock never causes speech.
struct Profile {
    struct Stat {
        string name, value;
    };
    map<int, Stat> fields[7];
    string person, title[7] = {"Offline", "Online",        "Play stats",   "Stage win rate",
                               "Offline", "Online 1 of 2", "Online 2 of 2"};
    struct Ranking {
        string number, name, wins, rate, usage, rank;
    } ranks[2][11];
    int page = -1, row = 0, selected = -1, online = 0, sort = -1;
    string order[2], sortNames[4], modes[2] = {"Offline ranking", "Online ranking"};
    struct Portrait {
        string name, status;
    } grid[64];
    bool origin = false, gridOpen = false;
    double x0 = 0, y0 = 0;
    int icon = 0;
    string license;
    bool active() const {
        return page >= 0 || gridOpen || selected >= 0 || sort >= 0 || !license.empty();
    }
    bool readable() const { return !gridOpen && page >= 0 && page < 7; }
    string read(int delta = 0, bool full = false) {
        if (!readable())
            return {};
        vector<string> lines;
        for (auto& [n, v] : fields[page]) {
            if (!v.name.empty() && !v.value.empty())
                lines.push_back(joined(v.name, v.value));
        }
        if (lines.empty())
            return {};
        int count = int(lines.size());
        row = (row + count + delta) % count;
        if (delta)
            return joined(to_string(row + 1) + " of " + to_string(count), lines[row]);
        auto line = joined(page >= 4 ? joined("Character information", person) : "Player information",
                           title[page]);
        if (full) {
            for (auto& v : lines)
                line = joined(line, v);
            return line;
        }
        return joined(joined(line, lines[row]), "F1 and F2 review rows. F8 reads the page");
    }
    string line() {
        if (gridOpen) {
            if (unsigned(icon) >= size(grid))
                return {};
            return joined("Change character", joined(grid[icon].name, grid[icon].status));
        }
        if (sort >= 0)
            return joined("Sort order", sortNames[sort]);
        if (selected >= 0) {
            auto& v = ranks[online][selected];
            auto s = joined(modes[online], joined(v.number, v.name));
            s = joined(s, v.rank);
            if (!order[online].empty())
                s = joined(s, "Sorted by " + order[online]);
            return joined(s, joined(v.wins, joined("Win rate " + v.rate, "Usage rate " + v.usage)));
        }
        if (!license.empty())
            return joined("Copyright", license);
        return read();
    }
    bool observe(const Event& e, string_view p, bool& trigger) {
        auto& v = e.value;
        if (p.ends_with(".License_mc.DT_License_mc")) {
            string body = v;
            replaceAll(body, "=", "");
            license = clean(body);
            trigger = true;
            return true;
        }
        if (p == "Character_Select_mc") {
            gridOpen = v == "Start";
            origin = false;
            icon = 1;
            trigger = true;
            if (gridOpen)
                for (auto& f : grid)
                    f = {};
            return true;
        }
        if (p.starts_with("Character_Select_mc.") && gridOpen) {
            int n = indexAfter(p, "Icon_Chara_");
            if (unsigned(n) < size(grid)) {
                if (p.ends_with(".DT_CH_NAME_mc"))
                    grid[n].name = clean(v);
                if (p.ends_with(".Icon_State_mc"))
                    grid[n].status = v == "Off" ? "" : clean(v);
            }
            if (p == "Character_Select_mc.Cursor_mc" && e.type == 'Z') {
                double x, y;
                if (sscanf_s(v.c_str(), "%lf %lf", &x, &y) == 2) {
                    if (!origin) {
                        x0 = x;
                        y0 = y;
                        origin = true;
                    }
                    // The portrait grid is nine columns, spaced 152 by 104 in movie units.
                    int col = int(lround((x - x0) / 152)), r = int(lround((y - y0) / 104));
                    if (unsigned(col) < 9 && unsigned(r) < 7) {
                        icon = 1 + col + 9 * r;
                        trigger = true;
                    }
                }
            }
            return true;
        }
        if (p == "RankingBadge") {
            if (selected >= 0)
                ranks[online][selected].rank = clean(v);
            return true;
        }
        if (p == "CHRank_mc") {
            if (v == "End") {
                selected = sort = -1;
            } else if (v == "Change" || v == "Start")
                page = sort = -1;
            return true;
        }
        if (p.starts_with("CHRank_mc.CHRank_")) {
            int side = has(p, "_ONLINE_");
            int n = indexAfter(p, ".Line");
            if (unsigned(n) < 4) {
                if (p.ends_with("DT_OptionValue_Line_mc"))
                    sortNames[n] = clean(v);
                if (v == "Select") {
                    sort = n;
                    trigger = true;
                }
            }
            if (p.ends_with(".DT_MODE_mc"))
                modes[side] = clean(v);
            if (p.ends_with(".DT_OptionValue_mc"))
                order[side] = clean(v);
            if (has(p, ".OptionMenu") && v == "End") {
                sort = -1;
                trigger = true;
            }
            int i = indexAfter(p, ".Panel");
            if (i < 0 && p.ends_with(".PanelRankBase_mc"))
                i = indexAfter(p.substr(0, p.rfind('.')), ".Panel");
            if (unsigned(i) < 11) {
                auto& r = ranks[side][i];
                if (p.ends_with(".DT_Rank_mc"))
                    r.number = clean(v);
                if (p.ends_with(".DT_CH_NAME_M_mc"))
                    r.name = clean(v);
                if (p.ends_with(".DT_WinsNum_mc")) {
                    r.wins = clean(v);
                    replaceAll(r.wins, " W", " wins");
                }
                if (p.ends_with(".DT_WinsPercent_mc"))
                    r.rate = clean(v);
                if (p.ends_with(".DT_UseRate_mc"))
                    r.usage = clean(v);
                if (p.ends_with(".PanelRankBase_mc") && v.starts_with("Panel_")) {
                    selected = i;
                    online = side;
                    page = -1;
                    trigger = true;
                }
            }
            return true;
        }
        if (p == "PLPro_mc" || p == "CHPro_mc") {
            bool ch = p == "CHPro_mc";
            if (v == "End") {
                page = -1;
                return true;
            }
            if (v == "Start" || v == "Change") {
                if (ch)
                    page = 4;
                else if (page < 0)
                    page = 0;
            } else if (has(v, "toPS1"))
                page = 2;
            else if (has(v, "toPS2"))
                page = 3;
            else if (has(v, "toOFF"))
                page = ch ? 4 : 0;
            else if (has(v, "toON2"))
                page = 6;
            else if (has(v, "toON"))
                page = ch ? 5 : 1;
            else
                return true;
            row = 0;
            selected = sort = -1;
            trigger = true;
            return true;
        }
        if (!p.starts_with("PLPro_mc.") && !p.starts_with("CHPro_mc."))
            return false;
        int target = p.starts_with("CHPro_mc.") ? (has(p, "ONLINE2")   ? 6
                                                   : has(p, "ONLINE1") ? 5
                                                                       : 4)
                     : has(p, "PlayingStats2")  ? 3
                     : has(p, "PlayingStats1")  ? 2
                     : has(p, "ONLINE")         ? 1
                                                : 0;
        if (v == "On" && (e.site == 0x521fdf || e.site == 0x522004 ||
                          (e.site == 0x51b09e || e.site == 0x51b0b5 || e.site == 0x51b0dd)))
            page = target;
        if (p.ends_with(".DT_StatsTitle_mc") || (target < 2 && has(p, ".DT_LineBase_")))
            title[target] = clean(v);
        if (has(p, ".DT_CH_NAME")) {
            if (person != v && page >= 4 && !gridOpen) {
                trigger = true;
                row = 0;
            }
            person = clean(v);
        }
        auto cut = p.find(".Panel");
        if (cut == p.npos)
            return true;
        auto panel = p.substr(cut + 1, p.find('.', cut + 1) - (cut + 1));
        int i = panel == "PanelAllStats_mc" ? 0
                                            : indexAfter(panel, target == 2   ? "PanelStats"
                                                                : target == 3 ? "PanelStage"
                                                                              : "Panel");
        if (unsigned(i) > 40)
            return true;
        auto& stat = fields[target][i];
        if (has(p, "DT_PanelTitle") || has(p, "DT_AllStats"))
            stat.name = clean(v);
        if (has(p, "DT_PanelValue") || p.ends_with(".StatsRank_mc")) {
            stat.value = clean(v);
            replaceAll(stat.value, "(s)", "s");
            replaceAll(stat.value, " / ", " out of ");
        }
        if (target == 3 && v == "Off" && p.ends_with(panel))
            stat.value.clear();
        return true;
    }
};