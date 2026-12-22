#include "../src/mod.cpp"
#include <iostream>
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::cerr << "Failed at " << __LINE__ << " " << #x << '\n';                                 \
            return 1;                                                                                   \
        }                                                                                               \
    } while (0)
int main() {
    CHECK(movies::clipName("Ui/Opening.usm") == "OPENING");
    CHECK(movies::clipName("Title_Loop") == "TITLE_LOOP");
    CHECK(movies::clipName("Ui/TWIMTBP_1920x1080.usm") == "TWIMTBP_1920X1080");
    CHECK(movies::clipName("BNE_LOGO_MOVIE") == "BNE_LOGO_MOVIE");
    CHECK(movies::clipName("MainMenuCS_05").empty());
    CHECK(movies::clipName("STARTUP_CARD_3").empty());
    {
        movies::FirstLoad initial;
        CHECK(!initial.view({}, 10).serial);
        initial.icon("Loop", 100);
        CHECK(initial.view({}, 3510).clip == "STARTUP_LOADING"); // -NoSplash
        initial.splash = true;
        auto p = initial.view({}, 3510);
        CHECK(p.clip == "STARTUP_SPLASH" && p.ms == 3410);
        initial.icon("Loop", 5800);
        auto crest = initial.view({}, 7760);
        CHECK(crest.clip == "STARTUP_LOADING" && crest.serial != p.serial && crest.ms == 7660);
        initial.icon("Off", 8100);
        CHECK(!initial.view({}, 8150).serial);
        initial.icon("Loop", 16000);
        CHECK(!initial.view({}, 20000).serial);
        movies::FirstLoad fast;
        fast.icon("Loop", 1000);
        CHECK(fast.view({"BNE_LOGO_MOVIE", 1, 10, 1300}, 1300).serial == 1);
        CHECK(!fast.view({}, 4500).serial);
    }
    {
        Reader speech;
        movies::Playhead logo{"BNE_LOGO_MOVIE", 42, 500, 1100};
        speech.lastTime = 1100;
        speech.retry = speech.lastSpoken = "Logo.";
        speech.startupVoice(logo, "Logo.");
        speech.checkStartup(logo, 1400);
        CHECK(speech.startupSpeech == 42 && !speech.retry.empty());
        speech.checkStartup(logo, 2500);
        CHECK(!speech.startupSpeech && speech.retry.empty());
        speech.retry = "Logo.";
        speech.startupVoice(logo, "Logo.");
        speech.checkStartup({"STARTUP_CARD_1", 43, 0, 1300}, 1300);
        CHECK(!speech.startupSpeech && speech.retry.empty());
        // Neither a subtitle nor a menu can acquire scene ownership.
        speech.retry = speech.lastSpoken = "Press any button.";
        speech.startupVoice(logo, "Logo.");
        speech.checkStartup({}, 1400);
        CHECK(!speech.startupSpeech && speech.retry == "Press any button.");
    }
    {
        movies::LogoTimeline logos;
        movies::Playhead p;
        CHECK(logos.advance(1, 1, p) && p.ms == 0 && p.clip == "STARTUP_CARD_1");
        CHECK(!logos.advance(1, 1, p));
        CHECK(logos.advance(1, 31, p) && p.ms == 1000);
        unsigned first = p.serial;
        CHECK(logos.advance(2, 181, p) && p.ms == 0 && p.serial != first);
        CHECK(logos.advance(2, 211, p) && p.ms == 1000 && p.clip == "STARTUP_CARD_2");
        CHECK(!logos.advance(2, -1, p));
    }
    {
        movies::Descriptions d;
        d.cues["BNE_LOGO_MOVIE"] = {{3420, 7750, 0, 0, "Fighters."}};
        movies::Playhead p{"BNE_LOGO_MOVIE", 1, 3436, 1000};
        CHECK(d.tick(p, 1700, true, false, 2).empty()); // Never start from a stalled decoder.
        p.updated = 1800;
        CHECK(d.tick(p, 1800, true, false, 2) == "Fighters.");
        CHECK(d.tick(p, 2870, true, false, 2).empty() && d.recent == "Fighters.");
        p = {"TWIMTBP_1920X1080", 2, 0, 2880};
        CHECK(d.tick(p, 2880, true, false, 2).empty() && d.recent.empty());
        CHECK(movies::expired(p, 4200));
    }
    {
        movies::Descriptions d;
        d.cues["OPENING"] = {{1200, 3500, 0, 0, "Photos."}, {4200, 6500, 0, 0, "A cliff."}};
        d.cues["TITLE_LOOP"] = {{2850, 7400, 0, 0, "Sparks."}};
        movies::Playhead p{"OPENING", 1, 1200, 1000};
        CHECK(d.tick(p, 1000, true, false, 2) == "Photos.");
        CHECK(d.tick(p, 1250, true, false, 2).empty() && d.recent.empty());
        p.ms = 4200;
        p.updated = 2000;
        CHECK(d.tick(p, 2000, true, true, 2).empty());
        CHECK(d.review(p, 2001, false, true) == "A cliff.");
        p = {"TITLE_LOOP", 2, 100, 2400};
        CHECK(d.tick(p, 2400, true, false, 2).empty());
        CHECK(d.review(p, 2400, false, true) == "No scene description yet");
        p.ms = 2900;
        p.updated = 5200;
        CHECK(d.tick(p, 5200, true, false, 2) == "Sparks.");
        p.ms = 8050;
        p.updated = 10400;
        CHECK(d.tick(p, 10400, true, false, 2).empty());
        p.ms = 2900;
        p.updated = 13300;
        CHECK(d.tick(p, 13300, true, false, 2).empty());
        p.serial = 3;
        CHECK(d.tick(p, 13300, true, false, 0).empty());
        CHECK(d.review(p, 13300, false, true) == "Sparks.");
    }
    CHECK(readableCaption("?!") == "Surprise");
    CHECK(readableCaption("!?") == "Surprise");
    CHECK(readableCaption("\xe2\x80\xa6") == "Ellipsis");
    CHECK(readableCaption("What?!") == "What?!");
    CHECK(readableCaption("").empty());
    CHECK(string(Reader::storyLabel(40, "CH02_01")) == "Jack 4");
    CHECK(string(Reader::storyLabel(40, "CH08_02")) == "Jack 6");
    CHECK(string(Reader::storyLabel(38, "CH04_01")) == "Soldier");
    CHECK(string(Reader::storyLabel(38, "CH07_02")) == "Tekken Force Soldier");
    CHECK(string(Reader::storyLabel(40, "")) == "Jack");
    {
        movies::Descriptions d;
        d.cues["CH01_01"] = {{1000, 2000, 0, 0, "A"}, {3000, 4000, 0, 0, "B"}};
        movies::Playhead pos{"CH01_01", 1, 1500, 1000};
        CHECK(d.tick(pos, 1000, true, true, 1).empty());
        CHECK(d.review(pos, 1000, false, true) == "A");
        CHECK(d.review(pos, 1150, true, false).empty());
        CHECK(d.review(pos, 8500, true, true) == "A");
        CHECK(d.review(pos, 8500, false, true) == "No movie playing");
        pos.ms = 3020;
        pos.updated = 9000;
        CHECK(d.tick(pos, 9000, true, false, 1) == "B");
        CHECK(d.tick(pos, 9020, true, false, 1).empty());
        CHECK(d.tick(pos, 9040, false, false, 1).empty() && d.recent.empty());
        pos.serial = 2;
        pos.ms = 10;
        CHECK(d.review(pos, 9050, false, true) == "No scene description yet");
    }
    {
        // Run the same timeline as the native player, with Prism text output
        // captured before synthesis. Check every installed entry, including
        // restart, paused review, a skip and the absence of any early speech.
        movies::Descriptions d;
        d.init(fs::path("assets"));
        ifstream index("assets/descriptions.tsv");
        CHECK(index && d.audio && !d.cues.empty());
        unsigned count = 0, total = 0, serial = 0;
        string row;
        while (getline(index, row))
            if (!row.empty())
                ++total;
        for (auto& [clip, lines] : d.cues) {
            movies::Playhead p{clip, ++serial, 0, 1000};
            CHECK(d.tick(p, 1000, true, false, 2).empty());
            CHECK(d.review(p, 1000, false, true) == "No scene description yet");
            for (auto& cue : lines) {
                CHECK(cue.samples > 0);
                p.ms = cue.from - 1;
                CHECK(d.tick(p, 1000, true, false, 2).empty());
                p.ms = cue.from;
                CHECK(d.tick(p, 1000, true, false, 2) == cue.text);
                CHECK(d.tick(p, 1000, true, false, 2).empty());
                CHECK(d.review(p, 1000, false, true) == cue.text);
                ++count;
            }
            p.serial = ++serial;
            p.ms = lines.front().from;
            CHECK(d.tick(p, 1000, true, true, 2).empty());
            CHECK(d.review(p, 1000, true, true) == lines.front().text);
            CHECK(d.review(p, 9000, true, true) == lines.front().text);
            CHECK(d.review(p, 9000, false, true) == "No movie playing");
        }
        CHECK(total == count);
        cout << "Checked " << count << " descriptions for " << d.cues.size() << " movies" << endl;
    }
    CHECK(movies::printedCaption({"CH16_01", 1, 59100, 4000}, 4001).ends_with("Oscar Wilde."));
    CHECK(movies::printedCaption({"CH16_01", 1, 59000, 4000}, 4001).empty());
    CHECK(movies::printedCaption({"CH16_01", 1, 67100, 4000}, 4001).empty());
    CHECK(movies::printedCaption({"CH16_01", 1, 60100, 4000}, 5001).empty());
    CHECK(movies::printedCaption({"CH16_00", 1, 61000, 4000}, 4001).empty());
    CHECK(movies::printedCaption({"CH00_03", 1, 8000, 4000}, 4001) == "Tekken 7");
    CHECK(movies::printedCaption({"CH00_03", 1, 11000, 4000}, 4001).empty());
    CHECK(movies::printedCaption({"CH00_01", 1, 1500, 4000}, 4001) == "Several decades ago");
    CHECK(movies::printedCaption({"CH00_01", 1, 5000, 4000}, 4001).empty());
    CHECK(movies::printedCaption({"EP28", 1, 200, 4000}, 4001).starts_with("Letter. Pause"));
    CHECK(movies::printedCaption({"EP28", 1, 199, 4000}, 4001).empty());
    CHECK(movies::printedCaption({"EP28", 1, 2100, 4000}, 4600).empty());
    CHECK(movies::printedCaption({"EP28", 1, 6790, 4000}, 4001).empty());
    CHECK(movies::printedCaption({"EP28_OP", 1, 2100, 4000}, 4001).empty());
    CHECK(movies::letterText({"EP28", 1, 2000, 4000}).find("25 dollars") != string::npos);
    CHECK(movies::letterText({"EP28", 1, 2000, 4000}).find("Signed") == string::npos);
    CHECK(movies::letterText({"EP28", 1, 3000, 4000}).ends_with("Kazuya Mishima."));
    CHECK(movies::letterText({"EP28", 1, 6790, 4000}).empty());
    CHECK(selectUI::movieChapter("CH13_00") == 13);
    CHECK(selectUI::movieChapter("CH14_00") == 14);
    CHECK(selectUI::movieChapter("CH15_00") == 15);
    CHECK(selectUI::movieChapter("CH13_01") == 0);
    CHECK(selectUI::movieChapter("CH14_BATTLE1_002_01") == 0);
    {
        Reader quick;
        ULONGLONG tick = 800;
        auto send = [&](string path, string value, char kind = 'P', U site = 0, U owner = 1) {
            quick.on({tick, site, owner, kind, path, value});
        };
        auto say = [&]() { return quick.takeMenu(tick += 500); };
        const string left = "Menu_L_mc.Menu_mc.Panel", cpu = "Menu_R_mc.Menu_mc.Panel";
        const string value = ".OptionValue_mc.DT_OptionValue_mc";
        const string label = ".OptionName_mc.DT_OptionName_mc";
        const string action = ".Command_mc.DT_Command_mc";
        const string list = "List_L_mc.List_mc.Panel", name = ".CharName_mc.DT_CharName_mc";
        auto open = [&]() {
            send("MainMenu_mc", "Black");
            send(left + "0", "Select", 'P', 0x47b6ff);
            send(cpu + "0", "Select", 'P', 0x47b716);
            send("_root.Menu_L_mc.Menu_mc.Title_mc.DT_Title_mc", "Player 1", 'T');
            send("_root.Menu_R_mc.Menu_mc.Title_mc.DT_Title_mc", "CPU", 'T');
            send(left + "0" + label, "Character", 'T');
            send(left + "1" + label, "Customized Slots", 'T');
            send(left + "2" + label, "Side", 'T');
            send(left + "3" + action, "Controller Setup", 'T');
            send(left + "4" + action, "Confirm", 'T');
            send(cpu + "0" + label, "Character", 'T');
            send(cpu + "3" + action, "Confirm", 'T');
            send(left + "0", "Select", 'P', 0x47bc61);
            send(left + "0" + value, "KAZUYA", 'T');
            send(left + "1" + value, "Default 1", 'T');
            send(cpu + "0" + value, "HEIHACHI", 'T');
            send(left + "2" + value, "LEFT", 'T');
            send(cpu + "2" + value, "RIGHT", 'T');
            send(list + "9", "Select");
            send(list + "9" + name, "KAZUYA", 'T');
        };
        open();
        CHECK(say().empty());
        send("Menu_L_mc", "Start");
        send("Menu_R_mc", "Start");
        CHECK(say() == "Player 1. Character. KAZUYA");
        send(left + "0" + value, "KAZUYA", 'T');
        send(left + "0" + value, "LARS", 'T', 0, 21);
        send(list + "8" + name, "KAZUMI", 'T');
        send("List_L_mc", "Off", 'S');
        CHECK(say().empty());
        send("List_L_mc", "On", 'S');
        CHECK(say() == "Player 1. Character list. KAZUYA");
        send(list + "8", "Select");
        CHECK(say() == "KAZUMI");
        send(list + "9", "Select");
        CHECK(say() == "KAZUYA");
        send(list + "8" + name, "KAZUYA", 'T');
        send(list + "9" + name, "KING", 'T');
        send(list + "10" + name, "KUMA", 'T');
        CHECK(say() == "KING" && quick.repeat() == "Player 1. Character list. KING");
        send(left + "0" + value, "KING", 'T');
        send(left + "0", "Select");
        send("List_L_mc", "Off", 'S');
        CHECK(say() == "Player 1. Character. KING");
        send(left + "1", "Select");
        CHECK(say() == "Player 1. Customized Slots. Default 1");
        send(left + "1" + value, "Default 2", 'T');
        CHECK(say() == "Default 2");
        send(left + "2", "Select");
        CHECK(say() == "Player 1. Side. LEFT");
        send(left + "2" + value, "RIGHT", 'T');
        send(cpu + "2" + value, "LEFT", 'T');
        CHECK(say() == "RIGHT");
        send(left + "3", "Select");
        CHECK(say() == "Player 1. Controller Setup");
        send(left + "3", "Decide", 'P', 0x47a770);
        CHECK(quick.repeat().empty());
        send(left + "3", "Select", 'P', 0x5461c8);
        CHECK(say() == "Player 1. Controller Setup");
        send(left + "4", "Select");
        CHECK(say() == "Player 1. Confirm. KING. Default 2. RIGHT");
        send(left + "4", "Decide", 'P', 0x47a25d);
        send(cpu + "0", "Select");
        CHECK(say() == "CPU. Character. HEIHACHI" && quick.monitor.playerOne == 0);
        send(left + "4", "Select");
        send("", "End", 'P', 0x478850);
        CHECK(say().empty() && quick.monitor.playerOne == 0 && quick.repeat().empty());
        open();
        send("Menu_L_mc", "Start");
        send(cpu + "0", "Select");
        send(cpu + "2" + value, "LEFT", 'T');
        send(left + "2" + value, "RIGHT", 'T');
        send(cpu + "3", "Select");
        send(cpu + "3", "Decide", 'P', 0x47a25d);
        CHECK(say() == "Confirmed" && quick.monitor.playerOne == 1);
        send("AttackData_R_mc", "On", 'S');
        send("AttackData_R_mc.TotalDamage_R_mc", "On", 'S');
        send("", "End", 'P', 0x478850);
        send("LOADING_ICON_mc", "Loop");
        CHECK(!quick.practice.simple.active() && quick.monitor.playerOne == 1 && quick.paused);
        send("LOADING_ICON_mc", "Off", 'S');
        send("MainMenu_mc", "End");
        send("AttackData_R_mc.TotalDamage_R_mc.Message_Base_mc.DT_TotalDamage_R_mc", "Total Damage: 7", 'H');
        CHECK(!quick.paused && quick.practice.read(1) == "Total Damage: 7");
        send("StageSelect_mc", "Start");
        send("Stage", "Random", 'G');
        CHECK(say() == "Stage. Random");
        send("StageSelect_mc.StagePanel_mc", "Decide");
        CHECK(say() == "Stage confirmed. Random");
        send("StageSelect_mc", "End");
        CHECK(quick.repeat().empty());
        send("StageSelect_mc", "Start");
        send("StageSelect_mc.InfoPanel_mc.Gimmick_mc.Icon_Wall_mc", "On", 'S');
        send("Stage", "MISHIMA DOJO", 'G');
        send("Stage", "Random", 'G', 0, 2);
        CHECK(say() == "Stage. MISHIMA DOJO. Wall");
        send("StageSelect_mc.StagePanel_mc", "Decide");
        CHECK(say() == "Stage confirmed. MISHIMA DOJO");
        send("HelpArea_mc", "End");
        CHECK(say().empty() && quick.repeat().empty());
        send("StageSelect_mc", "Start");
        for (int i = 0; i < 4; ++i) {
            send("Stage", to_string(i), 'G');
            CHECK(quick.takeMenu(tick).empty());
            tick += 66;
        }
        CHECK(quick.takeMenu(tick) == "Stage. 3");
        send("Stage", "ARENA", 'G');
        CHECK(say() == "Stage. ARENA");
    }
    Reader r;
    ULONGLONG time = 1000;
    auto ui = [&](string p, string value, char kind = 'S', U site = 0) {
        r.on({time, site, 1, kind, p, value});
    };
    auto next = [&]() {
        time += 500;
        return r.takeMenu(time);
    };
    {
        CHECK(OfflineUI::hint("<#rageart>Rage Art") == "Right bumper by default. Rage Art");
        OfflineUI hints;
        hints.hints[1] = {"Assists", true};
        hints.hintDue = 1;
        CHECK(hints.takeHints(10) == "Assists");
        hints.hints[1].showing = false;
        hints.hintDue = 11;
        CHECK(hints.takeHints(12).empty() && hints.tutorial().empty());
        hints.hints[1].showing = true;
        hints.hintDue = 12;
        CHECK(hints.takeHints(13).empty() && hints.tutorial() == "Assists");
        hints.hints[0] = {"Rage Art", true};
        hints.hintDue = 11;
        CHECK(hints.takeHints(12) == "Rage Art");
        CHECK(hints.tutorial() == "Assists. Rage Art");
        hints.hints[0].showing = false;
        hints.hintDue = 13;
        CHECK(hints.takeHints(14).empty());
    }
    {
        Reader assist;
        assist.activeCaption = "Prepare yourself!";
        assist.offline.hints[3] = {"left punch. Basic Combo 1", true};
        assist.offline.hintDue = 1000;
        CHECK(assist.takeMenu(1200).empty());
        assist.offline.hints[0] = {OfflineUI::hint("<#rageart>Rage Art"), true};
        CHECK(assist.takeMenu(1201) == "Right bumper by default. Rage Art");
        CHECK(assist.takeMenu(1202).empty());
    }
    {
        auto row = string("ListArea_mc.List1_mc.Level1_mc.Area1_mc.Panel3");
        ui(row + ".OptionName_mc.DT_OptionName_mc", "Return to Story Mode", 'T');
        ui(row, "Select", 'P');
        ui("ListArea_mc", "Start", 'P', 0x4f6d95);
        CHECK(next() == "Return to Story Mode");
        ui("ListArea_mc", "End_Window", 'P', 0x4f4d34);
        CHECK(next().empty());
        r.on({time, 0x4f3e3a, 2, 'P', "ListArea_mc", "Start_Window"});
        CHECK(next().empty());
        ui("ListArea_mc", "Start_Window", 'P', 0x4f3e3a);
        CHECK(next() == "Return to Story Mode");
        CHECK(r.paused && next().empty());
    }
    for (string target : {"MainStory_mc.Photo_02_mc", "CharaEpisode_mc.Photo_01_mc"}) {
        ui("ListArea_mc", "Start", 'P', 0x4f6d95);
        ui("ListArea_mc", "End_Window", 'P', 0x4f4d34);
        CHECK(r.paused);
        r.listActive = true;
        ui(target + ".DT_CHAPTER_mc", "Chapter", 'T');
        CHECK(r.paused);
        ui(target, "Select", 'S');
        CHECK(!r.paused && !r.listActive);
    }
    string photo = "MainStory_mc.Photo_05_mc";
    ui(photo + ".DT_CHAPTER_mc", "Special Chapter", 'T');
    ui(photo, "Normal_Select", 'P');
    CHECK(next() == "Main story. Special Chapter");
    ui(photo, "Decide", 'P');
    CHECK(next().empty());
    ui("LOADING_ICON_mc", "Loop", 'P');
    CHECK(next() == "Special Match. Loading");
    ui("LOADING_ICON_mc", "Loop", 'P');
    CHECK(next().empty());
    string window = "WindowArea_mc.Window_mc.WindowContents_mc.";
    ui(window + "DT_Message_mc", "", 'T');
    ui("InfoArea_mc.DT_Info_L0_mc", "Retry this battle.", 'T');
    string retry = window + "Buttons_L_mc.Button_L0";
    ui(retry + ".DT_Button_L_mc", "Retry", 'H');
    ui(retry, "Select", 'D');
    CHECK(next() == "Retry. Retry this battle.");
    CHECK(next().empty());
    CHECK(r.repeat() == "Retry. Retry this battle.");
    ui("WindowArea_mc", "End");
    string story = "StoryMode_Option_mc.Menu_mc.";
    ui(story + "DT_TITLE_mc", "Select Story Mode Difficulty", 'T');
    ui("StoryMode_Option_mc", "Start");
    ui(story + "Row_02_mc", "Select");
    ui(story + "DT_Help_mc", "Standard", 'T');
    CHECK(next() == "Select Story Mode Difficulty. 3 stars. Standard");
    ui("TitleLabel", "Prologue. Stirrings of Destiny", 'J');
    ui("ChapterTitle_mc.DT_CHAPTER_TITLE_mc", "<#invsub>", 'T');
    CHECK(next().empty());
    ui("ChapterTitle_mc", "Start", 'P');
    CHECK(next() == "Prologue. Stirrings of Destiny");
    ui("DT_Story_mc", "A test line", 'T');
    CHECK(next() == "A test line");
    ui("DT_Story_mc", "A test line", 'T');
    CHECK(next().empty());
    ui("TitleLabel", "Chapter 1. Title", 'J');
    ui("DT_Story_mc", "First subtitle", 'T');
    ui("LOADING_ICON_mc", "Loop", 'P');
    CHECK(next().empty());
    ui("ChapterTitle_mc.DT_CHAPTER_TITLE_mc", "<#invsub>", 'T');
    ui("ChapterTitle_mc", "Start", 'P');
    CHECK(next() == "Chapter 1. Title. First subtitle");
    ui("DT_Story_mc", "Last subtitle", 'T');
    ui("HelpArea_mc.Help_mc.DT_Help_mc", "<#menu> Skip", 'T');
    CHECK(next() == "Last subtitle");
    time += 2300;
    ui("HelpArea_mc.Help_mc.DT_Help_mc", "<#menu> Skip", 'T');
    r.activeCaption = "First line over the movie";
    CHECK(next().empty());
    CHECK(r.repeat() == r.activeCaption && r.help == "Menu button Skip");
    r.activeCaption.clear();
    ui("HelpArea_mc.Help_mc.DT_Help_mc", "<#menu> Skip", 'T');
    CHECK(next() == "Menu button Skip");
    ui("CreditsStart", "Tekken 7. Staff credits", 'J');
    CHECK(next() == "Tekken 7. Staff credits");
    CHECK(next().empty());
    ui("CommandArea_mc.CommandBase_ADD_mc", "Right");
    CHECK(next().empty());
    ui("CommandArea_mc", "Start", 'P');
    CHECK(r.takeMenu(time) == "Right");
    r.activeCaption = "Battle line";
    CHECK(r.afterPrompt("Success", time + 265));
    CHECK(r.afterPrompt("Battle line", time + 297));
    CHECK(r.afterPrompt("Right side", time + 453));
    CHECK(!r.afterPrompt("Battle line", time + 1601));
    CHECK(!r.afterPrompt("Retry", time + 480));
    r.activeCaption.clear();
    ui("CommandArea_mc.CommandBase_ADD_mc", "Right");
    ui("CommandArea_mc", "Failed", 'P');
    CHECK(next() == "Failed");
    ui("ListArea_mc", "Start", 'P', 0x4f6d95);
    CHECK(r.paused);
    ui("LOADING_ICON_mc", "Loop", 'P');
    CHECK(!r.paused);
    ui("Continue_mc", "Continue_9", 'Q');
    CHECK(next() == "Continue? 9");
    ui("Continue_mc", "Continue_8", 'Q');
    CHECK(next() == "8");
    ui("Makuai_mc.StageNumber_mc", "On");
    ui("Makuai_mc.StageNumber_mc.DT_StageNumber_mc", "STAGE 2", 'T');
    CHECK(next().empty());
    ui("ArtL", "left punch", 'R');
    ui("Makuai_mc.Rage_L_mc.Rageattack_L_mc", "Rageattack", 'S', 0x4d4468);
    ui("Makuai_mc.PlayerInfo_L_mc", "Off", 'S', 0x4d479c);
    ui("Matchup", "A versus B. Arena", 'V');
    CHECK(r.help == "Left. Rage Art. left punch");
    CHECK(next() == "STAGE 2. A versus B. Arena");
    ui("History_mc", "On");
    for (int i = 1; i <= 2; ++i) {
        string owner = "ControlerSetup_mc.ControlerSetup_" + to_string(i) + "p_mc";
        string name = "Player " + to_string(i);
        ui(owner + ".DT_Player_mc", name, 'T');
        ui(owner + ".DT_Message_mc", "Press the <#menu> button on your controller.", 'T');
        ui(owner, "On");
        if (i == 1) {
            ui("CharacterLeft", "A", 'C');
            ui("CharacterRight", "B", 'C');
        }
        CHECK(next() == name + ". Press the Menu button on your controller.");
        ui(owner, "Off");
    }
    CHECK(next().starts_with("Left. A. Right. B."));
    ui("MainMenu_mc", "Black");
    ui("CommandList_mc.ButtonArea_mc.Button_1_mc.DT_PRACTICE_START_1_mc", "Begin Training", 'T');
    ui("CommandList_mc.ButtonArea_mc.Button_1_mc.DT_PRACTICE_START_2_mc", "(Normal)", 'T');
    ui("CommandList_mc.ButtonArea_mc.ButtonCursor_mc", "Select", 'S', 0x518cf9);
    CHECK(next() == "Begin Training. (Normal)");
    ui("TrainingMove", "Muso Tettsui. Checked", 'M');
    CHECK(next().empty());
    ui("CommandList_mc.Cursor_mc", "Select", 'S', 0x518cf9);
    CHECK(next() == "Muso Tettsui. Checked");
    ui("TrainingMove", "Muso Tettsui. Unchecked", 'M');
    CHECK(next() == "Muso Tettsui. Unchecked");
    ui("TrainingMove", "1. Dragon Uppercut. \ue004\ue034\ue001\ue002\ue015. Checked", 'M');
    CHECK(next() == "1. Dragon Uppercut. forward, star, neutral, down, down forward plus left punch. Checked");
    ui("MainMenu_mc", "On", 'S', 0x537037);
    CHECK(!r.paused);
    ui("AttackData_L_mc.TotalDamage_L_mc.Message_Base_mc.DT_TotalDamage_L_mc", "Total Damage: 20", 'H');
    ui("AttackData_L_mc.TotalDamage_L_mc", "On");
    CHECK(r.practice.read(0).empty());
    ui("LOADING_ICON_mc", "Loop", 'P');
    ui("AttackData_L_mc", "On");
    CHECK(r.practice.read(0) == "Total Damage: 20");
    ui("AttackData_L_mc", "Off");
    CHECK(r.practice.read(0).empty());
    ui("Speed_Area_mc.Speed_mc.Speed_Unit_mc", "kmh");
    string digits = "Speed_Area_mc.Speed_mc.Speed_Value_mc";
    ui(digits, "Digit3");
    ui(digits + ".Int01_mc", "Num7");
    ui(digits + ".Int02_mc", "Num1");
    ui(digits + ".Int03_mc", "Num3");
    CHECK(next() == "31.7 kilometers per hour");
    ui("TableArea_mc.Table_mc.Table_1P_mc.Frame01.Throw2", "Num9", 'S', 0x28848b);
    for (int i = 1; i <= 10; ++i)
        ui("NoText_Area_mc.Pins_mc.Pin" + to_string(i), i == 7 ? "On" : "Off");
    CHECK(next() == "9 pins. Standing pins 7");
    ui("Gauge_L_Area_mc", "Start");
    ui("MeterL", "-0.25 0.48", 'B');
    CHECK(r.offline.bowl.gauge == 1 && r.offline.bowl.curve < 0);
    ui("PowerGauge_L_Area_mc", "Start");
    CHECK(r.offline.bowl.gauge == 2);
    ui("PowerGauge_L_Area_mc.Gauge_mc.Power_mc.Power_Bar_mc", "Decide");
    CHECK(!r.offline.bowl.gauge);
    return 0;
}
