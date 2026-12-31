#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#include <stdexcept>

// Used both directly and through the AU and VST3 wrappers. Call unprepared.
inline void testRouting(juce::AudioProcessor &p, bool direct, const std::function<void()> &disconnect = {}) {
    using namespace juce;
    auto require = [](bool ok, const String &message) {
        if (!ok)
            throw std::runtime_error(message.toStdString());
    };
    auto find = [&](const String &name) -> AudioProcessorParameter * {
        for (auto *param : p.getParameters())
            if (param->getName(128) == name)
                return param;
        throw std::runtime_error("missing " + name.toStdString());
    };
    require(p.getBusCount(true) == 2 && p.getBusCount(false) == 1, "sidechain bus count");
    auto *source = find("SC Source");
    require(source->getDefaultValue() == 0 && source->getNumSteps() == 2 && source->isAutomatable(),
            "SC Source default or automation");
    find("Ratio")->setValueNotifyingHost(.1f);
    find("GR Off")->setValueNotifyingHost(0);
    find("SC HPF")->setValueNotifyingHost(0);
    p.getBypassParameter()->setValueNotifyingHost(0);
    source->setValueNotifyingHost(1);
    MemoryBlock state;
    p.getStateInformation(state);
    source->setValueNotifyingHost(0);
    p.setStateInformation(state.getData(), int(state.getSize()));
    require(source->getValue() == 1, "EXT recall");
    for (int main : {2, 1}) {
        for (int side : {2, 1, 0}) {
            const auto tag = String(main) + " main / " + String(side) + " key";
            auto layout = p.getBusesLayout();
            layout.inputBuses.set(0, AudioChannelSet::canonicalChannelSet(main));
            layout.outputBuses.set(0, AudioChannelSet::canonicalChannelSet(main));
            const int inputs = !side && disconnect ? 1 : side;
            layout.inputBuses.set(1, inputs ? AudioChannelSet::canonicalChannelSet(inputs) : AudioChannelSet::disabled());
            require(p.setBusesLayout(layout) && p.getBusesLayout() == layout, "layout " + tag);
            constexpr int block = 256;
            p.prepareToPlay(48000, block);
            if (!side && disconnect)
                disconnect();
            require(p.getLatencySamples() == 48, "latency " + tag);
            MidiBuffer midi;
            AudioBuffer<float> buffer(main + inputs, block);
            auto render = [&](float program, float key, int count, bool rightOnly = false) {
                double energy = 0;
                for (int b = 0; b < count; ++b) {
                    for (int i = 0; i < block; ++i) {
                        const double t = MathConstants<double>::twoPi * (b * block + i);
                        for (int c = 0; c < main; ++c)
                            buffer.setSample(c, i, program * float(std::sin(t / 48)));
                        for (int c = 0; c < inputs; ++c)
                            buffer.setSample(main + c, i, (c ? -key : rightOnly ? 0.f : key) * float(std::sin(t / 480)));
                    }
                    const auto snapshot = buffer;
                    p.processBlock(buffer, midi);
                    if (direct)
                        for (int c = main; c < main + side; ++c)
                            require(std::equal(buffer.getReadPointer(c), buffer.getReadPointer(c) + block,
                                               snapshot.getReadPointer(c)), "wrote to key");
                    for (int c = 0; c < main; ++c) {
                        if (program == 0)
                            require(buffer.getMagnitude(c, 0, block) == 0, "key leaked " + tag);
                        if (c > 0)
                            require(std::equal(buffer.getReadPointer(0), buffer.getReadPointer(0) + block,
                                               buffer.getReadPointer(c)), "unlinked channels " + tag);
                    }
                    if (b >= count - 15) {
                        auto rms = buffer.getRMSLevel(0, 0, block);
                        energy += rms * rms;
                    }
                }
                return std::sqrt(energy / 15);
            };
            // Flush tails from previous layouts before comparing levels.
            render(.25f, 0, 750);
            const auto unkeyed = render(.25f, 0, 75);
            const auto keyed = render(.25f, .6f, 180);
            std::cout << tag << " EXT delta dB " << 20 * std::log10(keyed / unkeyed) << std::endl;
            require(unkeyed > .16 && (side ? keyed < unkeyed * .5 : std::abs(keyed - unkeyed) < .001),
                    "external detector " + tag);
            if (side == 2)
                require(render(.25f, .6f, 180, true) < unkeyed * .5, "right key ignored");
            require(render(.25f, 0, 750) > .95 * unkeyed, "no release " + tag);
            source->setValueNotifyingHost(0);
            require(render(.25f, 0, 180) < .6 * unkeyed, "internal detector " + tag);
            source->setValueNotifyingHost(1);
            p.releaseResources();
            p.prepareToPlay(48000, block);
            if (!side && disconnect)
                disconnect();
            p.reset();
            render(0, .6f, 30);
            p.releaseResources();
        }
    }
}
