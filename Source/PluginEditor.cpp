#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    const juce::Colour kGold { 0xffffc21f };

    juce::Image asset (const juce::String& name)
    {
        int size = 0;
        if (auto* data = BinaryData::getNamedResource ((name + "_png").toRawUTF8(), size))
            return juce::ImageCache::getFromMemory (data, size);
        return {};
    }

    juce::Font font (float size, bool bold = true)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }

    void drawImage (juce::Graphics& g, const juce::Image& im, juce::Rectangle<float> area)
    {
        g.drawImage (im, area, juce::RectanglePlacement::stretchToFit);
    }

    juce::String valueText (int type, int k, float norm)
    {
        const auto& knob = r44::info (type).knobs[k];
        const float v = r44::toReal (knob, norm);
        if (type == r44::Microfono && k == 0) return r44::micName (juce::roundToInt (v));
        if (type == r44::DeEsser && k == 3)   return norm > 0.5f ? "Si" : "No";
        if (type == r44::CompTubo && k == 2)  return juce::String (juce::roundToInt (v));
        if (type == r44::ReverbSalas && k == 0) return r44::roomName (juce::roundToInt (v));
        if (k == 9 && (type == r44::ReductorRuido || type == r44::ReductorResp || type == r44::EqDinamico))
            return norm > 0.5f ? "Si" : "No";
        if (type == r44::Doubler && k == 0)   return juce::String (juce::roundToInt (v));
        if (type == r44::Filtro && (k == 1 || k == 4)) return juce::String (juce::roundToInt (v) * 12) + " dB/oct";
        const int decimals = std::abs (v) >= 100.0f ? 0 : 1;
        return juce::String (v, decimals) + " " + knob.unit;
    }

    bool hasGrMeter (int type)
    {
        return type == r44::CompRayo || type == r44::CompLuz || type == r44::DeEsser
            || type == r44::CompBus || type == r44::CompTubo
            || type == r44::CompParalelo || type == r44::ReductorRuido
            || type == r44::ReductorResp || type == r44::EqDinamico;
    }

    bool darkText (int type) { return type == r44::EqConsola || type == r44::CompLuz || type == r44::MicTokio; }

    const juce::Rectangle<float> curveArea (196.0f, 14.0f, 368.0f, 130.0f);

    int numKnobs (int type)
    {
        int n = 0;
        while (n < r44::kNumKnobs && juce::String (r44::info (type).knobs[n].name).isNotEmpty()) ++n;
        return n;
    }

    float knobLeft (int type)  { return type == r44::EqCurva ? 576.0f : hasGrMeter (type) ? 382.0f : 356.0f; }
    float knobRight (int type)
    {
        if (type == r44::Valvula) return 902.0f;
        if (type == r44::TuboDoble || type == r44::CompTubo) return 962.0f;
        return 1068.0f;
    }
    float knobStep (int type)  { return (knobRight (type) - knobLeft (type)) / (float) juce::jmax (1, numKnobs (type)); }

    // Centro horizontal de cada control, en coordenadas del panel.
    float knobCentre (int type, int k)
    {
        if (type == r44::EqConsola) return k < 9 ? 230.0f + (float) k * 80.0f : 990.0f;
        return knobLeft (type) + knobStep (type) * ((float) k + 0.5f);
    }

    float curveX (double f) { return curveArea.getX() + curveArea.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); }
    float curveY (double db) { return curveArea.getCentreY() - (float) db / 18.0f * curveArea.getHeight() * 0.46f; }

    void glow (juce::Graphics& g, juce::Point<float> c, float radius, juce::Colour colour, float alpha)
    {
        g.setGradientFill (juce::ColourGradient (colour.withAlpha (juce::jlimit (0.0f, 1.0f, alpha)), c.x, c.y,
                                                 colour.withAlpha (0.0f), c.x + radius, c.y, true));
        g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
    }

    // pos: 0..1 a lo largo de la escala de la cara del medidor
    void drawNeedle (juce::Graphics& g, const juce::Image& face, juce::Rectangle<float> r, float pos)
    {
        drawImage (g, face, r);
        const juce::Point<float> pivot (r.getCentreX(), r.getY() + r.getHeight() * 0.95f);
        const float angle = juce::degreesToRadians (-42.0f + 84.0f * juce::jlimit (0.0f, 1.0f, pos));
        g.setColour (juce::Colour (0xff1a0e08));
        g.drawLine ({ pivot, pivot.getPointOnCircumference (r.getHeight() * 0.68f, angle) }, 2.5f);
        g.fillEllipse (pivot.x - 6.0f, pivot.y - 6.0f, 12.0f, 12.0f);
    }

    float vuPosition (float level)
    {
        static const float marks[6] = { -20.0f, -10.0f, -7.0f, -3.0f, 0.0f, 3.0f };
        const float vu = r44::gainToDb (level) + 18.0f;   // 0 VU = -18 dBFS
        if (vu <= marks[0]) return 0.0f;
        for (int i = 1; i < 6; ++i)
            if (vu <= marks[i]) return ((float) (i - 1) + (vu - marks[i - 1]) / (marks[i] - marks[i - 1])) / 5.0f;
        return 1.0f;
    }

    // Imagen del panel que acompana al cursor mientras se arrastra.
    void startPanelDrag (juce::Component& source, const juce::String& what, int type, const SlotState* state)
    {
        auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor (&source);
        auto* editor = source.findParentComponentOfClass<Rack44Editor>();
        if (dnd == nullptr || editor == nullptr || dnd->isDragAndDropActive()) return;

        ModuleRow preview (nullptr, -1, {});
        preview.setLookAndFeel (&editor->getLookAndFeel());
        preview.setSize (ModuleRow::faceWidth, ModuleRow::faceHeight);
        preview.setType (type);
        if (state != nullptr)
            for (int k = 0; k < r44::kNumKnobs; ++k)
                if (auto* s = dynamic_cast<juce::Slider*> (preview.getChildComponent (k)))
                    s->setValue (state->knobs[(size_t) k], juce::dontSendNotification);

        const float scale = 0.7f * (float) editor->getWidth() / (float) Rack44Editor::baseWidth;
        const auto image = preview.createComponentSnapshot (preview.getLocalBounds(), true, scale);
        preview.setLookAndFeel (nullptr);
        const juce::Point<int> offset (-image.getWidth() / 8, -image.getHeight() / 2);
        dnd->startDragging (what, &source, juce::ScaledImage (image), false, &offset);
    }
}

