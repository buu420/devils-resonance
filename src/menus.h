#pragma once
#include "menuaccess.h"
#include "panels.h"
#include "leaderboard.h"

struct Menus {
    Profile profile;
    Board board;
    ReplayView replay;
    ButtonCheck buttons;
    Wardrobe wardrobe;
    Collection gallery;
    enum Screen { None, Stats, Album, Editor, News, Rankings } current = None;
    string newsTitle, newsText, previous, money;
    map<int, bool> marks[2];
    U markOwner = 0;
    void leave(bool loading) {
        current = None;
        buttons = {};
        board = {};
        gallery = {};
        profile = {};
        // The model viewer strings are set up on character select. The next
        // load swaps in the stage, without resending the guide or portrait.
        Wardrobe next;
        if (loading) {
            std::swap(next.viewerActions, wardrobe.viewerActions);
            next.fighter = std::move(wardrobe.fighter);
            next.portrait = wardrobe.portrait;
        }
        wardrobe = std::move(next);
        replay = {};
        money.clear();
    }
    bool canReview() const {
        return (current == Stats && profile.readable()) || (current == Rankings && board.details);
    }
    string read(bool full = false) {
        string line;
        if (current == Stats)
            return full && profile.readable() ? profile.read(0, true) : profile.line();
        if (current == Rankings)
            return board.line();
        if (current == News)
            return joined("News", joined(newsTitle, newsText));
        if (current == Album)
            line = gallery.line();
        if (current == Editor)
            line = wardrobe.line();
        if (full && !line.empty() && !money.empty())
            line = joined(line, "Fight Money " + money);
        return line;
    }
    bool observe(const Event& e, string_view p, string& line, bool& trigger, const string& selection) {
        if ((p.starts_with("Menu_mc.MainMenu_mc.Main") && e.value == "Select") ||
            (p == "LOADING_ICON_mc" && e.value == "Loop")) {
            if (current != None || board.visible || buttons.test || !replay.controls.empty() ||
                replay.index >= 0 || !money.empty() || !wardrobe.fighter.empty())
                leave(p == "LOADING_ICON_mc");
        }
        if (p == "FightMoney_mc.DT_MONEY_NUM_mc") {
            money = clean(e.value);
            return true;
        }
        if (p.starts_with("News_mc")) {
            if (p.ends_with(".DT_News_L_Title_mc"))
                newsTitle = clean(e.value);
            if (p.ends_with(".DT_News_L_Body_mc"))
                newsText = clean(e.value);
            if (p == "News_mc" && e.value == "S-to-L") {
                previous = selection;
                current = News;
                trigger = true;
            } else if (p == "News_mc" && e.value == "L-to-S") {
                current = None;
                line = previous;
            } else if (current == News && p.ends_with(".DT_News_L_Body_mc"))
                trigger = true;
            return true;
        }
        if (board.observe(e, p, trigger)) {
            if (trigger)
                current = Rankings;
            return true;
        }
        if (buttons.observe(e, p, line) || replay.observe(e, p, line))
            return true;
        if (wardrobe.observe(e, p, trigger)) {
            if (trigger)
                current = Editor;
            return true;
        }
        if (profile.observe(e, p, trigger)) {
            if (trigger)
                current = Stats;
            return true;
        }
        if (gallery.observe(e, p, trigger)) {
            if (trigger)
                current = Album;
            return true;
        }
        return false;
    }
};
