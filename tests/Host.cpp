#include "Routing.h"
#include <AudioUnit/AudioUnit.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#include <set>
#include <stdexcept>
using namespace juce;
void check(bool b, String s) {
    if (!b)
        throw std::runtime_error(s.toStdString());
}
int main(int argc, char **argv) {
    ScopedJuceInitialiser_GUI init;
    try {
        check(argc == 2, "HostCheck <path.vst3|au>");
        bool au = String(argv[1]) == "au";
        std::unique_ptr<AudioPluginFormat> format;
        if (au)
            format = std::make_unique<AudioUnitPluginFormat>();
        else
            format = std::make_unique<VST3PluginFormat>();
        OwnedArray<PluginDescription> types;
        format->findAllTypesForFile(
            types, au ? "AudioUnit:Effects/aufx,Fet7,Wsst"
                      : File::getCurrentWorkingDirectory().getChildFile(argv[1]).getFullPathName());
        check(types.size() == 1, "missing plugin");
        std::cout << "Host discovered " << types[0]->name << "\n";
        check(types[0]->name == "Heavy Venom FET", "unexpected plug-in name");
        String error;
        auto plugin = format->createInstanceFromDescription(*types[0], 48000, 256, error);
        check(plugin != nullptr, error);
        auto &p = *plugin;
        p.setPlayConfigDetails(2, 2, 48000, 256);
        p.prepareToPlay(48000, 256);
        AudioProcessorParameter *ratio = nullptr, *grOff = nullptr;
        AudioProcessorParameter *meter = nullptr, *meterOff = nullptr, *meterPlus2 = nullptr, *scHpf = nullptr;
        for (auto *par : p.getParameters()) {
            if (par->getName(128) == "GR Off")
                grOff = par;
            if (par->getName(128) == "Meter")
                meter = par;
            if (par->getName(128) == "Meter Off")
                meterOff = par;
            if (par->getName(128) == "Meter +2")
                meterPlus2 = par;
            if (par->getName(128) == "SC HPF")
                scHpf = par;
            std::cout << par->getName(128) << " " << par->getNumSteps() << "\n";
            if (par->getName(128) == "Ratio")
                ratio = par;
        }
        check(ratio && ratio->getNumSteps() == 11 && ratio->isAutomatable(), "ratio automation");
        check(meter && meter->getNumSteps() == 3 && meterOff && meterOff->getNumSteps() == 2,
              "meter parameter compatibility");
        check(meterPlus2 && meterPlus2->getNumSteps() == 2 && meterPlus2->isAutomatable() &&
                  meterPlus2->getDefaultValue() == 0 && meterPlus2->getValue() == 0,
              "Meter +2 parameter or default");
        check(p.getBusCount(true) == 2 && p.getBusCount(false) == 1, "missing sidechain bus");
        check(scHpf && scHpf->getNumSteps() == 4 && scHpf->isAutomatable() &&
                  scHpf->getDefaultValue() == 0 && scHpf->getValue() == 0,
              "SC HPF parameter or default");
        check(p.getLatencySamples() == 48, "latency: " + String(p.getLatencySamples()));
        juce::AudioBuffer<float> buf(p.getTotalNumInputChannels(), 256);
        buf.clear();
        MidiBuffer midi;
        std::set<int> levels;
        auto render = [&](int period = 48, int blocks = 50) {
            // The last 15 blocks contain exactly four 50 Hz or eighty 1 kHz cycles.
            double energy = 0;
            for (int block = 0; block < blocks; block++) {
                for (int i = 0; i < 256; ++i) {
                    float x = .25f * std::sin((block * 256 + i) * MathConstants<double>::twoPi / period);
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                p.processBlock(buf, midi);
                if (block >= blocks - 15) {
                    const double rms = buf.getRMSLevel(0, 0, 256);
                    energy += rms * rms;
                }
                for (int i = 0; i < 256; ++i)
                    check(std::isfinite(buf.getSample(0, i)) && buf.getSample(0, i) == buf.getSample(1, i),
                          "stereo output");
            }
            return std::sqrt(energy / 15);
        };
        double low[4], high[4];
        for (int i = 0; i < 4; ++i) {
            const float value = i / 3.f;
            scHpf->setValueNotifyingHost(value);
            low[i] = render(960, 375);
            high[i] = render(48, 375);
            check(low[i] > 0 && high[i] > 0 && p.getLatencySamples() == 48, "SC HPF output or latency");
            if (i > 0) {
                check(low[i] > low[i - 1], "SC HPF should ease compression at 50 Hz");
                check(std::abs(20 * std::log10(high[i] / high[0])) < .3, "SC HPF altered 1 kHz excessively");
            }
            MemoryBlock saved;
            p.getStateInformation(saved);
            scHpf->setValueNotifyingHost(i == 0 ? 1.f : 0.f);
            p.setStateInformation(saved.getData(), int(saved.getSize()));
            check(std::abs(scHpf->getValue() - value) < .001f, "SC HPF recall " + String(i));
        }
        check(low[3] > low[0] * 1.25, "SC HPF effect too small at 50 Hz");
        std::cout << "SC HPF 150 Hz vs OFF (dB), 50 Hz: " << 20 * std::log10(low[3] / low[0])
                  << ", 1 kHz: " << 20 * std::log10(high[3] / high[0]) << "\n";
        scHpf->setValueNotifyingHost(0);
        for (int i = 0; i <= 10; ++i) {
            float v = i * .1f;
            ratio->setValueNotifyingHost(v);
            auto rms = render();
            check(rms > .0001f, "silent");
            levels.insert(int(rms * 1e6f));
            MemoryBlock saved;
            p.getStateInformation(saved);
            ratio->setValueNotifyingHost(i == 0 ? 1.f : 0.f);
            p.setStateInformation(saved.getData(), int(saved.getSize()));
            check(std::abs(ratio->getValue() - v) < .001, "recall " + String(i));
        }
        check(levels.size() == 11, "independent ratio outputs");
        // A whole number of periods keeps the sine continuous across the switch.
        ratio->setValueNotifyingHost(.1f);
        const auto reference = render(48, 750);
        meterPlus2->setValueNotifyingHost(1.f);
        check(std::abs(render(48, 75) - reference) < 1.e-5, "Meter +2 changed output RMS");
        auto checkMeter = [&](float value, float off, float plus2) {
            meter->setValueNotifyingHost(value);
            meterOff->setValueNotifyingHost(off);
            meterPlus2->setValueNotifyingHost(plus2);
            render();
            MemoryBlock saved;
            p.getStateInformation(saved);
            meter->setValueNotifyingHost(value == 0 ? 1.f : 0.f);
            meterOff->setValueNotifyingHost(1.f - off);
            meterPlus2->setValueNotifyingHost(1.f - plus2);
            p.setStateInformation(saved.getData(), int(saved.getSize()));
            check(std::abs(meter->getValue() - value) < .001f && meterOff->getValue() == off &&
                      meterPlus2->getValue() == plus2, "meter recall");
        };
        for (float value : {0.f, .5f, 1.f})
            for (float off : {1.f, 0.f})
                for (float plus2 : {1.f, 0.f})
                    checkMeter(value, off, plus2);
        auto *bp = p.getBypassParameter();
        check(bp != nullptr, "bypass parameter");
        check(grOff && grOff->getNumSteps() == 2 && grOff->isAutomatable(), "GR Off compatibility");
        grOff->setValueNotifyingHost(1.f);
        render();
        MemoryBlock legacy;
        p.getStateInformation(legacy);
        grOff->setValueNotifyingHost(0.f);
        p.setStateInformation(legacy.getData(), int(legacy.getSize()));
        check(grOff->getValue() > .5f && bp->getValue() < .5f, "GR Off recall independent of bypass");
        grOff->setValueNotifyingHost(0.f);
        bp->setValueNotifyingHost(1);
        render();
        for (int i = 0; i < 256; ++i) {
            float expected = .25f * std::sin((49 * 256 + i - 48) * MathConstants<double>::twoPi / 48);
            check(std::abs(expected - buf.getSample(0, i)) < .00001f, "bypass delay");
        }
        bp->setValueNotifyingHost(0);
        render();
        check(p.hasEditor(), "editor missing");
        std::unique_ptr<AudioProcessorEditor> editor(p.createEditorAndMakeActive());
        check(editor && editor->getWidth() > 0, "editor load");
        std::cout << "editor " << editor->getWidth() << " x " << editor->getHeight() << "\n";
        editor.reset();
        p.releaseResources();
        std::function<void()> disconnect;
        if (au)
            disconnect = [&p] {
                // AU retains the input element when a DAW removes its send.
                AURenderCallbackStruct empty{};
                const auto unit = p.getAudioUnitClient()->getAudioUnitHandle();
                check(AudioUnitSetProperty(unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input,
                                           1, &empty, sizeof(empty)) == noErr, "disconnect AU sidechain");
            };
        testRouting(p, false, disconnect);
        std::cout << "PASS: Meter +2, 4 SC HPF settings, 11 modes, stereo, state, latency, editor\n";
    } catch (std::exception &e) {
        std::cerr << "FAIL " << e.what() << "\n";
        return 1;
    }
}
