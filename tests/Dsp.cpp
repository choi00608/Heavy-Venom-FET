#include "../Source/Fet.h"
#include <vector>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <stdexcept>
using namespace fet;
using Samples = std::vector<float>;
constexpr double tau = 6.283185307179586;
void check(bool c, const char *s) {
    if (!c)
        throw std::runtime_error(s);
}
float level(const Samples &a, int start, int n) {
    double sum = 0;
    for (int i = start; i < start + n; ++i)
        sum += a.at(i) * a.at(i);
    return db(float(std::sqrt(2 * sum / n)));
}
Samples tone(float hz, float input, int n, int sr = 48000) {
    Samples x(n);
    for (int i = 0; i < n; ++i)
        x[i] = lin(input) * std::sin(hz * tau * i / sr);
    return x;
}
template <int N = 4> Samples process(Samples x, Settings p, int sr = 48000) {
    Engine<N> e;
    e.prepare(sr);
    e.set(p);
    e.render(x.data(), nullptr, int(x.size()));
    return x;
}
float steady(Settings p, float x) {
    auto y = process(tone(1000, x, 14400), p);
    return level(y, 9600, 4800);
}
float harmonic(Settings p) {
    auto y = process(tone(80, -12, 48000), p);
    auto mag = [&](int h) {
        double a = 0, b = 0;
        for (int i = 24000; i < 48000; ++i) {
            double phase = tau * 80 * h * i / 48000;
            a += y[i] * std::cos(phase);
            b += y[i] * std::sin(phase);
        }
        return std::hypot(a, b);
    };
    return db(float(mag(3) / mag(1)));
}
struct Result {
    float pk, loss;
    int recovery;
};
Result burst(Settings p, int ms, float input, bool tail = true) {
    const int n = ms * 48;
    const int pre = 4800, end = pre + n, delay = Engine<>::latency;
    auto x = tone(1000, -48, end + (tail ? 144000 : 96));
    for (int i = pre; i < end; i++)
        x[i] *= lin(input + 48);
    auto y = process(std::move(x), p);
    float peak = 0;
    for (int i = pre + delay; i < pre + delay + 48; ++i)
        peak = std::max(peak, std::abs(y[i]));
    float baseline = level(y, 2400, 1920);
    int w = std::min(n / 5, 12000);
    float loss = baseline + 48 + input - level(y, end + delay - w, w);
    int t = -1, count = 0;
    if (tail)
        for (int i = 0; i < 2999; ++i) {
            count = std::abs(level(y, end + delay + i * 48, 48) - baseline) <= 1 ? count + 1 : 0;
            if (count == 50) {
                t = i - 49;
                break;
            }
        }
    return {db(peak), loss, t};
}
int matched(Settings p, int ms) {
    float lo = -36, hi = 2;
    for (int i = 0; i < 11; ++i) {
        auto mid = (lo + hi) * .5f;
        if (burst(p, ms, mid, false).loss > 6)
            hi = mid;
        else
            lo = mid;
    }
    auto r = burst(p, ms, (lo + hi) * .5f);
    check(std::abs(r.loss - 6) < .1f && r.recovery > 0, "matched GR");
    return r.recovery;
}
void regression() {
    check(range(1, 4) == 10 && range(3, 1) == 8 && range(2, 4) == 9, "mask");
    for (int sr : {44100, 48000, 88200, 96000, 192000}) {
        auto x = tone(487, -6, 8192, sr);
        Settings p;
        p.input = 14;
        auto y = process(x, p, sr);
        for (int q : {32, 64, 128, 256, 512, 1024, 137}) {
            Engine<> e;
            e.prepare(sr);
            auto l = x, r = x;
            for (auto &v : r)
                v = -v;
            for (int i = 0; i < int(x.size()); i += q) {
                e.set(p);
                e.render(l.data() + i, r.data() + i, std::min(q, int(x.size()) - i));
            }
            auto ref = x;
            Engine<> mono;
            mono.prepare(sr);
            mono.set(p);
            for (int i = 0; i < int(x.size()); i += q)
                mono.render(ref.data() + i, nullptr, std::min(q, int(x.size()) - i));
            check(y == ref, "block independence");
            check(e.gr() > 1, "stereo antiphase");
        }
        p.bypass = true;
        y = process(x, p, sr);
        check(std::equal(y.begin() + 48, y.end(), x.begin()), "latency compensated dry");
        p.bypass = false;
        p.off = true;
        Samples impulse(512);
        impulse[0] = .01f;
        auto ir = process(impulse, p, sr);
        check(std::max_element(ir.begin(), ir.end()) - ir.begin() == 48, "wet latency");
        p.off = false;
        p.attack = 7;
        p.release = 7;
        p.input = 30;
        Engine<> e;
        e.prepare(sr);
        for (int a = 0; a < 11; ++a)
            for (int b = 0; b < 11; ++b)
                if (a != b) {
                    for (int m : {a, b}) {
                        p.mode = m;
                        e.set(p);
                        auto z = x;
                        e.render(z.data(), nullptr, 1024);
                        for (int i = 0; i < 1024; ++i)
                            check(std::isfinite(z[i]) && std::abs(z[i]) < 8, "transition");
                    }
                }
    }
    for (int m = 0; m < 11; m++) {
        float gr = 0;
        for (float trim : {-6.f, 0.f, 6.f}) {
            Settings p;
            p.mode = m;
            p.output = trim;
            Engine<> e;
            e.prepare(48000);
            e.set(p);
            auto x = tone(1000, -9, 9600);
            e.render(x.data(), nullptr, 9600);
            if (trim == -6)
                gr = e.gr();
            check(std::abs(gr - e.gr()) < .001, "output affects detector");
        }
    }
}
template <int N> void bench() {
    auto l = tone(1000, -12, 480000), r = l;
    Engine<N> e;
    e.prepare(48000);
    e.set({});
    auto start = std::chrono::steady_clock::now();
    e.render(l.data(), r.data(), 480000);
    std::cerr << N << "x, 10s stereo: "
              << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() << " s, GR "
              << e.gr() << "\n";
}
void extras() {
    for (int a = 1; a <= 4; a++)
        for (int b = 1; b <= 4; b++)
            check(range(a, b) == range(b, a) && range(a, b) > 0, "reverse drag");
    for (int m = 0; m < 11; m++) {
        Settings p;
        p.mode = m;
        float prior = 1e5;
        for (float a : {1, 4, 7}) {
            p.attack = a;
            auto x = tone(1000, -12, 1920, 192000);
            auto y = process(x, p, 192000);
            float pk = 0;
            for (int i = 48; i < 240; ++i)
                pk = std::max(pk, std::abs(y[i]));
            check(pk < prior, "attack direction");
            prior = pk;
        }
        p.attack = 4;
        Engine<> e;
        e.prepare(48000);
        e.set(p);
        auto l = tone(1000, -9, 24000);
        Samples r(l.size());
        e.render(l.data(), r.data(), int(r.size()));
        check(e.gr() > 1 && *std::max_element(r.begin(), r.end()) == 0, "one-sided stereo");
        p.bypass = true;
        e.set(p);
        auto ref = tone(1000, -3, 24000);
        l = ref;
        e.render(l.data(), nullptr, int(l.size()));
        check(std::equal(l.begin() + 400, l.end(), ref.begin() + 352), "switched bypass");
        p.bypass = false;
        e.set(p);
        auto weak = tone(1000, -54, 9600);
        e.render(weak.data(), nullptr, int(weak.size()));
        check(e.gr() < .1f, "stale attenuation");
        p.off = true;
        e.set(p);
        l = tone(1000, -12, 24000);
        e.render(l.data(), nullptr, int(l.size()));
        check(e.gr() == 0 && std::abs(level(l, 19200, 4800) + 12) < 1, "GR off");
    }
    Settings p;
    p.mode = 4;
    auto twenty = burst(p, 10, -12, false);
    auto h20 = harmonic(p);
    p.mode = 10;
    check(burst(p, 10, -12, false).pk > twenty.pk && harmonic(p) > h20, "all button response");
}
int main() {
    try {
        regression();
        extras();
        bench<2>();
        bench<4>();
        std::cout << "ratio,out_-36,out_-30,out_-24,out_-18,out_-12,out_-6,rise_dB,pk_1ms_dBFS,H3_dBc,"
                     "recovery_10ms,recovery_2s\n"
                  << std::fixed << std::setprecision(3);
        float prev = 7;
        for (int m = 0; m < 11; m++) {
            Settings p;
            p.mode = m;
            std::cout << labels[m];
            for (float v : {-36, -30, -24, -18, -12, -6})
                std::cout << "," << steady(p, v);
            float rise = steady(p, -6) - steady(p, -12);
            auto a = matched(p, 10), b = matched(p, 2000);
            std::cout << "," << rise << "," << burst(p, 10, -12, false).pk << "," << harmonic(p) << "," << a
                      << "," << b << std::endl;
            if (m < 5) {
                check(rise > 0 && rise < prev, "slope");
                prev = rise;
                check(std::abs(rise * profiles[m].ratio - 6) < .5f, "local ratio");
            }
            if (!m)
                check(std::abs(rise - 3) < .3 && std::abs(steady(p, -12) - steady(p, -18) - 3) < .3, "2:1");
            check(b > a, "program dependent recovery");
        }
    } catch (std::exception &ex) {
        std::cerr << "FAIL " << ex.what() << "\n";
        return 1;
    }
}
