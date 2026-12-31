#pragma once
#include "Processor.h"

namespace rack {
using namespace juce;
inline const Colour ivory(0xfffaf3df), mint(0xff94dfbe), ink(0xff0b1512);

// Preset and sidechain lists share the header styling and open inside the editor.
struct PanelKey final : Button {
    struct MenuTheme final : LookAndFeel_V4 {
        MenuTheme() {
            setColour(PopupMenu::backgroundColourId, Colour(0xff171b19));
            setColour(PopupMenu::textColourId, ivory);
            setColour(PopupMenu::highlightedBackgroundColourId, mint);
            setColour(PopupMenu::highlightedTextColourId, ink);
        }
        Font getPopupMenuFont() override {
            return Font(FontOptions(16.f, Font::bold)).withHorizontalScale(.9f);
        }
        void drawPopupMenuBackground(Graphics &g, int width, int height) override {
            g.fillAll(findColour(PopupMenu::backgroundColourId));
            g.setColour(Colour(0xff535955));
            g.drawRect(0, 0, width, height);
        }
    };

    enum class Kind { action, presets, filter, source, confirm };
    const Kind kind;
    bool expanded = false;

    explicit PanelKey(const String &title, Kind k = Kind::action) : Button(title), kind(k) {
        setMouseCursor(MouseCursor::PointingHandCursor);
    }

    void showList(PopupMenu &menu, std::function<void(int)> select) {
        if (expanded)
            return;
        expanded = true;
        repaint();
        auto theme = std::make_shared<MenuTheme>();
        menu.setLookAndFeel(theme.get());
        auto options = PopupMenu::Options().withTargetComponent(this).withDeletionCheck(*this)
                           .withParentComponent(findParentComponentOfClass<AudioProcessorEditor>())
                           .withMinimumWidth(getWidth()).withStandardItemHeight(29)
                           .withMaximumNumColumns(1)
                           .withPreferredPopupDirection(PopupMenu::Options::PopupDirection::downwards);
        // Keep the look and feel alive until the asynchronous menu has closed.
        menu.showMenuAsync(options, [safe = SafePointer<PanelKey>(this), theme, select = std::move(select)](int id) {
            if (safe) {
                safe->expanded = false;
                safe->repaint();
                if (id > 0)
                    select(id);
            }
        });
    }

    void paintButton(Graphics &g, bool over, bool down) override {
        const bool presets = kind == Kind::presets, source = kind == Kind::source;
        const bool accent = down || kind == Kind::confirm;
        auto r = getLocalBounds().toFloat().reduced(.5f);
        g.setGradientFill(ColourGradient(Colour(0xff242524), 0, 0, Colour(0xff0e0e0e), 0, r.getHeight(), false));
        if (accent)
            g.setColour(over ? mint.brighter(.15f) : mint);
        g.fillRoundedRectangle(r, 3);
        g.setColour(over || expanded || hasKeyboardFocus(false) ? mint : Colour(0xff535955));
        g.drawRoundedRectangle(r, 3, 1);
        g.setFont(Font(FontOptions(16.f, Font::bold)).withHorizontalScale(.9f));
        g.setColour(accent ? ink : (presets || getButtonText() == "CANCEL" ? ivory : mint));
        if (presets || kind == Kind::filter || source) {
            const auto y = r.getCentreY(), x = r.getRight() - 14.f;
            const float d = expanded ? -2.5f : 2.5f;
            Path arrow;
            arrow.addTriangle(x - 4, y - d, x + 4, y - d, x, y + d);
            g.fillPath(arrow);
            r.removeFromRight(24);
            if (presets) {
                for (auto dy : {-4.f, 0.f, 4.f})
                    g.drawLine(10, y + dy, 22, y + dy, 1.5f);
                r.removeFromLeft(24);
            } else {
                auto tag = r.removeFromLeft(source ? 37.f : 65.f);
                g.setColour(accent ? ink : ivory);
                g.drawText(source ? "SC" : "SC HPF", tag, Justification::centred);
                g.setColour((accent ? ink : ivory).withAlpha(.25f));
                g.drawVerticalLine(int(tag.getRight()), 7, getHeight() - 7.f);
                g.setColour(accent ? ink : mint);
            }
        }
        g.drawText(getButtonText(), r, Justification::centred, true);
    }
};

class PresetControls final : public Component {
    Processor &proc;
    const File directory;
    PanelKey browse{"Presets", PanelKey::Kind::presets}, save{"Save preset"};
    PanelKey confirm{"Confirm", PanelKey::Kind::confirm}, cancel{"Cancel"};
    TextEditor name{"Preset name"};
    String message, pending;
    const Rectangle<int> card{338, 88, 410, 186};
    bool dialog = false;
    int refreshCounter = 0;

