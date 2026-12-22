#pragma once
#include "simple_select.h"
struct Practice {
    SimpleSelect simple;
    bool replacingFighters = false;
    struct Panel {
        bool visible = false;
        U owner = 0;
        map<string, string> fields;
        map<string, bool> active;
        string read() const {
            string line;
            if (!visible)
                return {};
            for (auto label : {"TotalDamage", "MaxComboDamage", "Damage", "HitCombo", "ComboDamage",
                               "CleanHit", "CounterHit", "WallHit", "Punish"}) {
                auto item = fields.find(label);
                auto on = active.find(label);
                if (item != fields.end() && on != active.end() && on->second)
                    line = joined(line, item->second);
            }
            return line;
        }
    } panel[2];
    bool moves = false;
    string title[2], level[2], move;
    int button = 0;
    void clear() { *this = Practice{}; }
    string read(int seat) const {
        auto line = panel[seat].read();
        if (line.empty())
            line = panel[1 - seat].read();
        return line;
    }
    bool observe(const Event& e, string_view p, string& line) {
        if (p.starts_with("AttackData_L_mc") || p.starts_with("AttackData_R_mc")) {
            auto& side = panel[p.starts_with("AttackData_R_mc")];
            if (e.player != side.owner) {
                side = {};
                side.owner = e.player;
            }
            auto pos = p.find('.');
            if (pos == p.npos) {
                if (e.value == "On" || e.value == "Off")
                    side.visible = e.value == "On";
                return true;
            }
            p.remove_prefix(pos + 1);
            string label(p.substr(0, p.find('_')));
            if (p.find('.') == p.npos && (e.value == "On" || e.value == "Off"))
                side.active[label] = e.value == "On";
            if (has(p, ".Message_Base_mc.DT_") && (e.type == 'H' || e.type == 'T'))
                side.fields[label] = clean(e.value);
            return true;
        }
        if (p == "CommandList_mc" && e.value == "Start" && e.site == 0x5164e8) {
            moves = false;
            move.clear();
            return true;
        }
        if (p == "TrainingMove") {
            move = clean(e.value);
            if (moves)
                line = move;
            return true;
        }
        if (p.starts_with("CommandList_mc.ButtonArea_mc.Button_")) {
            int i = indexAfter(p, ".Button_") - 1;
            if (i < 0 || i > 1)
                return true;
            if (p.ends_with("DT_PRACTICE_START_1_mc"))
                title[i] = clean(e.value);
            if (p.ends_with("DT_PRACTICE_START_2_mc"))
                level[i] = clean(e.value);
            if (e.value == "SelectedState") {
                button = i;
                if (!moves)
                    line = joined(title[i], level[i]);
            }
            return true;
        }
        if (e.site == 0x518cf9 && e.value == "Select") {
            moves = p == "CommandList_mc.Cursor_mc";
            line = moves ? move : joined(title[button], level[button]);
            return true;
        }
        return false;
    }
};
