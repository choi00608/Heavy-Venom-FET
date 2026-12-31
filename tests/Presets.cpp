#include "../Source/Processor.h"
#include "../Source/Presets.h"
#include <iostream>
#include <stdexcept>

using namespace juce;
using presets::Values;

static void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
static void check(Result status) {
    if (status.failed())
        throw std::runtime_error(status.getErrorMessage().toStdString());
}
static bool same(const Values &a, const Values &b) {
    return std::equal(a.begin(), a.end(), b.begin(),
                      [](float x, float y) { return std::abs(x - y) < .0001f; });
}

struct Gesture final : AudioProcessorParameter::Listener {
    int starts = 0, ends = 0;
    void parameterValueChanged(int, float) override {}
    void parameterGestureChanged(int, bool start) override { ++(start ? starts : ends); }
};

int main() try {
    ScopedJuceInitialiser_GUI init;
    TemporaryFile scratch;
    const auto &dir = scratch.getFile();
    Processor p;
    auto &state = p.state;
    const Values initial{0, 0, 4, 5, 1, 0, 0, 0, 0, 0};
    const Values target{-12.75f, 8.61f, 3.77f, 6.24f, 10, 1, 2, 1, 3, 1, 1};
    check(same(presets::defaults(state), initial), "wrong initial settings");
    const char *ids[] = {"input", "output", "attack", "release", "ratioMode", "grOff",
                         "meter", "meterOff", "scHpf", "meterPlus2", "scSource"};
    for (size_t i = 0; i < target.size(); ++i) {
        auto *param = state.getParameter(ids[i]);
        param->setValueNotifyingHost(param->convertTo0to1(target[i]));
    }
    const auto captured = presets::capture(state);
    check(same(captured, target), "parameter mapping");
    const auto name = String::fromUTF8("보컬 01");
    StringArray names;
    check(presets::list(dir, names));
    check(names.isEmpty(), "unexpected presets");
    check(presets::save(dir, name, captured, false));
    check(presets::exists(dir, name), "missing save");
    check(presets::save(dir, name, initial, false).failed(), "unconfirmed overwrite");
    check(dir.getChildFile("notes.txt").replaceWithText("ignore"), "create unrelated file");
    check(presets::list(dir, names));
    check(names.size() == 1 && names[0].convertToPrecomposedUnicode() == name, "Korean preset list");

    presets::apply(state, initial);
    p.getBypassParameter()->setValueNotifyingHost(1);
    Values loaded{};
    check(presets::read(dir, names[0], state, loaded));
    check(same(loaded, target) && same(presets::capture(state), initial), "read modified live state or file");
    std::array<Gesture, presets::ids.size()> listeners;
    for (size_t i = 0; i < target.size(); ++i)
        state.getParameter(ids[i])->addListener(&listeners[i]);
    presets::apply(state, loaded);
    presets::apply(state, loaded); // Reapplying identical values must not generate gestures.
    for (size_t i = 0; i < target.size(); ++i)
        state.getParameter(ids[i])->removeListener(&listeners[i]);
    for (const auto &listener : listeners)
        check(listener.starts == 1 && listener.ends == 1, "unexpected gesture count");
    check(same(presets::capture(state), target) && p.getBypassParameter()->getValue() == 1,
          "recall changed bypass or lost settings");
    check(presets::save(dir, name, initial, true));
    check(presets::read(dir, name, state, loaded));
    check(same(loaded, initial), "confirmed overwrite");

    // Exercise the endpoints, zero, every ratio, HPF and +2 from another instance.
    Processor other;
    for (int i = 0; i < 11; ++i) {
        Values settings{(i % 2 ? -24.f : 30.f), (i % 2 ? 18.f : -36.f), 7, 1,
                        float(i), 0, float(i % 3), 0, float(i % 4), float(i % 2), float(i % 2)};
        if (i == 1)
            settings = initial;
        presets::apply(state, settings);
        check(presets::save(dir, "Bounds", presets::capture(state), true));
        check(presets::read(dir, "Bounds", other.state, loaded));
        auto *hpf = other.state.getParameter("scHpf");
        const int changed = other.state.getRawParameterValue("scHpf")->load() != settings[8] ? 1 : 0;
        Gesture gesture;
        hpf->addListener(&gesture);
        presets::apply(other.state, loaded);
        hpf->removeListener(&gesture);
        check(gesture.starts == changed && gesture.ends == changed, "HPF gesture count");
        check(same(presets::capture(other.state), settings), "cross-instance recall");
    }
    const String legacy = "HeavyVenomFET 1\ninput=0.00\noutput=0.00\nattack=3.50\nrelease=5.00\n"
                          "ratioMode=10.00\ngrOff=0.00\nmeter=2.00\nmeterOff=1.00\n";
    const String v2 = "HeavyVenomFET 2\ninput=0.00\noutput=0.00\nattack=3.50\nrelease=5.00\n"
                      "ratioMode=10.00\ngrOff=0.00\nmeter=1.00\nmeterOff=0.00\nscHpf=2.00\n";
    const auto v3 = v2.replace("HeavyVenomFET 2", "HeavyVenomFET 3") + "meterPlus2=1.00\n";
    const auto legacyFile = dir.getChildFile("Legacy.hvpreset");
    auto checkLegacy = [&](const String &text, const Values &expected) {
        const Values active{0, 0, 4, 5, 1, 0, 0, 0, 3, 1, 1};
        presets::apply(state, active);
        check(legacyFile.replaceWithData(text.toRawUTF8(), text.getNumBytesAsUTF8()), "write legacy fixture");
        check(presets::read(dir, "Legacy", state, loaded));
        check(same(presets::capture(state), active), "legacy read changed live state");
        presets::apply(state, loaded);
        check(same(presets::capture(state), expected) && p.getBypassParameter()->getValue() == 1 &&
                  legacyFile.loadFileAsString() == text, "legacy recall, +2 reset, bypass or source file");
    };
    checkLegacy(legacy, {0, 0, 3.5f, 5, 10, 0, 2, 1, 0, 0});
    checkLegacy(v2, {0, 0, 3.5f, 5, 10, 0, 1, 0, 2, 0});
    checkLegacy(v3, {0, 0, 3.5f, 5, 10, 0, 1, 0, 2, 1, 0});
    presets::apply(state, target);
    for (auto invalid : {"", "   ", "..", "folder/name", "folder\\name", "a:b", ".hidden", "~user"})
        check(presets::validateName(invalid).failed() && presets::save(dir, invalid, initial, true).failed(),
              "unsafe preset name");
    check(presets::validateName(String::repeatedString("x", 65)).failed(), "name length");
    const auto file = dir.getChildFile(name + ".hvpreset");
    const auto valid = file.loadFileAsString();
    check(valid.startsWith("HeavyVenomFET 4\n") && valid.endsWith("meterPlus2=0.00\nscSource=0.00\n"), "preset schema");
    p.selectPreset({name, initial});
    MemoryBlock session;
    p.getStateInformation(session);
    for (auto invalid : {valid.replace("HeavyVenomFET 4", "HeavyVenomFET 5"),
                         valid.replace("scSource=0.00", "scSource=0.50"),
                         valid.replace("scSource=0.00\n", ""),
                         valid.replace("HeavyVenomFET 4", "HeavyVenomFET 3"),
                         v2.replace("HeavyVenomFET 2", "HeavyVenomFET 1"),
                         v2.replace("scHpf=2.00\n", ""), v2.replace("scHpf=2.00", "scHpf=4.00"),
                         valid.replace("meterPlus2=0.00\n", ""), valid.replace("meterPlus2=0.00", "meterPlus2=0.50"),
                         legacy.replace("ratioMode=10.00", "ratioMode=10.50"),
                         legacy.replace("meterOff=1.00\n", ""),
                         valid.replace("scHpf=0.00\n", ""), valid.replace("scHpf=0.00", "scHpf=4.00"),
                         valid.replace("scHpf=0.00", "scHpf=1.50"),
                         valid.replace("input=", "unknown="), valid.replace("meterOff=", "meter="),
                         valid.replace("input=0.00", "input=31.00"), valid.replace("attack=4.00", "attack=nan"),
                         valid.replace("meterOff=0.00", "meterOff=0.50"),
                         valid.replace("ratioMode=1.00", "ratioMode=1.50"),
                         valid.upToFirstOccurrenceOf("meterOff=", false, false)}) {
        check(invalid != valid && file.replaceWithData(invalid.toRawUTF8(), invalid.getNumBytesAsUTF8()),
              "corrupt fixture");
        loaded = target;
        check(presets::read(dir, name, state, loaded).failed() && loaded == target &&
                  same(presets::capture(state), target),
              "malformed preset accepted or partially applied");
    }
    other.setStateInformation(session.getData(), int(session.getSize()));
    check(other.currentPreset().name == name && same(other.currentPreset().baseline, initial) &&
              same(presets::capture(other.state), target) && other.getBypassParameter()->getValue() == 1,
          "DAW state depended on external preset");
    std::cout << "PASS: v1/v2/v3/v4 presets, +2 meter, HPF, automation gestures, bypass, names and invalid data\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
