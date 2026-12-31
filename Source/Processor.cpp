#include "Processor.h"
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    auto knob = [&](String id, String name, float lo, float hi, float initial) {
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{id, 1}, name,
                                                    NormalisableRange<float>(lo, hi, .01f), initial));
    };
    knob("input", "Input (dB)", -24, 30, 0);
    knob("output", "Output (dB)", -36, 18, 0);
    knob("attack", "Attack", 1, 7, 4);
    knob("release", "Release", 1, 7, 5);
    StringArray choices;
    for (auto label : fet::labels)
        choices.add(label);
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"ratioMode", 1}, "Ratio", choices, 1));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"grOff", 1}, "GR Off", false));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass", 1}, "Bypass", false));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"meter", 1}, "Meter",
                                                 StringArray{"GR", "+4", "+8"}, 0));
    // An additional choice would remap existing normalised VST3 automation.
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"meterOff", 2}, "Meter Off", false));
    StringArray hpfChoices;
    for (int hz : fet::hpfHz)
        hpfChoices.add(hz == 0 ? String("OFF") : String(hz) + " Hz");
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"scHpf", 3}, "SC HPF", hpfChoices, 0));
    // Keep the three original Meter automation values and the last selection beneath OFF.
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"meterPlus2", 4}, "Meter +2", false));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"scSource", 5}, "SC Source",
                                                 StringArray{"INT", "EXT"}, 0));
    return l;
}
const String Processor::getName() const { return JucePlugin_Name; }

Processor::Processor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", AudioChannelSet::stereo(), true)
                         .withInput("Sidechain", AudioChannelSet::stereo(), false)
                         .withOutput("Output", AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "FET1176", layout()) {
    int i = 0;
    for (auto id : {"input", "output", "attack", "release", "ratioMode", "grOff", "bypass", "scHpf", "scSource"})
        controls[i++] = state.getRawParameterValue(id);
    bypass = state.getParameter("bypass");
    setLatencySamples(engine.latency);
}
bool Processor::isBusesLayoutSupported(const BusesLayout &b) const {
    if (b.inputBuses.size() != 2 || b.outputBuses.size() != 1)
        return false;
    const auto &key = b.inputBuses[1];
    if (!key.isDisabled() && (!supportsExternalKey() ||
        (key != AudioChannelSet::mono() && key != AudioChannelSet::stereo())))
        return false;
    auto out = b.getMainOutputChannelSet();
    return b.getMainInputChannelSet() == out &&
           (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo());
}
void Processor::prepareToPlay(double sr, int) {
    engine.prepare(float(sr));
    resetNeeded = false;
    attenuation = 0;
    outputRms = 0;
    setLatencySamples(engine.latency);
}
void Processor::processBlock(AudioBuffer<float> &b, MidiBuffer &) { run(b, false); }
void Processor::processBlockBypassed(AudioBuffer<float> &b, MidiBuffer &) { run(b, true); }
void Processor::run(AudioBuffer<float> &b, bool bypassed) {
    ScopedNoDenormals guard;
    if (!b.getNumChannels() || !b.getNumSamples())
        return;
    if (resetNeeded.exchange(false))
        engine.prepare(float(getSampleRate()));
    auto v = [&](int i) { return controls[i]->load(std::memory_order_relaxed); };
    engine.set({v(0), v(1), v(2), v(3), int(v(4)), v(5) > .5f, bypassed || v(6) > .5f,
                int(v(7)), supportsExternalKey() && v(8) > .5f});
    // An auxiliary input can occupy channel 1 even when the main output is mono.
    auto main = getBusBuffer(b, false, 0);
    const int keys = getChannelCountOfBus(true, 1);
    const float *left = nullptr, *right = nullptr;
    if (keys > 0 && b.getNumChannels() >= main.getNumChannels() + keys) {
        const auto side = getBusBuffer(b, true, 1);
        left = side.getReadPointer(0);
        if (keys == 2)
            right = side.getReadPointer(1);
    }
    engine.render(main.getWritePointer(0), main.getNumChannels() == 2 ? main.getWritePointer(1) : nullptr,
                  b.getNumSamples(), left, right);
    attenuation.store(engine.gr(), std::memory_order_relaxed);
    outputRms.store(engine.rms(), std::memory_order_relaxed);
}
Processor::Selection Processor::currentPreset() const {
    const ScopedLock lock(selectionLock);
    return selection;
}
void Processor::selectPreset(Selection next) {
    {
        const ScopedLock lock(selectionLock);
        selection = std::move(next);
    }
    updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
void Processor::getStateInformation(MemoryBlock &dest) {
    if (auto xml = state.copyState().createXml()) {
        // Session recall never depends on a preset file still existing on this machine.
        const auto selected = currentPreset();
        if (selected.name.isNotEmpty()) {
            auto *info = xml->createNewChildElement("Preset");
            info->setAttribute("name", selected.name);
            for (size_t i = 0; i < selected.baseline.size(); ++i)
                info->setAttribute(presets::ids[i], double(selected.baseline[i]));
        }
        copyXmlToBinary(*xml, dest);
    }
}
void Processor::setStateInformation(const void *data, int bytes) {
    auto xml = getXmlFromBinary(data, bytes);
    if (!xml || !xml->hasTagName(state.state.getType()))
        return;
    Selection selected;
    if (auto *info = xml->getChildByName("Preset")) {
        auto name = info->getStringAttribute("name");
        if (presets::validateName(name).wasOk()) {
            selected.name = name;
            for (size_t i = 0; i < selected.baseline.size(); ++i)
                selected.baseline[i] = float(info->getDoubleAttribute(presets::ids[i]));
        }
        xml->removeChildElement(info, true);
    }
    auto restored = ValueTree::fromXml(*xml);
    // An older session must reset missing controls even when loaded over a newer preset.
    for (const auto *id : {"meterOff", "scHpf", "meterPlus2", "scSource"})
        if (!restored.getChildWithProperty("id", id).isValid())
            restored.appendChild(ValueTree("PARAM", {{"id", id}, {"value", 0}}), nullptr);
    if (!supportsExternalKey()) {
        restored.getChildWithProperty("id", "scSource").setProperty("value", 0, nullptr);
        selected.baseline[presets::sourceIndex] = 0;
    }
    state.replaceState(restored);
    const ScopedLock lock(selectionLock);
    selection = std::move(selected);
}
AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
