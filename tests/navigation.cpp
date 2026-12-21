#include "../src/mod.cpp"
#include <iostream>
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::cerr << "Line " << __LINE__ << " failed " << #x << "\n";                               \
            return 1;                                                                                   \
        }                                                                                               \
    } while (0)
static map<string, string> labels, states;
static int forwards = 0;
static U textField(U, const char* path, const char* value, const char*, char, char, int, char, char) {
    labels[path] = value;
    return 1;
}
static void newState(U, const char* name, U value) { states[name] = (const char*)value; }
static void pass(U, U) { forwards++; }
int main() {
    Reader r;
    auto ui = [&](char t, string p, string v) { r.on({1000, 0, 1, t, p, v}); };
    ui('T',
       "_root.Menu_mc.MainMenu_mc.Main3.Button_Main_Style_mc.Button_Main_Text_mc.DT_Button_Main3_mc",
       "Offline");
    ui('T', "_root.Menu_mc.SubMenu_mc.SubMenu_Base_mc.Sub3.Button_Sub_Text_mc.DT_Button_Sub3_mc",
       "Practice");
    ui('P', "Menu_mc.MainMenu_mc.Main3", "Select");
    CHECK(r.repeat() == "Offline");
    ui('P', "Menu_mc.SubMenu_mc.SubMenu_Base_mc.Sub3", "Select");
    CHECK(r.repeat() == "Practice");
    ui('M', "Move", "5. Example. \ue002\ue016");
    CHECK(r.repeat() == "5. Example. down forward plus right punch");
    ui('S', "StageSelect_mc.InfoPanel_mc.Gimmick_mc.Icon_FloorBreak_mc", "On");
    ui('G', "Stage", "Forgotten Realm");
    CHECK(r.repeat() == "Stage. Forgotten Realm. Floor break");
    ui('G', "Stage", "Random");
    CHECK(r.repeat() == "Stage. Random");
    ui('C', "CharacterRight", "Random");
    CHECK(r.repeat() == "Right. Random");
    r.changed = false;
    ui('C', "CharacterRight", "Random");
    CHECK(!r.changed);
    string slots = "SlotSelect_mc.SlotSelect_R_mc.SlotSelectPanels_mc.Slot_";
    ui('S', slots + "0_mc", "Blue");
    ui('T', slots + "0_mc.SlotName_mc.DT_SlotName_R0_mc", "Default 1");
    ui('T', slots + "1_mc.SlotName_mc.DT_SlotName_R1_mc", "Preset 1");
    CHECK(r.repeat() == "Costume. Default 1");
    ui('P', slots + "1_mc", "Normal_Blue");
    CHECK(r.repeat() == "Costume. Preset 1");
    ui('P', "SlotSelect_mc.SlotSelect_R_mc", "End");
    CHECK(r.repeat() == "Right. Random");
    ui('S', "MainMenu_mc.Menu_mc.Row_01_mc", "Select");
    ui('T', "InfoArea_mc.DT_Info_L0_mc", "Customize");
    ui('P', "MainMenu_mc", "Start");
    ui('T', "MainMenu_mc.NavigationBar_mc.DT_NAVI_01_mc", "Action Settings");
    ui('S', "MainMenu_mc.Menu_mc", "Row_13");
    ui('T', "MainMenu_mc.Menu_mc.Row_01_mc.DT_MENU_mc", "CPU Opponent Action 1");
    ui('T', "MainMenu_mc.Menu_mc.Row_01_mc.OptionValue_mc.DT_VALUE_mc", "Stand");
    ui('S', "MainMenu_mc.NavigationBar_mc", "Navi_01");
    CHECK(r.paused && r.repeat() == "CPU Opponent Action 1. Stand. Customize" &&
          r.newTab == "Action Settings");
    ui('T', "CommandList_mc.CharaName_mc.DT_NAME_mc", "Kazuya");
    ui('S', "CommandList_mc.CommandList_Select_mc.Row_03_mc", "Sample_Select");
    ui('T', "CommandList_mc.CommandList_Select_mc.Row_03_mc.DT_DAMAGE_COMMAND_mc", "61 Damage");
    ui('T', "CommandList_mc.CommandList_Select_mc.Row_04_mc.DT_DAMAGE_COMMAND_mc", "67 Damage");
    ui('M', "SampleCombo", "2. Test");
    CHECK(r.repeat() == "Kazuya. 2. Test. 61 Damage");
    ui('M', "SampleCombo", "3. Sample Combo 3. \ue004\ue034\ue001\ue002\ue016. Difficulty 3");
    CHECK(r.repeat() == "3. Sample Combo 3. forward, star, neutral, down, down forward plus right punch. "
                        "Difficulty 3. 61 Damage");
    ui('P', "MainMenu_mc", "End");
    CHECK(!r.paused);
    ui('P', "Main_mc.PlaySide_R_mc", "Decide");
    CHECK(r.monitor.playerOne == 1 && cfg.get(Settings::Seat) == 0);
    combat::Frame actual{};
    actual.visible = true;
    actual.hud = 10;
    actual.current[0] = 9175040;
    actual.current[1] = 11468800;
    actual.maximum[0] = actual.maximum[1] = 11468800;
    actual.distance[0] = 1990;
    auto simulate = [&](int t, int side) {
        actual.facing[0] = side;
        actual.time = t;
        actual.clock[0] = t;
        return r.monitor.tick(actual, t, true, false, false);
    };
    auto gauges = simulate(5100, 0);
    CHECK(gauges.own == 100 && gauges.other == 80);
    simulate(5120, 0);
    auto start = simulate(5140, 0);
    CHECK(start.side == 1 && start.pan < 0);
    simulate(5760, 1);
    simulate(5780, 1);
    auto flip = simulate(5800, 1);
    CHECK(flip.side == -1 && flip.pan > 0);
    ui('P', "Main_mc.PlaySide_L_mc", "Decide");
    CHECK(r.monitor.playerOne == 0);
    const string windGodFist = "51. Wind God Fist. forward, star, neutral, down, down forward plus right punch";
    ui('M', "Move", "51. Wind God Fist. \ue004\ue034\ue001\ue002\ue016");
    CHECK(r.repeat() == windGodFist);
    ui('P', "Command_Help_mc", "Start");
    CHECK(r.repeat().starts_with("Move list help"));
    ui('P', "Command_Help_mc", "End");
    CHECK(r.repeat() == windGodFist);
    alignas(8) unsigned char data[0x580]{};
    U menu = (U)data;
    string rows[9], names[9], glows[9];
    auto path = [&](U offset, const string& text) {
        auto ptr = text.c_str();
        memcpy(data + offset, &ptr, sizeof ptr);
    };
    for (int i = 0; i < 9; i++) {
        rows[i] = "Menu_mc.SubMenu_mc.SubMenu_Base_mc.Sub" + to_string(i);
        names[i] = rows[i] + ".Button_Sub_Text_mc";
        glows[i] = rows[i] + ".Button_Sub_Text_Glow_mc";
        path(0x2f0 + i * 8, rows[i]);
        path(0x390 + i * 8, names[i]);
        path(0x3e0 + i * 8, glows[i]);
    }
    data[0x20] = 1;
    data[0x4b4] = 7;
    data[0x4c0] = 8;
    options::original = pass;
    options::fill = [](U) {};
    setText<'T'> = textField;
    go<'P'> = newState;
    options::refresh(menu);
    CHECK(labels["_root." + names[8] + ".DT_Button_Sub8_mc"] == "Accessibility");
    CHECK(labels["_root." + glows[8] + ".DT_Button_Glow_Sub8_mc"] == "Accessibility");
    auto run = [&](unsigned bits, bool ok = false, bool back = false, bool f4 = false, int native = 0) {
        options::navigate(menu, 0, native, bits, ok, back, f4);
        for (auto& e : pending)
            r.on(e);
        pending.clear();
    };
    run(1);
    CHECK(r.repeat() == "Accessibility. Confirm to open" && options::slot);
    run(0, true);
    CHECK(!options::slot && options::row == 0 && states[rows[0]] == "Select");
    CHECK(labels["_root." + names[0] + ".DT_Button_Sub0_mc"] == "Distance, Wood click");
    for (int i = 1; i <= 5; i++) {
        run(8);
        CHECK(cfg.get(0) == i % 5 && r.repeat() == cfg.line(0));
        run(0, true);
        CHECK(r.repeat() == cfg.line(0));
    }
    for (int i = 1; i < Settings::Count; i++) {
        run(2);
        int slot = min(i, 8);
        CHECK(r.repeat() == cfg.line(i) && states[rows[slot]] == "Select");
        CHECK(labels["_root." + names[slot] + ".DT_Button_Sub" + to_string(slot) + "_mc"] == cfg.line(i));
        int old = cfg.get(i);
        run(4);
        CHECK(cfg.get(i) != old && r.repeat() == cfg.line(i));
        run(8);
        CHECK(cfg.get(i) == old);
    }
    run(2);
    CHECK(options::row == 0);
    run(1);
    CHECK(options::row == Settings::FighterPan && states[rows[8]] == "Select");
    CHECK(r.repeat() == "Fighter panning, 100 percent");
    run(0, true);
    CHECK(options::row == Settings::FighterPan && r.repeat() == cfg.line(Settings::FighterPan));
    CHECK(labels["_root." + names[0] + ".DT_Button_Sub0_mc"] == cfg.line(1));
    run(4);
    CHECK(labels["_root." + names[8] + ".DT_Button_Sub8_mc"] == "Fighter panning, 90 percent");
    run(8);
    run(1);
    CHECK(options::row == Settings::Description && states[rows[8]] == "Select");
    CHECK(labels["_root." + names[0] + ".DT_Button_Sub0_mc"] == cfg.line(0));
    run(0, false, true);
    CHECK(options::slot && options::row < 0 && forwards == 0);
    run(1);
    CHECK(!options::slot && forwards == 1);
    run(2, false, false, false, 7);
    CHECK(options::slot);
    run(0, false, true, false, 7);
    CHECK(!options::slot && forwards == 2);
    run(0, false, false, true);
    CHECK(options::row == 0);
    run(0, false, false, true);
    CHECK(options::row < 0);
    CHECK(data[0x4c0] == 8 && data[0x4b4] == 7);
    std::cout << "PASS synthetic Options inputs, nine slots, ten settings, F4, return to Tekken, "
                 "moves, stage flags and selection\n";
}