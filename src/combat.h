#pragma once
namespace combat {
struct Frame {
    U hud{};
    ULONGLONG time{};
    int id[2]{-1, -1};
    int current[2]{}, maximum[2]{}, facing[2]{}, mode{};
    float distance[2]{}, pos[2][3]{};
    unsigned clock[2]{};
    bool visible = false, reverse = false;
};
static mutex sync;
static Frame latest;
static void (*stock)(U, int, int, int);
// Captures the four arguments Tekken sends to its life bar routine. Only combine
// samples from the same pass of the gauge loop. No lookup of enemy actions or moves.
static void update(U hud, int current, int maximum, int bar) {
    const auto site = (U)_ReturnAddress() - base;
    stock(hud, current, maximum, bar);
    if (site != 0x4c36eb || unsigned(bar) > 1)
        return;
    bool reverse = readAt<unsigned char>(hud + 0x43) != 0;
    int who = bar ^ int(reverse);
    static Frame pair;
    if (!who) {
        pair = {};
        pair.hud = hud;
        pair.reverse = reverse;
    }
    if (pair.hud != hud || reverse != pair.reverse)
        return;
    pair.current[who] = current;
    pair.maximum[who] = maximum;
    if (!who)
        return;
    pair.visible = readAt<unsigned char>(hud + 0x57) != 0 && readAt<unsigned char>(hud + 0x40) != 0;
    pair.mode = readAt<int>(base + 0x34d5b50);
    for (int i = 0; i < 2; i++) {
        U fighter = readAt<U>(base + 0x34e9970 + i * 8);
        if (pair.visible && pair.mode == 1 && fighter)
            sample(fighter + 0xdc, pair.id[i]);
        if (!fighter || !sample(fighter + 0x160, pair.pos[i]) ||
            !sample(fighter + 0x1450, pair.distance[i]) || !sample(fighter + 0x14cc, pair.facing[i]) ||
            !sample(fighter + 0xa70, pair.clock[i]))
            return;
    }
    pair.time = GetTickCount64();
    {
        lock_guard lock(sync);
        latest = pair;
    }
    pair.hud = 0;
}
static bool attach() { return hook(0x4c6930, &update, &stock); }
static Frame snapshot() {
    lock_guard lock(sync);
    return latest;
}
inline int percent(int hp, int cap) {
    // Tekken 7 uses 16.16 fixed point on the HUD. 175 HP is 11,468,800.
    // Widen before scaling and retain the fractional part for pitch boundaries.
    if (cap < 1 || hp < 0 || hp > cap)
        return -1;
    if (hp == 0 || hp == cap)
        return hp == 0 ? 0 : 100;
    return clamp(int((int64_t(hp) * 100) / cap), 1, 99);
}
struct Feedback {
    int own = -1, other = -1, side = 0;
    float pan = 0;
    bool pulse = false, clear = false, unavailable = false;
};
struct Monitor {
    ULONGLONG lastChange = 0, priorSample = 0, nextGauge = 0, lastPulse = 0;
    ULONGLONG candidateSince{};
    bool spinning = false;
    int hp[2]{-1, -1};
    unsigned marker = 0;
    int side = 0, candidate = 0, stable = 0, seat = -1;
    U hud = 0;
    bool playing = false;
    // The selected side determines the life-bar slot, even in single-player Practice.
    int playerOne = 0;
    void reset() {
        side = stable = candidate = 0;
        priorSample = candidateSince = 0;
        spinning = false;
        hp[0] = hp[1] = -1;
        playing = false;
        lastPulse = nextGauge = 0;
    }
    Feedback tick(const Frame& f, ULONGLONG now, bool allowed, bool request, bool readSide) {
        Feedback out;
        // The game thread may have posted a frame between reading the timer and
        // taking the snapshot. Avoid an unsigned age wrap and a false pause.
        now = max(now, f.time);
        int following = cfg.get(Settings::Seat) ^ playerOne;
        if (hud != f.hud || seat != following) {
            reset();
            hud = f.hud;
            seat = following;
            marker = 0;
            lastChange = 0;
        }
        if (f.clock[0] != marker) {
            if (f.clock[0] < marker)
                reset();
            marker = f.clock[0];
            lastChange = now;
        }
        int values[2] = {percent(f.current[seat], f.maximum[seat]),
                         percent(f.current[1 - seat], f.maximum[1 - seat])};
        if (!allowed || !f.visible || !f.hud || now - f.time > 180 || !lastChange ||
            now - lastChange > 220 || values[0] < 0 || values[1] < 0) {
            out.clear = playing;
            out.unavailable = request || readSide;
            if (playing)
                reset();
            return out;
        }
        playing = true;
        bool automatic = cfg.get(Settings::Health) != 0;
        if (request || (automatic && now >= nextGauge) || !values[0] || !values[1]) {
            bool both = request || hp[0] < 0 || hp[1] < 0;
            if (request || automatic) {
                if (both || cues::stepped(hp[0], values[0]))
                    out.own = hp[0] = values[0];
                if (both || cues::stepped(hp[1], values[1]))
                    out.other = hp[1] = values[1];
                if (out.own >= 0 || out.other >= 0)
                    nextGauge = now + 650;
            }
        }
        if (!values[0] || !values[1]) {
            out.unavailable = readSide;
            return out;
        }
        float gap = f.distance[0];
        int present = f.facing[0];
        if (present < 0 || present > 1 || !isfinite(gap) || gap < 0 || gap > 1.e6f) {
            out.unavailable = readSide;
            return out;
        }
        int actual = (present ^ seat ^ int(f.reverse)) ? 1 : -1;
        if (f.time != priorSample) {
            priorSample = f.time;
            if (candidate != actual) {
                // During an aerial cinematic the camera can cross the fighters
                // several times per second. Settle only repeated reversals.
                spinning = side && now < candidateSince + 500;
                candidateSince = now;
                candidate = actual;
                stable = 1;
            } else if (stable < 4)
                stable++;
        }
        if (spinning && now >= candidateSince + 350)
            spinning = false;
        if (spinning && !readSide)
            return out;
        if (stable >= 3 && side != actual) {
            side = actual;
            if (cfg.get(Settings::Side))
                out.side = side;
        }
        if (readSide) {
            out.side = side;
            out.unavailable = !side;
        }
        // Practice, Mishima Dojo measured 1,130 at contact, 2,000 at opening.
        // Do not recalibrate the cue when a fighter moves or play resumes.
        if (side != actual)
            return out;
        float ratio = clamp((gap - 1100.f) / 3200.f, 0.f, 1.f);
        unsigned interval = 165 + unsigned(1335 * ratio);
        if (cfg.get(Settings::Sound) != 4 && cfg.get(Settings::DistanceVolume) > 0 &&
            now - lastPulse >= interval) {
            out.pan = -side * (.2f + .7f * ratio);
            out.pulse = true;
            lastPulse = now;
        }
        return out;
    }
};
} // namespace combat