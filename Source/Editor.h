// Todo se dibuja en 1200 x 600 y se escala en bloque: nada se deforma ni se superpone.
#pragma once

struct Look : juce::LookAndFeel_V4 {
    Look() {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff9b7bff));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff11131f));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff11131f));
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
        auto r = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(4);
        const auto c = r.getCentre();
        const float rad = juce::jmin(r.getWidth(), r.getHeight()) / 2, k = rad * 0.72f, ang = a0 + pos * (a1 - a0);
        g.setColour(juce::Colour(0xffc9a86a));
        for (int i = 0; i <= 10; ++i) {
            const float a = a0 + (a1 - a0) * i / 10;
            g.drawLine({ c.getPointOnCircumference(rad * 0.88f, a), c.getPointOnCircumference(rad, a) }, 2);
        }
        g.setColour(juce::Colour(0xff15161c)); g.fillEllipse(c.x - rad * 0.84f, c.y - rad * 0.84f, rad * 1.68f, rad * 1.68f);
        g.setGradientFill({ juce::Colour(0xfff4f4f6), c.x - k, c.y - k, juce::Colour(0xff6d707a), c.x + k, c.y + k, false });
        g.fillEllipse(c.x - k, c.y - k, 2 * k, 2 * k);
        g.setColour(juce::Colour(0xff3a6bff));
        g.drawLine({ c.getPointOnCircumference(k * 0.45f, ang), c.getPointOnCircumference(k * 0.97f, ang) }, 4);
    }
};

struct VuMeter : juce::Component, juce::Timer {
    Processor& proc; float pos = 0; bool showOutput = false;
    explicit VuMeter(Processor& p) : proc(p) { startTimerHz(60); }
    static float toPos(float vu) {   // escala VU: -20 .. +3
        return juce::jlimit(0.0f, 1.0f, (std::pow(10.0f, vu / 20) - 0.1f) / 1.3125f);
    }
    void timerCallback() override {
        const float vu = showOutput ? juce::Decibels::gainToDecibels(proc.level.load()) + 18 : -proc.reduction.load();
        pos += 0.2f * (toPos(vu) - pos); repaint();
    }
    void mouseDown(const juce::MouseEvent&) override { showOutput = ! showOutput; }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff111114)); g.fillRoundedRectangle(r, 8);
        auto face = r.reduced(14);
        g.setGradientFill({ juce::Colour(0xffffe6a6), face.getCentreX(), face.getY(), juce::Colour(0xffe79a2c), face.getCentreX(), face.getBottom(), false });
        g.fillRect(face);
        const juce::Point<float> c(r.getCentreX(), r.getBottom() + 20);
        auto angle = [](float p) { return juce::jmap(p, -0.82f, 0.82f); };
        g.setFont(juce::FontOptions(14, juce::Font::bold));
        for (int v : { -20, -10, -7, -5, -3, -1, 0, 1, 2, 3 }) {
            const float a = angle(toPos((float) v));
            g.setColour(v > 0 ? juce::Colour(0xffb01818) : juce::Colours::black);
            g.drawLine({ c.getPointOnCircumference(165, a), c.getPointOnCircumference(176, a) }, 2);
            const auto t = c.getPointOnCircumference(189, a);
            g.drawText(juce::String(std::abs(v)), juce::Rectangle<float>(24, 16).withCentre(t), juce::Justification::centred);
        }
        g.setColour(juce::Colours::black);
        g.drawText(showOutput ? "VU  SALIDA" : "VU  REDUCCION", face.withTrimmedTop(face.getHeight() - 30), juce::Justification::centred);
        g.drawLine({ c.getPointOnCircumference(60, angle(pos)), c.getPointOnCircumference(180, angle(pos)) }, 2.5f);
    }
};

struct Panel : juce::Component {
    Processor& proc;
    Look look;
    VuMeter vu;
    juce::Slider knobs[6];
    juce::ToggleButton toggles[5];
    juce::ComboBox presets, sizes;
    juce::TextButton prev { "<" }, next { ">" }, saveAs { "Guardar como" }, del { "Borrar" }, ab { "A" };
    juce::ValueTree slots[2];
    int slot = 0;
    juce::Array<juce::File> user;
    std::unique_ptr<juce::AlertWindow> dialog;
    std::vector<std::unique_ptr<APVTS::SliderAttachment>> sa;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> ba;
    static constexpr const char* knobIds[6] = { "peak", "gain", "mix", "drive", "warmth", "output" };
    static constexpr const char* toggleIds[5] = { "bypass", "limit", "link", "rms", "noise" };
    const char* knobNames[6] = { "PEAK REDUCTION", "GAIN", "MIX", "TUBE DRIVE", "ANALOG WARMTH", "OUTPUT" };
    const juce::Rectangle<int> knobAt[6] = { { 160, 215, 220, 225 }, { 820, 215, 220, 225 }, { 1040, 250, 140, 160 },
                                             { 230, 495, 100, 100 }, { 500, 495, 100, 100 }, { 770, 495, 100, 100 } };