    void refresh() {
        const auto selected = proc.currentPreset();
        auto title = selected.name;
        if (title.isEmpty()) {
            title = "PRESETS";
        } else {
            const auto values = presets::capture(proc.state);
            for (size_t i = 0; i < values.size(); ++i)
                if (std::abs(values[i] - selected.baseline[i]) > .001f) {
                    title = "* " + title;
                    break;
                }
        }
        if (title != browse.getButtonText())
            browse.setButtonText(title);
    }

    void showDialog(bool visible, const String &error = {}) {
        dialog = visible;
        setInterceptsMouseClicks(visible, true);
        save.setVisible(!visible);
        browse.setVisible(!visible);
        const bool editing = visible && error.isEmpty();
        name.setVisible(editing);
        confirm.setVisible(editing);
        cancel.setVisible(visible);
        cancel.setButtonText(editing ? "CANCEL" : "CLOSE");
        message = error;
        pending.clear();
        confirm.setButtonText("SAVE");
        if (editing) {
            name.setText(proc.currentPreset().name, false);
            name.selectAll();
            name.grabKeyboardFocus();
        } else if (visible) {
            cancel.grabKeyboardFocus();
        } else {
            giveAwayKeyboardFocus();
            refresh();
        }
        repaint();
    }

    void submit() {
        if (!name.isVisible())
            return;
        const auto title = name.getText().trim().convertToPrecomposedUnicode();
        auto status = presets::validateName(title);
        if (status.wasOk()) {
            const bool replace = pending == title;
            if (!replace && presets::exists(directory, title)) {
                pending = title;
                message = "A preset with this name exists. Replace it?";
                confirm.setButtonText("REPLACE");
                repaint(card);
                return;
            }
            const auto values = presets::capture(proc.state);
            status = presets::save(directory, title, values, replace);
            if (status.wasOk()) {
                proc.selectPreset({title, values});
                showDialog(false);
                return;
            }
        }
        pending.clear();
        confirm.setButtonText("SAVE");
        message = status.getErrorMessage();
        repaint(card);
    }

    void recall(const String &title) {
        auto values = presets::defaults(proc.state);
        if (title.isNotEmpty()) {
            const auto status = presets::read(directory, title, proc.state, values);
            if (status.failed()) {
                showDialog(true, status.getErrorMessage());
                return;
            }
        }
        if (!proc.supportsExternalKey())
            values[presets::sourceIndex] = 0;
        presets::apply(proc.state, values);
        proc.selectPreset({title, values});
        refresh();
    }

    void showList() {
        StringArray names;
        auto status = presets::list(directory, names);
        if (status.failed()) {
            showDialog(true, status.getErrorMessage());
            return;
        }
        const auto selected = proc.currentPreset().name;
        PopupMenu menu;
        menu.addItem(1, "Reset to Default");
        menu.addSeparator();
        if (names.isEmpty())
            menu.addItem(2, "No saved presets", false);
        for (int i = 0; i < names.size(); ++i) {
            const bool current = selected == names[i];
            menu.addColouredItem(2 + i, names[i], current ? mint : ivory, true, current);
        }
        browse.showList(menu, [this, names](int id) {
            if (id <= names.size() + 1)
                recall(id == 1 ? String() : names[id - 2]);
        });
    }