//==============================================================================
RackLook::RackLook()
{
    setColour (juce::ScrollBar::thumbColourId, kGold.withAlpha (0.8f));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xcc14100e));
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1b1714));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff6b4c12));
}

void RackLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                 float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto centre = area.getCentre();
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) / 2.0f;
    const bool dark = s.getProperties()["dark"];

    g.setColour (dark ? juce::Colour (0xff1a1a1c) : juce::Colour (0xffece6dc));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        g.drawLine ({ centre.getPointOnCircumference (radius * 0.89f, a),
                      centre.getPointOnCircumference (radius * 0.99f, a) }, 1.6f);
    }

    const float cap = radius * 0.86f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (centre.x - cap + 2.0f, centre.y - cap + 5.0f, cap * 2.0f, cap * 2.0f);
    drawImage (g, asset ("perilla"), { centre.x - cap, centre.y - cap, cap * 2.0f, cap * 2.0f });

    const float angle = startAngle + pos * (endAngle - startAngle);
    g.setColour (juce::Colour (0xff111111));
    g.drawLine ({ centre.getPointOnCircumference (cap * 0.22f, angle),
                  centre.getPointOnCircumference (cap * 0.72f, angle) }, 3.5f);
}

void RackLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                 juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (juce::Colour (0xff0e0e10));
    g.fillRoundedRectangle (cx - 3.5f, (float) y - 8.0f, 7.0f, (float) h + 16.0f, 3.0f);
    g.setColour (juce::Colour (0xff222226));
    for (int i = 0; i <= 8; ++i)
    {
        const float yy = (float) y + (float) h * (float) i / 8.0f;
        g.fillRect (cx - 18.0f, yy, 11.0f, 1.5f);
        g.fillRect (cx + 7.0f, yy, 11.0f, 1.5f);
    }
    drawImage (g, asset ("fader"), { cx - 19.0f, pos - 17.0f, 38.0f, 34.0f });
}

void RackLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    const auto area = b.getLocalBounds().toFloat().reduced (3.0f);
    if (b.getButtonText() == "IN")
    {
        g.setColour (juce::Colour (0xff15151a));
        g.fillRoundedRectangle (area, 6.0f);
        g.setColour (on ? juce::Colour (0xff31d6ff) : juce::Colour (0xff2a4650));
        g.fillRoundedRectangle (area.reduced (4.0f), 4.0f);
        g.setColour (juce::Colours::white);
        g.setFont (font (20.0f));
        g.drawText ("IN", area, juce::Justification::centred);
        return;
    }
    const auto c = area.getCentre();
    g.setColour (juce::Colour (0xff17120f));
    g.fillEllipse (area);
    if (on)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0x99ff3b1f), c.x, c.y, juce::Colour (0x00ff3b1f), area.getRight(), c.y, true));
        g.fillEllipse (area);
    }
    g.setColour (on ? juce::Colour (0xffff4a2a) : juce::Colour (0xff4a1d16));
    g.fillEllipse (area.reduced (area.getWidth() * 0.27f));
    g.setColour (juce::Colours::white.withAlpha (on ? 0.8f : 0.2f));
    g.fillEllipse (c.x - 4.0f, c.y - 6.0f, 5.0f, 4.0f);
}

//==============================================================================
void LibraryTile::paint (juce::Graphics& g)
{
    drawImage (g, asset ("tile" + juce::String (type)), getLocalBounds().toFloat());
    if (! isMouseOver()) return;
    g.setColour (kGold.withAlpha (0.9f));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.5f), 8.0f, 2.5f);
}

void LibraryTile::mouseDrag (const juce::MouseEvent& e)
{
    if (e.getDistanceFromDragStart() >= 6)
        startPanelDrag (*this, "new:" + juce::String (type), type, nullptr);
}

void LibraryTile::mouseDoubleClick (const juce::MouseEvent&) { processor.insertModule (type, kNumSlots); }

