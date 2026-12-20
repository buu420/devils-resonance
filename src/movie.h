#pragma once
#include <sstream>
// Keep metadata on the game thread. This player preloads the next clip during
// fights. Only the advancing, started player may supply a movie clock.
namespace movies {
struct Playhead {
    string clip;
    unsigned serial{};
    int ms{};
    ULONGLONG updated{};
};
// These words are printed in the English video, with no caption-manager entry.
// Only expose them while the corresponding card or letter is on screen.
static bool jackLetter(const Playhead& head) {
    return head.clip == "EP28" && head.ms >= 200 && head.ms < 6790;
}
static string letterText(const Playhead& head) {
    if (!jackLetter(head))
        return {};
    string text =
        "G Corporation. Weapons Development Department. J Development Project. "
        "A, G C, N Y. B 7 6 5. April first. "
        "Jack 7 is hereby appointed Chief Humanoid Weapon of the G Corporation. "
        "All future accounts will be administered in accordance with references A A R and number "
        "1620. "
        "In your capacity as Chief Humanoid Weapon, you are authorized to exceed all approved "
        "expenditures "
        "as you deem appropriate for the furtherance and advancement of the G Corporation. "
        "You will also be commissioned an additional monthly allowance of 25 dollars for your own "
        "personal use.";
    // The camera moves down the page. The signature is out of shot at first.
    if (head.ms >= 2320)
        text += " Signed, Kazuya Mishima.";
    return text;
}
static string printedCaption(const Playhead& head, ULONGLONG now) {
    if (head.clip == "CH00_03" && head.ms >= 7350 && head.ms < 10800 &&
        (now <= head.updated || now - head.updated <= 300))
        return "Tekken 7";
    if (head.clip == "CH00_01" && head.ms >= 1050 && head.ms < 4550 &&
        (now <= head.updated || now - head.updated <= 300))
        return "Several decades ago";
    if (jackLetter(head) && (now <= head.updated || now - head.updated <= 300))
        return "Letter. Pause and press F8. Jack is appointed chief humanoid weapon.";
    if (head.clip != "CH16_01" || head.ms < 59100 || head.ms >= 67100 ||
        (now > head.updated && now - head.updated > 300))
        return {};
    return "Children begin by loving their parents; after a time they judge them; "
           "rarely, if ever, do they forgive them. Oscar Wilde.";
}
struct Task {
    string clip;
    U movie{};
    unsigned serial{};
    int frame = -1;
    bool started = false;
    int lastLog = -1;
};
static map<U, Task> tasks;
static unsigned generation;
static mutex sync;
static Playhead current;
static Playhead latest() {
    lock_guard guard(sync);
    return current;
}
using Load = U (*)(U, U, const char*, int, unsigned char, unsigned char, unsigned char, unsigned);
using Update = void (*)(U);
static Load prepare;
static Update start, update;
static bool startup(string_view s) {
    return s == "STARTUP_SPLASH" || s == "STARTUP_LOADING" || s == "BNE_LOGO_MOVIE" ||
           s == "TWIMTBP_1920X1080" || s == "OPENING" || s == "TITLE_LOOP" || s == "STARTUP_CARD_1" ||
           s == "STARTUP_CARD_2";
}
// A loading hitch can stall the first decoder for a second while the
// logo remains visible. Let an active line finish. A skip changes the
// serial immediately, and a stalled frame can never start a new line.
static bool expired(const Playhead& p, ULONGLONG now) {
    const bool logo = p.clip == "BNE_LOGO_MOVIE" || p.clip == "TWIMTBP_1920X1080";
    return now > p.updated + (logo ? 1300 : 210);
}
static string clipName(string s) {
    auto i = s.find_last_of("/\\");
    if (i != s.npos)
        s.erase(0, i + 1);
    if (auto ext = s.find('.'); ext != s.npos)
        s.resize(ext);
    for (auto& c : s)
        c = char(toupper(static_cast<unsigned char>(c)));
    if (s.size() > 48 || s.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789") != s.npos)
        return {};
    return s.starts_with("CH") || s.starts_with("EP") || s == "STAFFROLL" || startup(s) ? s : "";
}
// The native splash lasts less than a second here. Describe it during the
// first loading icon, after the mod greeting, only if our process displayed
// the window. Later loading screens and the -NoSplash switch never replay it.
struct FirstLoad {
    ULONGLONG since{};
    bool splash = false, finished = false;
    void observe() {
        if (finished || since || splash)
            return;
        HWND window = FindWindowW(L"SplashScreenClass", nullptr);
        DWORD pid = 0;
        if (window && IsWindowVisible(window) && GetWindowThreadProcessId(window, &pid) &&
            pid == GetCurrentProcessId())
            splash = true;
    }
    void icon(string_view value, ULONGLONG when) {
        if (!finished && !since && value == "Loop")
            since = when;
        if (since && value == "Off")
            finished = true;
    }
    Playhead view(Playhead actual, ULONGLONG now) {
        if (actual.serial)
            finished = true;
        if (finished || !since || now < since)
            return actual;
        int ms = int(min<ULONGLONG>(now - since, 60000));
        // Two reserved serials keep virtual loading cues separate from movie tasks.
        if (splash && ms < 7660)
            return {"STARTUP_SPLASH", ~1u, ms, now};
        return {"STARTUP_LOADING", ~0u, ms, now};
    }
};
// The two static engine cards are segments of SW_UI_AttractLogos, not
// decoder tasks. Follow the same currentFrame queries as the skip handler.
// Reset the origin on each card, since skipping can change the start frame.
struct LogoTimeline {
    int card = 0, first = 0, last = -1;
    unsigned serial = 0;
    bool advance(int number, int frame, Playhead& out) {
        if (frame < 0 || frame > 1000 || (card == number && last == frame))
            return false;
        if (card != number || frame < last) {
            card = number;
            first = frame;
            serial = ++generation;
        }
        last = frame;
        out = {number == 1 ? "STARTUP_CARD_1" : "STARTUP_CARD_2", serial, (frame - first) * 1000 / 30,
               GetTickCount64()};
        return true;
    }
};
static LogoTimeline logos;
static int (*frameNumber)(U, const char*);
static int logoFrame(U view, const char* path) {
    U from = (U)_ReturnAddress() - base;
    int frame = frameNumber(view, path);
    if (from != 0x422ad1 && from != 0x422b4f)
        return frame;
    Playhead next;
    if (logos.advance(from == 0x422ad1 ? 1 : 2, frame, next)) {
        if (tracing && (next.ms == 0 || next.ms % 1000 == 0))
            logmsg("Logo frame %s %d ms %d", next.clip.c_str(), frame, next.ms);
        lock_guard guard(sync);
        current = move(next);
    }
    return frame;
}
static U load(U task, U fiber, const char* key, int type, unsigned char a, unsigned char b,
              unsigned char c, unsigned d) {
    string id = key ? clipName(string(key, strnlen(key, 180))) : string{};
    tasks.erase(task);
    U ret = prepare(task, fiber, key, type, a, b, c, d);
    if (tracing)
        logmsg("Media prepare %zx %.80s %d", task, key ? key : "", type);
    if (!id.empty())
        tasks[task] = {id, readAt<U>(task + 0x20), ++generation};
    return ret;
}
static void play(U task) {
    start(task);
    auto it = tasks.find(task);
    if (it != tasks.end()) {
        it->second.started = true;
        if (startup(it->second.clip)) {
            // In particular, do not pre-empt Opening when the title is merely
            // prepared. This is the actual play call for the new movie.
            lock_guard guard(sync);
            if (startup(current.clip) && current.serial != it->second.serial)
                current = {};
        }
        if (tracing)
            logmsg("Media play %zx %s", task, it->second.clip.c_str());
    }
}
static void step(U task) {
    update(task);
    auto it = tasks.find(task);
    if (it == tasks.end() || !it->second.started)
        return;
    auto& t = it->second;
    U movie = readAt<U>(task + 0x20);
    if (!movie || movie != t.movie || readAt<unsigned char>(movie + 0x38e) ||
        readAt<unsigned char>(task + 0x2c)) {
        if (startup(t.clip)) {
            lock_guard guard(sync);
            if (current.serial == t.serial)
                current = {};
        }
        tasks.erase(it);
        return;
    }
    if (!readAt<unsigned char>(movie + 0x38d) || readAt<unsigned char>(task + 0x34) ||
        readAt<unsigned char>(task + 0x3c))
        return;
    U decoder = readAt<U>(movie + 0x380);
    if (!decoder || !readAt<U>(decoder + 0x110))
        return;
    // Same read-only frame query used for the chapter card by TekkenMoviePlayerTask.
    int info[4]{};
    if (!((bool (*)(U, int*))(base + 0x33d680))(movie, info))
        return;
    int frame = info[1];
    if (frame < 0 || frame > 180000 || t.frame == frame)
        return;
    if (t.frame < 0 && t.clip == "STAFFROLL")
        emit('J', base + 0x33db90, task, "CreditsStart", "Tekken 7. Staff credits");
    t.frame = frame;
    if (info[2] < 1 || info[3] < 1 || info[2] < info[3] * int64_t(10) ||
        info[2] > info[3] * int64_t(120))
        return;
    int ms = (int)(int64_t(frame) * 1000 * info[3] / info[2]);
    if (tracing && (t.lastLog < 0 || ms / 1000 != t.lastLog / 1000)) {
        logmsg("Media frame %s %d %d %d %d ms %d", t.clip.c_str(), info[0], frame, info[2], info[3], ms);
        t.lastLog = ms;
    }
    lock_guard guard(sync);
    current = {t.clip, t.serial, ms, GetTickCount64()};
}
static bool attach() {
    return hook(0x452d20, &logoFrame, &frameNumber) && hook(0x33df90, &load, &prepare) &&
           hook(0x33e3c0, &play, &start) && hook(0x33db90, &step, &update);
}
struct Line {
    int from{}, to{};
    long long offset{};
    unsigned samples{};
    string text;
};
struct Descriptions {
    map<string, vector<Line>> cues;
    ifstream audio;
    cues::Channel channel;
    unsigned serial{};
    size_t index{};
    int until{}, lastMode{};
    unsigned pausedTrack = 0;
    bool menuWasOpen = false;
    // Some clips have wall-to-wall dialogue. F3 can review the most recent
    // description in the pause menu, even when automatic narration was off.
    string review(const Playhead& p, ULONGLONG now, bool inMenu, bool request) {
        bool fresh = p.serial && (now <= p.updated || now - p.updated < 450);
        if (inMenu && !menuWasOpen)
            pausedTrack = fresh ? p.serial : 0;
        if (!inMenu)
            pausedTrack = 0;
        menuWasOpen = inMenu;
        if (!request)
            return {};
        if (!fresh && (!p.serial || pausedTrack != p.serial))
            return "No movie playing";
        auto item = cues.find(p.clip);
        if (item != cues.end()) {
            auto& lines = item->second;
            auto pos = upper_bound(lines.begin(), lines.end(), p.ms,
                                   [](int ms, const Line& l) { return ms < l.from; });
            if (pos != lines.begin())
                return prev(pos)->text;
        }
        return "No scene description yet";
    }
    string recent;
    void init(const fs::path& folder) {
        ifstream input(folder / L"descriptions.tsv");
        string s;
        while (getline(input, s)) {
            string key;
            istringstream row(s);
            Line cue;
            if (!(row >> key >> cue.from >> cue.to >> cue.offset >> cue.samples) || cue.from < 0 ||
                cue.to <= cue.from || cue.to > 6000000 || cue.offset < 0 || cue.samples > 24 * 24000 ||
                cue.samples > 24u * unsigned(cue.to - cue.from) || !getline(row >> ws, cue.text) ||
                cue.text.empty() || cue.text.size() > 900 || key != clipName(key))
                continue;
            auto& list = cues[key];
            if (list.empty() || list.back().to <= cue.from)
                list.push_back(move(cue));
        }
        audio.open(folder / L"descriptions.pcm", ios::binary);
        logmsg("Description tracks %zu", cues.size());
    }
    void stop() {
        channel.stop();
        until = 0;
        recent.clear();
    }
    bool voice(const Line& cue) {
        if (!cue.samples || !audio.is_open())
            return false;
        audio.clear();
        audio.seekg(cue.offset);
        vector<short> mono(cue.samples);
        if (!audio.read((char*)mono.data(), cue.samples * 2))
            return false;
        cues::Samples stereo(cue.samples * 2);
        for (size_t i = 0; i < mono.size(); i++)
            stereo[i * 2] = stereo[i * 2 + 1] = mono[i];
        return channel.play(move(stereo), 24000);
    }
    string tick(const Playhead& p, ULONGLONG now, bool allowed, bool speaking, int mode) {
        if (serial != p.serial) {
            stop();
            index = 0;
            serial = p.serial;
        }
        if (mode != lastMode) {
            stop();
            lastMode = mode;
        }
        if (until && (!serial || !allowed || !mode || speaking || p.ms >= until || expired(p, now)))
            stop();
        if (!allowed || !mode || !serial || now > p.updated + 210)
            return {};
        auto it = cues.find(p.clip);
        if (it == cues.end())
            return {};
        const auto& v = it->second;
        while (index < v.size() && p.ms >= v[index].to)
            ++index;
        if (index >= v.size() || p.ms < v[index].from || speaking)
            return {};
        const auto& line = v[index];
        ++index;
        if (p.ms > line.from + 550 || p.ms + int(line.samples / 24) > line.to + 75)
            return {};
        recent = line.text;
        until = line.to;
        if (tracing)
            logmsg("Describe %s %d at %d %s", p.clip.c_str(), line.from, p.ms, line.text.c_str());
        if (mode == 1 && voice(line))
            return {};
        return line.text;
    }
};
} // namespace movies
