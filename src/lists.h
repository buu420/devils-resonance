#pragma once
#include <bitset>
// Read existing menu fields for the highlighted row only. Lists often draw up to
// thirteen off-focus values before moving the cursor, sometimes on the next frame.
struct Lists {
    struct Item {
        string name, value, percent;
        bool locked = false;
        bitset<10> lit;
    };
    enum Screen {
        None,
        Options,
        Practice,
        Sub,
        Side,
        Controller1,
        Controller2,
        CostumeL,
        CostumeR,
        Count
    };
    map<int, Item> items[Count];
    U owner = 0;
    Screen active = None;
    int selected = -1;
    string title, sideName[2], device;
    static string binding(int slot) {
        static const char* names[] = {"",
                                      "D pad up",
                                      "D pad down",
                                      "D pad left",
                                      "D pad right",
                                      "A",
                                      "B",
                                      "X",
                                      "Y",
                                      "Menu",
                                      "View",
                                      "Left bumper",
                                      "Right bumper",
                                      "Left trigger",
                                      "Right trigger",
                                      "Left stick up",
                                      "Left stick down",
                                      "Left stick left",
                                      "Left stick right",
                                      "Right stick up",
                                      "Right stick down",
                                      "Right stick left",
                                      "Right stick right",
                                      "Left stick click",
                                      "Right stick click"};
        return unsigned(slot) < size(names) ? names[slot] : "";
    }
    int controllerRows[2]{40, 40};
    string line() const {
        if (selected < 0 || active == None)
            return {};
        if (active == Side)
            return joined(title, sideName[selected]);
        const auto& list = items[active];
        auto i = list.find(selected);
        if (i == list.end())
            return {};
        auto& r = i->second;
        string out = joined(r.name, joined(r.value, r.percent));
        if (active == Controller1 || active == Controller2)
            out = !device.empty() && active == Controller2
                      ? joined(device, joined(binding(selected), out))
                      : joined(active == Controller1 ? "Player one" : "Player two", out);
        if (active == CostumeL || active == CostumeR)
            out = joined("Costume", out.empty() ? "Slot " + to_string(selected + 1) : out);
        if (r.locked)
            out = joined(out, "Locked");
        return out;
    }
    void clear() { *this = Lists{}; }
    bool observe(const Event& e, string_view p) {
        const bool text = e.type == 'T' || e.type == 'H';
        const bool option =
            p.starts_with("ListArea_mc.List1_mc.") || p.starts_with("ListArea_mc.List2_mc.");
        const bool main = p.starts_with("MainMenu_mc.Menu_mc.Row_");
        const bool sub = p.starts_with("SubMenu_mc.Menu_mc.Row_");
        const bool side =
            p.starts_with("Main_mc.PlaySide_") || p == "Message_mc.DT_Message_mc" ||
            (p == "Main_mc" && (e.value.starts_with("Select_L") || e.value.starts_with("Select_R")));
        const bool player1 = p.starts_with("ListArea1_mc.List1_mc.Panel");
        const bool player2 = p.starts_with("ListArea2_mc.List2_mc.Panel");
        if (text && p == "ListArea2_mc.List2_mc.WinBase_mc.DT_ButtonGroup_mc") {
            clear();
            owner = e.player;
            device = clean(e.value);
            return false;
        }
        if (p.ends_with("Panel_ControllerType_mc.DT_ControllerType_mc"))
            device.clear();
        const bool slot =
            p.starts_with("SlotSelect_mc.SlotSelect_") && has(p, ".SlotSelectPanels_mc.Slot_");
        // Dismissing a confirmation restores focus without another Panel Select.
        if (p == "ListArea_mc" && e.value == "Start_Window")
            return e.player == owner && active == Options && selected >= 0 && !line().empty();
        if (e.value == "Start" && (p == "ListArea1_mc" || p == "ListArea2_mc") && owner == e.player) {
            bool second = p == "ListArea2_mc";
            active = second ? Controller2 : Controller1;
            selected = controllerRows[second];
            return true;
        }
        if (!option && !main && !sub && !side && !player1 && !player2 && !slot)
            return false;
        if (owner != e.player) {
            clear();
            owner = e.player;
        }
        if (side) {
            if (text) {
                if (p.ends_with(".DT_Left_mc"))
                    sideName[0] = clean(e.value);
                if (p.ends_with(".DT_Right_mc"))
                    sideName[1] = clean(e.value);
                if (p.ends_with(".DT_Message_mc"))
                    title = clean(e.value);
            }
            if (p == "Main_mc") {
                active = Side;
                selected = e.value.starts_with("Select_R");
                return true;
            }
            return false;
        }
        auto screen = main ? Practice : sub ? Sub : Options;
        if (player1 || player2)
            screen = player1 ? Controller1 : Controller2;
        if (slot)
            screen = has(p, ".SlotSelect_L_mc.") ? CostumeL : CostumeR;
        auto prefix = slot ? ".Slot_" : (option || player1 || player2) ? ".Panel" : ".Row_";
        bool typePanel = (player1 || player2) && has(p, ".Panel_ControllerType_mc");
        int idx = typePanel ? 40 : indexAfter(p, prefix);
        if (idx < 0 || idx > 40)
            return false;
        Item& item = items[screen][idx];
        if (text) {
            auto v = clean(e.value);
            string* field = nullptr;
            if (p.ends_with(".DT_OptionName_mc") || p.ends_with(".DT_MENU_mc"))
                field = &item.name;
            if (p.ends_with(".DT_OptionValue_mc") || p.ends_with(".DT_VALUE_mc") ||
                p.ends_with(".DT_VALUE_SELECT_mc"))
                field = &item.value;
            if (p.ends_with(".DT_Operation_mc") || p.ends_with(".DT_BtnName_mc") ||
                has(p, ".DT_SlotName_"))
                field = &item.name;
            if (p.ends_with(".DT_BtnValue_mc") || p.ends_with(".DT_BtnSymbol_mc"))
                field = &item.value;
            if (typePanel && p.ends_with(".DT_ControllerType_mc")) {
                item.name = "Controller type";
                field = &item.value;
            }
            if ((player1 || player2) && p.ends_with(".DT_OperationType_mc")) {
                if (idx == 13)
                    item.name = "Character movement";
                if (idx == 14)
                    item.name = "Basic combos";
                field = &item.value;
            }
            if (p.ends_with(".DT_PERCENT_mc"))
                field = &item.percent;
            if (field && field == &item.value && (player1 || player2)) {
                if (v == "--")
                    v = "Unassigned";
                else if (v == ";")
                    v = "Semicolon";
                else if (v == "-")
                    v = "Minus";
                else if (v == ",")
                    v = "Comma";
                else if (v == ".")
                    v = "Period";
                else if (v.ends_with(" Button"))
                    v = "Button " + v.substr(0, v.size() - 7);
                else if (v.ends_with(" +"))
                    v.replace(v.size() - 1, 1, "plus");
                else if (v.ends_with(" -"))
                    v.replace(v.size() - 1, 1, "minus");
            }
            if (!field || *field == v)
                return false;
            *field = v;
            return selected == idx && screen == active;
        }
        if (option && p.ends_with(".DifficultyValue_mc") && e.value.starts_with("Star")) {
            int stars = indexAfter(e.value, "Star");
            if (stars < 0 || stars > 10)
                return false;
            item.value = to_string(stars) + (stars == 1 ? " star" : " stars");
            return selected == idx && screen == active;
        }
        if (option && has(p, ".SoundValue_mc.SoundValuePart")) {
            int segment = indexAfter(p, ".SoundValuePart");
            if (segment < 0 || segment >= 10 || (!e.value.ends_with("On") && !e.value.ends_with("Off")))
                return false;
            item.lit.set(segment, e.value.ends_with("On"));
            item.value = to_string(item.lit.count()) + " of 10";
            return selected == idx && screen == active;
        }
        auto end = p.find_first_not_of("0123456789", p.rfind(prefix) + string_view(prefix).size());
        if (typePanel ? !p.ends_with(".Panel_ControllerType_mc")
                      : end != p.npos && p.substr(end) != "_mc" && p.substr(end) != ".PanelBase_mc")
            return false;
        if (e.value == "Select" || e.value == "Select1" || e.value == "Select2" ||
            e.value == "Normal_Select" || e.value == "Lock_Select" ||
            (slot &&
             (e.value == "Red" || e.value == "Blue" || e.value == "Green" || e.value == "Normal_Red" ||
              e.value == "Normal_Blue" || e.value == "Normal_Green"))) {
            if (player1 || player2)
                controllerRows[player2] = idx;
            active = screen;
            selected = idx;
            item.locked = e.value == "Lock_Select";
            return true;
        }
        return false;
    }
};