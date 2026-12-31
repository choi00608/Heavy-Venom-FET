#include "Processor.h"
#include "PresetControls.h"
#include "RackArt.h"

using namespace juce;
namespace {
using Rect = Rectangle<float>;
using APVTS = AudioProcessorValueTreeState;
constexpr float pi = MathConstants<float>::pi;
using rack::ivory;
using rack::mint;
using rack::ink;

void label(Graphics &g, const String &text, Rect r, float size, Colour col = ivory,
           int style = Font::bold, const String &face = Font::getDefaultSansSerifFontName()) {
    auto font = style & Font::italic ? Font(FontOptions("Helvetica Neue", "Bold Italic", size))
                                    : Font(FontOptions(face, size, style));
    g.setFont(font.withHorizontalScale(.88f));
    g.setColour(col);
    g.drawText(text, r, Justification::centred, false);
}

enum class KeyStyle { plate, bypass };
void key(Graphics &g, Rect r, const String &text, bool on, bool hover = false, KeyStyle style = KeyStyle::plate) {
    if (on) {
        g.setGradientFill(ColourGradient(Colour(0xffdeffee), 0, r.getY(),
                                        Colour(0xff50886e), 0, r.getBottom(), false));
        g.fillRoundedRectangle(r, 3);
        auto cap = r.reduced(1.5f);
        ColourGradient fill(Colour(0xffb2ebd1), cap.getTopLeft(), Colour(0xff87d4ac),
                            cap.getBottomRight(), false);
        fill.addColour(.55, mint);
        g.setGradientFill(fill);
        g.fillRoundedRectangle(cap, 2);
        g.setColour(Colours::white.withAlpha(.26f));
        g.drawRoundedRectangle(cap, 2, 1.f);
        g.setColour(Colours::white.withAlpha(.75f));
        g.drawHorizontalLine(int(cap.getY()), cap.getX() + 2, cap.getRight() - 2);
    }
    if (style == KeyStyle::bypass && !on) {
        // Cover the printed BYPASS legend so the type stays identical in both states.
        g.setGradientFill(ColourGradient(Colour(0xff242425), 0, r.getY(),
                                        Colour(0xff101011), 0, r.getBottom(), false));
        g.fillRoundedRectangle(r.reduced(1, 1.5f), 2);
    }
    if (hover) {
        g.setColour(Colours::white.withAlpha(.09f));
        g.fillRoundedRectangle(r, 3);
    }
    label(g, text, r, style == KeyStyle::plate ? 20 : 17, on ? ink : ivory);
}
Point<float> radial(float x, float y, float angle, float len) {
    return {x + len * std::sin(angle), y - len * std::cos(angle)};
}
float dialAngle(float normalised) { return (normalised - .5f) * 1.5f * pi; }

struct Dial final : Slider {
    Image face, smallFace;

    void setFace(const Image &art, int x, int y, int radius) {
        // Use the unmarked 2x plate so printed graduations never rotate with the dial.
        const int size = radius * 2;
        face = art.getClippedImage({2 * (x - radius), 2 * (y - radius), size * 2, size * 2});
        smallFace = face.rescaled(size, size, Graphics::highResamplingQuality);
    }

    void paint(Graphics &g) override {
        const auto c = getLocalBounds().toFloat().getCentre();
        const float r = c.x, angle = dialAngle(float(valueToProportionOfLength(getValue())));
        {
            Graphics::ScopedSaveState clip(g);
            Path circle;
            circle.addEllipse(getLocalBounds().toFloat());
            g.reduceClipRegion(circle);
            const bool retina = g.getInternalContext().getPhysicalPixelScaleFactor() > 1.f;
            auto transform = AffineTransform::scale(retina ? .5f : 1.f).rotated(angle, c.x, c.y);
            g.drawImageTransformed(retina ? face : smallFace, transform);
        }
        auto line = Line<float>(radial(c.x, c.y, angle, r * .26f), radial(c.x, c.y, angle, r - 1));
        g.setColour(Colours::black.withAlpha(.42f));
        g.drawLine({line.getStart().translated(0, 1), line.getEnd().translated(0, 1)},
                   r > 40 ? 5.f : 3.6f);
        g.setColour(Colours::white);
        g.drawLine(line, r > 40 ? 4.f : 2.8f);
    }
};
// Use the same slider attachment for typing, dragging and host automation.
class ValueReadout final : public Label {
    Slider &dial;
    const bool gain;
    bool pending = false;

