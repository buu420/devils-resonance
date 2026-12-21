#include "../src/mod.cpp"
#include <iostream>
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::cerr << "Line " << __LINE__ << " failed: " << #x << "\n";                              \
            return 1;                                                                                   \
        }                                                                                               \
    } while (0)
int main() {
    cues::Bank bank;
    CHECK(bank.load("assets"));
    for (int i = 0; i < 4; i++) {
        auto left = bank.beacon(i, 100, -1), right = bank.beacon(i, 100, 1);
        CHECK(!left.empty() && left.size() == right.size() && left.size() <= 2 * 48000 * .15);
        CHECK(!left.front() && !left[left.size() - 2]);
        for (size_t j = 0; j < left.size(); j += 2) {
            CHECK(left[j] == right[j + 1] && !right[j] && !left[j + 1]);
            CHECK(abs(int(left[j])) < 31000);
        }
    }
    CHECK(bank.beacon(4, 100, 0).empty());
    for (int i = 0; i <= 10; i++) {
        for (int which = 0; which < 2; which++) {
            auto a = bank.health(which ? -1 : i * 10, which ? i * 10 : -1, 100);
            auto& src = bank.pcm[4 + which];
            size_t n = src.size() / 11;
            CHECK(n * 2 == a.size());
            for (size_t j = 0; j < n; j++) {
                CHECK(a[2 * j] == a[2 * j + 1] && abs(int(a[2 * j])) < 31000);
                CHECK(abs(int(a[j * 2]) - int(src[n * i + j] * .90f)) <= 1);
            }
        }
    }
    CHECK(cues::stepped(-1, 100) && cues::stepped(100, 99) && !cues::stepped(99, 90) &&
          cues::stepped(90, 89) && cues::stepped(4, 0));
    CHECK(combat::percent(101, 100) == -1 && combat::percent(40, 0) == -1 &&
          combat::percent(175, 175) == 100 && combat::percent(1, 175) == 1);
    CHECK(combat::percent(11468800, 11468800) == 100 && combat::percent(11010048, 11468800) == 96);
    CHECK(combat::percent(49152000, 65536000) == 75);
    home = fs::absolute("build") / ("scratch-" + to_string(GetCurrentProcessId()));
    fs::create_directories(home);
    Settings a;
    a.load();
    CHECK(a.get(Settings::Sound) == 0);
    CHECK(a.get(Settings::FighterPan) == 100);
    a.change(Settings::FighterPan, -1);
    a.change(Settings::Sound, -1);
    a.change(Settings::Seat, 1);
    a.change(Settings::HealthVolume, 1);
    CHECK(a.save());
    Settings b;
    b.load();
    CHECK(b.get(Settings::FighterPan) == 90);
    for (int i = 0; i < 11; ++i)
        b.change(Settings::FighterPan, -1);
    CHECK(b.line(Settings::FighterPan) == "Fighter panning, Off");
    CHECK(b.get(Settings::Sound) == 4 && b.get(Settings::Seat) == 1 &&
          b.get(Settings::HealthVolume) == 100);
    fs::remove(a.path);
    fs::remove(home);
    combat::Monitor m;
    combat::Frame f{};
    f.visible = true;
    f.hud = 1;
    f.current[0] = f.current[1] = f.maximum[0] = f.maximum[1] = 175;
    f.distance[0] = f.distance[1] = 2000;
    auto run = [&](int t, bool allowed = true, bool request = false) {
        f.time = t;
        f.clock[0] = t;
        return m.tick(f, t, allowed, request, false);
    };
    auto r = run(2000);
    CHECK(r.own == 100 && r.other == 100);
    run(2020);
    r = run(2040);
    CHECK(r.pulse && r.pan > 0 && r.side == -1);
    r = run(2300);
    CHECK(!r.pulse && r.own < 0 && r.other < 0);
    f.time = 2310;
    f.clock[0] = 2310;
    r = m.tick(f, 2309, true, false, false);
    CHECK(!r.clear && r.own < 0 && r.other < 0);
    f.distance[0] = 100;
    r = run(2320);
    CHECK(r.pulse && r.pan > 0);
    f.current[1] = 79;
    r = run(2700);
    CHECK(r.other == 45 && r.own < 0);
    f.facing[0] = 1;
    r = run(2750);
    CHECK(r.side == 0 && !r.pulse);
    run(2780);
    r = run(2800);
    CHECK(r.side == 1 && !r.pulse);
    r = run(2880);
    CHECK(r.pulse && r.pan < 0);
    r = run(2900, true, true);
    CHECK(r.own == 100 && r.other == 45);
    r = run(2950, false);
    CHECK(r.clear && !r.pulse);

    f.visible = false;
    r = run(3000, true, true);
    CHECK(r.unavailable && !r.pulse);
    f.visible = true;
    run(3300);
    r = m.tick(f, 3700, true, true, false);
    CHECK(r.clear && r.unavailable);
    // Hwoarang vs Devil Jin, spinning aerial attack. Keep the first
    // switch fast and report the landing without narrating every camera cut.
    f.facing[0] = 0;
    run(4010);
    run(4030);
    CHECK(run(4050).side == -1);
    f.facing[0] = 1;
    run(4750);
    run(4770);
    CHECK(run(4790).side == 1);
    for (int t = 4900; t < 6100; t += 20) {
        f.facing[0] = ((t - 4900) / 150) % 2;
        auto spin = run(t);
        CHECK(!spin.side && !spin.pulse);
    }
    f.facing[0] = 0;
    run(6100);
    run(6120);
    CHECK(!run(6140).side);
    CHECK(run(6460).side == -1);
    CHECK(!run(6500).side);
    combat::Monitor other;
    cfg.change(Settings::Seat, 1);
    f.facing[0] = 0;
    f.clock[0] = 1;
    f.time = 6000;
    f.current[0] = 140;
    f.current[1] = 88;
    r = other.tick(f, 6000, true, false, false);
    CHECK(r.own == 50 && r.other == 80);
    f.time += 20;
    f.clock[0]++;
    other.tick(f, f.time, true, false, false);
    f.time += 20;
    f.clock[0]++;
    r = other.tick(f, f.time, true, false, false);
    CHECK(r.side == 1 && r.pan < 0 && r.pulse);
    f.current[1] = 0;
    f.time += 20;
    f.clock[0]++;
    r = other.tick(f, f.time, true, false, false);
    CHECK(r.own == 0 && r.other < 0 && !r.pulse);
    f.time += 20;
    f.clock[0]++;
    r = other.tick(f, f.time, true, false, false);
    CHECK(r.own < 0 && !r.pulse);
    cfg.change(Settings::Seat, 1);
    cfg.change(Settings::Health, 1);
    cfg.change(Settings::Side, 1);
    cfg.change(Settings::Sound, -1);
    f.current[1] = 88;
    f.time += 20;
    f.clock[0]++;
    r = other.tick(f, f.time, true, false, false);
    CHECK(r.own < 0 && r.other < 0);
    f.time += 20;
    f.clock[0]++;
    other.tick(f, f.time, true, false, false);
    f.time += 20;
    f.clock[0]++;
    r = other.tick(f, f.time, true, false, false);
    CHECK(!r.pulse && !r.side);
    r = other.tick(f, f.time, true, true, true);
    CHECK(r.own == 80 && r.other == 50 && r.side == -1);
    cfg.change(Settings::Health, 1);
    cfg.change(Settings::Side, 1);
    cfg.change(Settings::Sound, 1);
    CHECK(clean("\ue004\ue034\ue001\ue002\ue017") ==
          "forward, star, neutral, down, down forward plus left punch plus right punch");
    CHECK(clean("\ue004\ue034\ue001\ue002\ue01c\ue034\ue01c\ue01c") ==
          "forward, star, neutral, down, down forward plus right kick, star, neutral, right kick, right kick");
    CHECK(clean("\ue004\ue004\ue034\ue016") == "forward, forward, star, neutral, right punch");
    CHECK(clean("Difficulty 3. 3 stars. *") == "Difficulty 3. 3 stars. *");
    CHECK(clean("\ue003\ue01c\ue016\ue00c") == "back plus right kick, right punch, hold forward");
    CHECK(clean("\ue015\ue015\ue004\ue018\ue016") ==
          "left punch, left punch, forward plus left kick, right punch");
    CHECK(clean("\ue006\ue020") == "up plus left kick plus right kick");
    CHECK(clean("<#x> \ue063 <#y>") == "X then Y");
    Lists rows;
    auto row = [&](char type, string path, string value) {
        return rows.observe({0, 0, 2, type, path, value}, path);
    };
    CHECK(!row('T', "ListArea_mc.List1_mc.List1_Panel_mc.Panel0.OptionName_mc.DT_OptionName_mc",
               "Difficulty"));
    CHECK(!row('T', "ListArea_mc.List1_mc.List1_Panel_mc.Panel1.OptionName_mc.DT_OptionName_mc",
               "Rounds"));
    CHECK(row('P', "ListArea_mc.List1_mc.List1_Panel_mc.Panel0", "Select1"));
    CHECK(row('T', "ListArea_mc.List1_mc.List1_Panel_mc.Panel0.OptionValue_mc.DT_OptionValue_mc",
              "Normal"));
    CHECK(!row('T', "ListArea_mc.List1_mc.List1_Panel_mc.Panel1.OptionValue_mc.DT_OptionValue_mc", "3"));
    CHECK(rows.line() == "Difficulty. Normal");
    row('T', "Message_mc.DT_Message_mc", "Select Side");
    row('T', "Main_mc.PlaySide_R_mc.DT_Right_mc", "Right");
    CHECK(row('P', "Main_mc", "Select_R_Start") && rows.line() == "Select Side. Right");
    row('T', "MainMenu_mc.Menu_mc.Row_01_mc.DT_MENU_mc", "Move List");
    CHECK(row('S', "MainMenu_mc.Menu_mc.Row_01_mc", "Select") && rows.line() == "Move List");
    string pad = "ListArea1_mc.List1_mc.Panel";
    row('T', pad + "13.OperationValue_mc.DT_OperationType_mc", "<#arrow_all> / <#ls>");
    CHECK(row('S', pad + "13", "Select") &&
          rows.line() == "Player one. Character movement. D pad / left stick");
    row('T', pad + "14.OperationValue_mc.DT_OperationType_mc", "Off");
    CHECK(row('S', pad + "14", "Select") && rows.line() == "Player one. Basic combos. Off");
    row('T', pad + "_ControllerType_mc.ControllerType_mc.DT_ControllerType_mc", "Type A");
    CHECK(row('S', pad + "_ControllerType_mc", "Select") &&
          rows.line() == "Player one. Controller type. Type A");
    string sound = "ListArea_mc.List1_mc.List1_Panel_mc.Panel2";
    row('T', sound + ".OptionName_mc.DT_OptionName_mc", "BGM");
    row('S', sound, "Select1");
    for (int i = 0; i < 10; i++)
        row('S', sound + ".SoundValue_mc.SoundValuePart" + to_string(i) + "_mc",
            i < 7 ? "BlueOn" : "BlueOff");
    CHECK(rows.line() == "BGM. 7 of 10");
    row('S', sound + ".SoundValue_mc.SoundValuePart7_mc", "BlueOn");
    CHECK(rows.line() == "BGM. 8 of 10");
    row('T', sound + ".OptionName_mc.DT_OptionName_mc", "Difficulty");
    row('S', sound + ".DifficultyValue_mc", "Star3");
    CHECK(rows.line() == "Difficulty. 3 stars");
    CHECK(clean("\u3010\ue01c\ue018\u3011") == "quickly right kick, left kick");
    CHECK(clean("\ue004\u3010\ue016\ue017\u3011") ==
          "forward plus quickly right punch, left punch plus right punch");
    Dialog dlg;
    auto e = [&](char t, string p, string v) { dlg.observe({0, 0, 1, t, p, v}); };
    e('T', "_root.WindowArea_mc.Window_mc.WindowContents_mc.DT_Message_mc", "Select a region.");
    e('H', "_root.WindowArea_mc.Window_mc.WindowContents_mc.Buttons_L_mc.Button_L0.DT_Button_L_mc",
      "Japan");
    e('D', "_root.WindowArea_mc.Window_mc.WindowContents_mc.Buttons_L_mc.Button_L0", "Select");
    CHECK(dlg.take() == "Select a region. Japan");
    CHECK(dlg.take().empty());
    e('Q', "_root.WindowArea_mc", "End");
    CHECK(!dlg.active);
    e('T', "WindowArea_mc.Window_mc.WindowContents_mc.DT_Message_mc",
      "Start. This is a common line that still appears on screen.");
    e('S', "WindowArea_mc.Window_mc.ScrollBar_mc", "On");
    CHECK(has(dlg.take(), "Use up and down"));
    e('T', "WindowArea_mc.Window_mc.WindowContents_mc.DT_Message_mc",
      "This is a common line that still appears on screen. End.");
    CHECK(dlg.take() == "End." && has(dlg.repeat(), "common line"));
    e('T', "WindowArea_mc.Window_mc.WindowContents_mc.DT_Message_mc",
      "Start. This is a common line that still appears on screen.");
    CHECK(dlg.take() == "Start.");
    e('Q', "WindowArea_mc", "End");
    e('T', "WindowArea_L_mc.Window_mc.WindowContents_mc.DT_Title_mc", "Reward");
    e('T', "WindowArea_L_mc.Window_mc.WindowContents_mc.DT_Message_L1_mc", "Unlocked");
    CHECK(dlg.take() == "Reward. Unlocked");
    std::cout << "PASS 4 stereo distance styles, 22 health pitches, settings, simulated HUD state and "
                 "dialogs\n";
    return 0;
}