//==============================================================================
ModuleRow::ModuleRow (Rack44Processor* p, int s, std::function<void (int, int)> onKnobTouched)
    : processor (p), slot (s), touched (onKnobTouched)
{
    for (int k = 0; k < r44::kNumKnobs; ++k)
    {
        auto& knob = knobs[(size_t) k];
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        knob.setScrollWheelEnabled (false);   // la rueda desplaza el rack
        knob.setRange (0.0, 1.0);
        addChildComponent (knob);             // hijos 0..9, en orden
        if (processor == nullptr) continue;

        attachments[(size_t) k] = std::make_unique<juce::SliderParameterAttachment> (*processor->apvts.getParameter (knobId (s, k)), knob);
        knob.onDragStart = [onKnobTouched, s, k] { onKnobTouched (s, k); };
        knob.onValueChange = [this, onKnobTouched, s, k]
        {
            if (knobs[(size_t) k].isMouseOverOrDragging()) onKnobTouched (s, k);
        };
    }
    addAndMakeVisible (power);
    addAndMakeVisible (remove);
    power.setToggleState (true, juce::dontSendNotification);
    if (processor != nullptr)
    {
        powerAttachment = std::make_unique<juce::ButtonParameterAttachment> (*processor->apvts.getParameter (onId (s)), power);
        remove.onClick = [this] { processor->removeModule (slot); };
    }
}

ModuleRow::~ModuleRow() = default;