    void textWasEdited() override {
        auto value = getText().trim().replaceCharacter(',', '.').replaceCharacter(0x2212, '-');
        if (gain && value.endsWithIgnoreCase("dB"))
            value = value.dropLastCharacters(2).trimEnd();
        const auto digits = (value.startsWithChar('+') || value.startsWithChar('-')) ? value.substring(1) : value;
        if (digits.containsOnly("0123456789.") && digits.containsAnyOf("0123456789")
            && digits.indexOfChar('.') == digits.lastIndexOfChar('.')) {
            auto number = value.getDoubleValue();
            if (std::isfinite(number)) {
                auto next = dial.getNormalisableRange().snapToLegalValue(
                    jlimit(dial.getMinimum(), dial.getMaximum(), number));
                if (std::abs(next - dial.getValue()) > .0001) {
                    Slider::ScopedDragNotification gesture(dial);
                    dial.setValue(next, sendNotificationSync);
                }
            }
        }
        sync();
    }

  public:
    ValueReadout(Slider &s, bool isGain) : dial(s), gain(isGain) {
        setEditable(true, true, false);
        setMouseCursor(MouseCursor::IBeamCursor);
        setJustificationType(Justification::centred);
        setBorderSize({});
        auto face = gain ? Font::getDefaultMonospacedFontName() : Font::getDefaultSansSerifFontName();
        setFont(Font(FontOptions(face, gain ? 19.f : 17.f, Font::bold)).withHorizontalScale(.88f));
        setColour(textColourId, mint);
        setColour(textWhenEditingColourId, ivory);
        setColour(backgroundWhenEditingColourId, ink);
        setColour(outlineWhenEditingColourId, mint);
        onEditorShow = [this] {
            auto *ed = getCurrentTextEditor();
            ed->setJustification(Justification::centred);
            ed->setIndents(1, 0);
            ed->setBorder({});
            ed->setColour(TextEditor::highlightColourId, mint);
            ed->setColour(TextEditor::highlightedTextColourId, ink);
            ed->setColour(CaretComponent::caretColourId, mint);
            ed->selectAll();
        };
    }

    void sync() {
        // Don't replace a draft while the host is playing automation.
        pending = isBeingEdited();
        if (pending)
            return;
        auto number = String(std::abs(dial.getValue()) < .005 ? 0. : dial.getValue(), 2);
        if (gain && number.endsWithChar('0'))
            number = number.dropLastCharacters(1);
        setText(number + (gain ? " dB" : ""), dontSendNotification);
    }

    void flushPending() {
        if (pending && !isBeingEdited())
            sync();
    }
};

class RatioBank final : public Component {
    APVTS &state;
    int start = -1, preview = -1;
    static constexpr int buttonCount = 5;
    static Rect rect(int i) { return {5.f, 36.f + (buttonCount - 1 - i) * 39, 90.f, 34.f}; }
    static int hit(Point<int> p) {
        for (int i = 0; i < buttonCount; ++i)
            if (rect(i).contains(p.toFloat()))
                return i;
        return -1;
    }
    void select(int index) {
        auto *v = state.getParameter("ratioMode");
        v->beginChangeGesture();
        v->setValueNotifyingHost(v->convertTo0to1(float(index)));
        v->endChangeGesture();
    }

