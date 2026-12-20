#pragma once
// Tekken Bowl uses animated digit clips and separate on-screen control hints.
struct Bowl {
    struct Digits {
        int count = 0, value = 0, seen = 0;
        void start(const string& label) {
            *this = {};
            count = indexAfter(label, "Digit");
        }
        bool add(string_view p, const string& v) {
            int i = indexAfter(p, ".Int"), n = indexAfter(v, "Num");
            if (i < 1 || i > count || count > 6 || n < 0 || n > 9)
                return false;
            int place = 1;
            for (int j = 1; j < i; ++j)
                place *= 10;
            value += place * (n - value / place % 10);
            seen |= 1 << (i - 1);
            return seen == ((1 << count) - 1);
        }
    } best, score, speed, striker[3];
    bool showStriker = false;
    string strikeInfo() const {
        auto balls = striker[2].value;
        return "Frame " + to_string(striker[0].value) + ". Score " + to_string(striker[1].value) + ". " +
               to_string(balls) + (balls == 1 ? " ball" : " balls");
    }
    string bowler, frame, unit, controls, shot, remaining, total;
    string buttons[6], actions[6];
    int count = 0, gauge = 0;
    ULONGLONG nextTone = 0, lastMeter = 0;
    float curve = 0, power = 0;
    bool right = false;
    string summary() const { return joined(joined(shot, total), remaining); }
    void reset() {
        showStriker = false;
        gauge = 0;
        controls.clear();
        frame.clear();
        bowler.clear();
        shot.clear();
        total.clear();
        remaining.clear();
    }
    bool meter(const Event& e, string_view p) {
        if (e.type == 'B') {
            if (gauge && right == (p == "MeterR")) {
                float c = 0, w = 0;
                if (sscanf_s(e.value.c_str(), "%f %f", &c, &w) == 2 && isfinite(c) && isfinite(w)) {
                    curve = clamp(c, -1.f, 1.f);
                    power = clamp(w, 0.f, 1.f);
                    lastMeter = e.when;
                }
            }
            return true;
        }
        if (p == "Gauge_L_Area_mc" || p == "Gauge_R_Area_mc" || p == "PowerGauge_L_Area_mc" ||
            p == "PowerGauge_R_Area_mc") {
            if (e.value == "Start") {
                gauge = p.starts_with("Power") ? 2 : 1;
                right = has(p, "_R_");
                nextTone = 0;
                lastMeter = 0;
            } else if (e.value == "End")
                gauge = 0;
            return true;
        }
        if (p.ends_with("Power_Bar_mc") && (e.value == "Decide" || e.value == "SpeedUp")) {
            gauge = 0;
            return true;
        }
        return false;
    }
    bool observe(const Event& e, string_view p, string& out) {
        auto& v = e.value;
        if (meter(e, p))
            return true;
        if (p == "StrikerInfo_Area_mc") {
            showStriker = v == "Start";
            return true;
        }
        if (p.starts_with("StrikerInfo_Area_mc.StrikerInfo_mc.")) {
            int i = has(p, "StrikerFrame")   ? 0
                    : has(p, "StrikerScore") ? 1
                    : has(p, "StrikerBall")  ? 2
                                             : -1;
            if (i < 0)
                return true;
            if (v.starts_with("Digit"))
                striker[i].start(v);
            else if (striker[i].add(p, v) && i == 2 && showStriker && count == 2 && !controls.empty()) {
                out = joined(strikeInfo(), controls);
            }
            return true;
        }
        if (p.starts_with("Thorw_")) {
            if (p.ends_with("Moji_PLAYER_mc"))
                bowler = v == "P1" ? "Player 1" : v == "P2" ? "Player 2" : "";
            if (p.ends_with("Moji_FRAME_mc")) {
                int f = indexAfter(v, "Frame");
                if (f > 0)
                    frame = joined(has(p, "_2P_") ? bowler : "", "Frame " + to_string(f));
            }
            if (p.ends_with("Moji_THROW_mc")) {
                int t = indexAfter(v, "Throw");
                if (t > 0)
                    out = joined(frame, "Throw " + to_string(t));
                shot.clear();
                remaining.clear();
                total.clear();
            }
            return true;
        }
        if (p.starts_with("ButtonHelp_") && has(p, "_Area_mc")) {
            if (p.ends_with("_Area_mc") && v == "End") {
                controls.clear();
                return true;
            }
            if (p.ends_with(".ButtonHelp_mc") && v.starts_with("Num")) {
                count = clamp(indexAfter(v, "Num"), 0, 6);
                for (int i = 0; i < count; ++i) {
                    buttons[i].clear();
                    actions[i].clear();
                }
            }
            int i = indexAfter(p, ".Line");
            if (i >= 0 && i < count) {
                if (p.ends_with("DT_Button_mc"))
                    buttons[i] = clean(v);
                if (p.ends_with("DT_Help_mc"))
                    actions[i] = clean(v);
                string line;
                for (int j = count - 1; j >= 0; --j) {
                    if (actions[j].empty() || buttons[j].empty())
                        return true;
                    line = joined(line, clean(buttons[j] + " " + actions[j]));
                }
                if (gauge)
                    line = joined(gauge == 2 ? "Power" : "Curve", line);
                if (controls != line) {
                    controls = line;
                    out = showStriker && count == 2 ? joined(strikeInfo(), controls) : controls;
                }
            }
            return true;
        }
        if (p.starts_with("Speed_Area_mc.")) {
            if (p.ends_with(".Speed_Unit_mc"))
                unit = v == "kmh" ? "kilometers per hour" : "miles per hour";
            if (p.ends_with(".Speed_Value_mc"))
                speed.start(v);
            if (has(p, "Speed_Value_mc.Int") && speed.add(p, v))
                out = to_string(speed.value / 10) + "." + to_string(speed.value % 10) + " " + unit;
            return true;
        }
        if (p.starts_with("TableArea_mc.") && has(p, ".Frame")) {
            if (e.site == 0x28848b && has(p, ".Throw")) {
                int n = indexAfter(v, "Num");
                if (n >= 0)
                    shot = to_string(n) + (n == 1 ? " pin" : " pins");
                else if (v == "Gutter" || v == "Strike" || v == "Spare" || v == "Miss")
                    shot = v;
                if (!shot.empty())
                    out = summary();
            }
            if (p.ends_with(".Score_mc"))
                score.start(v);
            if (p.starts_with("TableArea_mc.") && has(p, ".Score_mc.Int") && score.add(p, v) &&
                !shot.empty()) {
                total = "Score " + to_string(score.value);
                out = summary();
            }
            return true;
        }
        if (has(p, "_Area_mc.Pins_mc.Pin")) {
            int i = indexAfter(p, ".Pin");
            if (i == 1)
                remaining.clear();
            if (v == "On" && i > 0 && i <= 10)
                remaining += remaining.empty() ? "Standing pins " + to_string(i) : ", " + to_string(i);
            if (i == 10 && !remaining.empty())
                out = summary();
            return true;
        }
        if (p == "Gutter_Area_mc" || p == "Strike_Area_mc" || p == "Spare_Area_mc") {
            if (v == "Start") {
                shot = string(p.substr(0, p.find('_')));
                out = summary();
            }
            return true;
        }
        return false;
    }
    // Read the same values the UI uses to rotate and fill its two meters.
    using Update = void (*)(U, U);
    static inline Update update{};
    static void draw(U screen, U context) {
        for (int i = 0; i < 2; ++i) {
            U offset = screen + i * 0x68;
            if (readAt<unsigned char>(offset + 0x55)) {
                char value[60];
                auto c = readAt<float>(offset + 0x34), w = readAt<float>(offset + 0x30);
                if (isfinite(c) && isfinite(w) && abs(c) <= 2 && abs(w) <= 2) {
                    sprintf_s(value, "%.4f %.4f", c, w);
                    emit('B', base + 0x282560, readAt<U>(screen + 0x28), i ? "MeterR" : "MeterL", value);
                }
            }
        }
        update(screen, context);
    }
    static bool attach() { return hook(0x282560, &draw, &update); }
    void tone(ULONGLONG now, cues::Channel& channel, int volume) {
        if (!gauge || !lastMeter || now < nextTone || now > lastMeter + 120 || volume <= 0)
            return;
        float pan = gauge == 1 ? curve : 0;
        float frequency = gauge == 1 ? 540.f + curve * 190.f : 320.f + power * 670.f;
        nextTone = now + 65;
        cues::Samples data;
        constexpr int frames = 1728;
        data.reserve(frames * 2);
        for (int i = 0; i < frames; ++i) {
            float envelope = sin(3.141593f * i / frames);
            float v = sin(6.283185f * frequency * i / 48000) * envelope * envelope *
                      clamp(volume, 0, 100) * 100.f;
            data.push_back(short(v * sqrt(.5f * (1 - pan))));
            data.push_back(short(v * sqrt(.5f * (1 + pan))));
        }
        channel.play(move(data), 48000);
    }
};