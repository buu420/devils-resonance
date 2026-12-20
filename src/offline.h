#pragma once
// Offline interface state belongs to one reader. Text is staged until the game
// selects a visible row. In particular, undisplayed chapters and move hints
// can be filled in before Tekken actually shows their movie clip.
struct OfflineUI {
    Bowl bowl;
    string title, stageNumber, bonusName, bonus, rank;
    struct RageInfo {
        string art, drive, driveLabel;
        bool visible = false;
        string read() const {
            if (!visible)
                return {};
            string out;
            if (!art.empty())
                out = "Rage Art. " + art;
            if (!drive.empty())
                out = joined(out, joined(driveLabel, drive));
            return out;
        }
    } rage[2];
    U rageOwner = 0;
    string matchGuide;
    void clearRage() {
        rage[0] = {};
        rage[1] = {};
        rageOwner = 0;
        matchGuide.clear();
    }
    string rageHelp() const {
        string line;
        for (int i = 0; i < 2; ++i) {
            string row = rage[i].read();
            if (!row.empty())
                line = joined(line, joined(i ? "Right" : "Left", row));
        }
        return line;
    }
    map<int, pair<string, string>> breakdown;
    string resultText() const {
        string line;
        if (!bonus.empty())
            line = joined(bonusName, bonus + " G");
        for (auto& [i, row] : breakdown)
            if (!row.first.empty() && !row.second.empty())
                line = joined(line, row.first + " " + row.second + " G");
        return line;
    }
    U stageOwner = 0;
    bool showingResults = false;
    string difficulty, difficultyNote, storyText;
    bool opening = false, episode = false;
    int level = -1;
    struct Hint {
        string label;
        bool showing = false;
    };
    map<int, Hint> hints;
    U hintOwner = 0;
    string spokenHints;
    ULONGLONG hintDue = 0;
    string tutorial() const {
        string line;
        for (auto it = hints.rbegin(); it != hints.rend(); ++it)
            if (it->second.showing)
                line = joined(line, it->second.label);
        return line;
    }
    string takeHints(ULONGLONG now) {
        if (!hintDue || now < hintDue)
            return {};
        hintDue = 0;
        string current = tutorial();
        // A short mid-fight cutaway hides and restores every row. Preserve
        // the last spoken set until it changes or the entire guide closes.
        if (current.empty() || current == spokenHints)
            return {};
        // Only the bottom Rage Art hint changed. Keep the rest available through F7.
        const auto rageRow = hints.find(0);
        const string rageLabel = rageRow == hints.end() ? "Rage Art" : rageRow->second.label;
        if (rageRow != hints.end() && rageRow->second.showing &&
            rageLabel == "Right bumper by default. Rage Art") {
            spokenHints = current;
            return rageLabel;
        }
        if (!spokenHints.empty() && !rageLabel.empty() && current == joined(spokenHints, rageLabel)) {
            spokenHints = current;
            return rageLabel;
        }
        if (!current.empty() && !rageLabel.empty() && spokenHints == joined(current, rageLabel)) {
            spokenHints = current;
            return {};
        }
        bool release = current == "Assists" && !spokenHints.empty();
        spokenHints = current;
        if (release)
            return {};
        return current;
    }
    static string hint(const string& raw) {
        // The story guide uses an action tag, not a physical binding.
        // Lead with its default Xbox button, and identify it as the default.
        if (raw == "<#rageart>Rage Art")
            return "Right bumper by default. Rage Art";
        string c = clean(raw);
        for (auto [motion, repeat] :
             {pair{"left punch", "Left Punch"}, pair{"right punch", "Right Punch"},
              pair{"left kick", "Left Kick"}, pair{"right kick", "Right Kick"}}) {
            if (c == string(motion) + " " + repeat)
                return repeat;
        }
        if (c == "assists" || c == "assist Assists")
            return "Assists";
        return c;
    }
    bool guide(const Event& e, string_view p) {
        if ((p == "GuideArea_L_mc" || p == "GuideArea_R_mc") && (e.value == "Off" || e.value == "End") &&
            e.player == hintOwner) {
            hints.clear();
            spokenHints.clear();
            hintDue = 0;
            return true;
        }
        bool area = has(p, "GuideArea_L_mc.") || has(p, "GuideArea_R_mc.");
        if (!p.starts_with("Guide") || (!area && p.size() > 5 && !isdigit((unsigned char)p[5])))
            return false;
        int i = indexAfter(p, "Guide");
        if (p.ends_with(".DT_Guide_mc")) {
            i = indexAfter(p.substr(0, p.find(".GuideBase_mc")), "Guide");
        }
        if (i < 0 || i > 5)
            return false;
        if (hintOwner != e.player) {
            hints.clear();
            spokenHints.clear();
            hintOwner = e.player;
        }
        auto& item = hints[i];
        if (p.ends_with(".DT_Guide_mc")) {
            auto label = hint(e.value);
            if (label == item.label)
                return true;
            item.label = label;
        } else if (p.ends_with("Guide" + to_string(i))) {
            if (e.value == "Start" || e.value == "On")
                item.showing = true;
            else if (e.value == "End" || e.value == "Off")
                item.showing = false;
            else
                return false;
        } else
            return false;
        // Wait for a deliberate hold of Assist. A quick special move must
        // not restart speech on both the press and release.
        hintDue = e.when + (i == 0 ? 0
                            : item.label == "Assists" || item.label.find(" punch ") != string::npos ||
                                    item.label.find(" kick ") != string::npos
                                ? 420
                                : 95);
        if (i != 0 && tutorial().find(" punch ") != string::npos)
            hintDue = e.when + 420;
        return true;
    }
    struct Page {
        string name, cleared;
        bool isNew = false, done = false;
    };
    map<string, Page> pages;
    string selectedPage;
    ULONGLONG loadingSpecial{};
    bool chapter(const Event& e, string_view p, string& line) {
        auto at = p.find(".Photo_");
        if (at == p.npos)
            return false;
        auto dot = p.find('.', at + 1);
        string key(p.substr(0, dot));
        Page& page = pages[key];
        if (dot == p.npos) {
            if (e.value == "Off") {
                page = {};
                return true;
            }
            if (e.value == "Decide" && key == selectedPage && p.starts_with("MainStory") &&
                page.name == "Special Chapter")
                loadingSpecial = e.when;
            if (e.value != "Select" && e.value != "Normal_Select")
                return true;
            selectedPage = key;
        } else if (p.ends_with("DT_CHAPTER_mc"))
            page.name = clean(e.value);
        else if (p.ends_with("Icon_New_mc")) {
            page.isNew = e.value == "On";
            if (!page.isNew)
                return true;
        } else if (p.ends_with("Clear_mc"))
            page.done = e.value == "On";
        else if (p.ends_with("DT_CLEAR_mc"))
            page.cleared = clean(e.value);
        else
            return true;
        if (key == selectedPage && !page.name.empty()) {
            line = joined(p.starts_with("MainStory") ? "Main story" : "Character episode", page.name);
            if (page.isNew)
                line = joined(line, "New");
            if (page.done)
                line = joined(line, page.cleared.empty() ? "Cleared" : page.cleared);
        }
        return true;
    }
    // Return true if this event belongs to the current offline page.
    bool observe(const Event& e, string_view p, string& line) {
        bool text = e.type == 'T' || e.type == 'H';
        if (bowl.observe(e, p, line))
            return true;
        if (p == "CreditsStart") {
            line = e.value;
            return true;
        }
        if (p == "TitleLabel") {
            title = e.value;
            return true;
        }
        if (p == "ChapterTitle_mc" && e.value == "Start" && !title.empty()) {
            line = title;
            title.clear();
            return true;
        }
        if (e.type == 'R') {
            if (e.player != rageOwner) {
                clearRage();
                rageOwner = e.player;
            }
            auto& row = rage[p.ends_with("R")];
            if (p.starts_with("Drive"))
                row.drive = clean(e.value);
            else
                row.art = clean(e.value);
            return true;
        }
        if (e.site == 0x4d4468 && p.starts_with("Makuai_mc.Rage_") && e.player == rageOwner) {
            auto& row = rage[has(p, "Rage_R_mc")];
            row.visible = true;
            row.driveLabel = e.value == "SuperCombo"         ? "Super Combo"
                             : e.value == "BloodyDrive"      ? "Bloody Drive"
                             : e.value == "SuperSpecialMove" ? "Super Special Move"
                                                             : "Rage Drive";
        }
        // PlayerInfo may be hidden independently of the command strip in Practice.
        // The glyph builder and the visible Rageattack row gate the commands.
        if (p == "Makuai_mc.StageNumber_mc") {
            if (e.value == "Off" || stageOwner != e.player)
                stageNumber.clear();
            stageOwner = e.player;
        }
        if (p.ends_with(".DT_StageNumber_mc") && p.starts_with("Makuai_mc.")) {
            stageOwner = e.player;
            stageNumber = clean(e.value);
        }
        if (p == "Matchup") {
            line = joined(stageOwner == e.player ? stageNumber : "", e.value);
            matchGuide = e.player == rageOwner ? rageHelp() : "";
            stageNumber.clear();
            return true;
        }
        if (p.starts_with("RNK_M_") && has(p, ".DT_Status_") && text) {
            string v = clean(e.value);
            if (!v.empty())
                line = joined(has(p, "_R_mc") ? "Right" : "Left", v);
            return true;
        }
        if (p == "Continue_mc" && e.value.starts_with("Continue_")) {
            int n = indexAfter(e.value, "Continue_");
            if (n >= 0 && n <= 9)
                line = (n == 9 ? "Continue? " : "") + to_string(n);
            return true;
        }
        if (e.type == 'I' && e.value == "2" && e.site >= 0x4b8c20 && e.site < 0x4b8e30) {
            if (p == "YouWin_mc")
                line = "You win";
            if (p == "YouLose_mc")
                line = "You lose";
            if (p == "Draw_mc")
                line = "Draw";
            if (!line.empty())
                return true;
        }
        if (p == "RankGauge_mc.Point_mc.DT_Point_mc") {
            rank = clean(e.value);
            return true;
        }
        if (p == "RankGauge_mc.Point_mc" && e.value == "Start" && !rank.empty()) {
            line = rank + " rank points";
            rank.clear();
            return true;
        }
        if (p == "RankGauge_mc" && (e.value == "Promotion" || e.value == "Demotion")) {
            line = e.value;
            return true;
        }
        if (p.starts_with("Result_mc.FightMoney_mc.")) {
            int n = indexAfter(p, ".Detail");
            if (n >= 0) {
                if (p.ends_with("DT_DetailTitle_mc"))
                    breakdown[n].first = clean(e.value);
                if (p.ends_with("DT_DetailValue_mc"))
                    breakdown[n].second = clean(e.value);
            }
            if (p.ends_with("DT_TotalTitle_mc"))
                bonusName = clean(e.value);
            if (p.ends_with("DT_TotalValue_mc")) {
                auto value = clean(e.value);
                if (value != bonus) {
                    bonus = value;
                    if (showingResults && !value.empty())
                        line = resultText();
                }
            }
            return true;
        }
        if (p == "Result_mc") {
            if (e.value == "Start") {
                showingResults = true;
                line = resultText();
            }
            if (e.value == "End" || e.value == "Off") {
                showingResults = false;
                breakdown.clear();
                bonus.clear();
                bonusName.clear();
            }
            return true;
        }
        if (p == "PrologueText_mc")
            episode = e.value == "Start";
        if (p == "Skip_mc" && e.value == "Start" && episode) {
            line = "Menu button. Begin battle";
            episode = false;
            return true;
        }
        if (p.starts_with("StoryMode_Option_mc")) {
            if (text && p.ends_with(".DT_TITLE_mc"))
                difficulty = clean(e.value);
            if (text && p.ends_with(".DT_HELP_SUB_mc"))
                difficultyNote = clean(e.value);
            if (p == "StoryMode_Option_mc" && e.value == "Start") {
                opening = true;
                level = -1;
            }
            if (e.value == "Select" && has(p, ".Row_"))
                level = indexAfter(p, ".Row_");
            if (level >= 1 && level <= 4 && text && p.ends_with(".DT_Help_mc")) {
                static const char* stars[] = {"1 star", "3 stars", "5 stars", "10 stars"};
                line = joined(stars[level - 1], clean(e.value));
                if (opening) {
                    line = joined(joined(difficulty, line), difficultyNote);
                    opening = false;
                }
            }
            return true;
        }
        if (p.starts_with("MainStory_mc.") || p.starts_with("CharaEpisode_mc."))
            return chapter(e, p, line);
        if (guide(e, p))
            return true;
        if (text && (p == "DT_Story_mc" || p == "Caption_mc.DT_Caption_mc")) {
            string v = readableCaption(clean(e.value));
            if (storyText != v)
                line = v;
            storyText = v;

            return true;
        }
        return false;
    }
};