void ModuleRow::setType (int newType)
{
    if (newType == type) return;
    type = newType;
    for (int k = 0; k < r44::kNumKnobs; ++k)
    {
        const auto& spec = r44::info (type).knobs[k];
        auto& knob = knobs[(size_t) k];
        const bool used = juce::String (spec.name).isNotEmpty();
        knob.setVisible (used);
        if (! used) continue;

        const float def = r44::toNorm (spec, spec.def);
        knob.setSliderStyle (type == r44::EqConsola && k < 9 ? juce::Slider::LinearVertical
                                                             : juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        knob.setDoubleClickReturnValue (true, def);
        knob.getProperties().set ("dark", darkText (type));
        if (processor == nullptr) knob.setValue (def, juce::dontSendNotification);
    }
    power.setButtonText (type == r44::EqConsola ? "IN" : "");
    layoutControls();
    repaint();
}

void ModuleRow::layoutControls()
{
    if (type <= r44::Empty) return;
    for (int k = 0; k < numKnobs (type); ++k)
    {
        const int cx = juce::roundToInt (knobCentre (type, k));
        if (type == r44::EqConsola && k < 9) knobs[(size_t) k].setBounds (cx - 24, 36, 48, 110);
        else
        {
            const int size = type == r44::EqConsola ? 96 : juce::jmin (96, juce::roundToInt (knobStep (type)));
            knobs[(size_t) k].setBounds (cx - size / 2, 70 - size / 2, size, size);
        }
    }
    power.setBounds (type == r44::EqConsola ? juce::Rectangle<int> (1062, 56, 62, 46)
                                            : juce::Rectangle<int> (1078, 56, 48, 48));
    remove.setBounds (1088, 8, 28, 24);
}

void ModuleRow::resized() { layoutControls(); }

void ModuleRow::refresh()
{
    if (processor == nullptr) return;
    const auto rack = processor->readRack();
    const int now = slot < (int) rack.size() ? rack[(size_t) slot].type : (int) r44::Empty;
    setVisible (now != r44::Empty);
    setType (now);
    if (now == r44::Empty) return;

    shownGr = juce::jmax (processor->gainReduction[(size_t) slot].load(), shownGr * 0.8f);
    const float level = processor->slotLevel[(size_t) slot].exchange (0.0f);
    shownLevel = juce::jmax (level, shownLevel * 0.85f);

    const float target = power.getToggleState() ? juce::jlimit (0.0f, 1.0f, (r44::gainToDb (shownLevel) + 48.0f) / 48.0f) : 0.0f;
    const bool moving = target > 0.001f || energy > 0.001f;
    energy = target > energy ? target : energy * 0.85f + target * 0.15f;
    phase += energy * 0.45f;
    reelAngle += energy * 0.4f;
    std::rotate (history.begin(), history.begin() + 1, history.end());
    history.back() = energy;

    if (moving || type == r44::EqCurva)
    {
        repaint (0, 0, 576, faceHeight);
        repaint (900, 10, 180, 140);
    }
}

void ModuleRow::paint (juce::Graphics& g)
{
    if (type <= r44::Empty) return;
    drawImage (g, asset ("face" + juce::String (type)), { 0.0f, 0.0f, (float) faceWidth, (float) faceHeight });
    drawDynamics (g);

    const bool dark = darkText (type);
    for (int k = 0; k < numKnobs (type); ++k)
    {
        const int cx = juce::roundToInt (knobCentre (type, k));
        const int ty = type == r44::EqConsola && k < 9 ? 8 : 124;
        const int w = type == r44::EqConsola ? 80 : juce::jmin (112, juce::roundToInt (knobStep (type)));
        const juce::String name (r44::info (type).knobs[k].name);
        const bool tight = knobStep (type) < 90.0f && type != r44::EqConsola;
        const int lines = tight ? 2 : 1;
        const int th = tight ? 30 : 22;
        const int tyy = tight ? ty - 6 : ty;
        g.setFont (font (tight ? 14.0f : 17.0f));
        g.setColour (dark ? juce::Colours::white.withAlpha (0.5f) : juce::Colours::black.withAlpha (0.7f));
        g.drawFittedText (name, cx - w / 2, tyy + 1, w, th, juce::Justification::centred, lines);
        g.setColour (dark ? juce::Colour (0xff141416) : juce::Colours::white);
        g.drawFittedText (name, cx - w / 2, tyy, w, th, juce::Justification::centred, lines);
    }

    if (hasGrMeter (type))
        drawNeedle (g, asset ("medidor_gr"), { 200.0f, 16.0f, 162.0f, 126.0f }, shownGr / 20.0f);
    else if (type == r44::Valvula)
        drawNeedle (g, asset ("medidor_vu"), { 912.0f, 20.0f, 152.0f, 120.0f }, vuPosition (shownLevel));
}

// Animaciones de cada panel; se mueven con el sonido que pasa por el modulo.
void ModuleRow::drawDynamics (juce::Graphics& g)
{
    const float e = energy;
    const float flicker = std::sin (phase * 7.3f) * 0.07f * e;
    const auto colour = juce::Colour (r44::info (type).colour);

    auto tube = [&] (float x, float y, float size, juce::Colour c)
    {
        glow (g, { x, y }, size * (0.8f + 0.45f * e), c, 0.12f + 0.6f * e + flicker);
        glow (g, { x, y + size * 0.15f }, size * 0.28f, juce::Colours::white, 0.75f * e + flicker);
    };

    if (type == r44::Valvula)   tube (272.0f, 82.0f, 62.0f, juce::Colour (0xffff7a1a));
    if (type == r44::EqTubo)    tube (272.0f, 82.0f, 62.0f, juce::Colour (0xff2ad4ff));
    if (type == r44::TuboDoble) { tube (272.0f, 82.0f, 62.0f, juce::Colour (0xffff3a14)); tube (1020.0f, 80.0f, 50.0f, juce::Colour (0xffff3a14)); }
    if (type == r44::CompTubo)  tube (1020.0f, 80.0f, 50.0f, juce::Colour (0xffff8a1a));

    if (type == r44::Cinta)
    {
        const char* names[2] = { "carrete_izq", "carrete_der" };
        const float xs[2] = { 228.2f, 301.6f };
        for (int i = 0; i < 2; ++i)
        {
            const float cx = xs[i], cy = 71.1f, r = 34.8f;
            g.drawImageTransformed (asset (names[i]), juce::AffineTransform::scale (r * 2.0f / 108.0f)
                                                          .translated (cx - r, cy - r)
                                                          .rotated (reelAngle, cx, cy));
        }
    }

    // pantallas
    const juce::Rectangle<float> screen (198.0f, 36.0f, 148.0f, 86.0f);
    auto clearScreen = [&]
    {
        g.setColour (juce::Colour (0xff061016));
        g.fillRoundedRectangle (screen, 5.0f);
        g.setColour (colour.withAlpha (0.18f));
        for (int i = 1; i < 6; ++i) g.fillRect (screen.getX() + (float) i * screen.getWidth() / 6.0f, screen.getY(), 1.0f, screen.getHeight());
        for (int i = 1; i < 4; ++i) g.fillRect (screen.getX(), screen.getY() + (float) i * screen.getHeight() / 4.0f, screen.getWidth(), 1.0f);
    };

    if (type == r44::EqSeda || type == r44::DeEsserSuave)
    {
        clearScreen();
        g.setColour (colour);
        for (int i = 0; i < 36; ++i)
        {
            const float v = history[(size_t) i + 4] * (0.55f + 0.45f * std::abs (std::sin ((float) i * 1.7f + phase)));
            const float h = 1.0f + v * screen.getHeight() * 0.45f;
            g.fillRect (screen.getX() + 4.0f + (float) i * 3.9f, screen.getCentreY() - h, 2.4f, h * 2.0f);
        }
    }
    if (type == r44::Aire)
    {
        clearScreen();
        g.setColour (colour);
        for (int line = 0; line < 3; ++line)
        {
            juce::Path path;
            for (int i = 0; i <= 36; ++i)
            {
                const float x = screen.getX() + (float) i * screen.getWidth() / 36.0f;
                const float y = screen.getY() + 22.0f + (float) line * 21.0f
                              + std::sin ((float) i * 0.35f - phase * 1.6f + (float) line * 2.0f) * (1.5f + 9.0f * e);
                if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
            }
            g.strokePath (path, juce::PathStrokeType (2.0f + e));
        }
    }
    if (type == r44::Eter)
    {
        clearScreen();
        for (int i = 0; i < 34; ++i)
        {
            const float x = screen.getX() + 6.0f + std::fmod ((float) i * 37.0f, screen.getWidth() - 12.0f);
            const float rise = std::fmod ((float) i * 0.137f + phase * (0.03f + 0.004f * (float) (i % 5)), 1.0f);
            const float r = 1.0f + e * (float) (1 + i % 3);
            g.setColour (colour.withAlpha ((1.0f - rise) * (0.25f + 0.75f * e)));
            g.fillEllipse (x, screen.getBottom() - 6.0f - rise * (screen.getHeight() - 12.0f), r * 2.0f, r * 2.0f);
        }
    }

    if (type == r44::ReverbSalas || type == r44::Delay || type == r44::Doubler
        || type == r44::Ensanchador || type == r44::Filtro)
    {
        clearScreen();
        g.setColour (colour);
        auto real = [&] (int k) { return r44::toReal (r44::info (type).knobs[k], (float) knobs[(size_t) k].getValue()); };
        const float cy = screen.getCentreY();

        if (type == r44::ReverbSalas)
        {
            const float decay = juce::jlimit (0.15f, 1.0f, real (1) / 4.0f);
            for (int i = 0; i < 28; ++i)
            {
                const float a = std::pow (1.0f - (float) i / 28.0f, 1.0f + 2.2f * (1.0f - decay));
                const float h = screen.getHeight() * 0.42f * a * (i == 0 ? 1.0f : 0.5f + 0.5f * std::abs (std::sin ((float) i * 1.9f + phase * 0.5f)))
                              * (0.35f + 0.65f * juce::jmax (e, 0.25f));
                g.fillRoundedRectangle (screen.getX() + 6.0f + (float) i * 5.1f, cy - h, 2.6f, h * 2.0f, 1.2f);
            }
        }
        else if (type == r44::Delay)
        {
            const float fb = real (2) / 100.0f;
            for (int i = 0; i < 6; ++i)
            {
                const float a = std::pow (fb * 0.95f + 0.05f, (float) i);
                const float h = screen.getHeight() * 0.40f * a * (0.4f + 0.6f * juce::jmax (e, 0.3f));
                g.setColour (colour.withAlpha (0.3f + 0.7f * a));
                g.fillRoundedRectangle (screen.getX() + 14.0f + (float) i * 24.0f, cy - h, 7.0f, h * 2.0f, 3.0f);
            }
        }
        else if (type == r44::Doubler)
        {
            const float amp = 5.0f + 24.0f * juce::jmax (e, 0.2f);
            const float shift = real (1) / 60.0f * 2.0f + real (2) / 40.0f;
            for (int line = 0; line < 2; ++line)
            {
                juce::Path path;
                for (int i = 0; i <= 74; ++i)
                {
                    const float x = screen.getX() + (float) i * screen.getWidth() / 74.0f;
                    const float y = cy + std::sin ((float) i * 0.17f - phase * 1.2f + (float) line * shift) * amp;
                    if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
                }
                g.setColour (colour.withAlpha (line == 0 ? 1.0f : 0.55f));
                g.strokePath (path, juce::PathStrokeType (2.2f));
            }
        }
        else if (type == r44::Ensanchador)
        {
            const float width = juce::jlimit (0.0f, 2.0f, real (0) / 100.0f);
            const float rx = 14.0f + 46.0f * width * (0.8f + 0.2f * e);
            g.drawEllipse (screen.getCentreX() - rx, cy - 34.0f, rx * 2.0f, 68.0f, 2.2f);
            g.setColour (colour.withAlpha (0.35f));
            g.drawEllipse (screen.getCentreX() - rx * 0.5f, cy - 34.0f, rx, 68.0f, 1.4f);
            g.fillRect (screen.getCentreX() - 0.5f, cy - 38.0f, 1.0f, 76.0f);
        }
        else
        {
            auto resp = [&] (double f)
            {
                const double hp = 1.0 / std::sqrt (1.0 + std::pow (real (0) / f, 4.0 * real (1)));
                const double lp = 1.0 / std::sqrt (1.0 + std::pow (f / real (3), 4.0 * real (4)));
                return hp * lp;
            };
            juce::Path path;
            for (int i = 0; i <= 90; ++i)
            {
                const double f = 20.0 * std::pow (1000.0, (double) i / 90.0);
                const float db = juce::jlimit (-36.0f, 6.0f, (float) (20.0 * std::log10 (resp (f) + 1.0e-6)));
                const float x = screen.getX() + (float) i * screen.getWidth() / 90.0f;
                const float y = screen.getBottom() - 10.0f - (db + 36.0f) / 42.0f * (screen.getHeight() - 22.0f);
                if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
            }
            g.strokePath (path, juce::PathStrokeType (2.4f));
        }
    }

    // microfonos: ondas alrededor de la capsula
    if (type == r44::Microfono || (type >= r44::MicTokio && type <= r44::MicChicago))
    {
        const juce::Point<float> head (272.0f, type == r44::Microfono ? 66.0f : 55.0f);
        glow (g, head, 46.0f, colour, 0.5f * e);
        for (int i = 0; i < 3; ++i)
        {
            const float radius = 34.0f + (float) i * 13.0f + 5.0f * std::sin (phase * 2.0f - (float) i);
            const float alpha = juce::jlimit (0.0f, 1.0f, e * 1.3f - (float) i * 0.3f);
            if (alpha <= 0.0f) continue;
            juce::Path arcs;
            arcs.addCentredArc (head.x, head.y, radius, radius, 0.0f, 0.9f, 2.25f, true);
            arcs.addCentredArc (head.x, head.y, radius, radius, 0.0f, -2.25f, -0.9f, true);
            g.setColour (colour.withAlpha (alpha));
            g.strokePath (arcs, juce::PathStrokeType (3.0f));
        }
    }

    if (type == r44::EqCurva)   drawCurve (g);
    if (type == r44::EqConsola) glow (g, { 96.0f, 46.0f }, 70.0f, juce::Colour (0xff6fe0ff), 0.55f * e);

    // brillo que recorre la placa del nombre
    if (e > 0.01f)
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (8, 8, 176, 142);
        const float x = std::fmod (phase * 22.0f, 320.0f) - 60.0f;
        juce::Path band;
        band.addQuadrilateral (x, 8.0f, x + 26.0f, 8.0f, x - 14.0f, 150.0f, x - 40.0f, 150.0f);
        g.setColour (juce::Colours::white.withAlpha (0.2f * e));
        g.fillPath (band);
    }
}