    void paint(Graphics &g) override {
        if (!dialog)
            return;
        g.fillAll(Colour(0x9b000000));
        auto box = card.toFloat();
        g.setGradientFill(ColourGradient(Colour(0xff202321), box.getTopLeft(), Colour(0xff0e100f), box.getBottomRight(), false));
        g.fillRoundedRectangle(box, 8);
        g.setColour(Colour(0xff5b6660));
        g.drawRoundedRectangle(box, 8, 1);
        g.setColour(mint);
        g.setFont(Font(FontOptions("Helvetica Neue", "Bold Italic", 19.f)));
        g.drawText(name.isVisible() ? "SAVE PRESET" : "PRESETS", card.getX() + 20, card.getY() + 14, 360, 26,
                   Justification::centredLeft);
        g.setColour(message.isEmpty() ? ivory.withAlpha(.75f) : Colour(0xffffcf92));
        g.setFont(Font(FontOptions(15.f)));
        g.drawFittedText(message.isEmpty() ? "Enter to save   /   Esc to cancel" : message,
                         card.getX() + 20, card.getY() + (name.isVisible() ? 88 : 49), 370, 37,
                         Justification::centredLeft, 2);
    }
    void mouseDown(const MouseEvent &event) override {
        if (dialog && !card.contains(event.getPosition()))
            showDialog(false);
    }
    bool keyPressed(const KeyPress &key) override {
        if (dialog && key == KeyPress::escapeKey) {
            showDialog(false);
            return true;
        }
        return false;
    }

  public:
    PresetControls(Processor &p, const File &folder) : proc(p), directory(folder) {
        setFocusContainerType(FocusContainerType::keyboardFocusContainer);
        addAndMakeVisible(browse);
        addAndMakeVisible(save);
        if (proc.supportsExternalKey()) {
            browse.setBounds(397, 12, 183, 30);
            save.setBounds(586, 12, 62, 30);
        } else {
            browse.setBounds(436, 12, 220, 30);
            save.setBounds(662, 12, 64, 30);
        }
        save.setButtonText("SAVE");
        save.onClick = [this] { showDialog(true); };
        browse.onClick = [this] { showList(); };
        addChildComponent(name);
        addChildComponent(confirm);
        addChildComponent(cancel);
        name.setBounds(card.getX() + 20, card.getY() + 50, 370, 36);
        name.setFont(Font(FontOptions(18.f)));
        name.setIndents(8, 0);
        name.setJustification(Justification::centredLeft);
        name.setColour(TextEditor::backgroundColourId, ink);
        name.setColour(TextEditor::textColourId, ivory);
        name.setColour(TextEditor::focusedOutlineColourId, mint);
        name.setColour(TextEditor::highlightColourId, mint);
        name.setColour(TextEditor::highlightedTextColourId, ink);
        name.setColour(CaretComponent::caretColourId, mint);
        name.setTextToShowWhenEmpty("Preset name", ivory.withAlpha(.55f));
        name.onTextChange = [this] {
            pending.clear();
            message.clear();
            confirm.setButtonText("SAVE");
            repaint(card);
        };
        name.onReturnKey = [this] { if (pending.isEmpty()) submit(); };
        name.onEscapeKey = [this] { showDialog(false); };
        cancel.setBounds(card.getRight() - 224, card.getBottom() - 50, 96, 31);
        confirm.setBounds(card.getRight() - 120, card.getBottom() - 50, 100, 31);
        cancel.onClick = [this] { showDialog(false); };
        confirm.onClick = [this] { submit(); };
        showDialog(false);
    }

    void tick() {
        if (++refreshCounter == 4) {
            refreshCounter = 0;
            refresh();
        }
    }
};
} // namespace rack
