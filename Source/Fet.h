#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace fet {
inline constexpr const char *labels[] = {"2:1",  "4:1",   "8:1",    "12:1",    "20:1", "4+8",
                                         "8+12", "12+20", "4+8+12", "8+12+20", "All"};
inline constexpr int masks[] = {1, 2, 4, 8, 16, 6, 12, 24, 14, 28, 30};
inline constexpr std::array<int, 4> hpfHz{0, 60, 90, 150};
inline int range(int a, int b) {
    if (a == 0 || b == 0)
        return 0;
    int mask = 0;
    for (int i = std::min(a, b); i <= std::max(a, b); ++i)
        mask |= 1 << i;
    for (int i = 0; i < 11; ++i)
        if (masks[i] == mask)
            return i;
    return 1;
}
struct Settings {
    float input = 0, output = 0, attack = 4, release = 5;
    int mode = 1;
    bool off = false, bypass = false;
    int scHpf = 0;
    bool external = false;
};
struct Profile {
    float ratio, threshold, knee, charge, discharge, colour, all;
    void slew(const Profile &dest, float a) {
        auto step = [a](float &v, float t) { v += a * (t - v); };
        step(ratio, dest.ratio);
        step(threshold, dest.threshold);
        step(knee, dest.knee);
        step(charge, dest.charge);
        step(discharge, dest.discharge);
        step(colour, dest.colour);
        step(all, dest.all);
    }
};
// Independent detector curves. Ratio is a local design slope, not a label
// for multi-button settings. Charge/discharge scale the front-panel times.
inline constexpr Profile profiles[] = {
    {2, -23, 7, 1.1f, 1, .07f, 0},     {4, -23, 5, 1, 1, .11f, 0},
    {8, -21, 2, 1.05f, 1, .13f, 0},    {12, -20, 1.2f, .86f, 1, .14f, 0},
    {20, -18, .75f, .93f, 1, .15f, 0}, {9, -24, 4, .58f, .88f, .21f, 0},
    {13, -22, 3, .68f, .84f, .24f, 0}, {18, -20, 2.5f, .49f, .80f, .25f, 0},
    {16, -23, 3, .39f, .82f, .31f, 0}, {22, -21, 2, .43f, .76f, .34f, 0},
    {15, -26, 6, 1, .47f, .89f, 1}};
inline float lin(float db) { return std::exp(db * 0.11512925465f); }
inline float db(float x) { return 8.685889638f * std::log(std::max(1.e-8f, x)); }
inline float bend(float x, float drive) {
    float z = x * drive;
    return x / std::sqrt(1 + z * z);
}

// 65-tap symmetric half-band FIR. Even phase is a delay, only the
// 32 non-zero odd taps need a dot product. No buffers allocated on render.
struct History {
    float data[64]{};
    int pos = 0;
    void push(float x) {
        pos = (pos + 31) & 31;
        data[pos] = data[pos + 32] = x;
    }
    float delayed() const { return data[pos + 16]; }
    float dot(const float *h) const {
        const float *d = data + pos;
        float s = 0;
        for (int i = 0; i < 16; ++i)
            s += h[i] * (d[i] + d[31 - i]);
        return s;
    }
};
struct Interpolator {
    History up;
    std::array<float, 2> split(float x, const float *h) {
        up.push(x);
        return {up.delayed(), up.dot(h)};
    }
};
struct Stage : Interpolator {
    History even, odd;
    float join(float a, float b, const float *h) {
        even.push(a);
        float out = .5f * (even.delayed() + odd.dot(h));
        odd.push(b);
        return out;
    }
};
struct Channel {
    Stage outer, inner;
    float hp = 0, dc = 0;
    float dry[48]{};
};

// First-order high-pass on the feedback detector tap only. The two integrators
// run at the oversampled rate. Both channels share one control ramp at host rate.
struct DetectorHPF {
    std::array<float, hpfHz.size()> poles{};
    float state[2]{};
    float pole = 0, mix = 0, targetPole = 0, targetMix = 0, poleStep = 0, mixStep = 0;
    int choice = -1, fade = 1, remaining = 0;

    void prepare(float sampleRate, int oversampling) {
        *this = DetectorHPF{};
        fade = std::max(1, int(std::round(.005f * sampleRate)));
        for (size_t i = 1; i < poles.size(); ++i) {
            const auto g = std::tan(3.141592653589793 * hpfHz[i] / (sampleRate * oversampling));
            poles[i] = float(g / (1 + g));
        }
        pole = poles[1];
    }
    void select(int index) {
        index = std::clamp(index, 0, int(poles.size()) - 1);
        if (choice == index)
            return;
        targetPole = index == 0 ? pole : poles[index];
        targetMix = index == 0 ? 0.f : 1.f;
        if (choice < 0) {
            pole = targetPole;
            mix = targetMix;
        } else {
            remaining = fade;
            poleStep = (targetPole - pole) / fade;
            mixStep = (targetMix - mix) / fade;
        }
        choice = index;
    }
    void advance() {
        if (remaining == 0)
            return;
        if (--remaining == 0) {
            pole = targetPole;
            mix = targetMix;
        } else {
            pole += poleStep;
            mix += mixStep;
        }
    }
    float process(int channel, float x) {
        // Trapezoidal integrator. Track the low band even in OFF so enabling
        // the filter mid-note doesn't start from silence.
        const float delta = pole * (x - state[channel]);
        const float low = state[channel] + delta;
        state[channel] = low + delta;
        return mix == 0 ? x : x - mix * low;
    }
    void clearHistory() { state[0] = state[1] = 0; }
};