  public:
    explicit RatioBank(APVTS &s) : state(s) {
        setMouseCursor(MouseCursor::PointingHandCursor);
        setTitle("Ratio");
    }
    void paint(Graphics &g) override {
        int index = preview >= 0 ? preview : int(state.getRawParameterValue("ratioMode")->load());
        label(g, "RATIO", {0, 3, 100, 24}, 19, ivory, Font::bold | Font::italic);
        for (int i = 0; i < buttonCount; ++i)
            key(g, rect(i), fet::labels[i], (fet::masks[index] & (1 << i)) != 0);
    }
    void mouseDown(const MouseEvent &e) override {
        if (e.mods.isPopupMenu()) {
            start = preview = -1;
            PopupMenu menu;
            for (int i = 0; i < 11; ++i)
                menu.addItem(i + 1, fet::labels[i], true,
                             i == int(state.getRawParameterValue("ratioMode")->load()));
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(this),
                               [safe = SafePointer<RatioBank>(this)](int n) {
                                   if (safe && n > 0)
                                       safe->select(n - 1);
                               });
            return;
        }
        start = hit(e.getPosition());
        mouseDrag(e);
    }
    void mouseDrag(const MouseEvent &e) override {
        int end = hit(e.getPosition());
        preview = -1;
        if (start >= 0 && end >= 0) {
            if (start == end)
                preview = start;
            else if (start > 0 && end > 0)
                preview = fet::range(start, end);
        }
        repaint();
    }
    void mouseUp(const MouseEvent &e) override {
        mouseDrag(e);
        if (preview >= 0)
            select(preview);
        start = preview = -1;
        repaint();
    }
};
struct Switch final : Button {
    KeyStyle style = KeyStyle::plate;
    Switch() : Button("") { setMouseCursor(MouseCursor::PointingHandCursor); }
    void paintButton(Graphics &g, bool over, bool down) override {
        key(g, getLocalBounds().toFloat(), getButtonText(), getToggleState() || down, over, style);
    }
};
class Panel final : public AudioProcessorEditor, private Timer {
    Processor &proc;
    Dial knobs[4];
    ValueReadout values[4]{{knobs[0], true}, {knobs[1], true}, {knobs[2], false}, {knobs[3], false}};
    std::unique_ptr<APVTS::SliderAttachment> attachments[4];
    RatioBank bank;
    // Only the first three modes are part of the original Meter parameter.
    enum class Meter { gr = 0, plus4 = 1, plus8 = 2, plus2, off, unset };
    struct MeterKey { Meter mode; const char *text; };
    static constexpr MeterKey meterKeys[] = {
        {Meter::gr, "GR"}, {Meter::plus8, "+8"}, {Meter::plus4, "+4"}, {Meter::plus2, "+2"}, {Meter::off, "OFF"}};
    std::array<Switch, std::size(meterKeys)> meterButtons;
    Meter meter = Meter::unset;
    Switch bypassButton;
    rack::PanelKey hpfButton{"SC HPF", rack::PanelKey::Kind::filter};
    rack::PanelKey sourceButton{"SC Source", rack::PanelKey::Kind::source};
    // Coordinates are logical pixels on a 2x faceplate.
    static constexpr int width = 1086, height = 362;
    static constexpr int X[] = {140, 338, 487, 487}, Y[] = {193, 193, 140, 265}, R[] = {66, 66, 32, 32};
    const Rectangle<int> meterBounds{691, 114, 245, 153};
    APVTS::ButtonAttachment bypassAttachment;
    rack::PresetControls presetControls;
    float needle = 0;
    int ratio = -1, hpf = -1, source = -1;
    Image panel;
    Meter currentMeter() const {
        if (proc.state.getRawParameterValue("meterOff")->load() > .5f)
            return Meter::off;
        if (proc.state.getRawParameterValue("meterPlus2")->load() > .5f)
            return Meter::plus2;
        return static_cast<Meter>(int(proc.state.getRawParameterValue("meter")->load()));
    }
    void timerCallback() override {
        presetControls.tick();
        for (auto &field : values)
            field.flushPending();
        auto mode = int(proc.state.getRawParameterValue("ratioMode")->load());
        if (mode != ratio) {
            ratio = mode;
            bank.repaint();
        }
        auto syncList = [&](rack::PanelKey &button, const char *id, int &last) {
            const int selected = int(proc.state.getRawParameterValue(id)->load());
            if (last != selected) {
                last = selected;
                button.setButtonText(proc.state.getParameter(id)->getAllValueStrings()[selected]);
                button.setTitle(button.getName() + " " + button.getButtonText());
            }
        };
        syncList(hpfButton, "scHpf", hpf);
        syncList(sourceButton, "scSource", source);
        if (const auto current = currentMeter(); current != meter) {
            meter = current;
            for (size_t i = 0; i < meterButtons.size(); ++i)
                meterButtons[i].setToggleState(meterKeys[i].mode == meter, dontSendNotification);
            repaint(meterBounds);
        }
        if (meter == Meter::off) {
            needle = -27.f;
            return;
        }
        // 0 VU at -20, -18 or -14 dBFS RMS. Never change the audio gain.
        const float zeroVu = meter == Meter::plus2 ? -20.f : meter == Meter::plus4 ? -18.f : -14.f;
        const float value = meter == Meter::gr ? -proc.attenuation.load() : fet::db(proc.outputRms.load()) - zeroVu;
        needle += .26f * (std::clamp(value, -27.f, 4.f) - needle);
        repaint(meterBounds);
    }
    void apply(const char *id, float value) {
        auto *v = proc.state.getParameter(id);
        const float normalised = v->convertTo0to1(value);
        if (v->getValue() == normalised)
            return;
        v->beginChangeGesture();
        v->setValueNotifyingHost(normalised);
        v->endChangeGesture();
    }
    void selectMeter(Meter choice) {
        if (choice != Meter::off) {
            if (choice != Meter::plus2)
                apply("meter", static_cast<float>(choice));
            apply("meterPlus2", choice == Meter::plus2 ? 1.f : 0.f);
        }
        apply("meterOff", choice == Meter::off ? 1.f : 0.f);
        timerCallback();
    }
    void showList(rack::PanelKey &button, const char *parameter) {
        const auto &choices = proc.state.getParameter(parameter)->getAllValueStrings();
        const auto selected = int(proc.state.getRawParameterValue(parameter)->load());
        PopupMenu menu;
        for (int i = 0; i < choices.size(); ++i)
            menu.addColouredItem(i + 1, choices[i], i == selected ? mint : ivory, true, i == selected);
        button.showList(menu, [this, parameter](int id) {
            apply(parameter, float(id - 1));
            timerCallback();
        });
    }
    void scale(Graphics &g, int i) {
        const float x = X[i], y = Y[i], r = R[i];
        const bool gain = i < 2;
        const int steps = gain ? 54 : 12;
        for (int j = 0; j <= steps; j++) {
            const auto a = dialAngle(float(j) / steps);
            const bool major = j % (gain ? 6 : 2) == 0;
            g.setColour(major ? ivory : ivory.withAlpha(.82f));
            // Leave a gutter between the two gain scales and the time section.
            const bool side = gain && std::abs(std::sin(a)) > .94f;
            const bool right = side && a > 0;
            const float len = gain ? (major ? (right ? 7 : 11) : (j % 3 ? 4 : 6)) : (major ? 8 : 4);
            g.drawLine({radial(x, y, a, r + 2), radial(x, y, a, r + len)}, major ? 1.7f : .9f);
            if (major) {
                const auto offset = right ? 16 : (gain ? 25 : 16);
                auto pos = radial(x, y, a, r + offset);
                int val = i == 0 ? -24 + j : i == 1 ? -36 + j : 1 + j / 2;
                label(g, String(val), {pos.x - 15, pos.y - 9, 30, 18}, side ? 14 : 15);
            }
        }
        const char *names[] = {"INPUT", "OUTPUT", "ATTACK", "RELEASE"};
        const auto box = gain ? Rect(x - 50, 63, 100, 24) : Rect(x - 56, y - 78, 64, 21);
        label(g, names[i], box, gain ? 20 : 17, ivory, Font::bold | Font::italic);
    }

