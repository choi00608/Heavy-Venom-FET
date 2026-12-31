#include "../Source/Fet.h"
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace fet;
using Samples = std::vector<float>;

static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

static Samples tone(int rate, int hz, float peakDb = -9.f) {
    Samples x(rate);
    const auto peak = lin(peakDb);
    for (int i = 0; i < rate; ++i)
        x[i] = peak * float(std::sin(6.283185307179586 * hz * i / rate));
    return x;
}

// Average the detector's dB reading over the last 200 ms of a one-second tone.
static double meanGr(int rate, int hz, int setting, bool antiphase = false) {
    Engine<> engine;
    engine.prepare(rate);
    Settings params;
    params.scHpf = setting;
    engine.set(params);
    auto left = tone(rate, hz);
    auto right = left;
    if (antiphase)
        for (auto &v : right)
            v = -v;
    const int begin = rate - rate / 5;
    engine.render(left.data(), antiphase ? right.data() : nullptr, begin);
    double sum = 0;
    for (int i = begin; i < rate; ++i) {
        engine.render(&left[i], antiphase ? &right[i] : nullptr, 1);
        sum += engine.gr();
    }
    return sum / (rate - begin);
}

static void cutoff(int rate, int setting, int hz) {
    for (int factor : {2, 4}) {
        DetectorHPF filter;
        filter.prepare(rate, factor);
        filter.select(setting);
        const auto input = tone(rate * factor, hz);
        double dry = 0, filtered = 0;
        for (size_t i = 0; i < input.size(); ++i) {
            const auto y = filter.process(0, input[i]);
            if (i >= input.size() / 2) {
                dry += input[i] * input[i];
                filtered += y * y;
            }
        }
        check(std::abs(10 * std::log10(filtered / dry) + 3.0103) < .01, "SC HPF cutoff");
    }
}

static void audioPath() {
    for (int mode = 0; mode < 3; ++mode) {
        Settings params;
        params.off = mode == 1;
        params.bypass = mode == 2;
        const auto dry = tone(48000, 50, mode == 0 ? -48.f : -9.f);
        Samples reference;
        for (int setting = 0; setting < 4; ++setting) {
            Engine<> engine;
            engine.prepare(48000);
            params.scHpf = setting;
            engine.set(params);
            auto audio = dry;
            engine.render(audio.data(), nullptr, int(audio.size()));
            if (!setting)
                reference = audio;
            check(engine.gr() == 0 && audio == reference, "SC HPF altered the uncompressed audio path");
            if (params.bypass)
                check(std::equal(audio.begin() + 48, audio.end(), dry.begin()), "bypass latency");
        }
    }
}

// Time from the end of a 100 ms low-frequency burst to less than 1 dB of GR.
static int recovery(int setting) {
    Engine<> engine;
    engine.prepare(48000);
    Settings params;
    params.scHpf = setting;
    engine.set(params);
    auto input = tone(48000, 50);
    engine.render(input.data(), nullptr, 4800);
    check(engine.gr() > 1, "missing burst compression");
    for (int ms = 1; ms <= 3000; ++ms) {
        float silence[48]{};
        engine.render(silence, nullptr, 48);
        if (engine.gr() < 1)
            return ms;
    }
    throw std::runtime_error("SC HPF burst recovery");
}

static Samples automate(int block) {
    Engine<> engine;
    engine.prepare(48000);
    Settings params;
    auto audio = tone(48000, 50);
    int pos = 0;
    // Switch near a peak and interrupt some of the transitions with another change.
    for (auto [end, setting] : {std::pair{9864, 3}, {19200, 0}, {20103, 1}, {20136, 2},
                                {20200, 0}, {28800, 3}, {38500, 2}, {48000, 1}}) {
        params.scHpf = setting;
        while (pos < end) {
            const int size = std::min(block, end - pos);
            engine.set(params);
            engine.render(audio.data() + pos, nullptr, size);
            pos += size;
        }
    }
    for (size_t i = 1; i < audio.size(); ++i)
        check(std::abs(audio[i] - audio[i - 1]) < .015f, "SC HPF discontinuity or nonfinite output");
    return audio;
}

// Sending an exact copy to the auxiliary input should reproduce the internal
// detector, including its interpolation delay, feedback slope and HPF response.
static void external() {
    for (int sr : {44100, 48000, 96000, 192000}) {
        const auto key = tone(sr, 61);
        for (int m = 0; m < 11; ++m) {
            Settings s;
            s.mode = m;
            s.scHpf = m % 4;
            Engine<> internal, ext;
            internal.prepare(sr);
            ext.prepare(sr);
            internal.set(s);
            s.external = true;
            ext.set(s);
            auto a = key, b = key;
            internal.render(a.data(), nullptr, sr / 8);
            ext.render(b.data(), nullptr, sr / 8, key.data());
            check(a == b && internal.gr() == ext.gr(), "external detector alignment");
        }
    }
    auto x = tone(48000, 1000, -32);
    auto key = tone(48000, 50, -6);
    for (bool bypass : {false, true}) {
        Settings s;
        s.external = true;
        s.off = !bypass;
        s.bypass = bypass;
        Engine<> e;
        e.prepare(48000);
        e.set(s);
        auto y = x;
        e.render(y.data(), nullptr, int(y.size()), key.data());
        check(e.gr() == 0, "key ignored GR Off or Bypass");
        if (bypass)
            check(std::equal(y.begin() + 48, y.end(), x.begin()), "EXT bypass delay");
    }
    float last = 0;
    for (int setting = 0; setting < 4; ++setting) {
        Engine<> e;
        e.prepare(48000);
        Settings s;
        s.external = true;
        s.scHpf = setting;
        e.set(s);
        auto y = x;
        e.render(y.data(), nullptr, 24000, key.data());
        check(e.gr() > 2 && (!setting || e.gr() < last - 1), "external HPF");
        last = e.gr();
        e.render(y.data() + 24000, nullptr, 24000, nullptr);
        check(e.gr() < last * .65f, "release after key removal");
    }
}

int main() try {
    external();
    audioPath();
    check(automate(37) == automate(1024), "block-dependent SC HPF switching");
    std::cout << "sc_hpf_hz,mean_gr_50hz_db,mean_gr_1000hz_db,burst_50hz_recovery_ms\n"
              << std::fixed << std::setprecision(3);
    constexpr int hz[] = {0, 60, 90, 150};
    for (int rate : {48000, 44100, 88200, 96000, 192000}) {
        const auto highRef = meanGr(rate, 1000, 0);
        double previous = 0;
        for (int i = 0; i < 4; ++i) {
            if (i)
                cutoff(rate, i, hz[i]);
            const auto low = meanGr(rate, 50, i);
            const auto high = i ? meanGr(rate, 1000, i) : highRef;
            if (rate == 48000) {
                if (i)
                    std::cout << hz[i];
                else
                    std::cout << "OFF";
                std::cout << ',' << low << ',' << high << ',' << recovery(i) << '\n';
                check(std::abs(meanGr(rate, 50, i, true) - low) < .25, "antiphase stereo detection");
            }
            check(i ? low < previous - 1.0 : low > 8., "50 Hz compression order");
            check(std::abs(high - highRef) < .25, "1 kHz gain reduction changed excessively");
            previous = low;
        }
    }
    return 0;
} catch (const std::exception &error) {
    std::cerr << "FAIL " << error.what() << '\n';
    return 1;
}
