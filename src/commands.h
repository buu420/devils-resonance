#pragma once
// Scaleform turns the game's private-use characters into direction and button icons.
// Spell out the displayed motion in facing-relative order, as used by move lists.
inline string commandSymbols(const string& in) {
    static const char* dirs[] = {"down back", "down",    "down forward", "back",
                                 "forward",   "up back", "up",           "up forward"};
    static const char* hits[] = {"left punch", "right punch", "left kick", "right kick"};
    string result;
    bool direction = false, previous = false;
    for (size_t i = 0; i < in.size(); i++) {
        auto b = [&](size_t j) { return static_cast<unsigned char>(in[j]); };
        // Tekken uses full-width brackets for rapid button sequences.
        if (i + 2 < in.size() && b(i) == 0xe3 && b(i + 1) == 0x80 &&
            (b(i + 2) == 0x90 || b(i + 2) == 0x91)) {
            if (b(i + 2) == 0x90) {
                result += direction ? " plus quickly " : previous ? ", quickly " : " quickly ";
                previous = direction = false;
            } else {
                direction = false;
                previous = true;
            }
            i += 2;
            continue;
        }
        if (b(i) != 0xee || i + 2 >= in.size() || b(i + 1) < 0x80 || b(i + 1) > 0x81 ||
            b(i + 2) < 0x80 || b(i + 2) > 0xbf) {
            if (previous && b(i) > 32 && in[i] != ',' && in[i] != '.')
                result += " ";
            if (b(i) > 32) {
                previous = false;
                direction = false;
            }
            result += in[i];
            continue;
        }
        int n = (b(i + 1) - 128) * 64 + b(i + 2) - 128;
        i += 2;
        bool button = n >= 0x15 && n <= 0x23;
        if (previous && n != 0x62 && n != 0x63)
            result += button && direction ? " plus " : ", ";
        else if (!result.empty() && result.back() != ' ')
            result += " ";
        if (n < 16) {
            if (n >= 8)
                result += "hold ";
            result += dirs[n % 8];
        } else if (button) {
            int mask = n - 0x14;
            bool join = false;
            for (int bit = 0; bit < 4; bit++)
                if (mask & (1 << bit)) {
                    if (join)
                        result += " plus ";
                    result += hits[bit];
                    join = true;
                }
        } else if (n == 0x34)
            // U+E034 is the command star. Speak both words even with punctuation disabled.
            result += "star, neutral";
        else if (n == 0x62 || n == 0x63)
            result += "then ";
        else if (n == 0x61)
            result += "homing";
        else if (n == 0x60)
            result += "bound";
        else if (n == 0x5f)
            result += "tag";
        else if (n == 0x14 || n == 0x35)
            result += " ";
        else
            result += "unknown icon";
        previous = n != 0x62 && n != 0x63;
        direction = n < 16;
    }
    return result;
}

namespace commands {
using Draw = void (*)(U, int, int*, int, int, char);
static Draw draw;
struct Row {
    const char* name;
    const char* command;
    int reserved;
    short number;
    unsigned char title, sample, stars, equip, enabled, power, screw, pad, homing, wall;
};
static_assert(sizeof(Row) == 32 && offsetof(Row, homing) == 30);
static void readFocus(U list, int selected, bool combo, bool punishment) {
    int page = readAt<int>(list + (punishment ? 0x130 : 0x188));
    if (page < 0 || page > 1 || selected < 0 || selected > 2000)
        return;
    U rows = list + (punishment ? 0x60 : 0x80) + page * 0x60;
    U begin = readAt<U>(rows), end = readAt<U>(rows + 8);
    if (!begin || end <= begin || end - begin > 65536 || U(selected) >= (end - begin) / sizeof(Row))
        return;
    Row item{};
    if (!sample(begin + sizeof(Row) * selected, item) || item.title || (!punishment && !item.enabled))
        return;
    U movie = readAt<U>(list + (punishment ? 0x28 : 0x180));
    string line;
    if (item.number > 0)
        line = to_string(item.number) + ". ";
    if (item.name)
        line += string(item.name, strnlen(item.name, 1024));
    if (item.command && *item.command) {
        if (!line.empty() && line.back() != ' ')
            line += ". ";
        line += string(item.command, strnlen(item.command, 2048));
    }
    if (item.sample)
        line += ". Difficulty " + to_string(item.stars);
    else {
        if (item.power)
            line += ". Power crush";
        if (item.screw)
            line += ". Screw";
        if (item.homing)
            line += ". Homing";
        if (item.wall)
            line += ". Wall bounce";
    }
    if (punishment) {
        line += item.equip ? ". Checked" : ". Unchecked";
        emit('M', base + selected, movie, "TrainingMove", line.c_str());
        return;
    }
    emit('M', base + selected, movie, combo ? "SampleCombo" : "Move", line.c_str());
}
static void display(U list, int selected, int* scroll, int animate, int prior, char combo) {
    draw(list, selected, scroll, animate, prior, combo);
    readFocus(list, selected, combo != 0, false);
}
using Punish = void (*)(U, int, int*, int, int);
static Punish train;
static void training(U list, int selected, int* scroll, int animate, int prior) {
    train(list, selected, scroll, animate, prior);
    readFocus(list, selected, false, true);
}
static bool attach() { return hook(0x518340, &training, &train) && hook(0x48e720, &display, &draw); }
} // namespace commands