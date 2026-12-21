#include "../src/mod.cpp"
#include <iostream>
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::cerr << "Failed at line " << __LINE__ << " " #x "\n";                                  \
            return 1;                                                                                   \
        }                                                                                               \
    } while (0)

int main() {
    using namespace fighterPan;
    CHECK(stepOwner(L"PlayerOne_FootSteps") == 0 && stepOwner(L"PlayerTwo_FootSteps") == 1);
    CHECK(stepOwner(L"PlayerTwo_FootSteps_Extra") == -1 && stepOwner(L"BGM_Container") == -1);
    CHECK(stepOwner(nullptr) == -1 && stepOwner(L"SE_cmn_Mainmenu_Cursor") == -1);
    cues::Bank bank;
    CHECK(bank.load("assets"));
    for (int sound = 0; sound <= 4; ++sound) {
        auto sample = bank.panPreview(sound, 90, 100);
        CHECK(!sample.empty() && bank.panPreview(sound, 0, 80).empty());
        size_t n = bank.pcm[sound == 4 ? 0 : sound].size() * 2;
        long long l = 0, r = 0;
        for (size_t i = 0; i < n; i += 2) {
            CHECK(sample[i] == sample[sample.size() - n + i + 1] &&
                  sample[i + 1] == sample[sample.size() - n + i]);
            l += abs(int(sample[i]));
            r += abs(int(sample[i + 1]));
        }
        CHECK(l > r * 6 && r > 0);
        auto flat = bank.panPreview(sound, 90, 0);
        for (size_t i = 0; i < flat.size(); i += 2)
            CHECK(flat[i] == flat[i + 1]);
    }
    combat::Frame f{};
    f.hud = 1;
    f.visible = true;
    f.time = GetTickCount64();
    f.distance[0] = 1100;
    CHECK(target(f, true, 100) == -240);
    f.distance[0] = 2000;
    CHECK(target(f, true, 100) < -400 && target(f, true, 100) > -500);
    f.distance[0] = 4300;
    CHECK(target(f, true, 100) == -960);
    CHECK(target(f, true, 50) == -480);
    CHECK(target(f, true, 0) == 0 && target(f, false, 100) == 0);
    update(f, true);
    CHECK(position(0) == -960 && position(1) == 960 && position(-1) == 0);
    cfg.change(Settings::Seat, 1);
    cfg.change(Settings::Side, -1);
    cfg.change(Settings::Sound, -1);
    update(f, true);
    CHECK(position(0) == -960 && position(1) == 960);
    f.facing[0] = 1;
    CHECK(target(f, true, 100) == 960);
    f.reverse = true;
    CHECK(target(f, true, 100) == -960);
    f.facing[0] = 2;
    CHECK(target(f, true, 100) == 0);
    f.facing[0] = 0;
    f.time -= 230;
    update(f, true);
    CHECK(!position(0) && !position(1));
    for (float gap : {-1.f, NAN, INFINITY, 2.e6f}) {
        f.distance[0] = gap;
        CHECK(target(f, true, 100) == 0);
    }
    f.distance[0] = 3200;
    f.visible = false;
    CHECK(target(f, true, 100) == 0);

    Queues q{};
    Command a{effect, {}, 34}, b{voice, {}, 300};
    // Identical attacks on the same frame, across a vector reallocation.
    q.put(0, 0x1000, 0x1000 + stride, a, 0, 100);
    q.put(0, 0x2000, 0x2000 + 2 * stride, a, 1, 100);
    q.put(1, 0x4000, 0x4000 + stride, b, 1, 110);
    CHECK(q.take(0x1000, a, 120) == -1);
    CHECK(q.take(0x2000, a, 120) == 0);
    CHECK(q.take(0x2000, a, 120) == -1);
    CHECK(q.take(0x2000 + stride, a, 120) == 1);
    CHECK(q.take(0x4000, b, 130) == 1);
    q.put(1, 0x4000, 0x4000 + stride, b, 0, 200);
    CHECK(q.take(0x4000, b, 700) == -1);
    q.put(1, 0x4000, 0x4000 + stride, b, 1, 800);
    CHECK(q.take(0x4000, a, 801) == -1);
    q.put(0, 0x1000, 0x1000 + stride, a, 0, 900);
    q.put(0, 0x1000, 0x1000 + 2 * stride, b, 0, 900);
    q.put(0, 0x1000, 0x1000 + stride, a, -1, 901);
    CHECK(q.take(0x1000, a, 910) == -1 && q.take(0x1000 + stride, b, 910) == -1);
    CHECK(!tracked(29) && !tracked(0));
    for (unsigned out : {stereo, surround, wide}) {
        for (int p : {-960, -240, 0, 240, 960}) {
            float levels[8] = {.70710678f, .70710678f, .1f, .2f, .3f, .4f, .5f, .6f};
            Matrix m{nullptr, 1, 2, 3, levels, mono, out};
            CHECK(balance(m, p) == (p != 0));
            float l = levels[0], r = levels[1];
            CHECK(l > 0 && l <= 1 && r > 0 && r <= 1);
            CHECK((p < 0 && l > r) || (p > 0 && l < r) || (!p && l == r));
            CHECK(abs(l * l + r * r - 1.f) < .00001f);
            CHECK(levels[2] == .1f && levels[7] == .6f);
            CHECK(m.playingID == 2 && m.eventID == 3 && m.object == 1);
        }
    }
    float levels[2] = {.5f, .5f};
    Matrix m{nullptr, 1, 2, 3, levels, mono, mono};
    CHECK(!balance(m, 940) && levels[0] == .5f && levels[1] == .5f);
    m.input = 0;
    m.output = stereo;
    CHECK(!balance(m, 940) && levels[0] == .5f && levels[1] == .5f);
    std::cout << "PASS fighter panning, sides, spacing, stale frames, queue reuse and channel routing\n";
}
