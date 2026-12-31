#include "../Source/Processor.h"
#include <iostream>
#include <CoreFoundation/CoreFoundation.h>

int main(int argc, char **argv) {
    using namespace juce;
    if (argc != 2 && argc != 3)
        return 1;
    const String mode = argc == 3 ? argv[2] : "default";
    if (mode != "default" && mode != "off" && mode != "all" && mode != "retina"
        && mode != "editing" && mode != "turned" && mode != "click" && mode != "preset" && mode != "hpf"
        && mode != "hpf-list" && mode != "plus2" && mode != "external")
        return 1;
    ScopedJuceInitialiser_GUI init;
    Processor p;
    if (p.getName() != "Heavy Venom FET")
        throw std::runtime_error("processor name");
    TemporaryFile folder;
    std::unique_ptr<AudioProcessorEditor> editor(p.createEditor(folder.getFile()));
    if (mode == "click") {
        editor->centreWithSize(editor->getWidth(), editor->getHeight());
        editor->addToDesktop(ComponentPeer::windowHasTitleBar);
        editor->setAlwaysOnTop(true);
    }
    editor->setVisible(true);
    if (mode == "click") {
        editor->toFront(true);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, .1, false);
    }
    if (editor->getWidth() != 1086 || editor->getHeight() != 362)
        throw std::runtime_error("Mint Rack bounds");
    const auto face = editor->createComponentSnapshot(editor->getLocalBounds());
    // White reflection in the concept occupied the space above the left scale markings.
    for (int y = 121; y < 133; ++y)
        for (int x = 713; x < 760; ++x)
            if (face.getPixelAt(x, y).getBrightness() > .30f)
                throw std::runtime_error("glare on VU face");
    auto keyColour = face.getPixelAt(575, 232);
    if (keyColour.getGreen() <= keyColour.getRed() || keyColour.getSaturation() > .50f
        || keyColour.getSaturation() < .18f || keyColour.getGreen() < 180)
        throw std::runtime_error("muted mint key");
    auto dial = [&](int x, int y, const char *id) {
        auto *knob = dynamic_cast<Slider *>(editor->getComponentAt(x, y));
        if (!knob || knob->getName() != id)
            throw std::runtime_error("dial hit area");
        auto original = knob->getValue();
        knob->setValue(knob->proportionOfLengthToValue(.5), sendNotificationSync);
        auto centre = knob->createComponentSnapshot(knob->getLocalBounds());
        knob->setValue(knob->proportionOfLengthToValue(.75), sendNotificationSync);
        auto turned = knob->createComponentSnapshot(knob->getLocalBounds());
        int changes = 0;
        // The pointer stays above the centre in both positions.
        for (int j = centre.getHeight() / 2; j < centre.getHeight(); ++j)
            for (int i = 0; i < centre.getWidth(); ++i)
                if (std::abs(centre.getPixelAt(i, j).getBrightness() -
                             turned.getPixelAt(i, j).getBrightness()) > .09f)
                    ++changes;
        if (changes < centre.getWidth())
            throw std::runtime_error("stationary dial body");
        for (auto v : {knob->getMaximum(), knob->getMinimum(), original}) {
            knob->setValue(v, sendNotificationSync);
            if (std::abs(*p.state.getRawParameterValue(id) - v) > .001)
                throw std::runtime_error("dial binding");
        }
    };
    dial(140, 193, "input");
    dial(338, 193, "output");
    dial(487, 140, "attack");
    dial(487, 265, "release");
    std::cout << "PASS: matte VU, muted mint, dial hit areas and ranges\n";
    auto startEdit = [&](int x, int y) {
        auto *component = editor->getComponentAt(x, y);
        auto *field = dynamic_cast<Label *>(component);
        if (!field || !field->isEditableOnSingleClick() || field->doesLossOfFocusDiscardChanges())
            throw std::runtime_error("editable readout missing");
        if (mode == "click") {
            const auto at = component->getLocalBounds().toFloat().getCentre();
            const auto now = Time::getCurrentTime();
            MouseEvent event(Desktop::getInstance().getMainMouseSource(), at,
                             ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, field, field, now,
                             at, now, 1, false);
            component->mouseDown(event);
            component->mouseUp(event);
        } else {
            // Offscreen snapshots have no native window for Label::mouseUp's hit test.
            field->showEditor();
        }
        auto *ed = field->getCurrentTextEditor();
        if (!ed || ed->getHighlightedRegion().getLength() != ed->getText().length())
            throw std::runtime_error(ed ? "selection" : "editor not open");
        return field;
    };
    if (mode == "default" || mode == "click") {
        struct Gesture final : AudioProcessorParameter::Listener {
            int begins = 0, ends = 0;
            void parameterValueChanged(int, float) override {}
            void parameterGestureChanged(int, bool start) override { ++(start ? begins : ends); }
        };
        auto type = [&](int x, int y, const char *id, String text, float expected, int key) {
            auto *param = p.state.getParameter(id);
            const auto before = p.state.getRawParameterValue(id)->load();
            auto *field = startEdit(x, y);
            Gesture gesture;
            param->addListener(&gesture);
            auto *ed = field->getCurrentTextEditor();
            ed->setText(text, false);
            if (key == 0)
                static_cast<Component *>(field)->inputAttemptWhenModal();
            else {
                ed->keyPressed(KeyPress(key));
                for (int i = 0; field->isBeingEdited() && i < 12; ++i)
                    CFRunLoopRunInMode(kCFRunLoopDefaultMode, .01, false);
            }
            param->removeListener(&gesture);
            if (field->isBeingEdited() || std::abs(*p.state.getRawParameterValue(id) - expected) > .001f)
                throw std::runtime_error("entry failed: " + text.toStdString());
            const int changed = std::abs(before - expected) > .001f ? 1 : 0;
            if (gesture.begins != changed || gesture.ends != changed)
                throw std::runtime_error("unbalanced gesture");
        };
        type(140, 288, "input", "-12.75 dB", -12.75f, KeyPress::returnKey);
        type(140, 288, "input", "12.3.4", -12.75f, KeyPress::returnKey);
        type(140, 288, "input", "", -12.75f, 0);
        type(140, 288, "input", "18", -12.75f, KeyPress::escapeKey);
        type(140, 288, "input", "0", 0, 0);
        type(338, 288, "output", "+6,5", 6.5f, KeyPress::returnKey);
        type(338, 288, "output", "-44", -36, 0);
        type(338, 288, "output", "0", 0, 0);
        type(521, 72, "attack", "9", 7, KeyPress::returnKey);
        type(521, 72, "attack", "4", 4, 0);
        type(521, 197, "release", "3.25", 3.25f, 0);
        type(521, 197, "release", "5", 5, 0);
        auto *field = startEdit(521, 72);
        field->getCurrentTextEditor()->setText("6.75", false);
        auto *attack = p.state.getParameter("attack");
        attack->setValueNotifyingHost(attack->convertTo0to1(3.25f));
        if (!field->isBeingEdited() || field->getText(true) != "6.75")
            throw std::runtime_error("automation replaced draft");
        field->getCurrentTextEditor()->keyPressed(KeyPress(KeyPress::escapeKey));
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, .1, false);
        if (field->getText() != "3.25" || *p.state.getRawParameterValue("attack") != 3.25f)
            throw std::runtime_error("automation not restored after escape");
        type(521, 72, "attack", "4", 4, 0);
        std::cout << "PASS: numeric input, Enter/Esc, click outside, invalid input, limits, host gestures\n";
    }
    for (auto *child : editor->getChildren())
        if (auto *key = dynamic_cast<Button *>(child); key && key->getButtonText() == "GR OFF")
            throw std::runtime_error("unexpected GR OFF button");
    auto *bypass = dynamic_cast<Button *>(editor->getComponentAt(987, 26));
    if (!bypass || bypass->getButtonText() != "BYPASS" || !bypass->getClickingTogglesState())
        throw std::runtime_error("header bypass");
    auto unlit = bypass->createComponentSnapshot(bypass->getLocalBounds(), true, 2.f);
    for (bool on : {true, false}) {
        bypass->setToggleState(on, sendNotificationSync);
        if ((*p.state.getRawParameterValue("bypass") > .5f) != on || *p.state.getRawParameterValue("grOff") != 0)
            throw std::runtime_error("bypass binding");
        if (on) {
            auto lit = bypass->createComponentSnapshot(bypass->getLocalBounds(), true, 2.f);
            int different = 0, lettering = 0;
            for (int y = 7; y < lit.getHeight() - 7; ++y)
                for (int x = 8; x < lit.getWidth() - 8; ++x) {
                    bool lightText = unlit.getPixelAt(x, y).getGreen() > 135;
                    bool darkText = lit.getPixelAt(x, y).getGreen() < 122;
                    lettering += lightText;
                    different += lightText != darkText;
                }
            if (lettering < 100 || different > lettering / 12)
                throw std::runtime_error("BYPASS typography changed");
        }
    }
    auto button = [&](int x, int y) {
        auto *key = dynamic_cast<Button *>(editor->getComponentAt(x, y));
        if (!key)
            throw std::runtime_error("button missing");
        return key;
    };
    auto *browser = button(550, 27);
    auto *save = button(615, 27);
    auto *source = button(715, 27);
    if (source->getName() != "SC Source" || source->getButtonText() != "INT")
        throw std::runtime_error("sidechain source default");
    for (int x : {75, 235, 412, 670, 820, 950})
        if (face.getPixelAt(x, 330).getGreen() < 175)
            throw std::runtime_error("lower mint lines");
    auto *hpfButton = button(835, 27);
    if (browser->getButtonText() != "PRESETS" || save->getButtonText() != "SAVE" || hpfButton->getName() != "SC HPF")
        throw std::runtime_error("header controls");
    for (int x : {174, 240, 306, 372, 780, 902})
        if (editor->getComponentAt(x, 320) != editor.get())
            throw std::runtime_error("old bottom hit target");
    std::cout << "PASS: header presets, SAVE, SC HPF and independent BYPASS, no bottom controls\n";
    auto *bank = editor->getComponentAt(611, 235);
    if (!bank || bank->getTitle() != "Ratio")
        return 2;
    auto current = [&] { return int(p.state.getRawParameterValue("ratioMode")->load()); };
    auto checkLights = [&](int mask) {
        const auto image = bank->createComponentSnapshot(bank->getLocalBounds());
        for (int i = 0; i < 5; ++i) {
            const auto colour = image.getPixelAt(15, 209 - 39 * i);
            const bool lit = colour.getGreen() > 165 && colour.getGreen() > colour.getRed() + 25;
            if (lit != bool(mask & (1 << i)))
                throw std::runtime_error("ratio lights");
        }
    };
    auto test = [&](int a, int b, int expected) {
        int before = current();
        auto point = [&](int i) { return juce::Point<float>{55.f, 209.f - i * 39.f}; };
        auto event = [&](int i) {
            return MouseEvent(Desktop::getInstance().getMainMouseSource(), point(i),
                              ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, bank, bank,
                              Time::getCurrentTime(), point(a), Time::getCurrentTime(), 1, i != a);
        };
        bank->mouseDown(event(a));
        bank->mouseDrag(event(b));
        if (current() != before)
            throw std::runtime_error("early commit");
        checkLights(fet::masks[expected]);
        bank->mouseUp(event(b));
        if (current() != expected)
            throw std::runtime_error("wrong ratio");
        checkLights(fet::masks[expected]);
    };
    for (int i = 0; i < 5; ++i)
        test(i, i, i);
    auto bothWays = [&](int a, int b, int expected) {
        test(a, b, expected);
        test(0, 0, 0);
        test(b, a, expected);
    };
    bothWays(1, 2, 5);
    bothWays(2, 3, 6);
    bothWays(3, 4, 7);
    bothWays(1, 3, 8);
    bothWays(2, 4, 9);
    bothWays(1, 4, 10);
    checkLights(0b11110);
    test(1, 0, 10);
    test(0, 4, 10);
    test(4, 5, 10); // Release on title cancels.
    test(1, 1, 1);
    if (editor->getComponentAt(622, 303) == bank)
        throw std::runtime_error("old dropdown hit target");
    std::cout << "PASS: 11 modes, bidirectional drag, lights, cancellation, no dropdown\n";
    if (mode == "default") {
        auto now = Time::getCurrentTime();
        juce::Point<float> position(55.f, 156.f);
        MouseEvent rightClick(Desktop::getInstance().getMainMouseSource(), position,
                              ModifierKeys::rightButtonModifier, 0, 0, 0, 0, 0, bank, bank,
                              now, position, now, 1, false);
        bank->mouseDown(rightClick);
        auto *popup = Component::getCurrentlyModalComponent();
        if (!popup || popup->getNumChildComponents() != 11 || current() != 1)
            throw std::runtime_error("ratio popup");
        PopupMenu::dismissAllActiveMenus();
        bank->mouseUp(rightClick);
        std::cout << "PASS: 11 entries in right-click menu\n";
    }
    auto meter = [&](int slot, const char *name, int choice, bool plus2 = false) {
        auto *key = button(1005, 117 + slot * 39);
        if (key->getButtonText() != name)
            throw std::runtime_error("meter button order");
        key->onClick();
        for (int i = 0; i < 5; ++i)
            if (button(1005, 117 + i * 39)->getToggleState() != (i == slot))
                throw std::runtime_error("meter lights");
        if (int(p.state.getRawParameterValue("meter")->load()) != choice ||
            (p.state.getRawParameterValue("meterPlus2")->load() > .5f) != plus2 ||
            (p.state.getRawParameterValue("meterOff")->load() > .5f) != (slot == 4))
            throw std::runtime_error("meter selection");
    };
    // With the same -20 dBFS RMS output, the needle should point at 0, -2 and -6 VU.
    auto checkNeedle = [&](int slot, int x) {
        p.outputRms.store(.1f);
        for (int n = 0; n < 40; ++n)
            button(1005, 117 + slot * 39)->onClick();
        auto image = editor->createComponentSnapshot(editor->getLocalBounds());
        if (image.getPixelAt(x, 180).getGreen() < 160)
            throw std::runtime_error("meter calibration " + std::to_string(slot));
    };
    meter(1, "+8", 2);
    checkNeedle(1, 796);
    meter(2, "+4", 1);
    checkNeedle(2, 826);
    meter(3, "+2", 1, true);
    checkNeedle(3, 847);
    const StringArray hpfNames{"OFF", "60 Hz", "90 Hz", "150 Hz"};
    auto checkHpf = [&](int index) {
        for (int i = 0; i < 30 && hpfButton->getButtonText() != hpfNames[index]; ++i)
            CFRunLoopRunInMode(kCFRunLoopDefaultMode, .01, false);
        if (*p.state.getRawParameterValue("scHpf") != index || hpfButton->getButtonText() != hpfNames[index])
            throw std::runtime_error("SC HPF value or display");
    };
    auto hpf = [&](int index) {
        auto *param = p.state.getParameter("scHpf");
        param->setValueNotifyingHost(param->convertTo0to1(float(index)));
        checkHpf(index);
    };
    checkHpf(0);
    auto legacy = p.state.copyState();
    legacy.removeChild(legacy.getChildWithProperty("id", "meterPlus2"), nullptr);
    legacy.removeChild(legacy.getChildWithProperty("id", "meterOff"), nullptr);
    legacy.removeChild(legacy.getChildWithProperty("id", "scHpf"), nullptr);
    legacy.removeChild(legacy.getChildWithProperty("id", "scSource"), nullptr);
    MemoryBlock old;
    AudioProcessor::copyXmlToBinary(*legacy.createXml(), old);
    meter(4, "OFF", 1, true);
    if (mode == "click") {
        hpf(2);
        for (int i : {-1, 0, 1, 2, 3}) {
            hpfButton->onClick();
            auto *menu = Component::getCurrentlyModalComponent();
            if (!menu || menu->getNumChildComponents() != 4)
                throw std::runtime_error("SC HPF popup");
            for (int j = 0; j <= std::max(i, 0); ++j)
                menu->keyPressed(KeyPress(KeyPress::downKey));
            menu->keyPressed(KeyPress(i < 0 ? KeyPress::escapeKey : KeyPress::returnKey));
            CFRunLoopRunInMode(kCFRunLoopDefaultMode, .05, false);
            if (Component::getCurrentlyModalComponent())
                throw std::runtime_error("SC HPF popup did not close");
            checkHpf(i < 0 ? 2 : i);
        }
        std::cout << "PASS: SC HPF menu, four choices, Enter and Esc with Meter OFF\n";
    } else {
        hpf(3);
    }
    auto *sourceParam = p.state.getParameter("scSource");
    sourceParam->setValueNotifyingHost(1);
    MemoryBlock saved;
    p.getStateInformation(saved);
    p.setStateInformation(old.getData(), int(old.getSize()));
    checkHpf(0);
    if (sourceParam->getValue() != 0 || source->getButtonText() != "INT")
        throw std::runtime_error("legacy sidechain");
    if (*p.state.getRawParameterValue("meterOff") != 0 || *p.state.getRawParameterValue("meter") != 1 ||
        *p.state.getRawParameterValue("meterPlus2") != 0 || !button(1005, 195)->getToggleState())
        throw std::runtime_error("legacy state");
    p.setStateInformation(saved.getData(), int(saved.getSize()));
    checkHpf(3);
    if (sourceParam->getValue() != 1 || source->getButtonText() != "EXT")
        throw std::runtime_error("external source recall");
    sourceParam->setValueNotifyingHost(0);
    if (*p.state.getRawParameterValue("meterOff") != 1 || *p.state.getRawParameterValue("meterPlus2") != 1 ||
        !button(1005, 273)->getToggleState())
        throw std::runtime_error("off recall");
    p.state.getParameter("meterOff")->setValueNotifyingHost(0);
    hpf(0);
    if (!button(1005, 234)->getToggleState())
        throw std::runtime_error("lost +2 after turning meter back on");
    std::cout << "PASS: SC HPF display, automation, default, legacy and new session recall\n";
    Processor reference;
    p.prepareToPlay(48000, 256);
    reference.prepareToPlay(48000, 256);
    MidiBuffer midi;
    for (int n = 0; n < 24; ++n) {
        AudioBuffer<float> a(2, 256), b(2, 256);
        for (int i = 0; i < 256; ++i)
            for (int c = 0; c < 2; ++c)
                a.setSample(c, i, 0.35f * std::sin((i + 256 * n) * 0.13f));
        b.makeCopyOf(a);
        if (n == 4)
            meter(0, "GR", 0);
        if (n == 8)
            meter(3, "+2", 0, true);
        if (n == 12)
            meter(1, "+8", 2);
        if (n == 16)
            meter(4, "OFF", 2);
        p.processBlock(a, midi);
        reference.processBlock(b, midi);
        for (int c = 0; c < 2; ++c)
            if (!std::equal(a.getReadPointer(c), a.getReadPointer(c) + 256, b.getReadPointer(c)))
                throw std::runtime_error("meter changed output");
    }
    if (mode == "plus2") {
        meter(3, "+2", 2, true);
        checkNeedle(3, 847);
    } else if (mode != "off")
        meter(0, "GR", 0);
    if (mode == "all")
        test(1, 4, 10);
    if (mode == "hpf" || mode == "hpf-list")
        hpf(2);
    std::cout << "PASS: GR/+8/+4/+2/OFF, VU calibration, legacy +4, +2 and OFF recall, identical output\n";
    if (mode == "turned" || mode == "editing" || mode == "preset") {
        auto set = [&](const char *id, float value) {
            auto *param = p.state.getParameter(id);
            param->setValueNotifyingHost(param->convertTo0to1(value));
        };
        set("input", 12.75f);
        set("output", -10.f);
        set("attack", 2.5f);
        set("release", 6.25f);
        bypass->setToggleState(mode != "preset", sendNotificationSync);
        if (mode == "editing")
            startEdit(140, 288);
    }
    if (mode == "click" || mode == "preset") {
        auto openSave = [&] {
            save->onClick();
            auto *field = dynamic_cast<TextEditor *>(editor->getComponentAt(420, 155));
            if (!field || !field->isVisible())
                throw std::runtime_error("preset name field missing");
            return field;
        };
        auto *field = openSave();
        const auto title = String::fromUTF8("보컬 01");
        field->setText(title);
        auto waitForUI = [] { CFRunLoopRunInMode(kCFRunLoopDefaultMode, .15, false); };
        waitForUI();
        if (mode == "click") {
            field->keyPressed(KeyPress(KeyPress::returnKey));
            waitForUI();
            if (field->isVisible() || !presets::exists(folder.getFile(), title) || browser->getButtonText() != title)
                throw std::runtime_error("save from keyboard");
            hpf(2);
            waitForUI();
            if (!browser->getButtonText().startsWith("* "))
                throw std::runtime_error("modified indication");
            test(1, 4, 10);
            MemoryBlock changed;
            p.getStateInformation(changed);
            auto choose = [&](bool reset) {
                browser->onClick();
                auto *menu = Component::getCurrentlyModalComponent();
                if (!menu || menu->getNumChildComponents() < 2)
                    throw std::runtime_error("preset menu");
                menu->keyPressed(KeyPress(reset ? KeyPress::downKey : KeyPress::upKey));
                menu->keyPressed(KeyPress(KeyPress::returnKey));
                waitForUI();
            };
            openSave();
            auto *confirm = button(679, 240);
            confirm->onClick();
            if (confirm->getButtonText() != "REPLACE")
                throw std::runtime_error("overwrite without asking");
            field->keyPressed(KeyPress(KeyPress::escapeKey));
            waitForUI();
            bypass->setToggleState(true, sendNotificationSync);
            choose(false);
            checkHpf(0);
            if (current() != 1 || browser->getButtonText() != title || !bypass->getToggleState())
                throw std::runtime_error("preset recall after cancellation");
            p.setStateInformation(changed.getData(), int(changed.getSize()));
            waitForUI();
            checkHpf(2);
            if (current() != 10 || browser->getButtonText() != "* " + title)
                throw std::runtime_error("edited session recall");
            openSave();
            confirm->onClick();
            confirm->onClick();
            choose(true);
            checkHpf(0);
            if (current() != 1 || p.currentPreset().name.isNotEmpty())
                throw std::runtime_error("reset");
            choose(false);
            checkHpf(2);
            if (current() != 10 || browser->getButtonText() != title)
                throw std::runtime_error("overwrite recall");
            p.setStateInformation(old.getData(), int(old.getSize()));
            waitForUI();
            if (p.currentPreset().name.isNotEmpty() || browser->getButtonText() != "PRESETS")
                throw std::runtime_error("old session name");
            std::cout << "PASS: preset dialog, name, Enter/Esc, Replace, menu, edited session, reset, bypass\n";
        }
    }
    if (mode == "click" || mode == "external") {
        for (int index : {1, 0}) {
            source->onClick();
            auto *menu = Component::getCurrentlyModalComponent();
            if (!menu || menu->getNumChildComponents() != 2)
                throw std::runtime_error("SC Source popup");
            menu->keyPressed(KeyPress(index ? KeyPress::upKey : KeyPress::downKey));
            menu->keyPressed(KeyPress(KeyPress::returnKey));
            CFRunLoopRunInMode(kCFRunLoopDefaultMode, .08, false);
            if (sourceParam->getValue() != index || source->getButtonText() != (index ? "EXT" : "INT"))
                throw std::runtime_error("SC Source selection");
            if (mode == "external")
                break;
        }
        std::cout << "PASS: SC source list, automation and session recall\n";
    }
    if (mode == "hpf-list") {
        // Avoid the reserved macOS menu-bar region when rendering without a peer.
        editor->setTopLeftPosition(50, 100);
        hpfButton->onClick();
        auto *menu = Component::getCurrentlyModalComponent();
        if (!menu || menu->getParentComponent() != editor.get() ||
            menu->getY() < hpfButton->getBottom() || !editor->getLocalBounds().contains(menu->getBounds()))
            throw std::runtime_error("HPF dropdown placement");
    }
    auto img = editor->createComponentSnapshot(editor->getLocalBounds(), true, mode == "retina" ? 2.0f : 1.0f);
    if (mode == "hpf-list") {
        PopupMenu::dismissAllActiveMenus();
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, .05, false);
    }
    FileOutputStream f(File::getCurrentWorkingDirectory().getChildFile(argv[1]));
    f.setPosition(0);
    f.truncate();
    return PNGImageFormat().writeImageToStream(img, f) ? 0 : 1;
}