    explicit Panel(Processor& p) : proc(p), vu(p) {
        setLookAndFeel(&look);
        addAndMakeVisible(vu); vu.setBounds(430, 215, 340, 200);
        for (int i = 0; i < 6; ++i) {
            knobs[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            knobs[i].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
            addAndMakeVisible(knobs[i]); knobs[i].setBounds(knobAt[i]);
            sa.push_back(std::make_unique<APVTS::SliderAttachment>(proc.state, knobIds[i], knobs[i]));
        }
        const char* t[5] = { "BYPASS", "LIMIT", "STEREO LINK", "RMS", "RUIDO" };
        const juce::Rectangle<int> at[5] = { { 40, 320, 110, 30 }, { 40, 515, 130, 28 }, { 920, 515, 150, 28 }, { 40, 550, 130, 28 }, { 920, 550, 150, 28 } };
        for (int i = 0; i < 5; ++i) {
            toggles[i].setButtonText(t[i]); addAndMakeVisible(toggles[i]); toggles[i].setBounds(at[i]);
            if (i == 0) toggles[i].setColour(juce::ToggleButton::textColourId, juce::Colours::black);
            if (i == 0) toggles[i].setColour(juce::ToggleButton::tickColourId, juce::Colours::black);
            ba.push_back(std::make_unique<APVTS::ButtonAttachment>(proc.state, toggleIds[i], toggles[i]));
        }
        for (auto* c : std::initializer_list<juce::Component*> { &prev, &presets, &next, &saveAs, &del, &ab, &sizes }) addAndMakeVisible(c);
        prev.setBounds(360, 14, 34, 32); presets.setBounds(398, 14, 300, 32); next.setBounds(702, 14, 34, 32);
        saveAs.setBounds(752, 14, 130, 32); del.setBounds(890, 14, 80, 32); ab.setBounds(980, 14, 50, 32); sizes.setBounds(1042, 14, 140, 32);
        sizes.addItemList({ "Compact", "Standard", "Large" }, 1); sizes.setTextWhenNothingSelected(juce::String::fromUTF8("Tamaño"));
        refresh();
        presets.onChange = [this] { load(presets.getSelectedId()); };
        prev.onClick = [this] { step(-1); };
        next.onClick = [this] { step(1); };
        saveAs.onClick = [this] { askName(); };
        del.onClick = [this] {
            const int i = presets.getSelectedId() - 1001;
            if (i >= 0 && i < user.size()) { user[i].deleteFile(); refresh(); }   // los de fábrica no se borran
        };
        ab.onClick = [this] {
            slots[slot] = proc.state.copyState(); slot = 1 - slot;
            if (slots[slot].isValid()) proc.state.replaceState(slots[slot].createCopy());
            ab.setButtonText(slot == 0 ? "A" : "B");
        };
    }
    ~Panel() override { setLookAndFeel(nullptr); }

    static juce::File folder() {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Paradize/TubeOpto");
    }
    void refresh() {
        presets.clear(juce::dontSendNotification);
        presets.addSectionHeading("Voces");
        for (int i = 0; i < numFactory; ++i) {
            if (i == numVocal) presets.addSectionHeading(juce::String::fromUTF8("Batería"));
            presets.addItem(factory[i].name, i + 1);
        }
        user = folder().findChildFiles(juce::File::findFiles, false, "*.xml"); user.sort();
        if (! user.isEmpty()) presets.addSectionHeading("Mis presets");
        for (int i = 0; i < user.size(); ++i) presets.addItem(user[i].getFileNameWithoutExtension(), 1001 + i);
        presets.setText(proc.state.state.getProperty("preset", "Ajuste actual").toString(), juce::dontSendNotification);
    }
    void load(int id) {
        if (id >= 1 && id <= numFactory) {
            const auto& f = factory[id - 1];
            const float v[] = { (float) f.peak, (float) f.gain, (float) f.mix, (float) f.drive, (float) f.warm, 0.0f };
            for (int i = 0; i < 6; ++i) proc.set(knobIds[i], v[i]);
            proc.set("limit", f.limit); proc.set("rms", f.rms); proc.set("bypass", 0); proc.set("link", 1); proc.set("noise", 0);
        } else if (id > 1000 && id - 1001 < user.size()) {
            if (auto x = juce::XmlDocument::parse(user[id - 1001]))
                if (x->hasTagName("TUBEOPTO")) proc.state.replaceState(juce::ValueTree::fromXml(*x));
        } else return;
        proc.state.state.setProperty("preset", presets.getText(), nullptr);
    }
    void step(int d) {
        const int n = presets.getNumItems();
        if (n > 0) presets.setSelectedItemIndex((juce::jmax(0, presets.getSelectedItemIndex()) + d + n) % n);
    }
    void askName() {
        dialog = std::make_unique<juce::AlertWindow>("Guardar preset", "Nombre (si ya existe, se reemplaza)", juce::MessageBoxIconType::NoIcon);
        dialog->addTextEditor("name", "Mi preset");
        dialog->addButton("Guardar", 1); dialog->addButton("Cancelar", 0);
        addAndMakeVisible(*dialog); dialog->centreAroundComponent(this, dialog->getWidth(), dialog->getHeight());
        dialog->enterModalState(true, juce::ModalCallbackFunction::create(
            [safe = juce::Component::SafePointer<Panel>(this)](int ok) {
                if (safe == nullptr) return;
                const auto name = juce::File::createLegalFileName(safe->dialog->getTextEditorContents("name")).trim();
                if (ok == 1 && name.isNotEmpty() && folder().createDirectory().wasOk()) {
                    safe->proc.state.state.setProperty("preset", name, nullptr);
                    if (auto x = safe->proc.state.copyState().createXml()) x->writeTo(folder().getChildFile(name + ".xml"));
                    safe->refresh();
                }
                safe->dialog->setVisible(false);
            }), false);
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff0c0d14));
        g.setFont(juce::FontOptions(24, juce::Font::bold));
        g.setColour(juce::Colours::white); g.drawText("PARADIZE", 20, 12, 130, 36, juce::Justification::left);
        g.setColour(juce::Colour(0xffc45cff)); g.drawText("TUBE OPTO", 155, 12, 160, 36, juce::Justification::left);
        for (int x : { 390, 600, 810 }) {   // válvulas
            g.setGradientFill({ juce::Colour(0x99ff9a2e), (float) x, 140.0f, juce::Colours::transparentBlack, (float) x + 90, 140.0f, true });
            g.fillEllipse((float) x - 90, 60, 180, 160);
            g.setColour(juce::Colour(0x55ffffff)); g.drawRoundedRectangle((float) x - 28, 85, 56, 105, 26, 2);
            g.setColour(juce::Colour(0xffffc46b));
            for (int i = -1; i <= 1; ++i) g.fillRect((float) x + i * 12 - 2, 115.0f, 4.0f, 55.0f);
        }
        g.setColour(juce::Colour(0xff6fa8ff)); g.setFont(juce::FontOptions(17, juce::Font::bold));
        g.drawText("VINTAGE OPTICAL COMPRESSOR", 24, 80, 300, 24, juce::Justification::left);
        juce::Rectangle<float> face(16, 190, 1168, 295);
        g.setGradientFill({ juce::Colour(0xffdedbd4), 0, 190, juce::Colour(0xffa9a59d), 0, 485, false });
        g.fillRoundedRectangle(face, 14);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        for (int y = 196; y < 480; y += 3) g.drawHorizontalLine(y, 24, 1176);
        g.setColour(juce::Colour(0xff6a3cff)); g.drawRoundedRectangle(face, 14, 3);
        g.setFont(juce::FontOptions(16, juce::Font::bold));
        for (int i = 0; i < 6; ++i) {
            g.setColour(i < 3 ? juce::Colours::black : juce::Colours::white);
            const auto k = knobAt[i];
            g.drawText(knobNames[i], i < 3 ? juce::Rectangle<int>(k.getX(), 445, k.getWidth(), 24)
                                          : juce::Rectangle<int>(k.getRight() + 4, 532, 150, 24), juce::Justification::centred);
        }
        g.setColour(juce::Colours::black); g.drawText("PARADIZE TUBE OPTO", 430, 435, 340, 30, juce::Justification::centred);
    }
};

class Editor : public juce::AudioProcessorEditor {
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p), proc(p), panel(p) {
        addAndMakeVisible(panel); panel.setBounds(0, 0, 1200, 600);
        const int width = juce::jlimit(900, 1800, (int) proc.state.state.getProperty("width", 1200));
        setResizable(true, true);
        setResizeLimits(900, 450, 1800, 900);
        getConstrainer()->setFixedAspectRatio(2.0);
        setSize(width, width / 2);
        panel.sizes.onChange = [this] {
            const int w = 600 + 300 * panel.sizes.getSelectedId();
            panel.sizes.setSelectedId(0, juce::dontSendNotification);
            if (w >= 900) setSize(w, w / 2);
        };
    }
    void resized() override {
        panel.setTransform(juce::AffineTransform::scale((float) getWidth() / 1200.0f));
        proc.state.state.setProperty("width", getWidth(), nullptr);
    }
private:
    Processor& proc;
    Panel panel;
};