void ModuleRow::drawCurve (juce::Graphics& g)
{
    float v[6];
    for (int k = 0; k < 6; ++k)
        v[k] = r44::toReal (r44::info (type).knobs[k], (float) knobs[(size_t) k].getValue());

    g.setColour (juce::Colour (0xff04100c));
    g.fillRoundedRectangle (curveArea, 7.0f);
    g.setColour (juce::Colour (0x333dffb0));
    for (double f : { 100.0, 1000.0, 10000.0 }) g.fillRect (curveX (f), curveArea.getY(), 1.0f, curveArea.getHeight());
    for (double db : { -12.0, 0.0, 12.0 })      g.fillRect (curveArea.getX(), curveY (db), curveArea.getWidth(), 1.0f);

    // barras que siguen el sonido
    for (int i = 0; i < 40; ++i)
    {
        const float h = history[(size_t) i] * 50.0f * (0.6f + 0.4f * std::abs (std::sin ((float) i * 2.1f)));
        g.fillRect (curveArea.getX() + 3.0f + (float) i * 9.1f, curveArea.getBottom() - h - 2.0f, 6.0f, h);
    }

    r44::Biquad low, mid, high;
    low.shelf (48000.0, 120.0, v[0], false);
    mid.peak (48000.0, v[1], v[3], v[2]);
    high.shelf (48000.0, 7000.0, v[4], true);
    juce::Path path;
    for (int i = 0; i <= 120; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / 120.0);
        const double db = low.magnitudeDb (48000.0, f) + mid.magnitudeDb (48000.0, f) + high.magnitudeDb (48000.0, f);
        const float y = curveY (juce::jlimit (-18.0, 18.0, db));
        if (i == 0) path.startNewSubPath (curveX (f), y); else path.lineTo (curveX (f), y);
    }
    g.setColour (juce::Colour (0xff3dffb0));
    g.strokePath (path, juce::PathStrokeType (3.0f));

    const juce::Point<float> points[3] = { { curveX (120.0), curveY (v[0]) }, { curveX (v[1]), curveY (v[2]) },
                                           { curveX (7000.0), curveY (v[4]) } };
    for (auto pt : points)
    {
        g.setColour (juce::Colours::white);
        g.fillEllipse (pt.x - 7.0f, pt.y - 7.0f, 14.0f, 14.0f);
        g.setColour (juce::Colour (0xff0b7a52));
        g.fillEllipse (pt.x - 4.0f, pt.y - 4.0f, 8.0f, 8.0f);
    }
}

