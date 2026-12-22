#pragma once
#include "offline.h"
#include "practice.h"
struct Reader {
    Menus menus;
    bool pendingPage = false;
    string pauseTitle;
    ULONGLONG pauseTitleAt = 0;
    OfflineUI offline;
    Practice practice;
    bool storyLine = false;
    ULONGLONG storyAt = 0;
    string openingLine;
    movies::FirstLoad firstLoad;
    unsigned startupSpeech = 0;
    ULONGLONG startupUntil = 0;
    void startupVoice(const movies::Playhead& movie, const string& line) {
        if (!movies::startup(movie.clip) || line.empty() || lastSpoken != line)
            return;
        startupSpeech = movie.serial;
        startupUntil = lastTime + min<ULONGLONG>(8000, 600 + line.size() * 72);
    }
    void checkStartup(const movies::Playhead& movie, ULONGLONG now) {
        if (!startupSpeech)
            return;
        if (now >= startupUntil) {
            // Do not retry an expired startup description after Prism reconnects.
            retry.clear();
            startupSpeech = 0;
            return;
        }
        if (startupSpeech != movie.serial || movies::expired(movie, now)) {
            // Discard a stale retry too. A subtitle or menu already clears
            // ownership in speak(), so it cannot be silenced on this path.
            if (retry.empty())
                speaker.cancelDescription();
            retry.clear();
            startupSpeech = 0;
        }
    }
    // Only the on-screen Xbox quick-time prompt. Never infer the next input.
    string qteButton, visibleQte;
    U qteOwner = 0;
    ULONGLONG qteAt = 0;
    ULONGLONG infoWhen = 0, windowSince = 0;
    Speaker speaker;
    movies::Descriptions descriptions;
    unsigned announcedLetter = 0;
    combat::Monitor monitor;
    ULONGLONG reportFrame = 0;
    bool wasPlaying = false, paused = false;
    int named[2]{-1, -1};
    string storyPair;
    static const char* storyLabel(int id, string_view lastMovie) {
        if (unsigned(id) >= size(selectUI::fighters))
            return "";
        // Costume variants share an internal number. Match the observed nameplate
        // using the last played scene, never the next preloaded clip.
        if (id == 40) {
            if (lastMovie.starts_with("CH08_"))
                return "Jack 6";
            if (lastMovie.starts_with("CH02_"))
                return "Jack 4";
            return "Jack";
        }
        if (id == 38 && !lastMovie.starts_with("CH01_") && !lastMovie.starts_with("CH07_"))
            return "Soldier";
        return selectUI::fighters[id];
    }
    ULONGLONG pairingAt{};
    string storyMatch(const combat::Frame& f, int player) {
        if (!f.visible || f.mode != 1 || unsigned(f.id[0]) >= size(selectUI::fighters) ||
            unsigned(f.id[1]) >= size(selectUI::fighters))
            return {};
        auto clip = movies::latest().clip;
        return string(storyLabel(f.id[player], clip)) + " versus " + storyLabel(f.id[1 - player], clip);
    }
    int sampleRow = -1, activeTab = -1;
    string damage, moveName, newTab, previousMove;
    bool commandHelp = false;
    ULONGLONG seatChanged = 0;
    map<int, string> tabNames;
    void battle(ULONGLONG now) {
        auto f = combat::snapshot();
        bool request = focus && edge(VK_F9), readSide = focus && edge(VK_F11);
        auto out = monitor.tick(f, now, focus && !paused && !dialog.active, request, readSide);
        fighterPan::update(f, monitor.playing);
        if (monitor.playing && !wasPlaying) {
            info.clear();
            selection.clear();
            help = f.mode == 8 ? menus.replay.controls : "";
            if (f.mode == 8 && !menus.replay.status.empty())
                selection = "Replay. " + menus.replay.status;
            lists.clear();
            overrideMenu = entered = listActive = false;
            changed = false;
        }
        wasPlaying = monitor.playing;
        if (out.clear) {
            ping.stop();
            hp.stop();
        }
        if (out.unavailable)
            speak("No active fight", true);
        if (monitor.playing && f.mode == 1 && (named[0] != f.id[0] || named[1] != f.id[1])) {
            storyPair = storyMatch(f, monitor.seat);
            if (!storyPair.empty()) {
                named[0] = f.id[0];
                named[1] = f.id[1];
                pairingAt = now;
            }
        }
        if (out.side) {
            string position = out.side < 0 ? "Left side" : "Right side";
            if (!readSide && seatChanged && now - seatChanged < 400)
                position = joined(cfg.line(Settings::Seat), position);
            if ((readSide || pairingAt) && monitor.playing && f.mode == 1 && !storyPair.empty()) {
                position = joined(storyMatch(f, monitor.seat), position);
                pairingAt = 0;
            }
            speak(position, readSide);
        } else if (pairingAt && monitor.playing && now >= pairingAt + 125) {
            pairingAt = 0;
            if (cfg.get(Settings::Menus))
                speak(storyPair);
        }
        if (out.pulse) {
            distance(out.pan);
        }
        if (out.own >= 0 || out.other >= 0) {
            health(out.own, out.other);
        }
    }
    cues::Bank bank;
    cues::Channel ping, hp, bowlSound;
    Dialog dialog;
    Lists lists;
    bool listActive = false;
    string help, info, selection, activeCaption, lastSpoken, retry, chapter;
    map<string, bool> stageFlags;
    U stageOwner = 0;
    string stageName;
    ULONGLONG scrollSince = 0;
    // Holding a direction advances the roster or stage grid every 66 ms.
    // Read the latest focus periodically, and always read where it stops.
    void schedulePicker(ULONGLONG when) {
        if (!changed || !scrollSince)
            scrollSince = when;
        due = min(when + 85, scrollSince + 230);
        changed = true;
    }
    string character[2], promptName[2], promptBody[2];
    bool versus = false;
    string stageGuide[2];
    int choosingStage = -1;
    int waitingFor = -1, wins[3]{};
    ULONGLONG assignmentWhen = 0;
    string versusScore() const {
        return "Left wins " + to_string(wins[0]) + ". Draws " + to_string(wins[2]) + ". Right wins " +
               to_string(wins[1]);
    }
    string controllerPrompt() const {
        if (waitingFor < 0)
            return {};
        return joined(promptName[waitingFor], promptBody[waitingFor]);
    }
    string dualHelp() const {
        if (choosingStage < 0)
            return {};
        string result;
        for (int i = 0; i < 2; ++i)
            if (!stageGuide[i].empty())
                result = joined(result, joined("Player " + to_string(i + 1), stageGuide[i]));
        return result;
    }
    bool assignment(const Event& e, string_view p) {
        if (p.starts_with("HelpArea_P1_mc") || p.starts_with("HelpArea_P2_mc")) {
            int side = p.starts_with("HelpArea_P2_mc");
            if (p.find('.') == p.npos && e.value == "End") {
                stageGuide[side].clear();
                choosingStage = -1;
            } else if (has(p, ".DT_Help_P")) {
                stageGuide[side] = clean(e.value);
                if (has(e.value, "<#decide>"))
                    choosingStage = side;
            }
            return true;
        }
        if (p.starts_with("Menu_mc.MainMenu_mc.Main") && e.value == "Select")
            choosingStage = -1;
        if (p == "History_mc") {
            versus = e.value == "On";
            if (versus)
                monitor.playerOne = 0;
            return true;
        }
        if (p.starts_with("History_mc.History_")) {
            int side = has(p, "_1P_") ? 0 : has(p, "_2P_") ? 1 : 2;
            int pos = indexAfter(p, ".int"), num = indexAfter(e.value, "Number");
            if (pos >= 1 && pos <= 3 && num >= 0 && num <= 9) {
                int place = pos == 1 ? 1 : pos == 2 ? 10 : 100;
                wins[side] += place * (num - wins[side] / place % 10);
            }
            return true;
        }
        if (!p.starts_with("ControlerSetup_mc.ControlerSetup_"))
            return false;
        int side = has(p, "_2p_") ? 1 : 0;
        if (p.ends_with(".DT_Player_mc"))
            promptName[side] = clean(e.value);
        if (p.ends_with(".DT_Message_mc"))
            promptBody[side] = clean(e.value);
        if (p.find('.', p.find('.') + 1) != p.npos)
            return true;
        if (e.value == "On") {
            waitingFor = side;
            assignmentWhen = e.when;
            selection = controllerPrompt();
        } else if (e.value == "Off" && waitingFor == side) {
            waitingFor = -1;
            selection = joined(character[0], character[1]);
            if (versus)
                selection = joined(selection, versusScore());
        } else
            return true;
        info.clear();
        overrideMenu = entered = listActive = false;
        changed = true;
        due = e.when + 110;
        return true;
    }
    map<int, string> mainNames, subNames;
    bool focus = false, loaded = false, changed = false, overrideMenu = false, entered = false,
         announced = false;
    bool keys[256]{};
    ULONGLONG due = 0, nextCaption = 0, retryAt = 0, lastTime = 0;
    int current = -1;
    bool sub = false;
    void init() {
        loaded = bank.load(home);
        descriptions.init(home);
        logmsg("Sound files %s", loaded ? "ready" : "missing or invalid");
        if (!speaker.init())
            logmsg("Prism not ready, will retry");
    }
    bool edge(int vk) {
        bool now = (GetAsyncKeyState(vk) & 0x8000) != 0, first = !keys[vk] && now;
        keys[vk] = now;
        return first;
    }
    bool afterPrompt(const string& s, ULONGLONG now) const {
        if (!qteAt || now < qteAt || now - qteAt >= 1600)
            return false;
        return s == "Success" || s == "Failed" || s == "Left side" || s == "Right side" ||
               (!activeCaption.empty() && s == activeCaption);
    }
    void speak(string s, bool manual = false) {
        if (!focus || s.empty())
            return;
        auto now = GetTickCount64();
        if (!manual && s == lastSpoken && now - lastTime < 350)
            return;
        bool append =
            !manual && monitor.playing && !storyPair.empty() &&
            (s == offline.tutorial() ||
             (s.starts_with(storyPair) && lastSpoken == offline.tutorial() && now - lastTime < 500));
        if (!manual && afterPrompt(s, now))
            append = true;
        if (!manual && s == descriptions.recent)
            append = true;
        if (!manual && !activeCaption.empty() && (s == activeCaption || s == offline.tutorial()) &&
            now - lastTime < 600 &&
            (lastSpoken == activeCaption || (!storyPair.empty() && lastSpoken.starts_with(storyPair))))
            append = true;
        if (!manual && now - lastTime < 600 && !activeCaption.empty()) {
            const auto side = [](const string& line) {
                return line == "Left side" || line == "Right side";
            };
            if ((s == activeCaption && side(lastSpoken)) || (side(s) && lastSpoken == activeCaption))
                append = true;
        }
        startupSpeech = 0;
        lastSpoken = s;
        lastTime = now;
        retry.clear();
        if (!speaker.say(s, !append)) {
            retry = s;
            retryAt = now + 1000;
        }
    }
    void distance(float pan) {
        if (loaded && cfg.get(Settings::Sound) < 4 && cfg.get(Settings::DistanceVolume) > 0) {
            if (!ping.play(bank.beacon(cfg.get(Settings::Sound), cfg.get(Settings::DistanceVolume), pan),
                           48000))
                speak("Distance audio unavailable");
        }
    }
    void health(int a, int b) {
        if (loaded && cfg.get(Settings::HealthVolume) > 0 && (a >= 0 || b >= 0)) {
            if (!hp.play(bank.health(a, b, cfg.get(Settings::HealthVolume)), 44100))
                speak("Health audio unavailable");
        }
    }
    void on(const Event& e) {
        string_view p = e.path;
        if (p.starts_with("_root."))
            p.remove_prefix(6);
        if (p == "LOADING_ICON_mc") {
            firstLoad.icon(e.value, e.when);
            if (practice.replacingFighters && e.value == "Off") {
                practice.replacingFighters = false;
                paused = false;
            }
        }
        if (p == "CommandArea_mc.CommandBase_ADD_mc") {
            qteOwner = e.player;
            qteButton = e.value == "Right"                 ? "Right"
                        : e.value == "RB"                  ? "Right bumper"
                        : e.value == "Y" || e.value == "X" ? e.value
                                                           : "";
            return;
        }
        if (p == "CommandArea_mc") {
            visibleQte.clear();
            if (e.value == "Start" && qteOwner == e.player && !qteButton.empty()) {
                visibleQte = qteButton;
                qteAt = e.when;
                if (cfg.get(Settings::Menus)) {
                    selection = qteButton;
                    info.clear();
                    listActive = overrideMenu = storyLine = false;
                    changed = true;
                    due = e.when;
                }
            } else {
                if (selection == qteButton) {
                    selection.clear();
                    changed = false;
                }
                if ((e.value == "Success" || e.value == "Failed") && cfg.get(Settings::Menus)) {
                    selection = e.value;
                    info.clear();
                    changed = true;
                    due = e.when;
                }
            }
            qteButton.clear();
            return;
        }
        bool text = e.type == 'T' || e.type == 'H';
        if ((p == "LOADING_ICON_mc" && e.value == "Loop") ||
            (p == "Round_mc" && e.value.starts_with("RD_")) ||
            (p.starts_with("Menu_mc.MainMenu_mc.Main") && e.value == "Select") || p == "Matchup") {
            // Simple Select reuses the fight HUD. Its clock can advance under the
            // loading screen with the old fighters still present.
            if (p != "LOADING_ICON_mc")
                practice.replacingFighters = false;
            paused = practice.replacingFighters;
            practice.simple = {};
            stageOwner = scrollSince = 0;
            stageName.clear();
            offline.bowl.reset();
            offline.hints.clear();
            offline.spokenHints.clear();
            offline.showingResults = false;
            offline.breakdown.clear();
            offline.bonus.clear();
            offline.bonusName.clear();
            if (p.starts_with("Menu_mc."))
                practice.clear();
            if (p == "Round_mc" || p.starts_with("Menu_mc."))
                offline.clearRage();
            if (p == "LOADING_ICON_mc") {
                pendingPage = false;
                storyPair.clear();
                named[0] = named[1] = -1;
                pairingAt = 0;
                // Story starts streaming the next fight underneath a visible line.
                // Keep a fresh subtitle across that loading icon, even in the same tick.
                if (storyLine && storyAt && e.when <= storyAt + 250)
                    return;
                selection.clear();
                listActive = overrideMenu = changed = false;
                lists.clear();
                help.clear();
                // The per-field On flags are set when entering Practice,
                // before the second loading screen, and retained by that movie.
                // A quick change moves the visible damage panel just before Loop.
                // The game does not send a second On when the new fight resumes.
                if (!practice.replacingFighters)
                    for (auto& side : practice.panel)
                        side.visible = false;
                choosingStage = -1;
                stageGuide[0].clear();
                stageGuide[1].clear();
                versus = false;
                waitingFor = -1;
                character[0].clear();
                character[1].clear();
                if (offline.loadingSpecial && e.when >= offline.loadingSpecial &&
                    e.when - offline.loadingSpecial < 6500) {
                    offline.loadingSpecial = 0;
                    selection = "Special Match. Loading";
                    info.clear();
                    changed = true;
                    due = e.when + 160;
                } else if (!info.empty() && infoWhen + 250 >= e.when) {
                    selection = info;
                    info.clear();
                    changed = true;
                    due = e.when + 220;
                }
            }
        }
        if (assignment(e, p))
            return;
        if (p.starts_with("CharacterInfo_") && has(p, ".CharacterInfo_mc.")) {
            if (waitingFor >= 0 || character[p.starts_with("CharacterInfo_R")].ends_with(". Random"))
                return;
            auto& best = offline.bowl.best;
            if (p.ends_with(".Score_mc"))
                best.start(e.value);
            if (has(p, "Score_mc.Int") && best.add(p, e.value))
                info = "Best score " + to_string(best.value);
            if (e.value.starts_with("Rank_")) {
                string name = e.value.substr(5);
                replaceAll(name, "+", " plus");
                if (p.ends_with("Rank_Power_mc"))
                    info = joined(info, "Power " + name);
                if (p.ends_with("Rank_Spin_mc"))
                    info = joined(info, "Spin " + name);
            }
            return;
        }
        bool was = dialog.active;
        bool reward = was && dialog.guide.find("Skip All") != string::npos;
        dialog.observe(e);
        if (!was && dialog.active) {
            windowSince = e.when;
            if (dialog.body.empty())
                selection.clear();
        }
        if (was && !dialog.active) {
            // A dismissed result window can still leave the previous help or
            // pause label in memory for a few frames. Wait for actual focus.
            changed = !selection.empty() && !offline.showingResults &&
                      (!paused || has(selection, "Begin Training") || has(selection, "checked") ||
                       has(selection, "Checked")) &&
                      !storyLine && !selection.starts_with("Menu button") &&
                      selection.find("PRESS ANY BUTTON") == string::npos && selection != character[0] &&
                      selection != character[1];
            // Consecutive reward windows alternate between large and small
            // templates. Don't announce the album in the gap between them.
            bool picker = stageOwner || (listActive && lists.active == Lists::Side);
            due = e.when + (reward ? 800 : selection.starts_with("Replay ") ? 425 : picker ? 350 : 200);
        }
        // Leaving the playback side picker for a match closes the whole
        // battle log after the dialog. Only restore the card on cancellation.
        if (p == "HelpArea_mc" && e.value == "End" && selection.starts_with("Replay ")) {
            selection.clear();
            changed = false;
        }
        if (dialog.changed && p.starts_with("WindowArea"))
            due = e.when + (dialog.document && !dialog.first ? 160 : 90);
        // Return to Story Mode closes the pause list via End_Window. Confirming
        // jumps straight to the album without a list End or a loading loop.
        // Wait for actual album focus so Cancel can still resume a paused movie.
        if ((p.starts_with("MainStory_mc.Photo_") || p.starts_with("CharaEpisode_mc.Photo_")) &&
            (e.value == "Select" || e.value == "Normal_Select")) {
            paused = listActive = false;
            lists.clear();
        }
        if (p == "TitleLabel" || (p == "DT_Story_mc" && e.value.empty()))
            openingLine.clear();
        if (p == "ChapterTitle_mc.DT_CHAPTER_TITLE_mc" && e.value == "<#invsub>")
            return;
        if (p.ends_with(".PlyaerNum_mc.DT_PLAYER_NUM_mc") && text && !e.value.empty()) {
            pauseTitle = clean(e.value);
            pauseTitleAt = e.when;
        }
        auto& simple = practice.simple;
        auto update = simple.observe(e, p);
        if (update != SimpleSelect::Unrelated) {
            if (update == SimpleSelect::Quiet)
                return;
            if (update == SimpleSelect::Commit) {
                // Both columns change when either side is edited. The first Confirm can
                // still be undone. Only the CPU's final Confirm starts a new fight.
                practice.replacingFighters = true;
                auto& left = simple.panel[0].values[2];
                auto& right = simple.panel[1].values[2];
                if ((left == "LEFT" && right == "RIGHT") || (left == "RIGHT" && right == "LEFT"))
                    monitor.playerOne = left == "RIGHT";
            }
            selection = simple.read(update == SimpleSelect::Value);
            info.clear();
            overrideMenu = entered = listActive = pendingPage = storyLine = false;
            if (update == SimpleSelect::Value && !selection.empty())
                schedulePicker(e.when);
            else {
                scrollSince = 0;
                changed = !selection.empty();
                due = e.when + 55;
            }
            return;
        }
        string extra;
        bool refresh = false;
        if (menus.observe(e, p, extra, refresh, selection)) {
            if (refresh || !extra.empty()) {
                pendingPage = refresh;
                if (!refresh) {
                    // Mapping may light the button that opened its input test
                    // before we have announced how to leave it.
                    if (menus.buttons.test && changed && selection.starts_with("Check button input.") &&
                        !extra.starts_with("Check button input"))
                        selection = joined(joined("Check button input", menus.buttons.guide), extra);
                    else
                        selection = extra;
                }
                info.clear();
                overrideMenu = entered = listActive = storyLine = false;
                changed = true;
                due = e.when + (menus.buttons.test ? 28 : 105);
            }
            return;
        }
        string offlineLine;
        if (practice.observe(e, p, offlineLine) || offline.observe(e, p, offlineLine)) {
            if (!offlineLine.empty()) {
                if (p == "ChapterTitle_mc" && !openingLine.empty()) {
                    if (cfg.get(Settings::Captions))
                        offlineLine =
                            cfg.get(Settings::Menus) ? joined(offlineLine, openingLine) : openingLine;
                    openingLine.clear();
                }
                if (p == "Matchup")
                    help = offline.matchGuide;
                else if (has(p, "ButtonHelp_"))
                    help = offline.bowl.controls;
                else if (p.starts_with("Thorw_") || has(p, "_Area_mc"))
                    help.clear();
                selection = offlineLine;
                info.clear();
                storyLine = p == "DT_Story_mc" || p == "Caption_mc.DT_Caption_mc";
                overrideMenu = entered = listActive = false;
                changed = true;
                due = e.when + (p.starts_with("Result_mc") || offline.bowl.showStriker ? 240 : 65);
                if (storyLine) {
                    storyAt = e.when;
                    if (!offline.title.empty() && p == "DT_Story_mc") {
                        openingLine = offlineLine;
                        due = e.when + 2600;
                    }
                }
                if (p == "ChapterTitle_mc" && !cfg.get(Settings::Menus) &&
                    offlineLine == offline.storyText)
                    storyLine = true;
            } else if (p == "DT_Story_mc" && offline.storyText.empty() && storyLine) {
                selection.clear();
                changed = storyLine = false;
            }
            return;
        }
        if (p == "HelpArea_mc.Help_mc.DT_Help_mc" && text &&
            (e.value == "<#menu> Skip" || e.value == "<#decide> Next")) {
            help = clean(e.value);
            if (!offline.episode && !listActive && activeCaption.empty() &&
                (!storyAt || e.when > storyAt + 1200)) {
                selection = help;
                info.clear();
                overrideMenu = entered = storyLine = false;
                changed = true;
                due = e.when + 100;
            }
            return;
        }
        if (text && p == "ChapterTitle_mc.DT_CHAPTER_NUM_mc") {
            chapter = clean(e.value);
            return;
        }
        if (text && (p == "ChapterTitle_mc.DT_CHAPTER_TITLE_mc" ||
                     p == "PrologueText_mc.Text_mc.DT_PROLOGUE_TEXT_mc")) {
            selection = clean(e.value);
            if (p.starts_with("ChapterTitle_mc"))
                selection = joined(chapter, selection);
            else if (!help.empty())
                selection = joined(selection, help);
            storyLine = false;
            info.clear();
            entered = overrideMenu = listActive = false;
            changed = !selection.empty();
            due = e.when + 160;
            return;
        }
        if (e.value == "Decide" && (p == "Main_mc.PlaySide_L_mc" || p == "Main_mc.PlaySide_R_mc"))
            monitor.playerOne = p == "Main_mc.PlaySide_R_mc";
        if (p == "Command_Help_mc") {
            if (e.value == "Start" && !commandHelp) {
                previousMove = selection;
                commandHelp = true;
                selection =
                    "Move list help. A white arrow means tap, a dark arrow means hold. A star in a "
                    "command means return to neutral. Press bracketed buttons quickly. The four buttons "
                    "in reading order are left punch, right punch, left kick and right kick. Press "
                    "highlighted buttons together. Power crush absorbs mid and high attacks. Homing "
                    "catches sidesteps. Screw spins an airborne opponent down. Wall bounce rebounds an "
                    "opponent off a wall. Stars rate combo difficulty.";
            } else if (e.value == "End" && commandHelp) {
                selection = previousMove;
                commandHelp = false;
            } else
                return;
            changed = true;
            due = e.when + 75;
            return;
        }
        if (p == "ListArea_mc" && e.site == 0x4f6d95 && e.value == "Start")
            paused = true;
        if (p == "ListArea_mc" && (e.value == "End" || e.value == "Off"))
            paused = false;
        if (p == "MainMenu_mc") {
            if (e.value == "Start" || e.value == "End" || e.value == "Off") {
                practice.simple = {};
                practice.replacingFighters = false;
            }
            if (e.value == "On" && e.site == 0x537037) {
                paused = false;
                selection.clear();
                info.clear();
                changed = false;
                listActive = false;
                return;
            }
            if (e.value == "Start" || e.value == "On" || e.value == "Black")
                paused = true;
            if (e.value == "End" || e.value == "Off") {
                paused = false;
                activeTab = -1;
                newTab.clear();
                selection.clear();
                changed = false;
                listActive = false;
                lists.clear();
            }
        }
        if (p == "MainMenu_mc.Menu_mc" && e.value.starts_with("Row_")) {
            // Row state arrives before the text, and can precede the row count too.
            lists.items[Lists::Practice].clear();
        }
        if (p.starts_with("MainMenu_mc.NavigationBar_mc")) {
            if (text) {
                int i = indexAfter(p, ".DT_NAVI_");
                if (i >= 0)
                    tabNames[i] = clean(e.value);
            } else if (e.value.starts_with("Navi_")) {
                int i = indexAfter(e.value, "Navi_");
                if (i != activeTab)
                    newTab = tabNames[i];
                activeTab = i;
            }
        }
        if (p == "CommandList_mc.CharaName_mc.DT_NAME_mc" && text)
            moveName = clean(e.value);
        if (p.starts_with("CommandList_mc.CommandList_Select_mc.Row_")) {
            int i = indexAfter(p, ".Row_");
            if (e.value == "Sample_Select") {
                sampleRow = i;
                damage.clear();
            }
            if (i == sampleRow && p.ends_with(".DT_DAMAGE_COMMAND_mc") && text)
                damage = clean(e.value);
        }
        if (p == "CommandList_mc" && e.value == "End") {
            damage.clear();
            sampleRow = -1;
            moveName.clear();
        }
        if (p == "StageSelect_mc" && e.value == "Start") {
            stageOwner = e.player;
            stageName.clear();
            scrollSince = 0;
            stageFlags.clear();
            return;
        }
        if (stageOwner && !stageName.empty() && e.player == stageOwner &&
            p == "StageSelect_mc.StagePanel_mc" && e.value == "Decide" && choosingStage < 0) {
            // A random pick still shows a question mark here. Keep its result private.
            selection = joined("Stage confirmed", stageName);
            info.clear();
            changed = true;
            due = e.when + 35;
            return;
        }
        if (e.value == "End" || e.value == "Off") {
            // Back to character select or the main menu can close only the help strip.
            bool stripEnd = p == "HelpArea_mc" && e.value == "End";
            bool sideExit = stripEnd && listActive && lists.active == Lists::Side;
            bool gridExit = stageOwner && ((p == "StageSelect_mc" && e.player == stageOwner) ||
                                           (stripEnd && choosingStage < 0));
            if (sideExit || gridExit) {
                if (sideExit) {
                    lists.clear();
                    listActive = false;
                }
                stageOwner = scrollSince = 0;
                stageName.clear();
                selection.clear();
                info.clear();
                changed = false;
            }
            if (p == "HelpArea_mc") {
                help.clear();
                dialog.guide.clear();
            }
            if (p == "InfoArea_mc")
                info.clear();
            if (p == "ListArea_mc" && listActive && e.player == lists.owner) {
                selection.clear();
                lists.clear();
                listActive = false;
                changed = false;
            }
        }
        if (e.value == "End" &&
            (p == "SlotSelect_mc.SlotSelect_L_mc" || p == "SlotSelect_mc.SlotSelect_R_mc")) {
            selection = character[p.ends_with("_R_mc")];
            listActive = false;
            changed = !selection.empty();
            due = e.when + 110;
            return;
        }
        if (lists.observe(e, p)) {
            storyLine = false;
            selection = lists.line();
            if (pauseTitleAt && e.when <= pauseTitleAt + 350 && has(p, "Level1_mc")) {
                selection = joined(pauseTitle, selection);
                pauseTitleAt = 0;
            }
            if (!listActive || lists.active == Lists::Sub || lists.active == Lists::Side)
                info.clear();
            listActive = true;
            overrideMenu = false;
            entered = false;
            changed = true;
            due = e.when + 95;
            return;
        }
        if (text && p.ends_with("DT_Info_L0_mc")) {
            infoWhen = e.when;
            info = clean(e.value);
            return;
        }
        if (e.type == 'M') {
            info.clear();
            overrideMenu = false;
            entered = false;
            selection = clean(e.value);
            commandHelp = false;
            if (p == "SampleCombo")
                selection = joined(selection, damage);
            if (!moveName.empty()) {
                selection = joined(moveName, selection);
                moveName.clear();
            }
            changed = true;
            due = e.when + 65;
            return;
        }
        if (stageOwner && e.player != stageOwner && (e.type == 'G' || p.starts_with("StageSelect_mc.")))
            return;
        if (p.starts_with("StageSelect_mc.InfoPanel_mc.Gimmick_mc.Icon_")) {
            auto name = string(p.substr(p.find("Icon_") + 5));
            if (name.ends_with("_mc"))
                name.resize(name.size() - 3);
            stageFlags[name] = e.value == "On";
            return;
        }
        if (p.ends_with("StagePanel_mc.Icon_Lock_L_mc")) {
            stageFlags["Locked"] = e.value == "On";
            return;
        }
        if (e.type == 'C' || e.type == 'G') {
            if (e.type == 'C') {
                bool right = e.path == "CharacterRight";
                auto pick = joined(right ? "Right" : "Left", clean(e.value));
                if (e.value == "Random" && character[right] == pick)
                    return;
                character[right] = pick;
                if (waitingFor >= 0 && e.when <= assignmentWhen + 180)
                    return;
                if (selection == character[right] ||
                    (listActive && (lists.active == Lists::CostumeL || lists.active == Lists::CostumeR)))
                    return;
            }
            listActive = false;
            info.clear();
            overrideMenu = false;
            entered = false;
            selection = clean(e.value);
            if (e.type == 'G') {
                stageName = selection;
                if (choosingStage >= 0) {
                    selection = joined("Player " + to_string(1 + choosingStage) + " selects the stage",
                                       selection);
                    help = joined("Player 1. " + stageGuide[0], "Player 2. " + stageGuide[1]);
                } else
                    selection = joined("Stage", selection);
                if (e.value != "Random")
                    for (auto& [name, on] : stageFlags)
                        if (on) {
                            string n = name;
                            replaceAll(n, "Break", " break");
                            info = joined(info, n);
                        }
            } else
                selection = joined(e.path == "CharacterLeft" ? "Left" : "Right", selection);
            if (e.type == 'G')
                schedulePicker(e.when);
            else {
                if (waitingFor >= 0)
                    info = controllerPrompt();
                changed = true;
                due = e.when + 85;
            }
            return;
        }
        if (p.ends_with("DT_Help_mc") && text) {
            help = clean(e.value);
            return;
        }
        if (text && p.ends_with("DT_OperationMessage_mc")) {
            selection = joined("Tekken 7", clean(e.value));
            info.clear();
            changed = true;
            due = e.when + 120;
            return;
        }
        if (e.type == 'A' || e.type == 'V') {
            selection = e.value;
            overrideMenu = true;
            changed = true;
            due = e.when;
            info.clear();
            if (focus && e.type == 'V') {
                if (e.site == Settings::FighterPan) {
                    int volume = cfg.get(Settings::DistanceVolume);
                    ping.stop();
                    if (loaded && volume > 0 &&
                        !ping.play(bank.panPreview(cfg.get(Settings::Sound), volume,
                                                   cfg.get(Settings::FighterPan)), 48000))
                        speak("Fighter panning preview unavailable");
                } else if (e.site <= 1) {
                    ping.stop();
                    distance(.48f);
                } else {
                    hp.stop();
                    if (cfg.get(Settings::Health))
                        health(80, 40);
                }
            }
            return;
        }
        int i = indexAfter(p, "Menu_mc.MainMenu_mc.Main");
        int j = indexAfter(p, "Menu_mc.SubMenu_mc.SubMenu_Base_mc.Sub");
        if (e.type == 'R')
            j = int(e.site);
        if (i >= 0 || j >= 0) {
            if (p.ends_with(".NewMark_mc") || p.ends_with(".Mark_mc")) {
                if (menus.markOwner != e.player) {
                    menus.markOwner = e.player;
                    menus.marks[0].clear();
                    menus.marks[1].clear();
                }
                menus.marks[j >= 0][j >= 0 ? j : i] = e.value == "On" || e.value == "New";
                return;
            }
            if (text && !has(p, "Glow") && has(p, "DT_Button_")) {
                if (i == 0 && mainNames[0] != clean(e.value)) {
                    menus.marks[0].clear();
                    menus.marks[1].clear();
                }
                if (i >= 0)
                    mainNames[i] = clean(e.value);
                else
                    subNames[j] = clean(e.value);
            } else if ((e.value == "Select" &&
                        p.find('.', p.rfind(i >= 0 ? ".Main" : ".Sub") + 1) == p.npos) ||
                       e.type == 'R') {
                listActive = pendingPage = false;
                lists.clear();
                sub = j >= 0;
                if (!sub) {
                    monitor.playerOne = 0;
                    offline = {};
                    storyLine = false;
                }
                current = sub ? j : i;
                selection = (sub ? subNames : mainNames)[current];
                if (e.player == menus.markOwner && menus.marks[sub][current])
                    selection = joined(selection, "New");
                if (e.type != 'R')
                    info.clear();
                int menuIndex = readAt<int>(base + 0x34d67a8);
                entered = sub && unsigned(menuIndex) < 14 &&
                          readAt<int>(base + 0x343da08 + menuIndex * 4) == 7;
                overrideMenu = false;
                changed = true;
                due = e.when + 80;
            }
        }
    }
    string withInfo(string line) const {
        if (!line.empty() && dialog.body.empty() && info != dialog.choice &&
            infoWhen + 250 >= windowSince)
            return joined(line, info);
        return line;
    }
    string repeat() {
        if (dialog.active) {
            string line = withInfo(dialog.repeat());
            return choosingStage >= 0 ? joined("Player " + to_string(choosingStage + 1), line) : line;
        }
        if (practice.simple.active())
            return joined(practice.simple.read(), help);
        if (menus.current != Menus::None) {
            auto all = menus.read(true);
            if (!all.empty()) {
                if (menus.current == Menus::Editor && menus.wardrobe.view == Wardrobe::Viewer)
                    return joined(all, menus.wardrobe.controls());
                return joined(all, help);
            }
        }
        if (!listActive && !paused && !menus.replay.controls.empty())
            return joined(activeCaption,
                          joined(joined("Replay", menus.replay.status), menus.replay.controls));
        if (!visibleQte.empty() && !paused && GetTickCount64() - qteAt < 8000)
            return visibleQte;
        if (!activeCaption.empty() && !paused && !listActive)
            return activeCaption;
        if (!paused && !descriptions.recent.empty())
            return descriptions.recent;
        if (!paused && !listActive && !offline.tutorial().empty())
            return offline.tutorial();
        if (monitor.playing && !paused && !listActive) {
            auto stats = practice.read(monitor.seat);
            if (!stats.empty())
                return stats;
        }
        return overrideMenu ? selection : joined(joined(selection, info), help);
    }
    string takeMenu(ULONGLONG now) {
        if (((dialog.active && dialog.changed) || changed) && now >= due) {
            string line;
            if (pendingPage) {
                selection = menus.read();
                pendingPage = false;
            }
            if (dialog.active) {
                bool firstChoice = dialog.first;
                line = dialog.take();
                if (line.empty() && changed)
                    line = dialog.repeat();
                line = withInfo(line);
                if (firstChoice && choosingStage >= 0 && !line.empty())
                    line = joined("Player " + to_string(choosingStage + 1), line);
            } else {
                line = overrideMenu ? selection : joined(selection, info);
                if (listActive && lists.active == Lists::Practice && !newTab.empty()) {
                    line = joined(newTab, line);
                    newTab.clear();
                }
                if (entered && !overrideMenu && current == 0)
                    line = joined(line, "Up for Accessibility, or press F4");
            }
            changed = false;
            // The first caption can start during the debounce of the movie's
            // Skip prompt. Keep the guide on F7 without interrupting that line.
            if (!dialog.active && line == "Menu button Skip" && !activeCaption.empty() &&
                cfg.get(Settings::Captions))
                return {};
            if (storyLine && !dialog.active && selection == offline.storyText) {
                openingLine.clear();
                return cfg.get(Settings::Captions) ? line : string{};
            }
            if (overrideMenu || cfg.get(Settings::Menus) || dialog.active)
                return line;
        }
        if (!dialog.active && !paused && cfg.get(Settings::Menus)) {
            // Releasing Assist restores the basic combo list, sometimes on top
            // of a voiced line. Keep the list on F7, but don't interrupt a
            // subtitle to repeat it. The brief Rage Art control takes priority.
            if (offline.hintDue && !activeCaption.empty() && cfg.get(Settings::Captions)) {
                auto quick = offline.hints.find(0);
                if ((quick == offline.hints.end() || !quick->second.showing) &&
                    offline.tutorial().find("Basic Combo") != string::npos)
                    return {};
            }
            return offline.takeHints(now);
        }
        return {};
    }
    void tick(const deque<Event>& events) {
        auto now = GetTickCount64();
        DWORD pid = 0;
        auto fg = GetForegroundWindow();
        GetWindowThreadProcessId(fg, &pid);
        bool prev = focus;
        focus = pid == GetCurrentProcessId() && !IsIconic(fg);
        if (prev && !focus) {
            ping.stop();
            hp.stop();
            bowlSound.stop();
            retry.clear();
            descriptions.stop();
            startupSpeech = 0;
        }
        firstLoad.observe();
        for (auto& e : events)
            on(e);
        if (cfg.dirty.exchange(false) && !cfg.save())
            speak("Could not save accessibility settings");
        if (!focus) {
            battle(now);
            return;
        }
        if (!announced) {
            announced = true;
            speak(loaded ? "Devil's Resonance. F8 repeats. Find Accessibility under Options."
                         : "Devil's Resonance. Sound files are missing or invalid.");
        }
        auto movie = firstLoad.view(movies::latest(), now);
        checkStartup(movie, now);
        if (!retry.empty() && now >= retryAt) {
            if (speaker.say(retry))
                retry.clear();
            retryAt = now + 2000;
        }
        if (!prev && (!selection.empty() || dialog.active)) {
            changed = true;
            due = now + 100;
        }
        if (now >= nextCaption) {
            nextCaption = now + 50;
            string cap = readableCaption(clean(caption()));
            bool letter = cap.empty() && !paused && !listActive && movies::jackLetter(movie);
            if (cap.empty() && !paused && !listActive)
                cap = movies::printedCaption(movie, now);
            if (cap != activeCaption) {
                activeCaption = cap;
                if (!cap.empty() && cfg.get(Settings::Captions) && !dialog.active &&
                    (!letter || announcedLetter != movie.serial)) {
                    if (letter)
                        announcedLetter = movie.serial;
                    speak(cap);
                }
            }
        }
        auto automatic = takeMenu(now);
        if (!automatic.empty())
            speak(automatic);
        if (edge(VK_F6)) {
            cfg.change(Settings::Description, 1);
            speak(cfg.line(Settings::Description), true);
        }
        auto review = descriptions.review(movie, now, paused || listActive, edge(VK_F3));
        if (!review.empty()) {
            descriptions.stop();
            speak(review, true);
            if (review != "No scene description yet" && review != "No movie playing")
                startupVoice(movie, review);
        }
        auto description = descriptions.tick(
            movie, now, !dialog.active && !paused && !listActive && !monitor.playing,
            (now < lastTime + 800) || (!activeCaption.empty() && cfg.get(Settings::Captions)),
            cfg.get(Settings::Description));
        if (!description.empty()) {
            speak(description);
            startupVoice(movie, description);
        }
        if (edge(VK_F10)) {
            cfg.change(Settings::Sound, 1);
            speak(cfg.line(Settings::Sound), true);
            ping.stop();
            distance(.35f);
        }
        if (edge(VK_F5)) {
            seatChanged = now;
            cfg.change(Settings::Seat, 1);
            speak(cfg.line(Settings::Seat), true);
        }
        battle(now);
        if (!paused && !dialog.active && cfg.get(Settings::Sound) < 4)
            offline.bowl.tone(now, bowlSound, cfg.get(Settings::DistanceVolume));
        bool prevStat = edge(VK_F1), nextStat = edge(VK_F2);
        if ((prevStat || nextStat) && !dialog.active && menus.canReview()) {
            int delta = nextStat ? 1 : -1;
            auto stat =
                menus.current == Menus::Stats ? menus.profile.read(delta) : menus.board.read(delta);
            if (!stat.empty()) {
                selection = stat;
                speak(stat, true);
            }
        }
        if (edge(VK_F7)) {
            string guide = dialog.active ? dialog.guide : help;
            if (!dialog.active && menus.current == Menus::Editor &&
                menus.wardrobe.view == Wardrobe::Viewer)
                guide = menus.wardrobe.controls();
            if (!dialog.active && menus.current == Menus::Rankings && !menus.board.details &&
                !menus.board.gridOpen)
                guide = joined(
                    guide,
                    "Left and right bumper change rankings. Menu button your rank. X change filter");
            if (!dialog.active && !menus.buttons.guide.empty())
                guide = menus.buttons.guide;
            if (!dialog.active && !paused && !listActive && !menus.replay.controls.empty())
                guide = menus.replay.controls;
            if (!dialog.active && menus.canReview())
                guide = joined(guide, "F1 previous row. F2 next row. F8 read page");
            if (choosingStage >= 0)
                guide = dualHelp();
            if (!dialog.active && !paused && !listActive && !offline.tutorial().empty())
                guide = offline.tutorial();
            if (!dialog.active && !paused && !offline.bowl.controls.empty())
                guide = offline.bowl.controls;
            if (!dialog.active && overrideMenu)
                guide = selection.starts_with("Options. Accessibility") ||
                                selection.starts_with("Accessibility. Confirm")
                            ? "Confirm to open Accessibility, or up or down for the other options"
                            : "Up or down to select. Left or right to change. Confirm to preview. Back "
                              "to close.";
            speak(guide.empty() ? "No button guide" : guide, true);
        }
        if (edge(VK_F8)) {
            const bool letter = !dialog.active && movies::jackLetter(movie) &&
                                (descriptions.pausedTrack == movie.serial || now <= movie.updated + 300);
            bool title = !dialog.active && movie.clip == "TITLE_LOOP" && now <= movie.updated + 300 &&
                         selection.starts_with("Tekken 7");
            auto line = letter ? movies::letterText(movie) : title ? selection : repeat();
            const bool repeatedScene = !title && !line.empty() && line == descriptions.recent;
            if (movies::startup(movie.clip))
                descriptions.stop();
            speak(line.empty() ? "No active text" : line, true);
            if (repeatedScene)
                startupVoice(movie, line);
        }
    }
};
