#pragma once
// Steam 10546199. Tekken queues move effects and fighter voices separately from the
// UI, stage, music and announcer. Both players use the same Wwise game object.
namespace fighterPan {
struct Command {
    unsigned kind, unused[5], sound;
};
static_assert(offsetof(Command, sound) == 0x18);
static constexpr U stride = 0x70;
static constexpr unsigned effect = 26, voice = 28;
static bool tracked(unsigned kind) { return kind == effect || kind == voice; }

// Keep the fighter associated with an ordinal, not the backing allocation. Tekken
// can grow this vector between two sounds in the same frame. No game data is edited.
struct Queues {
    struct Mark {
        unsigned kind, sound;
        int owner;
        DWORD when;
    };
    struct List {
        U address;
        Mark marks[128];
    } frames[8];
    void put(unsigned slot, U begin, U end, const Command& c, int owner, DWORD now) {
        if (slot >= size(frames) || !begin || end <= begin || (end - begin) % stride)
            return;
        auto& list = frames[slot];
        U index = (end - begin) / stride - 1;
        if (!index)
            list = {};
        list.address = begin;
        if (index < size(list.marks))
            list.marks[index] = {c.kind, c.sound, owner, now};
    }
    int take(U address, const Command& c, DWORD now) {
        for (auto& list : frames) {
            U offset = address - list.address;
            if (!list.address || offset >= size(list.marks) * stride || offset % stride)
                continue;
            auto m = exchange(list.marks[offset / stride], Mark{});
            if (m.kind == c.kind && m.sound == c.sound && now - m.when <= 350)
                return m.owner;
        }
        return -1;
    }
};
static thread_local Queues queues{};
static thread_local int source = -1, posting = -1;
static int player(U fighter) {
    if (!fighter)
        return -1;
    for (int i = 0; i < 2; i++)
        if (fighter == readAt<U>(base + 0x34e9970 + i * 8))
            return i;
    return -1;
}
// The battle sound pass visits the two fighters in turn. The same iteration
// emits move sounds, hit reactions, then jump and landing effects. Scope the
// current fighter to the pass, including those final sounds outside the handler.
static void (*battleSounds)();
static void pass() {
    int old = exchange(source, -1);
    battleSounds();
    source = old;
}
static void (*fighterSounds)(U, U, unsigned*);
static void each(U fighter, U other, unsigned* flags) {
    if (U(_ReturnAddress()) == base + 0x78c3ec)
        source = player(fighter);
    fighterSounds(fighter, other, flags);
}
static void (*action)(U, int, unsigned, unsigned char);
static void actionSound(U fighter, int type, unsigned value, unsigned char option) {
    int old = exchange(source, player(fighter));
    action(fighter, type, value, option);
    source = old;
}
using Push = void (*)(U, const Command*);
static Push push;
static void enqueue(U manager, const Command* c) {
    auto caller = (U)_ReturnAddress() - base;
    const auto kind = c->kind;
    push(manager, c);
    if (!tracked(kind))
        return;
    // Mirror just the sound ordinals in the same eight frame queues used by
    // Tekken's append and playback routines, including deferred playback.
    unsigned slot = readAt<unsigned>(manager + 0x10);
    U frames = readAt<U>(readAt<U>(manager + 8));
    struct Bounds {
        U first, end;
    } bounds;
    if (slot >= 8 || !frames || !sample(frames + slot * 0x1e710 + 0x1e6f8, bounds))
        return;
    bool known = (kind == effect && caller == 0x735f7d) || (kind == voice && caller == 0x73606d);
    queues.put(slot, bounds.first, bounds.end, *c, known ? source : -1, GetTickCount());
}
static U (*dispatch)(const Command*);
static U play(const Command* c) {
    if (!tracked(c->kind))
        return dispatch(c);
    int old = exchange(posting, queues.take(U(c), *c, GetTickCount()));
    auto result = dispatch(c);
    posting = old;
    return result;
}

// One atomic snapshot for Wwise. Negative is screen left for fighter zero.
// Track the visible side, independently of which gauges the user follows.
static atomic<uint64_t> current{};
static_assert(atomic<uint64_t>::is_always_lock_free);
static int target(const combat::Frame& f, bool active, int strength) {
    float gap = f.distance[0];
    if (!active || !f.hud || !f.visible || unsigned(f.facing[0]) > 1 || !isfinite(gap) || gap < 0 ||
        gap > 1.e6f || strength <= 0 || strength > 100)
        return 0;
    float t = clamp((gap - 1100.f) / 3200.f, 0.f, 1.f);
    int amount = int((.24f + .72f * t) * float(strength) * 10.f + .5f);
    return (f.facing[0] ^ int(f.reverse)) ? amount : -amount;
}
static void update(const combat::Frame& f, bool playing) {
    int pan = target(f, playing, cfg.get(Settings::FighterPan));
    current.store(pan ? (uint64_t(DWORD(f.time)) << 32) | unsigned(pan + 1000) : 0,
                  memory_order_relaxed);
}
static int position(int owner) {
    auto value = current.load(memory_order_relaxed);
    if (!value || unsigned(owner) > 1 || GetTickCount() - DWORD(value >> 32) > 180)
        return 0;
    int p = int(unsigned(value)) - 1000;
    return owner ? -p : p;
}
struct Matrix {
    void* cookie;
    U object;
    unsigned playingID, eventID;
    float* levels;
    unsigned input, output;
};
static_assert(offsetof(Matrix, levels) == 24 && offsetof(Matrix, output) == 36);
// Wwise standard channel layouts, packed as speaker mask, type and count.
static constexpr unsigned mono = 0x4101, stereo = 0x3102, surround = 0x3f106, wide = 0x63f108;
static bool balance(Matrix& m, int p) {
    if (!p || !m.levels || m.input != mono ||
        (m.output != stereo && m.output != wide && m.output != surround))
        return false;
    auto& l = m.levels[0];
    auto& r = m.levels[1];
    if (!(l > 0 && r > 0) || !isfinite(l) || !isfinite(r))
        return false;
    float t = p * .001f;
    float energy = .5f * (l * l + r * r);
    l = min(1.f, sqrtf(energy * (1.f - t)));
    r = min(1.f, sqrtf(energy * (1.f + t)));
    return true;
}
using Callback = void (*)(unsigned, void*);
using Post = unsigned (*)(const wchar_t*, U, unsigned, Callback, void*, unsigned, void*, unsigned);
static Post post;
static constexpr unsigned volumes = 0x10;
static constexpr U ueCallback = 0x25a3260;
template <int owner, bool forward> static void mix(unsigned type, void* info) {
    if (type != volumes) {
        if constexpr (forward)
            ((Callback)(base + ueCallback))(type, info);
        return;
    }
    if (!info)
        return;
    auto& m = *static_cast<Matrix*>(info);
    int p = position(owner);
    balance(m, p);
}
static int stepOwner(const wchar_t* name) {
    if (!name || *name != L'P')
        return -1;
    if (wcscmp(name, L"PlayerOne_FootSteps") == 0)
        return 0;
    return wcscmp(name, L"PlayerTwo_FootSteps") == 0 ? 1 : -1;
}
static unsigned start(const wchar_t* name, U obj, unsigned mask, Callback cb, void* cookie,
                      unsigned count, void* external, unsigned playing) {
    int owner = posting;
    U site = U(_ReturnAddress()) - base;
    // Only the game's normal per-component callback and its callback-free
    // positional footsteps are supported. Preserve UE's cookie and end callback.
    bool component = mask == 0x100001 && U(cb) == base + ueCallback && site == 0x25a74ac;
    bool foot = site == 0x25a7b18 && !mask && !cb && !cookie;
    if (foot)
        owner = stepOwner(name);
    bool apply = (component || foot) && !count && !external && !playing && position(owner);
    if (apply) {
        mask |= volumes;
        if (component)
            cb = owner ? mix<1, true> : mix<0, true>;
        else
            cb = owner ? mix<1, false> : mix<0, false>;
    }
    auto id = post(name, obj, mask, cb, cookie, count, external, playing);
    return id;
}
static bool attach() {
    return hook(0x78c330, &pass, &battleSounds) && hook(0x789ab0, &each, &fighterSounds) &&
           hook(0x78a4c0, &actionSound, &action) && hook(0x782640, &enqueue, &push) &&
           hook(0x76fc70, &play, &dispatch) && hook(0x25c8380, &start, &post);
}
} // namespace fighterPan