    static float angle(float db) { return -.78f + 1.56f * std::pow(10.f, (db - 4) / 25.f); }
    static Point<float> coil(float db, float radius) { return radial(814, 288, angle(db), radius); }

    void background() {
        auto art = ImageCache::getFromMemory(RackArt::MintRack_png, RackArt::MintRack_pngSize);
        jassert(art.getWidth() == width * 2 && art.getHeight() == height * 2);
        for (int i = 0; i < 4; ++i)
            knobs[i].setFace(art, X[i], Y[i], R[i]);
        panel = art.createCopy();
        Graphics g(panel);
        g.addTransform(AffineTransform::scale(2.f));
        // Use the original plate's spare black strip behind the header controls.
        // The studio mark and its two rules fit between the lower rack screws.
        g.drawImage(art, 376, 6, 560, 42, 752, 614, 1120, 84);
        g.setColour(mint);
        if (!proc.supportsExternalKey())
            g.fillRect(383, 26, 38, 2);
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImage(art, 440, 309, 211, 36, 929, 12, 494, 84);
        g.setColour(mint);
        g.fillRect(66, 329, 373, 2);
        g.fillRect(652, 329, 308, 2);
        // Reuse the five unlit Ratio keycaps for the matching meter column.
        g.drawImage(art, 955, 94, 100, 204, 1120, 188, 200, 408);
        for (int i = 0; i < 4; ++i)
            scale(g, i);
        label(g, "METER", {962, 67, 86, 24}, 19, ivory, Font::bold | Font::italic);
        label(g, "v" JucePlugin_VersionString, {955, 320, 75, 20}, 13, ivory.withAlpha(.72f));

        // Matte face. The arc, ticks and moving needle use the same dB law.
        for (int v = -25; v <= 4; ++v) {
            if (v < -10 && v % 5)
                continue;
            const bool major = v <= -10 || v == -7 || v == -5 || v == -3 || v == 0 || v == 2 || v == 4;
            g.setColour(mint);
            g.drawLine({coil(v, major ? 123 : 129), coil(v, 136)}, major ? 1.65f : .9f);
            if (major && v != -25 && v != -15) {
                auto p = coil(v, 149);
                label(g, String(std::abs(v)), {p.x - 11, p.y - 9, 22, 18}, 16, mint);
            }
        }
        for (int a : {-25, 0}) {
            Path arc;
            arc.addCentredArc(814, 288, 136, 136, 0, angle(a), angle(a == 0 ? 4 : 0), true);
            g.setColour(mint);
            g.strokePath(arc, PathStrokeType(a < 0 ? 1.9f : 3.7f));
        }
        label(g, "VU", {772, 187, 84, 36}, 32, ivory, Font::bold, "Georgia");
    }