// Puntos de la curva: 0 graves, 1 medios (frecuencia y ganancia), 2 agudos.
void ModuleRow::dragCurvePoint (juce::Point<float> pos)
{
    const auto& spec = r44::info (type).knobs;
    const float db = juce::jlimit (-15.0f, 15.0f, (curveArea.getCentreY() - pos.y) / (curveArea.getHeight() * 0.46f) * 18.0f);
    const int gainKnob = curvePoint == 0 ? 0 : curvePoint == 1 ? 2 : 4;
    if (curvePoint == 1)
    {
        const float f = 20.0f * std::pow (1000.0f, (pos.x - curveArea.getX()) / curveArea.getWidth());
        knobs[1].setValue (r44::toNorm (spec[1], juce::jlimit (spec[1].min, spec[1].max, f)), juce::sendNotificationSync);
    }
    knobs[(size_t) gainKnob].setValue (r44::toNorm (spec[gainKnob], db), juce::sendNotificationSync);
    if (touched) touched (slot, gainKnob);
    repaint();
}

// La placa con el nombre mueve el modulo; el resto del panel desplaza el rack.
void ModuleRow::mouseDown (const juce::MouseEvent& e)
{
    curvePoint = -1;
    if (processor != nullptr && type == r44::EqCurva && curveArea.contains (e.position))
    {
        const float midX = curveX (r44::toReal (r44::info (type).knobs[1], (float) knobs[1].getValue()));
        const float xs[3] = { curveX (120.0), midX, curveX (7000.0) };
        curvePoint = 0;
        for (int i = 1; i < 3; ++i)
            if (std::abs (e.position.x - xs[i]) < std::abs (e.position.x - xs[curvePoint])) curvePoint = i;
        for (int k : { 0, 1, 2, 4 }) processor->apvts.getParameter (knobId (slot, k))->beginChangeGesture();
        dragCurvePoint (e.position);
        return;
    }
    if (auto* vp = findParentComponentOfClass<juce::Viewport>())
        scrollStart = vp->getViewPositionY();
}

void ModuleRow::mouseDrag (const juce::MouseEvent& e)
{
    if (curvePoint >= 0) { dragCurvePoint (e.position); return; }
    if (processor == nullptr || e.getDistanceFromDragStart() < 6) return;
    if (e.getMouseDownX() < 190)
    {
        const auto rack = processor->readRack();
        if (slot < (int) rack.size())
            startPanelDrag (*this, "slot:" + juce::String (slot), rack[(size_t) slot].type, &rack[(size_t) slot]);
    }
    else if (auto* vp = findParentComponentOfClass<juce::Viewport>())
    {
        vp->setViewPosition (0, scrollStart - e.getEventRelativeTo (vp).getDistanceFromDragStartY());
    }
}

