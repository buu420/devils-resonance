#pragma once

// Practice's Simple Select has two menus and two ten-row views of the roster.
// The left panel is Player 1 even when that player starts on the right.
struct SimpleSelect {
    struct Panel {
        string title, labels[5], values[3], names[10];
        int item = -1, cursor = -1;
    } panel[2];
    U owner = 0;
    int focus = -1;
    bool visible = false, roster = false, confirmed = false;

    enum Change { Unrelated, Quiet, Focus, Value, Hide, Commit };
    bool active() const { return visible && focus >= 0; }
    string read(bool brief = false) const {
        if (!active())
            return {};
        if (confirmed)
            return "Confirmed";
        auto& side = panel[focus];
        if (roster) {
            if (side.cursor < 0 || side.names[side.cursor].empty())
                return {};
            auto& name = side.names[side.cursor];
            return brief ? name : joined(joined(side.title, "Character list"), name);
        }
        int item = side.item;
        if (item < 0 || side.labels[item].empty())
            return {};
        auto line = joined(side.title, side.labels[item]);
        if (item < 3)
            return brief ? side.values[item] : joined(line, side.values[item]);
        if (item == (focus ? 3 : 4))
            for (auto& value : side.values)
                line = joined(line, value);
        return line;
    }

    Change observe(const Event& e, string_view p) {
        // Ignore the two template highlights. The real cursor follows the labels,
        // and both lists are populated before either one has been opened.
        if (e.site == 0x47b6ff && p == "Menu_L_mc.Menu_mc.Panel0" && e.value == "Select") {
            *this = {};
            owner = e.player;
            return Quiet;
        }
        if (!owner || e.player != owner)
            return Unrelated;
        if (p.empty() && e.value == "End" && (e.site == 0x478850 || e.site == 0x477e73)) {
            *this = {};
            return Hide;
        }
        if (p == "Menu_L_mc" && e.value == "Start") {
            visible = true;
            return Focus;
        }
        bool list = p.starts_with("List_L_mc") || p.starts_with("List_R_mc");
        if (!list && !p.starts_with("Menu_L_mc") && !p.starts_with("Menu_R_mc"))
            return Unrelated;
        int index = p[5] == 'R';
        auto& side = panel[index];
        if (confirmed)
            return Quiet;
        if (list && p.size() == 9) {
            if (e.value == "On" && focus == index && !roster) {
                roster = true;
                return visible ? Focus : Quiet;
            }
            if (e.value == "Off" && focus == index && roster) {
                roster = false;
                return visible ? Focus : Quiet;
            }
            return Quiet;
        }
        bool text = e.type == 'T' || e.type == 'H';
        if (!list && text && p.ends_with(".Menu_mc.Title_mc.DT_Title_mc")) {
            side.title = clean(e.value);
            return Quiet;
        }
        if (!p.substr(9).starts_with(list ? ".List_mc.Panel" : ".Menu_mc.Panel"))
            return Quiet;
        int n = indexAfter(p, ".Panel");
        if (n < 0 || n >= (list ? 10 : 5))
            return Quiet;
        bool current = visible && focus == index && roster == list;
        if (e.type == 'P' && p.back() == '0' + n) {
            if (e.value == "Select") {
                if (list) {
                    side.cursor = n;
                    return current ? Value : Quiet;
                }
                if (e.site == 0x47b716)
                    return Quiet;
                focus = index;
                side.item = n;
                roster = false;
                return visible ? Focus : Quiet;
            }
            if (!list && current && n == side.item && e.value == "Decide") {
                if (e.site == 0x47a770) { // Controller Setup owns speech until it hands focus back.
                    focus = -1;
                    return Hide;
                }
                if (e.site == 0x47a25d && index == 1 && n == 3) {
                    confirmed = true;
                    return Commit;
                }
            }
        }
        if (!text)
            return Quiet;
        // Tekken writes the active character every frame. Only a changed value
        // under the current cursor can speak, including a scroll at either edge.
        if (list && p.ends_with(".CharName_mc.DT_CharName_mc")) {
            if (side.names[n] != e.value) {
                side.names[n] = clean(e.value);
                if (current && n == side.cursor)
                    return Value;
            }
        } else if (!list && n < 3 && p.ends_with(".OptionValue_mc.DT_OptionValue_mc")) {
            if (side.values[n] != e.value) {
                side.values[n] = clean(e.value);
                if (current && n == side.item)
                    return Value;
            }
        } else if (!list && (p.ends_with(".OptionName_mc.DT_OptionName_mc") ||
                             p.ends_with(".Command_mc.DT_Command_mc"))) {
            side.labels[n] = clean(e.value);
            if (current && n == side.item)
                return Focus;
        }
        return Quiet;
    }
};