    static Rect readout(int i) {
        if (i < 2)
            return {X[i] - 60.f, 275, 120, 26};
        return {X[i] + 12.f, Y[i] - 78.f, 44, 21};
    }
    void paint(Graphics &g) override {
        g.drawImage(panel, getLocalBounds().toFloat());
        if (!g.clipRegionIntersects(meterBounds))
            return;
        Graphics::ScopedSaveState clip(g);
        Path window;
        window.addRoundedRectangle(692, 115, 242, 150, 10);
        if (!g.reduceClipRegion(window))
            return;
        const auto end = coil(needle, 140);
        g.setColour(ivory);
        g.drawLine(814, 288, end.x, end.y, 2);
        const Rect hub(774, 245, 80, 80);
        g.setColour(Colour(0xff888481));
        g.fillEllipse(hub);
        g.setColour(Colour(0xff111112));
        g.fillEllipse(hub.reduced(1.5f));
        g.setGradientFill(ColourGradient(Colour(0xffd3cabb), 809, 257, Colour(0xff403b35), 819, 265, false));
        g.fillEllipse(807, 256, 14, 14);
        g.setColour(Colours::black);
        g.drawLine(810, 258, 818, 268, 1.8f);
        const bool off = meter == Meter::off;
        if (off)
            g.fillAll(Colour(0xdc060907));
        label(g, off ? "OFF" : (meter == Meter::gr ? "GR" : "OUT"),
              {698, 229, 44, 23}, 17, off ? ivory.withAlpha(.65f) : ivory, Font::bold, "Georgia");
    }
  public:
    Panel(Processor &p, const File &directory)
        : AudioProcessorEditor(p), proc(p), bank(p.state), bypassAttachment(p.state, "bypass", bypassButton),
          presetControls(p, directory) {
        setSize(width, height);
        background();
        const char *ids[] = {"input", "output", "attack", "release"};
        for (int i = 0; i < 4; ++i) {
            auto &k = knobs[i];
            k.setName(ids[i]);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
            int r = R[i];
            k.setBounds(X[i] - r, Y[i] - r, 2 * r, 2 * r);
            auto &field = values[i];
            field.setName(k.getName() + " value");
            field.setBounds(readout(i).toNearestInt());
            k.onValueChange = [this, i] { values[i].sync(); };
            addAndMakeVisible(field);
            addAndMakeVisible(k);
            attachments[i] = std::make_unique<APVTS::SliderAttachment>(p.state, ids[i], k);
            field.sync();
        }
        addAndMakeVisible(bank);
        bank.setBounds(560, 64, 100, 228);
        for (size_t i = 0; i < meterButtons.size(); ++i) {
            auto &b = meterButtons[i];
            addAndMakeVisible(b);
            b.setButtonText(meterKeys[i].text);
            b.setBounds(960, 100 + int(i) * 39, 90, 34);
            b.onClick = [this, i] { selectMeter(meterKeys[i].mode); };
        }
        addAndMakeVisible(bypassButton);
        bypassButton.style = KeyStyle::bypass;
        bypassButton.setButtonText("BYPASS");
        bypassButton.setBounds(946, 14, 81, 26);
        bypassButton.setClickingTogglesState(true);
        addAndMakeVisible(hpfButton);
        if (proc.supportsExternalKey()) {
            addAndMakeVisible(sourceButton);
            sourceButton.setBounds(662, 12, 105, 30);
            sourceButton.onClick = [this] { showList(sourceButton, "scSource"); };
            hpfButton.setBounds(773, 12, 154, 30);
        } else {
            hpfButton.setBounds(750, 12, 174, 30);
        }
        hpfButton.onClick = [this] { showList(hpfButton, "scHpf"); };
        addAndMakeVisible(presetControls);
        presetControls.setBounds(getLocalBounds());
        timerCallback();
        startTimerHz(40);
    }
    ~Panel() override { stopTimer(); }
};
} // namespace
AudioProcessorEditor *Processor::createEditor() { return createEditor(presets::defaultDirectory()); }
AudioProcessorEditor *Processor::createEditor(const File &directory) { return new Panel(*this, directory); }