void ModuleRow::mouseUp (const juce::MouseEvent&)
{
    if (curvePoint < 0) return;
    for (int k : { 0, 1, 2, 4 }) processor->apvts.getParameter (knobId (slot, k))->endChangeGesture();
    curvePoint = -1;
}

//==============================================================================
RackView::RackView (Rack44Processor& p, std::function<void (int, int)> onKnobTouched) : processor (p)
{
    for (int s = 0; s < kNumSlots; ++s)
    {
        auto* row = rows.add (new ModuleRow (&p, s, onKnobTouched));
        addChildComponent (row);
        row->setBounds (0, 0, ModuleRow::faceWidth, ModuleRow::faceHeight);
        const float scale = (float) viewWidth / (float) ModuleRow::faceWidth;
        row->setTransform (juce::AffineTransform::scale (scale).translated (0.0f, (float) (s * rowHeight)));
    }
}

void RackView::refresh()
{
    const int now = (int) processor.readRack().size();
    for (auto* r : rows) r->refresh();
    const int height = now * rowHeight + (kNumSlots - now) * emptyHeight;
    if (now != used || getHeight() != height)
    {
        used = now;
        setSize (viewWidth, height);
        repaint();
    }
}

void RackView::paint (juce::Graphics& g)
{
    const auto image = asset ("vacia");
    for (int s = used; s < kNumSlots; ++s)
    {
        const juce::Rectangle<float> area (0.0f, (float) (used * rowHeight + (s - used) * emptyHeight),
                                           (float) viewWidth, (float) emptyHeight - 4.0f);
        drawImage (g, image, area);
        g.setColour (juce::Colour (0xffb9b4ae));
        g.setFont (font (34.0f));
        g.drawText (juce::String (s + 1), area, juce::Justification::centred);
    }
}

void RackView::paintOverChildren (juce::Graphics& g)
{
    if (insertIndex < 0) return;
    g.setColour (kGold);
    g.fillRoundedRectangle (6.0f, (float) juce::jlimit (0, juce::jmax (0, getHeight() - 6), insertIndex * rowHeight - 4),
                            (float) viewWidth - 12.0f, 6.0f, 3.0f);
}

void RackView::mouseDown (const juce::MouseEvent&)
{
    if (auto* vp = findParentComponentOfClass<juce::Viewport>())
        scrollStart = vp->getViewPositionY();
}

void RackView::mouseDrag (const juce::MouseEvent& e)
{
    if (auto* vp = findParentComponentOfClass<juce::Viewport>())
        vp->setViewPosition (0, scrollStart - e.getEventRelativeTo (vp).getDistanceFromDragStartY());
}

int RackView::indexAt (int y) const { return juce::jlimit (0, used, (y + rowHeight / 2) / rowHeight); }

void RackView::autoScrollWhileDragging()
{
    if (insertIndex < 0) return;
    if (auto* vp = findParentComponentOfClass<juce::Viewport>())
    {
        const auto mouse = vp->getMouseXYRelative();
        if (vp->autoScroll (mouse.x, mouse.y, 70, 16))
        {
            insertIndex = indexAt (getMouseXYRelative().y);
            repaint();
        }
    }
}

void RackView::itemDragMove (const SourceDetails& d) { insertIndex = indexAt (d.localPosition.y); repaint(); }
void RackView::itemDragExit (const SourceDetails&)   { insertIndex = -1; repaint(); }

void RackView::itemDropped (const SourceDetails& d)
{
    const auto what = d.description.toString();
    const int value = what.fromFirstOccurrenceOf (":", false, false).getIntValue();
    const int index = indexAt (d.localPosition.y);
    insertIndex = -1;
    if (what.startsWith ("new:")) processor.insertModule (value, index);
    else                          processor.moveModule (value, index);
    refresh();
    repaint();
}

