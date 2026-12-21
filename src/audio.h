#pragma once
#include <mmsystem.h>
#include <cmath>
namespace cues {
constexpr const char* filenames[] = {"distance_wood_click.wav",  "distance_muted_knock.wav",
                                     "distance_mellow_tone.wav", "distance_classic_beep.wav",
                                     "hp-pitches.wav",           "opponent-hp-pitches.wav"};
constexpr const char* names[] = {"Wood click", "Muted knock", "Mellow tone", "Classic beep", "Off"};
using Samples = std::vector<short>;
struct Bank {
    Samples pcm[6];
    bool load(const fs::path& folder) {
        for (int i = 0; i < 6; i++) {
            std::ifstream file(folder / filenames[i], std::ios::binary);
            unsigned char head[44]{};
            if (!file.read((char*)head, 44))
                return false;
            auto word = [&](int at) {
                unsigned v;
                memcpy(&v, head + at, 4);
                return v;
            };
            unsigned n = word(40);
            if (memcmp(head, "RIFF", 4) || memcmp(head + 8, "WAVEfmt ", 8) || word(16) != 16 ||
                word(20) != 0x10001 || word(24) != (i < 4 ? 48000u : 44100u) || word(32) != 0x100002 ||
                memcmp(head + 36, "data", 4) || n < 512 || n > 600000 || n % (i < 4 ? 2 : 22) ||
                word(4) != n + 36)
                return false;
            pcm[i].resize(n / 2);
            if (!file.read((char*)pcm[i].data(), n) || file.peek() != EOF)
                return false;
        }
        return true;
    }
    Samples beacon(int sound, int volume, float pan) const {
        Samples out;
        if (sound < 0 || sound >= 4 || volume <= 0)
            return out;
        auto& src = pcm[sound];
        out.reserve(src.size() * 2);
        float gain = std::clamp(volume, 0, 100) * 0.01f;
        pan = std::clamp(pan, -1.f, 1.f);
        float l = gain * std::sqrt(0.5f * (1 - pan)), r = gain * std::sqrt(0.5f * (1 + pan));
        for (short v : src) {
            out.push_back(short(v * l));
            out.push_back(short(v * r));
        }
        return out;
    }
    // Explicit Options preview only. Two identical sounds isolate the balance change.
    Samples panPreview(int sound, int volume, int strength) const {
        float p = .0096f * std::clamp(strength, 0, 100);
        int timbre = sound == 4 ? 0 : sound;
        Samples left = beacon(timbre, volume, -p), right = beacon(timbre, volume, p);
        if (left.empty())
            return {};
        left.resize(left.size() + 2 * (48000 * 180 / 1000), 0);
        left.insert(left.end(), right.begin(), right.end());
        return left;
    }
    // The two original Budokai banks are concatenated, fixed-duration notes from empty to full.
    Samples health(int own, int other, int volume) const {
        Samples out;
        if (volume <= 0)
            return out;
        const float gain = std::clamp(volume, 0, 100) * .009f;
        for (int i = 0; i < 2; i++) {
            int percent = i ? other : own;
            if (percent < 0 || percent > 100)
                continue;
            auto& src = pcm[4 + i];
            size_t len = src.size() / 11, start = len * (percent / 10);
            if (!out.empty())
                out.resize(out.size() + 2 * (44100 * 35 / 1000), 0);
            for (size_t j = 0; j < len; j++) {
                short v = short(std::clamp(gain * src[start + j], -31000.f, 31000.f));
                out.push_back(v);
                out.push_back(v);
            }
        }
        return out;
    }
};
struct Channel {
    HWAVEOUT device{};
    WAVEHDR hdr{};
    Samples active;
    bool busy() const { return (hdr.dwFlags & WHDR_PREPARED) && !(hdr.dwFlags & WHDR_DONE); }
    void stop() {
        if (!device)
            return;
        if (busy())
            waveOutReset(device);
        if (hdr.dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(device, &hdr, sizeof hdr);
    }
    bool play(Samples data, DWORD rate) {
        if (data.empty())
            return false;
        stop();
        if (!device) {
            WAVEFORMATEX f{WAVE_FORMAT_PCM, 2, rate, rate * 4, 4, 16, 0};
            if (waveOutOpen(&device, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL))
                return false;
        }
        if (hdr.dwFlags & WHDR_PREPARED)
            return false;
        active = std::move(data);
        hdr = {};
        hdr.lpData = (LPSTR)active.data();
        hdr.dwBufferLength = (DWORD)active.size() * 2;
        if (waveOutPrepareHeader(device, &hdr, sizeof hdr))
            return false;
        if (waveOutWrite(device, &hdr, sizeof hdr)) {
            waveOutUnprepareHeader(device, &hdr, sizeof hdr);
            waveOutClose(device);
            device = nullptr;
            return false;
        }
        return true;
    }
};
inline bool stepped(int previous, int hp) {
    return previous != hp && (previous < 0 || hp == 0 || previous / 10 != hp / 10);
}
} // namespace cues