template <int factor = 4> class Engine {
    static_assert(factor == 2 || factor == 4);
    using Pair = std::array<float, 2>;
    Channel ch[2]{};
    struct KeyChannel {
        Interpolator outer, inner;
        float hp = 0;
    };
    std::array<KeyChannel, 2> keys{};
    DetectorHPF detectorFilter, keyFilter;
    int keyCount = 0;
    float externalMix = 0;
    float h[16]{};
    float fs = 48000, step = 0, slow = 0, dcPole = 0;
    float pre = 1, post = 1, amount = 1, wet = 1, atk = 0, rel = 0;
    float targetPre = 1, targetPost = 1, targetAtk = 0, targetRel = 0;
    float reduction = 0, memory = 0, feedbackGain = 1, level = 0;
    int index = 0, detectorHold = 0;
    Settings params{};
    Profile p = profiles[1];
    bool initial = true;
    float inputStage(float sample, float &hp) const {
        const float x = sample * pre;
        hp += dcPole * (x - hp);
        return bend(x - hp, .16f + p.all * .59f);
    }
    float attenuate(float x) const {
        const float z = bend(x * feedbackGain, p.colour * (1 + reduction * .055f));
        return z + (.009f + .025f * p.colour) * z * z;
    }
    Pair nonlinear(Pair in, int channels, Pair side) {
        Pair fet{};
        float peak = 0;
        for (int c = 0; c < channels; ++c) {
            const float x = inputStage(in[c], ch[c].hp);
            fet[c] = attenuate(x);
            const float key = detectorFilter.process(c, fet[c]);
            peak = std::max(peak, std::abs(key));
            if (amount < 1) {
                float uncompressed = bend(x, p.colour);
                uncompressed += (.009f + .025f * p.colour) * uncompressed * uncompressed;
                fet[c] = amount * fet[c] + (1 - amount) * uncompressed;
            }
        }
        // Mirror the feedback gain on the external detector. Crossfade the
        // rectified peaks so opposite polarities cannot cancel during a switch.
        float externalPeak = 0;
        for (int c = 0; c < keyCount; ++c) {
            const float v = attenuate(inputStage(side[c], keys[c].hp));
            externalPeak = std::max(externalPeak, std::abs(keyFilter.process(c, v)));
        }
        if (externalMix > 0)
            peak = externalMix == 1 ? externalPeak : peak + externalMix * (externalPeak - peak);
        // Sample the attenuated preamp, before Output. Normalising the
        // charge by loop gain bounds the closed-loop update even at 20:1.
        float over = db(peak) - p.threshold + p.all * memory * 2;
        float knee = std::clamp(over + .5f * p.knee, 0.f, p.knee);
        float pos = std::max(0.f, over - .5f * p.knee) + .5f * knee * knee / p.knee;
        float diff = (p.ratio - 1) * pos - reduction;
        if (detectorHold > 0 || amount == 0 || wet == 0) {
            memory = reduction = diff = 0;
        }
        float depth = std::min(1.f, reduction / 12);
        memory += slow * (depth - memory);
        if (diff > 0) {
            // All buttons lets the leading edge through at moderate speeds.
            float lag = 1 + p.all * (1 - depth) * (std::max(0.f, atk - .00002f) * 94000.f - .65f);
            float k = 1 - std::exp(-1 / (fs * factor * atk * p.charge * lag));
            reduction += diff * (k / p.ratio);
        } else {
            float t = rel * p.discharge * (1.85f + 5.0f * memory + p.all * memory * depth * 4);
            reduction += diff * std::min(1.f, 1 / (fs * factor * t));
        }
        feedbackGain = lin(-reduction);
        for (int c = 0; c < channels; ++c) {
            auto &s = ch[c];
            float v = fet[c] * post;
            v = bend(v, .34f + .24f * p.colour);
            s.dc += dcPole * (v - s.dc);
            in[c] = v - s.dc;
        }
        return in;
    }
    Pair inner(Pair in, int channels, Pair side) {
        if constexpr (factor == 2)
            return nonlinear(in, channels, side);
        Pair a{}, b{}, ka{}, kb{};
        for (int c = 0; c < channels; ++c) {
            auto t = ch[c].inner.split(in[c], h);
            a[c] = t[0];
            b[c] = t[1];
        }
        for (int c = 0; c < keyCount; ++c) {
            auto t = keys[c].inner.split(side[c], h);
            ka[c] = t[0];
            kb[c] = t[1];
        }
        a = nonlinear(a, channels, ka);
        b = nonlinear(b, channels, kb);
        for (int c = 0; c < channels; ++c)
            in[c] = ch[c].inner.join(a[c], b[c], h);
        return in;
    }

  public:
    static constexpr int latency = factor == 4 ? 48 : 32;
    void prepare(float sampleRate) {
        *this = Engine{};
        fs = sampleRate;
        detectorFilter.prepare(fs, factor);
        keyFilter.prepare(fs, factor);
        step = 1 - std::exp(-1 / (.002f * fs));
        slow = 1 - std::exp(-1 / (.18f * fs * factor));
        dcPole = 1 - std::exp(-2 * 3.14159265f * 4 / (fs * factor));
        double sum = 0;
        for (int i = 0; i < 16; ++i) {
            double u = 3.141592653589793 * (2 * i - 31);
            h[i] = float(2 * std::sin(.5 * u) / u * (.42 + .5 * std::cos(u / 32) + .08 * std::cos(u / 16)));
            sum += 2 * h[i];
        }
        for (auto &v : h)
            v /= float(sum);
    }
    void set(Settings x) {
        x.mode = std::clamp(x.mode, 0, 10);
        detectorFilter.select(x.scHpf);
        keyFilter.select(x.scHpf);
        params = x;
        targetPre = lin(x.input);
        targetPost = lin(x.output);
        targetAtk = .0008f * std::pow(.025f, (x.attack - 1) / 6);
        targetRel = 1.1f * std::pow(.05f / 1.1f, (x.release - 1) / 6);
        if (initial) {
            p = profiles[x.mode];
            pre = targetPre;
            post = targetPost;
            atk = targetAtk;
            rel = targetRel;
            amount = x.off ? 0 : 1;
            wet = x.bypass ? 0 : 1;
            externalMix = x.external ? 1 : 0;
            initial = false;
        }
    }
    float gr() const { return reduction * amount * wet; }
    float rms() const { return std::sqrt(level); }
    void render(float *l, float *r, int n, const float *keyL = nullptr, const float *keyR = nullptr) {
        int channels = r ? 2 : 1;
        const int numKeys = keyL == nullptr ? 0 : keyR == nullptr ? 1 : 2;
        if (numKeys != keyCount) {
            keyCount = numKeys;
            keys = {};
            keyFilter.clearHistory();
        }
        float meter = 1 - std::exp(-1 / (.11f * fs));
        for (int i = 0; i < n; ++i) {
            auto slew = [&](float &v, float dest) { v += step * (dest - v); };
            slew(pre, targetPre);
            slew(post, targetPost);
            slew(atk, targetAtk);
            slew(rel, targetRel);
            p.slew(profiles[params.mode], step);
            detectorFilter.advance();
            keyFilter.advance();
            auto ramp = [&](float &v, bool on) {
                v = std::clamp(v + (on ? 1.f : -1.f) * 200 / fs, 0.f, 1.f);
            };
            ramp(amount, !params.off);
            ramp(wet, !params.bypass);
            ramp(externalMix, params.external);
            // The interpolator still contains pre-switch audio. Keep the
            // detector clear until that signal has crossed its group delay.
            if (wet == 0 || amount == 0)
                detectorHold = latency / 2 + 1;
            else if (detectorHold > 0)
                --detectorHold;
            Pair a{}, b{}, dry{};
            for (int c = 0; c < channels; ++c) {
                float x = (c ? r : l)[i];
                if (!std::isfinite(x))
                    x = 0;
                auto &s = ch[c];
                dry[c] = s.dry[index];
                s.dry[index] = x;
                auto t = s.outer.split(std::clamp(x, -32.f, 32.f), h);
                a[c] = t[0];
                b[c] = t[1];
            }
            Pair ka{}, kb{};
            for (int c = 0; c < keyCount; ++c) {
                const float x = (c ? keyR : keyL)[i];
                auto t = keys[c].outer.split(std::isfinite(x) ? std::clamp(x, -32.f, 32.f) : 0.f, h);
                ka[c] = t[0];
                kb[c] = t[1];
            }
            a = inner(a, channels, ka);
            b = inner(b, channels, kb);
            if (detectorHold > 0) {
                detectorFilter.clearHistory();
                keyFilter.clearHistory();
            }
            float power = 0;
            for (int c = 0; c < channels; ++c) {
                float y = ch[c].outer.join(a[c], b[c], h);
                y = wet * y + (1 - wet) * dry[c];
                (c ? r : l)[i] = y;
                power += y * y;
            }
            if (++index == latency)
                index = 0;
            level += meter * (power / channels - level);
        }
    }
};
} // namespace fet