//==============================================================================
Content::Content (Rack44Processor& p)
    : processor (p),
      rack (p, [this] (int s, int k) { touchedSlot = s; touchedKnob = k; }),
      outputAttachment (*p.apvts.getParameter ("salida"), output)
{
    // orden por categoria
    for (int t : { r44::Valvula, r44::Cinta, r44::TuboDoble,
                   r44::EqConsola, r44::EqSeda, r44::EqTubo, r44::EqCurva, r44::EqDinamico,
                   r44::CompRayo, r44::CompLuz, r44::CompBus, r44::CompTubo, r44::CompParalelo,
                   r44::DeEsser, r44::DeEsserSuave, r44::Aire, r44::Eter,
                   r44::ReductorRuido, r44::ReductorResp, r44::Filtro,
                   r44::Microfono, r44::MicTokio, r44::MicViena, r44::MicBerlin, r44::MicChicago,
                   r44::ReverbSalas, r44::Delay, r44::Doubler, r44::Ensanchador })
        library.addAndMakeVisible (tiles.add (new LibraryTile (p, t)));

    libraryViewport.setViewedComponent (&library, false);
    libraryViewport.setScrollBarsShown (true, false);
    libraryViewport.setScrollBarThickness (9);
    addAndMakeVisible (libraryViewport);

    viewport.setViewedComponent (&rack, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (12);
    addAndMakeVisible (viewport);

    output.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    output.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    addAndMakeVisible (output);

    menuButton.onClick = [this] { showMenu(); };
    addAndMakeVisible (menuButton);

    rack.refresh();
    startTimerHz (30);
}

void Content::resized()
{
    for (int i = 0; i < tiles.size(); ++i)
        tiles[i]->setBounds (0, i * 84, 316, 80);
    library.setSize (316, tiles.size() * 84);
    libraryViewport.setBounds (12, 164, 327, 744);
    viewport.setBounds (354, 142, RackView::viewWidth + 12, 878);
    output.setBounds (1424, 24, 80, 80);
    menuButton.setBounds (598, 62, 36, 34);
}

void Content::paint (juce::Graphics& g)
{
    drawImage (g, asset ("fondo"), getLocalBounds().toFloat());

    juce::String title = "Toca una perilla", value = "Multiplugin";
    const auto state = processor.readRack();
    if (touchedSlot >= 0 && touchedSlot < (int) state.size())
    {
        const auto& st = state[(size_t) touchedSlot];
        const auto& m = r44::info (st.type);
        if (juce::String (m.knobs[touchedKnob].name).isNotEmpty())
        {
            title = juce::String (m.name) + " / " + m.knobs[touchedKnob].name;
            value = valueText (st.type, touchedKnob, st.knobs[(size_t) touchedKnob]);
        }
    }
    g.setColour (juce::Colours::white);
    g.setFont (font (23.0f));
    g.drawText (title, 442, 30, 430, 26, juce::Justification::left);
    g.setColour (kGold);
    g.setFont (font (36.0f));
    g.drawFittedText (value, 442, 60, 152, 40, juce::Justification::left, 1);

    g.setColour (juce::Colours::white);
    g.setFont (font (24.0f));
    const float db = -24.0f + 36.0f * (float) output.valueToProportionOfLength (output.getValue());
    g.drawText (juce::String (db, 1) + " dB", 1322, 64, 100, 28, juce::Justification::left);

    // vumetro estereo, con la misma escala que la imagen: -60 -36 -24 -12 -6 0
    static const float marks[6] = { -60.0f, -36.0f, -24.0f, -12.0f, -6.0f, 0.0f };
    const float levels[2] = { levelL, levelR };
    for (int ch = 0; ch < 2; ++ch)
    {
        const float d = r44::gainToDb (levels[ch]);
        float pos = d >= 0.0f ? 1.0f : 0.0f;
        for (int i = 1; i < 6; ++i)
            if (d > marks[i - 1] && d <= marks[i])
                pos = ((float) (i - 1) + (d - marks[i - 1]) / (marks[i] - marks[i - 1])) / 5.0f;

        for (int i = 0; i < 42; ++i)
        {
            const float f = (float) i / 41.0f;
            const auto c = f < 0.5f ? juce::Colour (0xff35e03a) : f < 0.72f ? juce::Colour (0xfff2dc25)
                         : f < 0.9f ? juce::Colour (0xffff9a1f) : juce::Colour (0xffff3426);
            g.setColour (f < pos ? c : c.withAlpha (0.14f));
            g.fillRect (939.0f + (float) i * 8.0f, 35.0f + (float) ch * 23.0f, 5.5f, 19.0f);
        }
    }
}

void Content::showMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Cadena: voz limpia");
    menu.addItem (2, "Cadena: voz urbana");
    menu.addItem (4, "Cadena: voz con espacio");
    menu.addSeparator();
    menu.addItem (3, "Vaciar rack");

    juce::Component::SafePointer<Content> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menuButton),
        [safe] (int choice)
        {
            if (safe == nullptr || choice == 0) return;
            if (choice == 1) safe->processor.loadChain ({ r44::EqConsola, r44::DeEsser, r44::CompLuz, r44::Aire });
            if (choice == 2) safe->processor.loadChain ({ r44::MicTokio, r44::TuboDoble, r44::CompRayo, r44::CompTubo, r44::DeEsserSuave, r44::Eter });
            if (choice == 4) safe->processor.loadChain ({ r44::Filtro, r44::DeEsserSuave, r44::CompBus, r44::Doubler, r44::ReverbSalas });
            if (choice == 3) safe->processor.loadChain ({});
            safe->touchedSlot = -1;
        });
}

void Content::itemDropped (const SourceDetails& d)
{
    if (viewport.getBounds().contains (d.localPosition)) return;   // p. ej. sobre la barra
    processor.removeModule (d.description.toString().fromFirstOccurrenceOf (":", false, false).getIntValue());
    rack.refresh();
}

void Content::timerCallback()
{
    levelL = juce::jmax (processor.peakLeft.load(), levelL * 0.85f);
    levelR = juce::jmax (processor.peakRight.load(), levelR * 0.85f);
    rack.refresh();
    rack.autoScrollWhileDragging();
    repaint (428, 22, 1090, 82);
}

//==============================================================================
Rack44Editor::Rack44Editor (Rack44Processor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.setBounds (0, 0, baseWidth, baseHeight);
    setResizable (true, true);
    setResizeLimits (baseWidth / 2, baseHeight / 2, baseWidth, baseHeight);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / baseHeight);
    setSize (baseWidth * 3 / 4, baseHeight * 3 / 4);
}

Rack44Editor::~Rack44Editor() { setLookAndFeel (nullptr); }

void Rack44Editor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseWidth));
}
