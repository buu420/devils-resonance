#pragma once
// Bounded reads for the one supported retail build. Blanks are unavailable, never guessed.
template <class T> static bool sample(U at, T& result) {
    SIZE_T done = 0;
    return at > 65535 && ReadProcessMemory(GetCurrentProcess(), (void*)at, &result, sizeof(T), &done) &&
           done == sizeof(T);
}
template <class T> static T readAt(U at) {
    T value{};
    return sample(at, value) ? value : T{};
}
static string caption() {
    U manager = readAt<U>(base + 0x34d5ce0);
    if (!manager || readAt<U>(manager) != base + 0x280a398)
        return {};
    struct Range {
        U first, end;
    };
    string result;
    for (int offset : {0x28, 0x40}) {
        Range v = readAt<Range>(manager + offset);
        if (!v.first || v.end <= v.first || v.end - v.first > 2048 || (v.end - v.first) % 8)
            continue;
        for (U at = v.first; at < v.end; at += 8) {
            U p = readAt<U>(at);
            struct Entry {
                U type, handle;
                char storage[16];
                U size, capacity;
                float start, end, now, alpha;
                unsigned char visible;
                char pad[3];
                int state;
            };
            static_assert(offsetof(Entry, state) == 0x44);
            Entry c{};
            if (!p || !sample(p, c) || (c.type != base + 0x280a468 && c.type != base + 0x280a448))
                continue;
            if (c.visible != 1 || c.state != 2 || !(c.start <= c.now && c.now < c.end) || !c.size ||
                c.size > 2048 || c.size > c.capacity)
                continue;
            U data = p + 16;
            if (c.capacity >= 16)
                memcpy(&data, c.storage, sizeof data);
            string text(c.size, '\0');
            SIZE_T size{};
            if (!ReadProcessMemory(GetCurrentProcess(), (void*)data, text.data(), text.size(), &size) ||
                size != c.size || readAt<int>(p + 0x44) != 2 || readAt<U>(at) != p)
                continue;
            if (!result.empty())
                result += " ";
            result += text;
        }
    }
    return result;
}