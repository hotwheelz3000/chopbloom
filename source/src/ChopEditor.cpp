// ChopBloom - editor implementation
#include "ChopEditor.h"

using namespace vbui;

namespace cbui
{
// ------------------------------------------------------------------ theme
const char* Theme::names[Theme::numColours] = { "Background", "Stage", "Accent 1", "Accent 2",
                                                "Sample 1", "Sample 2", "Sample 3", "Sample 4" };

const char* Theme::presetNames[Theme::numPresets] = { "Default", "Midnight", "Sunset", "Mono", "Olive", "Ocean", "Forest", "Neon", "Vapor", "Ember", "Ice", "Grape", "Gold", "Pastel", "Lo-fi" };

Theme Theme::preset (int which)
{
    // background, stage, accent 1, accent 2, sample 1-4
    static const juce::uint32 table[][numColours] = {
        { 0xff0a1024, 0xff060a18, 0xff5aa8ff, 0xff8f7bff, 0xff6fd3ff, 0xff9d8cff, 0xff4ef0c0, 0xffc6d4ff }, // Midnight
        { 0xff22101a, 0xff160a10, 0xffffb347, 0xffff5e78, 0xffffa04d, 0xffff6f91, 0xffffd166, 0xffc77dff }, // Sunset
        { 0xff141414, 0xff0b0b0b, 0xffd8d8d8, 0xff8c8c8c, 0xffeeeeee, 0xffbdbdbd, 0xff9a9a9a, 0xff767676 }, // Mono
        { 0xffA8A28E, 0xff0E1C0F, 0xffE8C26A, 0xffD9785A, 0xffE8A15A, 0xffC9D27A, 0xff8FC9A8, 0xffD98C8C },
        { 0xff0A1A2A, 0xff06111C, 0xff3FD0C9, 0xff3F8CFF, 0xff4FD6E0, 0xff3FA7FF, 0xff7FE3C4, 0xff8FB8FF },
        { 0xff12201A, 0xff0A140F, 0xffA8C66C, 0xffE0B85A, 0xff7FB069, 0xffC9B458, 0xff9DC5A0, 0xffD9A066 },
        { 0xff0B0B10, 0xff050507, 0xff2EA8FF, 0xffFF2EC4, 0xff2EE6FF, 0xffFF3ED0, 0xffB6FF3B, 0xffFFE53B },
        { 0xff241634, 0xff160C22, 0xffFF8AD8, 0xff7FF5D7, 0xffFF9BD6, 0xff9FF7E0, 0xffC8A8FF, 0xffFFD3A8 },
        { 0xff1A1414, 0xff0E0A0A, 0xffFF5A3C, 0xffFFB03C, 0xffFF6A4A, 0xffFF9A3C, 0xffFFC85A, 0xffE05A6A },
        { 0xff1C2530, 0xff111820, 0xff9FDBFF, 0xffE8F4FF, 0xffA8E0FF, 0xffD8EEFF, 0xff7FCFE0, 0xffB8C8FF },
        { 0xff1E1024, 0xff12081A, 0xffB47CFF, 0xffFF7EB6, 0xffA57BFF, 0xffD9A8FF, 0xffFF8EC2, 0xff8E9CFF },
        { 0xff121110, 0xff0A0908, 0xffE8C15A, 0xffC8955A, 0xffF0CF6E, 0xffE6D2A0, 0xffC9925A, 0xff9E8A6A },
        { 0xff2A2E3A, 0xff1C1F28, 0xffFFC2A8, 0xffA8E6CF, 0xffFFB7A0, 0xffA8E6CF, 0xffFFC8E0, 0xffB8D0FF },
        { 0xff2A211C, 0xff1A1410, 0xffD9C3A0, 0xff5FA8A0, 0xffD9B48A, 0xffE8DCC0, 0xff6FAFA8, 0xffC2665A }
    };
    Theme t;
    if (which >= 1 && which < numPresets)
        for (int i = 0; i < numColours; ++i) t.c[i] = juce::Colour (table[which - 1][i]);
    return t; // 0 = Default (as declared)
}

juce::File Theme::file()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Hotwheelz Audio").getChildFile ("ChopBloom").getChildFile ("Theme.xml");
}

Theme& Theme::current()
{
    static Theme t = [] { Theme x; x.load(); return x; }();
    return t;
}

void Theme::load()
{
    if (auto xml = juce::XmlDocument::parse (file()))
        for (int i = 0; i < numColours; ++i)
            if (xml->hasAttribute ("c" + juce::String (i)))
                c[i] = juce::Colour::fromString (xml->getStringAttribute ("c" + juce::String (i)));
}

bool Theme::save() const
{
    juce::XmlElement xml ("ChopBloomTheme");
    for (int i = 0; i < numColours; ++i) xml.setAttribute ("c" + juce::String (i), c[i].toString());
    file().getParentDirectory().createDirectory();
    return xml.writeTo (file());
}

juce::Colour loopColour (int loop)
{
    return Theme::current().c[Theme::sample1 + juce::jlimit (0, 3, loop)];
}

// Simple view: 16 cue colours round the colour wheel, like Serato's pads
juce::Colour padColour (int pad)
{
    return juce::Colour::fromHSV ((float) (pad % cb::numCues) / (float) cb::numCues, 0.62f, 0.95f, 1.0f);
}

// each key's chop gets its own shade of the sample's colour, shared by its pad and its block on the waveform
juce::Colour keyColour (int loop, int key)
{
    return loopColour (loop).withRotatedHue (((float) key - 2.5f) * 0.045f).withMultipliedBrightness (key % 2 ? 1.12f : 0.9f);
}

static juce::Colour themeA()     { return Theme::current().c[Theme::accentA]; }
static juce::Colour themeB()     { return Theme::current().c[Theme::accentB]; }
static juce::Colour themeStage() { return Theme::current().c[Theme::stage]; }

juce::Colour backgroundColour() { return Theme::current().c[Theme::background]; }
juce::Colour stageColour()      { return Theme::current().c[Theme::stage]; }

static float luminance (juce::Colour c)
{
    auto lin = [] (float v) { return v <= 0.03928f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); };
    return 0.2126f * lin (c.getFloatRed()) + 0.7152f * lin (c.getFloatGreen()) + 0.0722f * lin (c.getFloatBlue());
}

float contrastRatio (juce::Colour a, juce::Colour b)
{
    const float la = luminance (a), lb = luminance (b);
    return (juce::jmax (la, lb) + 0.05f) / (juce::jmin (la, lb) + 0.05f);
}

juce::Colour inkOn (juce::Colour surface)
{
    const juce::Colour light (0xfff6f4fa), dark (0xff15121c);
    return contrastRatio (light, surface) >= contrastRatio (dark, surface) ? light : dark;
}

juce::Colour dimOn (juce::Colour surface)
{
    // fade the text toward the surface only as far as it stays readable
    const auto ink = inkOn (surface);
    for (float t = 0.45f; t > 0.0f; t -= 0.05f)
    {
        const auto c = ink.interpolatedWith (surface, t);
        if (contrastRatio (c, surface) >= 4.5f) return c;
    }
    return ink;
}

juce::Colour controlColour()
{
    // a step lighter (or darker) than the stage, in the same colour family
    const auto st = stageColour();
    return st.interpolatedWith (inkOn (st), 0.12f);
}

juce::Colour busColour (int bus)
{
    return bus == 1 ? themeA() : bus == 2 ? themeB() : dimOn (stageColour());
}

juce::Colour stepColour (float t)
{
    return themeA().interpolatedWith (themeB(), juce::jlimit (0.0f, 1.0f, t));
}

static void glowRect (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float radius, float strength = 1.0f)
{
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (c.withAlpha (0.07f * strength * (4 - i)));
        g.drawRoundedRectangle (r.expanded ((float) i * 1.6f), radius + i * 1.6f, 2.0f);
    }
    g.setColour (c.withAlpha (0.9f * strength));
    g.drawRoundedRectangle (r, radius, 1.4f);
}

static void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent)
{
    g.setColour (Pal::panel);
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (juce::Colour (0x1fffffff));
    g.drawRoundedRectangle (r, 12.0f, 1.0f);
    if (title.isNotEmpty())
    {
        g.setColour (accent);
        g.setFont (font (12.5f));
        g.drawText (title, r.reduced (14, 8).removeFromTop (16), juce::Justification::topLeft);
    }
}

static void styleButton (juce::TextButton& b, juce::Colour accent, bool toggle = false)
{
    b.getProperties().set ("accent", (juce::int64) accent.getARGB());
    b.setClickingTogglesState (toggle);
}

// small caps labels with a little letter spacing, like hardware panel print
static juce::Font labelFont (float size = 10.0f) { return font (size, true).withExtraKerningFactor (0.12f); }
static constexpr float ctlRadius = 6.0f, panelRadius = 12.0f;

static void softShadow (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    for (int i = 1; i <= 6; ++i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.045f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f + i).expanded ((float) i), radius + i);
    }
}

static juce::String noteName (int note)
{
    return juce::MidiMessage::getMidiNoteName (note, true, true, 5); // FL Studio naming: middle C = C5
}

// ================================================================== look and feel
LookAndFeel::LookAndFeel()
{
    setColour (juce::Slider::thumbColourId, juce::Colours::white);
    applyTheme();
}

void LookAndFeel::applyTheme()
{
    using namespace juce;
    const auto ctl = controlColour(), menu = ctl.darker (0.35f), a = themeA();
    setColour (Slider::trackColourId, a.withAlpha (0.55f));
    setColour (Slider::backgroundColourId, ctl.darker (0.4f));
    setColour (Slider::textBoxTextColourId, inkOn (ctl));
    setColour (Label::textColourId, inkOn (stageColour()));
    setColour (ComboBox::textColourId, inkOn (ctl));
    setColour (ComboBox::backgroundColourId, ctl);
    setColour (ComboBox::arrowColourId, a);
    setColour (PopupMenu::backgroundColourId, menu);
    setColour (PopupMenu::textColourId, inkOn (menu));
    setColour (PopupMenu::highlightedBackgroundColourId, a);
    setColour (PopupMenu::highlightedTextColourId, inkOn (a));
    setColour (PopupMenu::headerTextColourId, dimOn (menu));
    setColour (TextButton::buttonColourId, ctl);
    setColour (TextButton::buttonOnColourId, a);
    setColour (TextButton::textColourOffId, inkOn (ctl));
    setColour (TextButton::textColourOnId, inkOn (a));
    setColour (TooltipWindow::backgroundColourId, menu.withAlpha (0.97f));
    setColour (TooltipWindow::textColourId, inkOn (menu));
    setColour (TooltipWindow::outlineColourId, a);
    setColour (AlertWindow::backgroundColourId, menu);
    setColour (AlertWindow::textColourId, inkOn (menu));
    setColour (TextEditor::backgroundColourId, ctl.darker (0.3f));
    setColour (TextEditor::textColourId, inkOn (ctl.darker (0.3f)));
    setColour (TextEditor::outlineColourId, a.withAlpha (0.4f));
    setColour (TextEditor::focusedOutlineColourId, a);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    using namespace juce;
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const auto a = themeA(), ctl = controlColour();
    const bool tab = (bool) b.getProperties()["tab"];
    const bool round = r.getWidth() <= r.getHeight() + 2.0f; // square icon buttons
    const float rad = round ? r.getHeight() * 0.5f : ctlRadius;
    if (b.getToggleState())
    {
        g.setColour (a.brighter (down ? 0.15f : over ? 0.07f : 0.0f));
        g.fillRoundedRectangle (r, rad);
        g.setColour (Colours::white.withAlpha (0.18f)); // a thin lit top edge
        g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + rad, r.getRight() - rad);
    }
    else if (tab)
    {
        if (over) { g.setColour (inkOn (ctl).withAlpha (0.06f)); g.fillRoundedRectangle (r, rad); }
    }
    else
    {
        g.setColour (ctl.brighter (down ? 0.18f : over ? 0.08f : 0.0f));
        g.fillRoundedRectangle (r, rad);
        g.setColour (over ? a.withAlpha (0.7f) : inkOn (ctl).withAlpha (0.10f));
        g.drawRoundedRectangle (r, rad, 1.0f);
    }
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    const auto surface = on ? themeA() : controlColour();
    auto ink = (bool) b.getProperties()["tab"] && ! on ? dimOn (surface) : inkOn (surface);
    g.setColour (ink.withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f));
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 2), juce::Justification::centred, 1);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton& b, int h)
{
    return font (juce::jlimit (10.5f, 13.0f, h * 0.44f), b.getToggleState()).withExtraKerningFactor (0.02f);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (12.5f, false); }
juce::Font LookAndFeel::getPopupMenuFont() { return font (13.5f, false); }

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    const auto menu = findColour (juce::PopupMenu::backgroundColourId);
    g.fillAll (menu);
    g.setColour (inkOn (menu).withAlpha (0.12f));
    g.drawRect (0, 0, w, h, 1);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace juce;
    Rectangle<float> r (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f);
    const auto a = themeA(), ctl = controlColour();
    const bool over = box.isMouseOver (true);
    g.setColour (ctl.brighter (over ? 0.08f : 0.0f));
    g.fillRoundedRectangle (r, ctlRadius);
    g.setColour (over ? a.withAlpha (0.7f) : inkOn (ctl).withAlpha (0.10f));
    g.drawRoundedRectangle (r, ctlRadius, 1.0f);
    // chevron
    Path chev;
    const float ax = (float) w - 13.0f, ay = h * 0.5f;
    chev.startNewSubPath (ax - 3.5f, ay - 1.8f);
    chev.lineTo (ax, ay + 1.8f);
    chev.lineTo (ax + 3.5f, ay - 1.8f);
    g.setColour (a);
    g.strokePath (chev, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                                    juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearBar)
    {
        vbui::LookAndFeel::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);
        return;
    }
    // value bars (tempo, sensitivity, step pitch and fades): a control-coloured box with an accent fill
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    g.setColour (controlColour());
    g.fillRoundedRectangle (r, ctlRadius);
    // bars that go both ways (step pitch) fill from zero
    float from = r.getX();
    if (s.getMinimum() < 0 && s.getMaximum() > 0)
        from = r.getX() + r.getWidth() * (float) ((0.0 - s.getMinimum()) / (s.getMaximum() - s.getMinimum()));
    const float to = juce::jlimit (r.getX(), r.getRight(), pos);
    g.setColour (themeA().withAlpha (0.38f));
    if (std::abs (to - from) > 0.5f)
        g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (from, to), r.getY(), juce::jmax (from, to), r.getBottom()), ctlRadius);
    g.setColour (s.isMouseOverOrDragging() ? themeA().withAlpha (0.7f) : inkOn (controlColour()).withAlpha (0.10f));
    g.drawRoundedRectangle (r.reduced (0.5f), ctlRadius, 1.0f);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    using namespace juce;
    const auto accent = themeA(), ctl = controlColour();
    const float size = (float) jmin (w, h) - 6.0f;
    const auto c = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;
    const float angle = start + pos * (end - start);
    const float stroke = 3.0f;

    // thin ring: track, value
    Path track;
    track.addCentredArc (c.x, c.y, r, r, 0, start, end, true);
    g.setColour (ctl.darker (0.5f));
    g.strokePath (track, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));
    Path value;
    value.addCentredArc (c.x, c.y, r, r, 0, start, angle, true);
    g.setColour (accent);
    g.strokePath (value, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));

    // cap with a soft shadow and a lit top edge
    const float inner = r - 6.5f;
    g.setColour (Colours::black.withAlpha (0.25f));
    g.fillEllipse (c.x - inner, c.y - inner + 1.5f, inner * 2, inner * 2);
    g.setGradientFill (ColourGradient (ctl.brighter (0.10f), c.x, c.y - inner, ctl.darker (0.10f), c.x, c.y + inner, false));
    g.fillEllipse (c.x - inner, c.y - inner, inner * 2, inner * 2);
    g.setColour (s.isMouseOverOrDragging() ? accent.withAlpha (0.8f) : inkOn (ctl).withAlpha (0.12f));
    g.drawEllipse (c.x - inner, c.y - inner, inner * 2, inner * 2, 1.0f);
    // pointer
    const Point<float> tip (c.x + (inner - 3.5f) * std::sin (angle), c.y - (inner - 3.5f) * std::cos (angle));
    g.setColour (inkOn (ctl));
    g.drawLine ({ c.getPointOnCircumference (inner * 0.45f, angle), tip }, 2.0f);
}

// ================================================================== knob
Knob::Knob (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& t, juce::Colour accent, const juce::String& tip)
    : title (t)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.getProperties().set ("accent", (juce::int64) accent.getARGB());
    slider.setTooltip (tip + "\n\nDouble-click to reset.");
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id)) slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (16)); }

void Knob::paint (juce::Graphics& g)
{
    // knobs in the top bar sit on the background, the rest on the stage or the bottom panel
    g.setColour (dimOn ((bool) getProperties()["onBackground"] ? backgroundColour() : stageColour()));
    g.setFont (labelFont (10.0f));
    g.drawText (title.toUpperCase(), getLocalBounds().removeFromTop (16), juce::Justification::centred);
}

// ================================================================== waveform
std::shared_ptr<const cb::Loop> WaveView::current() const
{
    auto set = proc.getLoops();
    return set->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, proc.selectedSlot)];
}

float WaveView::xOf (int sample, int length) const
{
    const double t = ((double) sample / juce::jmax (1, length) - viewStart) / viewSpan;
    return 10.0f + (getWidth() - 20.0f) * (float) t;
}

int WaveView::sampleAt (float x, int length) const
{
    const double t = viewStart + viewSpan * (x - 10.0f) / (getWidth() - 20.0f);
    return juce::jlimit (0, length - 1, (int) (t * length));
}

void WaveView::zoomBy (float factor, float atX)
{
    const double anchor = viewStart + viewSpan * juce::jlimit (0.0, 1.0, (atX - 10.0) / (getWidth() - 20.0));
    viewSpan = juce::jlimit (1.0 / 64.0, 1.0, viewSpan / factor);
    viewStart = juce::jlimit (0.0, 1.0 - viewSpan, anchor - viewSpan * juce::jlimit (0.0, 1.0, (atX - 10.0) / (getWidth() - 20.0)));
    repaint();
    if (onViewChanged) onViewChanged();
}

void WaveView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    // Cmd + scroll zooms around the mouse; scrolling moves along the loop while zoomed in
    if (e.mods.isCommandDown()) { zoomBy (std::pow (2.0f, w.deltaY * 2.0f), e.position.x); return; }
    if (! isZoomed()) return;
    const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : -w.deltaY;
    viewStart = juce::jlimit (0.0, 1.0 - viewSpan, viewStart + d * viewSpan * 0.5);
    repaint();
    if (onViewChanged) onViewChanged();
}

void WaveView::mouseMagnify (const juce::MouseEvent& e, float scale) { zoomBy (scale, e.position.x); }

int WaveView::markerNear (float x) const
{
    auto l = current();
    if (! l) return -1;
    const auto& m = dragIndex >= 0 ? dragMarkers : l->slices;
    if (proc.keyLayout() == cb::layoutZones)
        for (int i = 1; i < (int) m.size(); ++i)
            if (isKeyEdge (i) && std::abs (xOf (m[(size_t) i], l->length()) - x) < 8.0f) return i;
    for (int i = 1; i < (int) m.size(); ++i)
        if (std::abs (xOf (m[(size_t) i], l->length()) - x) < 6.0f) return i;
    return -1;
}

std::vector<WaveView::Chop> WaveView::keyChops (const std::vector<int>& markers) const
{
    // 2.0: every chop of the loop; the first 16 are on the keys and pads (Q 2 W 3 ...)
    std::vector<Chop> out;
    auto l = current();
    if (! l) return out;
    const int n = (int) markers.size(), len = l->length();
    for (int s = 0; s < n; ++s)
        out.push_back ({ s, s < cb::numPads ? cb::padFirstNote + s : -1, markers[(size_t) s], s + 1 < n ? markers[(size_t) s + 1] : len,
                         s < cb::numPads ? s : -1 });
    return out;
}

bool WaveView::isKeyEdge (int marker) const
{
    juce::ignoreUnused (marker);
    return false; // 2.0: every cut is a chop edge
    auto l = current();
    if (! l || proc.keyLayout() != cb::layoutZones) return false;
    const auto loops = proc.getLoops();
    const int chop = (int) proc.apvts.getRawParameterValue (CbID::chopLength)->load();
    for (int k = 0; k < cb::zoneKeys; ++k)
    {
        const int s = l->keySlice (k);
        if (s < 0) continue;
        if (s == marker || loops->chopEnd (proc.selectedSlot, s, cb::layoutZones, chop) == marker) return true;
    }
    return false;
}

void WaveView::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    const auto waveBg = stageColour().darker (0.35f);
    g.setColour (waveBg);
    g.fillRoundedRectangle (r, 12.0f);
    auto l = current();
    const auto colour = loopColour (proc.selectedSlot);
    if (! l || l->length() == 0)
    {
        g.setColour (Colour (0x22ffffff));
        g.drawRoundedRectangle (r.reduced (1), 12.0f, 1.0f);
        g.setColour (dimOn (waveBg));
        g.setFont (font (16.0f, false));
        g.drawText ("Drop a loop here: WAV, AIFF, FLAC or MP3. Or use the ... menu on a loop tab.",
                    getLocalBounds(), Justification::centred);
        return;
    }
    const auto& markers = dragIndex >= 0 ? dragMarkers : l->slices;
    const int len = l->length();
    const float mid = r.getCentreY() + 8.0f, amp = r.getHeight() * 0.38f;
    if (peaksFor != nullptr && peaksFor != l->original.get()) zoomFit(); // a different loop starts zoomed out
    juce::Graphics::ScopedSaveState clipState (g);
    g.reduceClipRegion (getLocalBounds().reduced (6, 0));

    // one plain background; the key blocks drawn after the waveform show the chops
    g.setColour (colour.withAlpha (0.04f));
    g.fillRect (xOf (0, len), r.getY() + 22.0f, xOf (len, len) - xOf (0, len), r.getHeight() - 30.0f);

    // waveform (min/max per pixel column, cached)
    const int w = getWidth() - 20;
    if (peaksFor != l->original.get() || peaksWidth != w || peaksStart != viewStart || peaksSpan != viewSpan)
    {
        peaks.assign ((size_t) w * 2, 0.0f);
        const auto& a = *l->original;
        const double v0 = viewStart * len, vLen = viewSpan * len;
        for (int px = 0; px < w; ++px)
        {
            const int s0 = juce::jlimit (0, len - 1, (int) (v0 + vLen * px / w));
            const int s1 = juce::jlimit (s0 + 1, len, (int) (v0 + vLen * (px + 1) / w));
            float lo = 0, hi = 0;
            for (int s = s0; s < s1; s += juce::jmax (1, (s1 - s0) / 64))
            {
                const float v = 0.5f * (a.getSample (0, s) + a.getSample (1, s));
                lo = juce::jmin (lo, v); hi = juce::jmax (hi, v);
            }
            peaks[(size_t) px * 2] = lo; peaks[(size_t) px * 2 + 1] = hi;
        }
        peaksFor = l->original.get();
        peaksWidth = w;
        peaksStart = viewStart; peaksSpan = viewSpan;
    }
    Path wave;
    for (int px = 0; px < w; ++px) wave.addRectangle (10.0f + px, mid - peaks[(size_t) px * 2 + 1] * amp, 1.0f,
                                                      juce::jmax (1.0f, (peaks[(size_t) px * 2 + 1] - peaks[(size_t) px * 2]) * amp));
    g.setColour (colour.withAlpha (0.25f));
    g.strokePath (wave, PathStrokeType (3.0f));
    g.setGradientFill (ColourGradient (colour.brighter (0.6f), 0, mid - amp, colour.darker (0.1f), 0, mid + amp, false));
    g.fillPath (wave);

    if (proc.simpleView)
    {
        paintCues (g, r, len);
        glowRect (g, r.reduced (1.5f), colour, 12.0f, 0.55f);
        return;
    }
    // beat grid: faint always, bright with bar numbers in Grid edit
    if (l->beats > 0)
    {
        const double beatLen = (double) len / l->beats;
        const int first = (int) std::floor ((viewStart * len - l->gridOffset) / beatLen) - 1;
        const int last = (int) std::ceil (((viewStart + viewSpan) * len - l->gridOffset) / beatLen) + 1;
        for (int b = first; b <= last; ++b)
        {
            const float x = xOf ((int) std::round (b * beatLen + l->gridOffset), len);
            const bool bar = ((b % 4) + 4) % 4 == 0;
            g.setColour (Colours::white.withAlpha (gridEdit ? (bar ? 0.75f : 0.35f) : (bar ? 0.10f : 0.04f)));
            g.fillRect (x - 0.5f, r.getY() + 22.0f, gridEdit && bar ? 2.0f : 1.0f, r.getHeight() - 30.0f);
            if (gridEdit && bar) { g.setFont (font (9.5f)); g.drawText (String (b / 4 + 1), Rectangle<float> (x + 3, r.getBottom() - 22, 30, 12), Justification::centredLeft); }
        }
    }
    // each key's chop as an outlined block with the key on a tab, so you can see what every key plays
    const bool zonesView = proc.keyLayout() == cb::layoutZones;
    {
        const auto chops = keyChops (markers);
        int idx = 0;
        for (const auto& ch : chops)
        {
            const float x0 = xOf (ch.start, len), x1 = xOf (ch.end, len);
            const bool held = proc.isNoteHeld (ch.note);
            const auto colour = ch.key >= 0 ? padColour (ch.key) : loopColour (proc.selectedSlot).withSaturation (0.15f);
            const bool picked = ch.key >= 0 && ch.key == selectedCue;
            const float top = r.getY() + 22.0f + (float) (idx % 2) * 3.0f; // overlapping chops stay readable
            auto block = Rectangle<float> (x0 + 1.0f, top, juce::jmax (2.0f, x1 - x0 - 2.0f), r.getBottom() - top - 8.0f);
            g.setColour (colour.withAlpha (held ? 0.42f : picked ? 0.24f : 0.12f));
            g.fillRoundedRectangle (block, 3.0f);
            g.setColour (picked ? Colours::white.withAlpha (0.9f) : colour.withAlpha (held ? 1.0f : 0.55f));
            g.drawRoundedRectangle (block, 3.0f, held || picked ? 1.6f : 1.0f);
            const float tx = juce::jmax (x0 + 2.0f, 12.0f); // stays on screen when the chop starts off the left edge
            const float tabW = juce::jmin (34.0f, x1 - tx - 2.0f);
            if (tabW >= 16.0f)
            {
                auto tab = Rectangle<float> (tx, r.getY() + 3.0f, tabW, 17.0f);
                g.setColour (held ? Colours::white : colour);
                g.fillRoundedRectangle (tab, 4.0f);
                g.setColour (inkOn (held ? Colours::white : colour));
                g.setFont (font (tabW < 30.0f ? 9.0f : 11.0f));
                const String label = ch.note >= 0 ? KeyboardView::macKey (ch.note) : String (ch.slice + 1);
                g.drawFittedText (label, tab.toNearestInt(), Justification::centred, 1, 0.7f);
            }
            ++idx;
        }
        // the selected step's slice: a white outline with a STEP label
        if (highlightSlice >= 0 && highlightSlice < (int) markers.size() && ! proc.simpleView)
        {
            const float x0 = xOf (markers[(size_t) highlightSlice], len);
            const float x1 = xOf (highlightSlice + 1 < (int) markers.size() ? markers[(size_t) highlightSlice + 1] : len, len);
            const auto hr = Rectangle<float> (x0 + 1, r.getY() + 23.0f, x1 - x0 - 2, r.getHeight() - 32.0f);
            g.setColour (Colours::white.withAlpha (0.85f));
            g.drawRoundedRectangle (hr, 4.0f, 1.5f);
            const auto lab = Rectangle<float> (x0 + 4, r.getBottom() - 26.0f, juce::jmin (52.0f, juce::jmax (30.0f, x1 - x0 - 8)), 15.0f);
            g.setColour (Colours::white);
            g.fillRoundedRectangle (lab, 3.0f);
            g.setColour (Colours::black);
            g.setFont (font (9.5f));
            g.drawFittedText ("STEP " + String (highlightStep + 1), lab.toNearestInt(), Justification::centred, 1, 0.7f);
        }
    }

    // markers
    for (int i = 1; i < (int) markers.size(); ++i)
    {
        const float x = xOf (markers[(size_t) i], len);
        const bool hot = i == hoverMarker || i == dragIndex;
        const bool keyEdge = false;
        if (false)
        {
            // slices only the sequence uses: faint, out of the way
            g.setColour (colour.withAlpha (0.22f));
            g.fillRect (x - 0.5f, r.getY() + 30.0f, 1.0f, r.getHeight() - 40.0f);
            continue;
        }
        g.setColour (hot ? Colours::white : colour.withAlpha (keyEdge ? 1.0f : 0.75f));
        g.fillRect (x - 0.5f, r.getY() + 20.0f, hot ? 2.0f : 1.0f, r.getHeight() - 26.0f);
        Path handle;
        handle.addTriangle (x - 5, r.getY() + 20.0f, x + 5, r.getY() + 20.0f, x, r.getY() + 27.0f);
        g.fillPath (handle);
    }

    // playhead
    if (proc.uiLoop.load() == proc.selectedSlot)
    {
        const float pos = proc.uiPos.load();
        if (pos >= 0 && pos <= 1)
        {
            const float x = 10.0f + (getWidth() - 20.0f) * (float) ((pos - viewStart) / viewSpan);
            g.setColour (Colours::white.withAlpha (0.15f));
            g.fillRect (x - 4, r.getY() + 20.0f, 8.0f, r.getHeight() - 26.0f);
            g.setColour (Colours::white);
            g.fillRect (x - 0.75f, r.getY() + 20.0f, 1.5f, r.getHeight() - 26.0f);
        }
    }
    glowRect (g, r.reduced (1.5f), colour, 12.0f, 0.55f);
}

void WaveView::mouseMove (const juce::MouseEvent& e)
{
    if (proc.simpleView)
    {
        setMouseCursor (gridEdit ? juce::MouseCursor::LeftRightResizeCursor
                                 : (e.position.y < 24.0f || e.position.y > getHeight() - 26.0f) ? juce::MouseCursor::PointingHandCursor
                                                                                                  : juce::MouseCursor::IBeamCursor);
        return;
    }
    const int m = markerNear (e.position.x);
    if (m != hoverMarker) { hoverMarker = m; repaint(); }
    setMouseCursor (m >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    setTooltip ("Each outlined block is one key's chop; its tab shows the key. Click a tab to hear the chop. "
                "Drag an edge to move where a chop starts or ends. Double-click to add a cut, right-click a cut to remove it. "
                "The white box marked STEP is the slice the selected step plays (Shift-click a slice to put it on that step).");
}

void WaveView::paintCues (juce::Graphics& g, juce::Rectangle<float> r, int len)
{
    using namespace juce;
    auto l = current();
    if (! l) return;
    // beat grid (always faint; bright with bar numbers in Grid edit)
    if (l->beats > 0)
    {
        const double beatLen = (double) len / l->beats;
        const int first = (int) std::floor ((viewStart * len - l->gridOffset) / beatLen) - 1;
        const int last = (int) std::ceil (((viewStart + viewSpan) * len - l->gridOffset) / beatLen) + 1;
        for (int b = first; b <= last; ++b)
        {
            const float x = xOf ((int) std::round (b * beatLen + l->gridOffset), len);
            const bool bar = ((b % 4) + 4) % 4 == 0;
            g.setColour (Colours::white.withAlpha (gridEdit ? (bar ? 0.75f : 0.35f) : (bar ? 0.12f : 0.05f)));
            g.fillRect (x - (gridEdit && bar ? 1.0f : 0.5f), r.getY() + 22.0f, gridEdit && bar ? 2.0f : 1.0f, r.getHeight() - 30.0f);
            if (gridEdit && bar)
            {
                g.setFont (font (9.5f));
                g.drawText (String (b / 4 + 1), Rectangle<float> (x + 3, r.getY() + 23, 30, 12), Justification::centredLeft);
            }
        }
    }
    // cues: a flag on top with the pad number, a shaded region to its end, an end flag at the bottom
    for (int k = 0; k < cb::numCues; ++k)
    {
        const auto& cue = l->cues[(size_t) k];
        if (cue.start < 0) continue;
        const auto col = padColour (k);
        const bool sel = k == selectedCue;
        const float x0 = xOf (cue.start, len);
        if (cue.end > cue.start)
        {
            const float x1 = xOf (cue.end, len);
            g.setColour (col.withAlpha (sel ? 0.30f : 0.14f));
            g.fillRect (x0, r.getY() + 22.0f, x1 - x0, r.getHeight() - 30.0f);
            // end flag
            g.setColour (col);
            g.fillRect (x1 - 1.0f, r.getY() + 22.0f, 2.0f, r.getHeight() - 30.0f);
            Path f; f.addTriangle (x1, r.getBottom() - 8.0f, x1 - 10.0f, r.getBottom() - 8.0f, x1, r.getBottom() - 20.0f);
            g.fillPath (f);
        }
        g.setColour (col.withAlpha (sel ? 1.0f : 0.85f));
        g.fillRect (x0 - (sel ? 1.0f : 0.5f), r.getY() + 20.0f, sel ? 2.0f : 1.0f, r.getHeight() - 28.0f);
        auto flag = Rectangle<float> (x0, r.getY() + 3.0f, 22.0f, 17.0f);
        g.fillRoundedRectangle (flag, 3.0f);
        if (sel) { g.setColour (Colours::white); g.drawRoundedRectangle (flag, 3.0f, 1.5f); }
        g.setColour (inkOn (col));
        g.setFont (font (10.5f));
        g.drawText (String (k + 1), flag, Justification::centred);
        if (sel && cue.end < 0)
        {
            // the selected cue's end flag sits at its start until you drag it out
            g.setColour (col.withAlpha (0.8f));
            Path f; f.addTriangle (x0, r.getBottom() - 8.0f, x0 + 10.0f, r.getBottom() - 8.0f, x0, r.getBottom() - 20.0f);
            g.fillPath (f);
        }
    }
    // what a pad or key is playing right now: a line moving across the waveform
    if (proc.uiLoop.load() == proc.selectedSlot && ! proc.isSourcePlaying())
    {
        const float pos = proc.uiPos.load();
        if (pos >= 0.0f && pos <= 1.0f)
        {
            const float lx = xOf ((int) (pos * len), len);
            int playing = -1;
            for (int k = 0; k < cb::numCues; ++k) if (proc.isNoteHeld (cb::cueFirstNote + k)) playing = k;
            g.setColour ((playing >= 0 ? padColour (playing) : Colours::white).withAlpha (0.95f));
            g.fillRect (lx - 1.0f, r.getY() + 20.0f, 2.0f, r.getHeight() - 26.0f);
        }
    }
    // playhead
    const float px = xOf (playhead, len);
    g.setColour (Colours::white);
    g.fillRect (px - 1.0f, r.getY() + 20.0f, 2.0f, r.getHeight() - 26.0f);
    Path ph; ph.addTriangle (px - 5.0f, r.getY() + 20.0f, px + 5.0f, r.getY() + 20.0f, px, r.getY() + 27.0f);
    g.fillPath (ph);
    if (frozen)
    {
        g.setColour (Colours::white.withAlpha (0.6f));
        g.setFont (labelFont (9.0f));
        g.drawText ("FROZEN", r.reduced (10, 26).removeFromBottom (14), Justification::bottomRight);
    }
}

void WaveView::followPlayhead (int sample)
{
    playhead = sample;
    auto l = current();
    if (! frozen && l && l->length() > 0 && isZoomed())
    {
        const double t = (double) sample / l->length();
        if (t < viewStart || t > viewStart + viewSpan * 0.9) { viewStart = juce::jlimit (0.0, 1.0 - viewSpan, t - viewSpan * 0.1); if (onViewChanged) onViewChanged(); }
    }
    repaint();
}

bool WaveView::cueMouseDown (const juce::MouseEvent& e)
{
    auto l = current();
    if (! l) return true;
    const int len = l->length();
    cueDrag = -1;
    if (gridEdit)
    {
        cueWhat = 3; gridDragFrom = sampleAt (e.position.x, len); gridOffsetFrom = l->gridOffset;
        return true;
    }
    // start flags along the top, then end flags along the bottom
    for (int k = cb::numCues - 1; k >= 0; --k)
    {
        const auto& cue = l->cues[(size_t) k];
        if (cue.start < 0) continue;
        const float x0 = xOf (cue.start, len);
        if (e.position.y < 24.0f && e.position.x >= x0 - 3 && e.position.x <= x0 + 24) { cueDrag = k; cueWhat = 0; break; }
        const float xe = cue.end > cue.start ? xOf (cue.end, len) : x0;
        if (e.position.y > getHeight() - 26.0f && std::abs (e.position.x - xe) < 12 && (cue.end > cue.start || k == selectedCue)) { cueDrag = k; cueWhat = 1; break; }
    }
    if (cueDrag >= 0) { selectedCue = cueDrag; if (onCueSelected) onCueSelected (cueDrag); repaint(); return true; }
    // anywhere else: move the playhead
    cueWhat = 2;
    playhead = sampleAt (e.position.x, len);
    if (onPlayheadMoved) onPlayheadMoved (playhead);
    repaint();
    return true;
}

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    auto l = current();
    if (! l) return;
    if (proc.simpleView || gridEdit) { cueMouseDown (e); return; }
    dragged = false;
    const int m = markerNear (e.position.x);
    if (e.mods.isPopupMenu())
    {
        if (m > 0)
        {
            auto starts = l->slices;
            starts.erase (starts.begin() + m);
            proc.setMarkers (proc.selectedSlot, starts);
        }
        return;
    }
    if (m > 0) { dragIndex = m; dragMarkers = l->slices; return; }
    if (e.position.y < 22.0f)
    {
        // the key tabs along the top: hear that key's whole chop
        const auto chops = keyChops (l->slices);
        for (auto it = chops.rbegin(); it != chops.rend(); ++it)
        {
            const float x0 = juce::jmax (xOf (it->start, l->length()) + 2.0f, 12.0f), x1 = xOf (it->end, l->length());
            if (e.position.x >= x0 && e.position.x <= juce::jmin (x1, x0 + 66.0f))
            {
                int endSlice = it->slice + 1;
                for (int i = 0; i < l->numSlices(); ++i) if (l->slices[(size_t) i] == it->end) endSlice = i;
                if (it->end >= l->length()) endSlice = l->numSlices();
                proc.audition (proc.selectedSlot, it->slice, endSlice);
                return;
            }
        }
    }
    const int s = sampleAt (e.position.x, l->length());
    int slice = 0;
    for (int i = 0; i < l->numSlices(); ++i) if (l->slices[(size_t) i] <= s) slice = i;
    proc.audition (proc.selectedSlot, slice);
    if (onChopClicked) onChopClicked (slice);
    if (e.mods.isShiftDown() && onSliceClicked) onSliceClicked (slice);
}

void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (proc.simpleView || (gridEdit && cueWhat == 3))
    {
        auto l = current();
        if (! l) return;
        const int len = l->length();
        int s = sampleAt (e.position.x, len);
        if (cueWhat == 3)
        {
            proc.setGrid (proc.selectedSlot, gridOffsetFrom + (s - gridDragFrom), 0);
            repaint();
            return;
        }
        if (cueWhat == 2 || cueDrag < 0)
        {
            playhead = s;
            if (onPlayheadMoved) onPlayheadMoved (playhead);
            repaint();
            return;
        }
        if (proc.apvts.getRawParameterValue (CbID::quantize)->load() > 0.5f) s = proc.snapToGrid (proc.selectedSlot, s);
        auto cue = l->cues[(size_t) cueDrag];
        if (cueWhat == 0)
        {
            const int length = cue.end > cue.start ? cue.end - cue.start : -1;
            cue.start = s;
            if (length > 0) cue.end = juce::jmin (len, s + length); // moving the start keeps the length, like Serato
        }
        else cue.end = s > cue.start + 32 ? s : -1;
        proc.setCue (proc.selectedSlot, cueDrag, cue, "cue" + juce::String (cueDrag));
        repaint();
        return;
    }
    auto l = current();
    if (! l || dragIndex < 1 || dragIndex >= (int) dragMarkers.size()) return;
    const int lo = dragMarkers[(size_t) (dragIndex - 1)] + 64;
    const int hi = (dragIndex + 1 < (int) dragMarkers.size() ? dragMarkers[(size_t) (dragIndex + 1)] : l->length()) - 64;
    if (hi <= lo) return;
    int at = sampleAt (e.position.x, l->length());
    if (proc.apvts.getRawParameterValue (CbID::quantize)->load() > 0.5f) at = proc.snapToGrid (proc.selectedSlot, at);
    dragMarkers[(size_t) dragIndex] = juce::jlimit (lo, hi, at);
    dragged = true;
    repaint();
}

void WaveView::mouseUp (const juce::MouseEvent&)
{
    if (proc.simpleView || gridEdit) { cueDrag = -1; return; }
    if (dragIndex > 0 && dragged)
    {
        auto l = current();
        if (l && proc.apvts.getRawParameterValue (CbID::quantize)->load() < 0.5f)
            dragMarkers[(size_t) dragIndex] = cb::analysis::snapToZero (*l->original, dragMarkers[(size_t) dragIndex], 150);
        proc.setMarkers (proc.selectedSlot, dragMarkers);
    }
    dragIndex = -1;
    repaint();
}

void WaveView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (proc.simpleView) return;
    auto l = current();
    if (! l || markerNear (e.position.x) >= 0) return;
    auto starts = l->slices;
    starts.push_back (cb::analysis::snapToZero (*l->original, sampleAt (e.position.x, l->length()), 150));
    proc.setMarkers (proc.selectedSlot, starts);
}

// ================================================================== step grid

static int patternLength (ChopBloomProcessor& proc)
{
    return proc.stepCount();
}

// peak of each of `buckets` pieces of a slice, for the little waveforms
static void slicePeaks (const cb::Loop& l, int slice, int buckets, std::vector<float>& out)
{
    out.assign ((size_t) buckets, 0.0f);
    if (! l.original || l.numSlices() == 0) return;
    const int a = l.sliceStart (slice), b = juce::jmax (a + 1, l.sliceEnd (slice));
    const auto& buf = *l.original;
    const int stride = juce::jmax (1, (b - a) / (buckets * 48));
    for (int k = 0; k < buckets; ++k)
    {
        const int s0 = a + (int) ((juce::int64) (b - a) * k / buckets), s1 = a + (int) ((juce::int64) (b - a) * (k + 1) / buckets);
        float m = 0;
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
        {
            const float* d = buf.getReadPointer (ch);
            for (int i = s0; i < s1; i += stride) m = juce::jmax (m, std::abs (d[i]));
        }
        out[(size_t) k] = juce::jmin (1.0f, m);
    }
}

// ================================================================== constellation
juce::Point<float> Constellation::orbCentre (int slot) const
{
    if (getWidth() < 600) // Simple view: a 2 x 2 grid
    {
        static const float cx[] = { 0.27f, 0.73f, 0.27f, 0.73f }, cy[] = { 0.27f, 0.27f, 0.7f, 0.7f };
        return { getWidth() * cx[slot], getHeight() * cy[slot] };
    }
    static const float fx[] = { 0.13f, 0.37f, 0.6f, 0.84f }, fy[] = { 0.5f, 0.36f, 0.55f, 0.34f };
    return { getWidth() * fx[slot], getHeight() * fy[slot] };
}

juce::Point<float> Constellation::dotPos (int slot, int slice, int count) const
{
    const auto c = orbCentre (slot);
    const float r = orbRadius();
    const bool twoRings = count > 20;
    const float ring = r + (twoRings && slice % 2 ? 42.0f : 26.0f);
    const float a = -juce::MathConstants<float>::halfPi + juce::MathConstants<float>::twoPi * (float) slice / (float) juce::jmax (1, count);
    return { c.x + ring * std::cos (a), c.y + ring * std::sin (a) };
}

int Constellation::orbAt (juce::Point<float> p) const
{
    for (int i = 0; i < cb::maxLoops; ++i)
        if (p.getDistanceFrom (orbCentre (i)) < orbRadius() + 4.0f) return i;
    return -1;
}

std::pair<int, int> Constellation::dotAt (juce::Point<float> p) const
{
    const auto loops = proc.getLoops();
    for (int l = 0; l < cb::maxLoops; ++l)
        if (const auto& loop = loops->loops[(size_t) l])
            for (int i = 0; i < loop->numSlices(); ++i)
                if (p.getDistanceFrom (dotPos (l, i, loop->numSlices())) < 7.0f) return { l, i };
    return { -1, -1 };
}

void Constellation::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto loops = proc.getLoops();
    const auto pat = proc.getPattern();
    const int len = patternLength (proc);
    const float r = orbRadius();

    // faint stars
    Random rng (7);
    for (int i = 0; i < 90; ++i)
    {
        g.setColour (Colours::white.withAlpha (0.05f + rng.nextFloat() * 0.12f));
        const float s = 1.0f + rng.nextFloat() * 1.4f;
        g.fillEllipse (rng.nextFloat() * getWidth(), rng.nextFloat() * getHeight(), s, s);
    }

    // sequence path: each step's slice joined to the next one
    Point<float> prev;
    bool havePrev = false;
    for (int i = 0; i < len; ++i)
    {
        const auto& s = pat.steps[(size_t) i];
        const auto& l = loops->loops[(size_t) jlimit (0, 3, s.loop)];
        if (! s.on || ! l || l->numSlices() == 0) continue;
        const auto p = dotPos (s.loop, jlimit (0, l->numSlices() - 1, s.slice), l->numSlices());
        if (havePrev)
        {
            const bool hot = i == playing;
            g.setColour (stepColour ((float) i / (float) len).withAlpha (hot ? 0.95f : 0.32f));
            g.drawLine ({ prev, p }, hot ? 2.4f : 1.2f);
        }
        prev = p;
        havePrev = true;
    }

    for (int slot = 0; slot < cb::maxLoops; ++slot)
    {
        const auto c = orbCentre (slot);
        const auto& l = loops->loops[(size_t) slot];
        const auto col = loopColour (slot);
        if (! l)
        {
            const bool hot = hoverOrb == slot;
            Path circle;
            circle.addEllipse (c.x - r, c.y - r, r * 2, r * 2);
            Path dashed;
            const float dashes[] = { 5.0f, 5.0f };
            PathStrokeType (1.4f).createDashedStroke (dashed, circle, dashes, 2);
            g.setColour (inkOn (stageColour()).withAlpha (hot ? 0.75f : 0.5f));
            g.fillPath (dashed);
            g.setFont (font (26.0f, false));
            g.drawText ("+", Rectangle<float> (c.x - r, c.y - r, r * 2, r * 2).translated (0, -6), Justification::centred);
            g.setFont (font (11.0f));
            g.drawText ("Add a sample", Rectangle<float> (c.x - 60, c.y + r + 8, 120, 16), Justification::centred);
            continue;
        }
        // glow
        g.setGradientFill (ColourGradient (col.withAlpha (0.2f), c.x, c.y, col.withAlpha (0.0f), c.x + r * 2.4f, c.y, true));
        g.fillEllipse (c.x - r * 2.4f, c.y - r * 2.4f, r * 4.8f, r * 4.8f);
        g.setGradientFill (ColourGradient (col.brighter (0.5f), c.x - r * 0.3f, c.y - r * 0.4f, col.darker (0.8f), c.x + r, c.y + r, true));
        g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        if (slot == proc.selectedSlot || hoverOrb == slot)
        {
            g.setColour (inkOn (stageColour()).withAlpha (slot == proc.selectedSlot ? 0.9f : 0.5f));
            g.drawEllipse (c.x - r - 3, c.y - r - 3, r * 2 + 6, r * 2 + 6, 1.5f);
        }
        g.setColour (inkOn (col));
        g.setFont (font (20.0f));
        g.drawText (String (slot + 1), Rectangle<float> (c.x - r, c.y - r, r * 2, r * 2), Justification::centred);
        if (l->mute || l->solo)
        {
            // M or S badge on the orb's shoulder; a muted orb also dims
            if (l->mute) { g.setColour (stageColour().withAlpha (0.55f)); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); }
            const auto badge = Rectangle<float> (c.x + r * 0.55f, c.y - r * 0.95f, 20.0f, 20.0f);
            const auto bc = l->solo ? themeA() : controlColour();
            g.setColour (bc);
            g.fillEllipse (badge);
            g.setColour (inkOn (stageColour()).withAlpha (0.5f));
            g.drawEllipse (badge, 1.0f);
            g.setColour (inkOn (bc));
            g.setFont (font (11.0f));
            g.drawText (l->solo ? "S" : "M", badge, Justification::centred);
        }
        // label
        g.setColour (inkOn (stageColour()));
        g.setFont (font (11.0f));
        const bool compact = getWidth() < 600; // Simple view: smaller orbs, shorter captions
        const float below = compact ? r + 30.0f : r + (l->numSlices() > 20 ? 50.0f : 34.0f);
        const float capW = compact ? getWidth() * 0.46f : 250.0f;
        // the whole file name, on two lines when it's long
        g.drawFittedText (l->name, Rectangle<float> (c.x - capW * 0.5f, c.y + below, capW, compact ? 14.0f : 28.0f).toNearestInt(),
                          Justification::centredTop, compact ? 1 : 2, 0.8f);
        const bool twoLines = font (11.0f).getStringWidthFloat (l->name) > 250.0f;
        g.setColour (dimOn (stageColour()));
        g.setFont (font (10.5f, false));
        String info;
        const double target = proc.targetBpm();
        static const String arrow = String::fromUTF8 ("\xe2\x86\x92");
        if (! l->stretch) info << roundToInt (l->bpm) << " BPM (not stretched)";
        else if (std::abs (l->bpm - target) > 0.5) info << roundToInt (l->bpm) << " " << arrow << " " << roundToInt (target) << (l->clamped ? "! BPM" : " BPM");
        else info << roundToInt (l->bpm) << " BPM";
        info << "  " << cb::analysis::keyName (l->effectiveKey(), l->effectiveMinor()) << "  " << l->numSlices() << " slices";
        if (compact) info = String (l->numSlices()) + " slices";
        g.drawText (info, Rectangle<float> (c.x - capW * 0.5f, c.y + below + (twoLines && ! compact ? 28.0f : 15.0f), capW, 14), Justification::centred);

        // slice dots
        for (int i = 0; i < l->numSlices(); ++i)
        {
            const auto p = dotPos (slot, i, l->numSlices());
            bool used = false, now = proc.isSliceHeld (slot, i);
            for (int k = 0; k < len; ++k)
            {
                const auto& s = pat.steps[(size_t) k];
                if (s.on && s.loop == slot && s.slice == i) { used = true; if (k == playing) now = true; }
            }
            if (now)
            {
                g.setColour (Colours::white.withAlpha (0.25f));
                g.fillEllipse (p.x - 9, p.y - 9, 18, 18);
            }
            g.setColour (now ? Colours::white : used ? col.brighter (0.3f) : col.withAlpha (0.35f));
            const float d = now ? 9.0f : used ? 7.0f : 5.0f;
            g.fillEllipse (p.x - d / 2, p.y - d / 2, d, d);
        }
    }
}

void Constellation::mouseMove (const juce::MouseEvent& e)
{
    const int o = orbAt (e.position);
    if (o != hoverOrb) { hoverOrb = o; repaint(); }
    const auto [l, s] = dotAt (e.position);
    if (l >= 0) setTooltip ("Loop " + juce::String (l + 1) + ", slice " + juce::String (s + 1) + ". Click to hear it.");
    else if (o >= 0 && proc.getLoops()->loops[(size_t) o]) setTooltip ("Double-click to edit this loop's slices. Right-click for tempo, key and more.");
    else if (o >= 0) setTooltip ("Click to load a sample, or drop audio files here.");
    else setTooltip ({});
}

void Constellation::mouseDown (const juce::MouseEvent& e)
{
    const int o = orbAt (e.position);
    if (e.mods.isPopupMenu()) { if (o >= 0 && onMenu) onMenu (o); return; }
    const auto [l, s] = dotAt (e.position);
    if (l >= 0) { if (! (onDot && onDot (l, s))) proc.audition (l, s); return; }
    if (o < 0) return;
    if (! proc.getLoops()->loops[(size_t) o]) { if (onAdd) onAdd (o); return; }
    if (onSelectSlot) onSelectSlot (o);
}

void Constellation::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int o = orbAt (e.position);
    if (o >= 0 && proc.getLoops()->loops[(size_t) o] && onOpen) onOpen (o);
}

// ================================================================== sequence strip
juce::Rectangle<float> SeqStrip::cellBounds (int i, int length) const
{
    const float gap = length > 16 ? 3.0f : 5.0f;
    const float cw = (getWidth() - gap * (length - 1)) / length;
    return { i * (cw + gap), 0.0f, cw, (float) getHeight() };
}

int SeqStrip::cellAt (juce::Point<float> p, int length) const
{
    for (int i = 0; i < length; ++i) if (cellBounds (i, length).contains (p)) return i;
    return -1;
}

int SeqStrip::slotAt (float x, int length) const
{
    const float gap = length > 16 ? 3.0f : 5.0f;
    const float cw = (getWidth() - gap * (length - 1)) / length;
    return juce::jlimit (0, length - 1, (int) std::floor ((x + gap * 0.5f) / (cw + gap)));
}

void SeqStrip::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto pat = proc.getPattern();
    const int len = patternLength (proc);
    const auto loops = proc.getLoops();
    std::vector<float> pk;
    for (int i = 0; i < len; ++i)
    {
        const auto& s = pat.steps[(size_t) i];
        const auto r = cellBounds (i, len);
        const auto c = stepColour ((float) i / (float) jmax (1, len - 1));
        const auto& l = loops->loops[(size_t) jlimit (0, 3, s.loop)];
        const bool live = s.on && l && l->numSlices() > 0;
        g.setColour (live ? c.withAlpha (0.16f) : controlColour().darker (0.25f));
        g.fillRoundedRectangle (r, 5.0f);
        if (i % 4 == 0) { g.setColour (Colour (0x22ffffff)); g.fillRect (r.withHeight (2.0f)); }
        auto body = r.reduced (3.0f, 16.0f);
        if (live)
        {
            const int buckets = jmax (4, (int) body.getWidth() / 3);
            slicePeaks (*l, s.slice, buckets, pk);
            if (s.reverse) std::reverse (pk.begin(), pk.end());
            // fades shape the drawing too
            for (int k = 0; k < buckets; ++k)
            {
                const float t = (float) k / (float) buckets;
                float gain = 1.0f;
                if (s.fadeIn > 0) gain *= jmin (1.0f, t / s.fadeIn);
                if (s.fade > 0) gain *= jmin (1.0f, (1.0f - t) / s.fade);
                pk[(size_t) k] *= gain;
            }
            const float bw = body.getWidth() / buckets;
            g.setColour (c);
            for (int k = 0; k < buckets; ++k)
            {
                const float h = jmax (1.0f, pk[(size_t) k] * body.getHeight());
                g.fillRect (body.getX() + k * bw, body.getCentreY() - h / 2, jmax (1.0f, bw - 1.0f), h);
            }
            // ratchet lines
            g.setColour (inkOn (stageColour()).withAlpha (0.8f));
            for (int d = 1; d < s.ratchet; ++d)
            {
                const float x = body.getX() + body.getWidth() * d / s.ratchet;
                g.drawLine (x, body.getY(), x, body.getBottom(), 1.2f);
            }
            // fade shapes
            g.setColour (inkOn (stageColour()).withAlpha (0.6f));
            if (s.fadeIn > 0) g.drawLine (body.getX(), body.getBottom(), body.getX() + body.getWidth() * s.fadeIn, body.getY(), 1.2f);
            if (s.fade > 0) g.drawLine (body.getRight() - body.getWidth() * s.fade, body.getY(), body.getRight(), body.getBottom(), 1.2f);
            // labels
            g.setFont (font (len > 16 ? 9.0f : 10.5f));
            g.setColour (inkOn (stageColour()));
            g.drawText (String (s.loop + 1) + "." + String (s.slice + 1), r.reduced (4, 2).withHeight (13), Justification::topLeft);
            String extras;
            if (s.reverse) extras << "R ";
            if (s.pitch != 0) extras << (s.pitch > 0 ? "+" : "") << s.pitch;
            g.setColour (dimOn (stageColour()));
            g.drawText (extras, r.reduced (4, 2).removeFromBottom (13), Justification::bottomLeft);
        }
        else
        {
            g.setColour (Colour (0x33ffffff));
            g.drawLine (body.getX() + 4, body.getCentreY(), body.getRight() - 4, body.getCentreY(), 1.0f);
        }
        // bus dot
        if (s.bus > 0)
        {
            g.setColour (busColour (s.bus));
            g.fillEllipse (r.getRight() - 10, r.getBottom() - 10, 6, 6);
        }
        // lock
        const auto lockArea = Rectangle<float> (r.getRight() - 14.0f, r.getY() + 3.0f, 10.0f, 10.0f);
        g.setColour (s.locked ? themeA() : inkOn (stageColour()).withAlpha (0.25f));
        g.drawRoundedRectangle (lockArea.withTrimmedTop (4.0f), 1.5f, 1.1f);
        Path shackle;
        shackle.addCentredArc (lockArea.getCentreX(), lockArea.getY() + 4.0f, 2.5f, 3.0f, 0, -1.57f, 1.57f, true);
        g.strokePath (shackle, PathStrokeType (1.1f));
        if (s.locked) g.fillRoundedRectangle (lockArea.withTrimmedTop (4.0f), 1.5f);

        if (i == playing) { g.setColour (Colours::white); g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 2.0f); }
        else if (i == selected) { g.setColour (c.brighter (0.4f)); g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.6f); }
        else if (i == hover && dragFrom < 0) { g.setColour (inkOn (stageColour()).withAlpha (0.35f)); g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f); }
        else { g.setColour (Colour (0x1cffffff)); g.drawRoundedRectangle (r, 5.0f, 1.0f); }
    }

    // a step being dragged: the source fades, a line or outline shows where it lands
    if (dragFrom >= 0 && dropAt >= 0 && dragFrom < len)
    {
        const auto src = cellBounds (dragFrom, len);
        if (! dragCopy) { g.setColour (stageColour().withAlpha (0.6f)); g.fillRoundedRectangle (src, 5.0f); }
        const auto dst = cellBounds (dropAt, len);
        g.setColour (themeA());
        if (dropAt == dragFrom) {}
        else if (dragCopy)
        {
            g.drawRoundedRectangle (dst.reduced (1.0f), 5.0f, 2.0f);
            g.fillEllipse (dst.getCentreX() - 9, dst.getCentreY() - 9, 18, 18);
            g.setColour (inkOn (themeA()));
            g.setFont (font (15.0f, true));
            g.drawText ("+", dst.withSizeKeepingCentre (18, 18), Justification::centred);
        }
        else
        {
            const float gap = len > 16 ? 3.0f : 5.0f;
            const float x = dropAt > dragFrom ? dst.getRight() + gap * 0.5f : dst.getX() - gap * 0.5f;
            g.fillRoundedRectangle (x - 1.5f, 0.0f, 3.0f, (float) getHeight(), 1.5f);
        }
        // the step follows the mouse
        auto ghost = src.withCentre (dragPos).withY (src.getY() + 6.0f);
        g.setColour (themeA().withAlpha (0.22f));
        g.fillRoundedRectangle (ghost, 5.0f);
        g.setColour (themeA().withAlpha (0.8f));
        g.drawRoundedRectangle (ghost, 5.0f, 1.2f);
    }
}

void SeqStrip::mouseDown (const juce::MouseEvent& e)
{
    const int len = patternLength (proc);
    const int i = cellAt (e.position, len);
    dragFrom = -1; dropAt = -1;
    if (i < 0) return;
    if (e.mods.isPopupMenu())
    {
        if (onSelect) onSelect (i);
        showStepMenu (i);
        return;
    }
    const auto r = cellBounds (i, len);
    if (juce::Rectangle<float> (r.getRight() - 18.0f, r.getY(), 18.0f, 18.0f).contains (e.position))
    {
        auto s = proc.getPattern().steps[(size_t) i];
        s.locked = ! s.locked;
        proc.setStep (i, s);
    }
    else
        dragFrom = i;
    if (onSelect) onSelect (i);
}

void SeqStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (dragFrom < 0 || e.getDistanceFromDragStart() < 6) return;
    const int len = patternLength (proc);
    dragCopy = e.mods.isAltDown();
    dragPos = e.position;
    dropAt = slotAt (e.position.x, len);
    setMouseCursor (dragCopy ? juce::MouseCursor::CopyingCursor : juce::MouseCursor::DraggingHandCursor);
    repaint();
}

void SeqStrip::mouseUp (const juce::MouseEvent& e)
{
    setMouseCursor (juce::MouseCursor::NormalCursor);
    const int from = dragFrom, to = dropAt;
    const bool copy = e.mods.isAltDown();
    dragFrom = -1; dropAt = -1;
    if (from >= 0 && to >= 0 && to != from)
    {
        proc.moveStep (from, to, copy);
        if (onSelect) onSelect (to);
        if (onChanged) onChanged();
    }
    repaint();
}

void SeqStrip::mouseMove (const juce::MouseEvent& e)
{
    const int h = cellAt (e.position, patternLength (proc));
    if (h != hover) { hover = h; repaint(); }
}

void SeqStrip::showStepMenu (int i)
{
    const int len = patternLength (proc);
    const auto s = proc.getPattern().steps[(size_t) i];
    juce::PopupMenu m;
    m.addSectionHeader ("STEP " + juce::String (i + 1));
    m.addItem (1, "Copy");
    m.addItem (2, "Paste", hasClip);
    m.addItem (3, "Duplicate to next step", i < len - 1);
    m.addSeparator();
    m.addItem (4, "Move left", i > 0);
    m.addItem (5, "Move right", i < len - 1);
    m.addSeparator();
    m.addItem (6, s.on ? "Turn off" : "Turn on");
    m.addItem (7, s.locked ? "Unlock" : "Lock");
    m.addItem (8, "Reset pitch, ratchet, fades, gate, volume and send");
    m.addSeparator();
    m.addItem (10, "Delete step (the rest slide left)", len > 1);
    m.addItem (11, "Remove empty steps");
    m.addSeparator();
    m.addItem (9, "Tip: drag to move, Option-drag to copy, Delete key removes", false);
    juce::Component::SafePointer<SeqStrip> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe, i] (int r) {
        if (safe == nullptr || r == 0) return;
        auto& self = *safe;
        auto st = self.proc.getPattern().steps[(size_t) i];
        int select = i;
        switch (r)
        {
            case 1: self.clip = st; self.hasClip = true; return;
            case 2: { const bool lock = st.locked; st = self.clip; st.locked = lock; self.proc.setStep (i, st); break; }
            case 3: self.proc.moveStep (i, i + 1, true); select = i + 1; break;
            case 4: self.proc.moveStep (i, i - 1, false); select = i - 1; break;
            case 5: self.proc.moveStep (i, i + 1, false); select = i + 1; break;
            case 6: st.on = ! st.on; self.proc.setStep (i, st); break;
            case 7: st.locked = ! st.locked; self.proc.setStep (i, st); break;
            case 8: st.pitch = 0; st.ratchet = 1; st.fade = st.fadeIn = 0; st.bus = 0; st.reverse = false; st.gate = 1; st.gainDb = 0; self.proc.setStep (i, st); break;
            case 10: self.proc.deleteStep (i); select = juce::jmin (i, patternLength (self.proc) - 1); break;
            case 11: self.proc.removeEmptySteps(); select = 0; break;
            default: return;
        }
        if (self.onSelect) self.onSelect (select);
        if (self.onChanged) self.onChanged();
    });
}

void SeqStrip::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = cellAt (e.position, patternLength (proc));
    if (i < 0) return;
    auto s = proc.getPattern().steps[(size_t) i];
    s.on = ! s.on;
    proc.setStep (i, s);
}

// ================================================================== keyboard
// Zones draws C5 first (samples 1 and 2), then C4 (samples 3 and 4); Classic runs up from C5
int KeyboardView::noteOf (int i) const
{
    if (proc.keyLayout() == cb::layoutZones) return i < 12 ? 60 + i : 48 + (i - 12);
    return cb::firstNote + i;
}

int KeyboardView::numKeys() const
{
    if (proc.keyLayout() == cb::layoutZones) return 24; // C4..B5: the four zones
    return juce::jlimit (24, 60, ((proc.getLoops()->totalSlices() + 11) / 12) * 12);
}

static bool isBlack (int note) { const int n = note % 12; return n == 1 || n == 3 || n == 6 || n == 8 || n == 10; }

// FL Studio's typing keyboard with Q = C5 and Z = C4
juce::String KeyboardView::macKey (int note)
{
    static const char* lower[] = { "Z", "S", "X", "D", "C", "V", "G", "B", "H", "N", "J", "M" };
    static const char* upper[] = { "Q", "2", "W", "3", "E", "R", "5", "T", "6", "Y", "7", "U",
                                   "I", "9", "O", "0", "P", "[", "=", "]" };
    if (note >= 48 && note < 60) return lower[note - 48];
    if (note >= 60 && note < 80) return upper[note - 60];
    return {};
}

juce::Rectangle<float> KeyboardView::keyBounds (int i, bool& black) const
{
    int whites = 0;
    for (int k = 0; k < numKeys(); ++k) if (! isBlack (noteOf (k))) ++whites;
    const float ww = getWidth() / (float) whites;
    int whiteIndex = 0;
    for (int k = 0; k < i; ++k) if (! isBlack (noteOf (k))) ++whiteIndex;
    black = isBlack (noteOf (i));
    if (black) return { whiteIndex * ww - ww * 0.32f, 0.0f, ww * 0.64f, getHeight() * 0.6f };
    return { whiteIndex * ww, 0.0f, ww, (float) getHeight() };
}

int KeyboardView::keyAt (juce::Point<float> p) const
{
    bool black = false;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < numKeys(); ++i)
            if (keyBounds (i, black).contains (p) && black == (pass == 0)) return i;
    return -1;
}

// ================================================================== Simple view
void OverviewView::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    const auto bg = stageColour().darker (0.35f);
    g.setColour (bg);
    g.fillRoundedRectangle (r, 6.0f);
    const auto l = proc.getLoops()->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, proc.selectedSlot)];
    if (! l || l->length() == 0) return;
    const int len = l->length(), w = juce::jmax (1, getWidth() - 8);
    if (peaksFor != l->original.get() || (int) peaks.size() != w)
    {
        peaks.assign ((size_t) w, 0.0f);
        for (int px = 0; px < w; ++px)
        {
            const int s0 = (int) ((juce::int64) len * px / w), s1 = juce::jmax (s0 + 1, (int) ((juce::int64) len * (px + 1) / w));
            float m = 0;
            for (int s = s0; s < s1; s += juce::jmax (1, (s1 - s0) / 32)) m = juce::jmax (m, std::abs (l->original->getSample (0, s)));
            peaks[(size_t) px] = m;
        }
        peaksFor = l->original.get();
    }
    auto xOf = [&] (int s) { return 4.0f + (float) w * (float) s / (float) len; };
    // chops in their key colours
    if (proc.keyLayout() == cb::layoutZones && ! proc.simpleView)
    {
        const auto loops = proc.getLoops();
        const int chop = (int) proc.apvts.getRawParameterValue (CbID::chopLength)->load();
        for (int k = 0; k < cb::zoneKeys; ++k)
        {
            const int s = l->keySlice (k);
            if (s < 0) continue;
            const int e = loops->chopEnd (proc.selectedSlot, s, cb::layoutZones, chop);
            g.setColour (keyColour (proc.selectedSlot, k).withAlpha (0.35f));
            g.fillRect (xOf (l->sliceStart (s)), r.getY() + 2.0f, xOf (e >= l->numSlices() ? len : l->sliceStart (e)) - xOf (l->sliceStart (s)) - 1.0f, r.getHeight() - 4.0f);
        }
    }
    g.setColour (loopColour (proc.selectedSlot).brighter (0.4f));
    const float mid = r.getCentreY();
    for (int px = 0; px < w; ++px)
    {
        const float a = peaks[(size_t) px] * (r.getHeight() * 0.45f);
        g.fillRect (4.0f + px, mid - a, 1.0f, juce::jmax (1.0f, a * 2.0f));
    }
    if (proc.simpleView)
        for (int k = 0; k < cb::numCues; ++k)
            if (l->cues[(size_t) k].start >= 0)
            {
                g.setColour (padColour (k));
                g.fillRect (xOf (l->cues[(size_t) k].start) - 1.0f, r.getY(), 2.0f, r.getHeight());
            }
    if (proc.simpleView) { g.setColour (Colours::white); g.fillRect (xOf (wave.playhead) - 1.0f, r.getY(), 2.0f, r.getHeight()); }
    // the part the big waveform shows
    const auto box = Rectangle<float> (4.0f + w * (float) wave.getViewStart(), r.getY() + 1.0f, juce::jmax (4.0f, w * (float) wave.getViewSpan()), r.getHeight() - 2.0f);
    g.setColour (Colours::white.withAlpha (0.08f));
    g.fillRoundedRectangle (box, 3.0f);
    g.setColour (Colours::white.withAlpha (0.8f));
    g.drawRoundedRectangle (box, 3.0f, 1.2f);
    if (proc.uiLoop.load() == proc.selectedSlot)
    {
        const float pos = proc.uiPos.load();
        if (pos >= 0 && pos <= 1) { g.setColour (Colours::white); g.fillRect (4.0f + w * pos, r.getY(), 1.5f, r.getHeight()); }
    }
}

juce::Rectangle<float> PadsView::padBounds (int k) const
{
    // 2 rows of 8, MPC-style like Serato Sample: pads 1-8 on the bottom row
    const float gap = 8.0f, w = (getWidth() - 7 * gap) / 8.0f, hgt = (getHeight() - gap) / 2.0f;
    const int col = k % 8, row = k / 8; // pad 1 (Q) top left, in keyboard order
    return { (float) col * (w + gap), (float) row * (hgt + gap), w, hgt };
}

void PadsView::paint (juce::Graphics& g)
{
    using namespace juce;
    const int slot = juce::jlimit (0, cb::maxLoops - 1, loopToShow ? loopToShow() : proc.selectedSlot);
    const auto l = proc.getLoops()->loops[(size_t) slot];
    for (int k = 0; k < cb::numPads; ++k)
    {
        const auto r = padBounds (k);
        const bool set = l && k < l->numSlices();
        const int note = cb::padFirstNote + k;
        const bool hot = set && (proc.isNoteHeld (note) || pressed == k);
        const auto col = padColour (k);
        auto fill = set ? col.withMultipliedSaturation (0.85f).withMultipliedBrightness (hot ? 1.1f : 0.8f) : controlColour().darker (0.15f);
        g.setColour (Colours::black.withAlpha (0.28f));
        g.fillRoundedRectangle (r.translated (0, 2), 6.0f);
        g.setColour (fill);
        g.fillRoundedRectangle (r, 6.0f);
        if (set)
        {
            g.setGradientFill (ColourGradient (Colours::white.withAlpha (hot ? 0.28f : 0.12f), 0, r.getY(), Colours::transparentWhite, 0, r.getCentreY(), false));
            g.fillRoundedRectangle (r, 6.0f);
            // a tiny picture of the chop
            const int s0 = l->sliceStart (k), s1 = l->sliceEnd (k);
            const auto wr = r.reduced (8.0f, 0).withTrimmedTop (r.getHeight() * 0.62f).withTrimmedBottom (8.0f);
            g.setColour (inkOn (fill).withAlpha (0.35f));
            const int cols = juce::jmax (1, (int) wr.getWidth() / 2);
            std::vector<float> peaks ((size_t) cols, 0.0f);
            float top = 1.0e-4f;
            const int total = l->original->getNumSamples();
            for (int i = 0; i < cols; ++i)
            {
                const int a = s0 + (int) ((juce::int64) (s1 - s0) * i / cols), b = juce::jmin (total, s0 + (int) ((juce::int64) (s1 - s0) * (i + 1) / cols));
                float m = 0;
                for (int sIdx = a; sIdx < b; sIdx += juce::jmax (1, (b - a) / 12)) m = juce::jmax (m, std::abs (l->original->getSample (0, sIdx)));
                peaks[(size_t) i] = m; top = juce::jmax (top, m);
            }
            g.setColour (inkOn (fill).withAlpha (0.55f));
            for (int i = 0; i < cols; ++i)
            {
                const float hgt = juce::jmax (1.0f, peaks[(size_t) i] / top * wr.getHeight());
                g.fillRect (wr.getX() + i * 2.0f, wr.getCentreY() - hgt * 0.5f, 1.2f, hgt);
            }
        }
        const bool sel = k == selected;
        g.setColour (sel ? Colours::white : inkOn (stageColour()).withAlpha (0.1f));
        g.drawRoundedRectangle (r.reduced (1.0f), 6.0f, sel ? 2.0f : 1.0f);
        const auto ink = set ? inkOn (fill) : dimOn (fill);
        g.setColour (ink);
        g.setFont (font (17.0f));
        g.drawText (KeyboardView::macKey (note), r.withHeight (r.getHeight() * 0.5f).translated (0, 4), Justification::centred);
        g.setFont (font (9.5f, false));
        g.setColour (ink.withAlpha (0.75f));
        g.drawText (String (k + 1), r.reduced (6, 4), Justification::topLeft);
        if (set && ! l->chopFx[(size_t) k].isNeutral()) g.drawText ("*", r.reduced (6, 3), Justification::topRight);
    }
    if (! l)
    {
        g.setColour (dimOn (stageColour()));
        g.setFont (font (13.0f, false));
        g.drawText ("Load a loop: click an empty orb or drop a file", getLocalBounds(), Justification::centred);
    }
}

void PadsView::mouseDown (const juce::MouseEvent& e)
{
    for (int k = 0; k < cb::numPads; ++k)
        if (padBounds (k).contains (e.position))
        {
            pressed = k;
            if (onPad) onPad (k, e.mods.isShiftDown());
            repaint();
            return;
        }
}

void KeyboardView::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto loops = proc.getLoops();
    const int layout = proc.keyLayout();
    const bool zones = layout == cb::layoutZones;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < numKeys(); ++i)
        {
            bool black = false;
            const auto r = keyBounds (i, black);
            if (black != (pass == 1)) continue;
            const int note = noteOf (i);
            int l = -1, s = -1;
            const bool mapped = loops->mapNote (note, layout, l, s);
            const int zone = zones ? (note >= 60 ? (note - 60) / cb::zoneKeys : 2 + (note - 48) / cb::zoneKeys) : -1;
            const bool lit = proc.isNoteHeld (note) || note == litNote;
            Colour base = black ? Colour (0xff15112c) : Colour (0xffd9d4ea);
            if (mapped) base = black ? loopColour (l).darker (0.9f) : loopColour (l).withSaturation (0.35f).brighter (0.6f);
            else if (zones) base = black ? loopColour (zone).darker (1.6f) : loopColour (zone).withSaturation (0.15f).brighter (0.9f).withAlpha (0.55f);
            if (lit) base = Colours::white;
            g.setColour (base);
            g.fillRoundedRectangle (r.reduced (1.0f, 0.0f), 3.0f);
            g.setColour (Colour (0xff0b0a1f));
            g.drawRoundedRectangle (r.reduced (1.0f, 0.0f), 3.0f, 1.0f);
            if (note == assignNote || (note == selectedNote && zones))
            {
                g.setColour (themeA().withAlpha (note == assignNote ? 1.0f : 0.6f));
                g.drawRoundedRectangle (r.reduced (2.0f, 1.0f), 3.0f, note == assignNote ? 2.5f : 1.5f);
            }
            if (zones && note == proc.melodyNote.load())
            {
                g.setColour (themeA());
                g.setFont (font (9.0f));
                g.drawText ("MELODY", r.withHeight (14.0f).translated (0, 8.0f), Justification::centred);
            }
            if (zones)
            {
                g.setColour (loopColour (zone));
                g.fillRect (r.reduced (3.0f, 0.0f).withHeight (5.0f));
            }
            const auto ink = black ? Colours::white : Colour (0xff15112c);
            if (mapped)
            {
                g.setColour (ink);
                g.setFont (font (r.getWidth() > 18 ? 10.5f : 8.5f));
                g.drawText (String (s + 1), r.withTrimmedTop (r.getHeight() - 22), Justification::centred);
                if (! zones)
                {
                    g.setColour (loopColour (l));
                    g.fillRect (r.reduced (3.0f, 0.0f).withHeight (4.0f));
                }
            }
            if (zones)
            {
                // the Mac key that plays it in FL's typing keyboard
                g.setColour (ink.withAlpha (0.75f));
                g.setFont (font (r.getWidth() > 18 ? 12.0f : 9.5f));
                g.drawText (macKey (note), r.withTrimmedTop (black ? r.getHeight() - 46 : r.getHeight() - 48).withHeight (16), Justification::centred);
            }
            if (! black && note % 12 == 0)
            {
                g.setColour (Colour (0xff5a5378));
                g.setFont (font (9.0f, false));
                g.drawText (noteName (note), r.withTrimmedTop (r.getHeight() - (zones ? 64 : 40)).withHeight (14), Justification::centred);
            }
        }
}

void KeyboardView::paintOverChildren (juce::Graphics& g)
{
    if (proc.keyLayout() != cb::layoutZones) return;
    // a gap line where C5-B5 ends and C4-B4 begins
    bool black = false;
    const auto r = keyBounds (12, black);
    g.setColour (themeA().withAlpha (0.8f));
    g.fillRect (r.getX() - 2.0f, 0.0f, 3.0f, (float) getHeight());
}

void KeyboardView::mouseMove (const juce::MouseEvent& e)
{
    const int i = keyAt (e.position);
    if (i < 0) { setTooltip ({}); return; }
    const int note = noteOf (i);
    juce::String tip = noteName (note);
    if (proc.keyLayout() == cb::layoutZones)
        tip << " (" << macKey (note) << " on FL's typing keyboard). Click to hear it and choose it, then click a slice dot or a waveform slice to put that slice on this key.";
    else
        tip << ". Click to hear it.";
    setTooltip (tip);
}

void KeyboardView::mouseDown (const juce::MouseEvent& e)
{
    const int i = keyAt (e.position);
    if (i < 0) return;
    const int note = noteOf (i);
    int l = -1, s = -1;
    const auto loops = proc.getLoops();
    const int chop = (int) proc.apvts.getRawParameterValue (CbID::chopLength)->load();
    if (loops->mapNote (note, proc.keyLayout(), l, s)) proc.audition (l, s, loops->chopEnd (l, s, proc.keyLayout(), chop));
    litNote = note;
    if (proc.keyLayout() == cb::layoutZones)
    {
        assignNote = assignNote == note ? -1 : note;
        selectedNote = note;
        if (proc.melodyNote.load() >= 0) proc.melodyNote = note; // Melody mode follows the key you pick
        if (onAssignChanged) onAssignChanged (assignNote);
        if (onSelected) onSelected (note);
    }
    repaint();
}

void KeyboardView::mouseUp (const juce::MouseEvent&)
{
    litNote = -1;
    repaint();
}

// ================================================================== step panel
StepPanel::StepPanel (ChopBloomProcessor& p) : proc (p)
{
    for (auto* b : { &prevSlice, &nextSlice, &hear, &splitBtn }) { styleButton (*b, Pal::space); addAndMakeVisible (*b); }
    for (auto* b : { &onBtn, &lockBtn, &revBtn }) { styleButton (*b, Pal::width); addAndMakeVisible (*b); }
    loopBox.getProperties().set ("accent", (juce::int64) Pal::space.getARGB());
    addAndMakeVisible (loopBox);
    sliceLabel.setFont (font (13.0f));
    sliceLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (sliceLabel);
    for (int i = 0; i < 4; ++i)
    {
        ratchet[i].setButtonText (juce::String (i + 1) + "x");
        styleButton (ratchet[i], Pal::dynamics);
        ratchet[i].setTooltip ("Ratchet: play this slice " + juce::String (i + 1) + (i ? " times" : " time") + " inside the step.");
        ratchet[i].onClick = [this, i] { commit ([i] (cb::Step& s) { s.ratchet = i + 1; }); };
        addAndMakeVisible (ratchet[i]);
    }
    const char* busNames[] = { "Dry", "Crush", "Space" };
    for (int i = 0; i < 3; ++i)
    {
        bus[i].setButtonText (busNames[i]);
        styleButton (bus[i], busColour (i == 0 ? 2 : i));
        bus[i].onClick = [this, i] { commit ([i] (cb::Step& s) { s.bus = i; }); };
        addAndMakeVisible (bus[i]);
    }
    bus[0].setTooltip ("Send this step straight to the output.");
    bus[1].setTooltip ("Send this step through the Crush effect.");
    bus[2].setTooltip ("Send this step through the Space effect (delay and reverb).");
    for (auto* s : { &pitch, &fadeIn, &fade, &stepGate, &stepVol })
    {
        s->setSliderStyle (juce::Slider::LinearBar);
        s->setColour (juce::Slider::trackColourId, Pal::dynamics.withAlpha (0.6f));
        s->setColour (juce::Slider::backgroundColourId, Pal::track);
        s->setColour (juce::Slider::textBoxTextColourId, Pal::text);
        s->setDoubleClickReturnValue (true, 0);
        addAndMakeVisible (*s);
    }
    pitch.setRange (-12, 12, 1);
    pitch.setTextValueSuffix (" st");
    pitch.setTooltip ("Repitch this step in semitones.");
    pitch.onValueChange = [this] { commit ([this] (cb::Step& s) { s.pitch = (int) pitch.getValue(); }); };
    fadeIn.setRange (0, 100, 1);
    fadeIn.setTextValueSuffix ("% fade in");
    fadeIn.setTooltip ("Fade this step in over part of its length.");
    fadeIn.onValueChange = [this] { commit ([this] (cb::Step& s) { s.fadeIn = (float) fadeIn.getValue() / 100.0f; }); };
    fade.setRange (0, 100, 1);
    fade.setTextValueSuffix ("% fade out");
    fade.setTooltip ("Fade this step out over part of its length.");
    fade.onValueChange = [this] { commit ([this] (cb::Step& s) { s.fade = (float) fade.getValue() / 100.0f; }); };

    stepGate.setRange (5, 100, 1);
    stepGate.setDoubleClickReturnValue (true, 100);
    stepGate.setTextValueSuffix ("% gate");
    stepGate.setTooltip ("How long this step rings before it cuts off. 100% rings until the next hit (or as long as the Gate knob allows).");
    stepGate.onValueChange = [this] { commit ([this] (cb::Step& s) { s.gate = (float) stepGate.getValue() / 100.0f; }); };
    stepVol.setRange (-24, 12, 0.5);
    stepVol.setDoubleClickReturnValue (true, 0);
    stepVol.textFromValueFunction = [] (double v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; };
    stepVol.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
    stepVol.updateText();
    stepVol.setTooltip ("Volume of this step, for quiet ghost notes and loud accents. Double-click for 0 dB.");
    stepVol.onValueChange = [this] { commit ([this] (cb::Step& s) { s.gainDb = (float) stepVol.getValue(); }); };

    prevSlice.onClick = [this] { commit ([this] (cb::Step& s) {
        auto l = proc.getLoops()->loops[(size_t) s.loop]; if (l) s.slice = (s.slice - 1 + l->numSlices()) % l->numSlices(); });
        proc.audition (step.loop, step.slice); };
    nextSlice.onClick = [this] { commit ([this] (cb::Step& s) {
        auto l = proc.getLoops()->loops[(size_t) s.loop]; if (l) s.slice = (s.slice + 1) % l->numSlices(); });
        proc.audition (step.loop, step.slice); };
    hear.onClick = [this] { proc.audition (step.loop, step.slice); };
    hear.setTooltip ("Hear this step's slice.");
    onBtn.onClick = [this] { commit ([] (cb::Step& s) { s.on = ! s.on; }); };
    onBtn.setTooltip ("Turn this step on or off (or double-click the step).");
    lockBtn.onClick = [this] { commit ([] (cb::Step& s) { s.locked = ! s.locked; }); };
    lockBtn.setTooltip ("Locked steps stay put when you randomize.");
    revBtn.onClick = [this] { commit ([] (cb::Step& s) { s.reverse = ! s.reverse; }); };
    splitBtn.onClick = [this] { proc.splitSlice (step.loop, step.slice); refresh(); };
    splitBtn.setTooltip ("Cut this slice into two at its middle.");
    loopBox.onChange = [this] {
        const int l = loopBox.getSelectedId() - 1;
        if (l >= 0 && l != step.loop) commit ([l] (cb::Step& s) { s.loop = l; s.slice = 0; });
    };
}

void StepPanel::commit (const std::function<void (cb::Step&)>& change)
{
    step = proc.getPattern().steps[(size_t) index];
    const auto before = step;
    change (step);
    if (std::memcmp (&before, &step, sizeof (cb::Step)) != 0) proc.setStep (index, step);
    refresh();
}

void StepPanel::refresh()
{
    step = proc.getPattern().steps[(size_t) index];
    const auto loops = proc.getLoops();
    loopBox.clear (juce::dontSendNotification);
    for (int i = 0; i < cb::maxLoops; ++i)
        if (const auto& l = loops->loops[(size_t) i]) loopBox.addItem (juce::String (i + 1) + ": " + l->name, i + 1);
    loopBox.setSelectedId (step.loop + 1, juce::dontSendNotification);
    const auto& l = loops->loops[(size_t) juce::jlimit (0, 3, step.loop)];
    const int n = l ? l->numSlices() : 0;
    sliceLabel.setText (n ? "Slice " + juce::String (step.slice + 1) + " / " + juce::String (n) : "No loop", juce::dontSendNotification);
    {
        const int note = n ? loops->noteFor (step.loop, step.slice, proc.keyLayout()) : -1;
        juce::String tip;
        if (note >= 0)
        {
            tip = "Played by MIDI key " + noteName (note);
            if (KeyboardView::macKey (note).isNotEmpty()) tip << " (" << KeyboardView::macKey (note) << " on FL's typing keyboard)";
        }
        else if (n) tip = "No key plays this slice. Put it on a key from the Keyboard tab.";
        sliceLabel.setTooltip (tip);
    }
    onBtn.setToggleState (step.on, juce::dontSendNotification);
    lockBtn.setToggleState (step.locked, juce::dontSendNotification);
    revBtn.setToggleState (step.reverse, juce::dontSendNotification);
    for (int i = 0; i < 4; ++i) ratchet[i].setToggleState (step.ratchet == i + 1, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) bus[i].setToggleState (step.bus == i, juce::dontSendNotification);
    if (! pitch.isMouseButtonDown()) pitch.setValue (step.pitch, juce::dontSendNotification);
    if (! fadeIn.isMouseButtonDown()) fadeIn.setValue (juce::roundToInt (step.fadeIn * 100), juce::dontSendNotification);
    if (! fade.isMouseButtonDown()) fade.setValue (juce::roundToInt (step.fade * 100), juce::dontSendNotification);
    if (! stepGate.isMouseButtonDown()) stepGate.setValue (juce::roundToInt (step.gate * 100), juce::dontSendNotification);
    if (! stepVol.isMouseButtonDown()) stepVol.setValue (step.gainDb, juce::dontSendNotification);
    repaint();
}

void StepPanel::refreshColours()
{
    sliceLabel.setColour (juce::Label::textColourId, inkOn (stageColour()));
}

void StepPanel::paint (juce::Graphics& g)
{
    const auto st = stageColour();
    const auto c = stepColour ((float) index / 31.0f);
    g.setColour (contrastRatio (c, st) >= 3.0f ? c : inkOn (st));
    g.setFont (labelFont (11.5f));
    g.drawText ("STEP " + juce::String (index + 1), 0, 4, 70, 26, juce::Justification::centredLeft);
    g.setColour (dimOn (st));
    g.setFont (labelFont());
    g.drawText ("RATCHET", 0, 62, 70, 26, juce::Justification::centredLeft);
    g.drawText ("SEND", 330, 62, 50, 26, juce::Justification::centredLeft);
}

void StepPanel::resized()
{
    loopBox.setBounds (72, 4, 220, 26);
    prevSlice.setBounds (300, 4, 28, 26);
    sliceLabel.setBounds (330, 4, 104, 26);
    nextSlice.setBounds (436, 4, 28, 26);
    hear.setBounds (472, 4, 56, 26);
    splitBtn.setBounds (534, 4, 56, 26);
    onBtn.setBounds (604, 4, 56, 26);
    lockBtn.setBounds (666, 4, 60, 26);
    revBtn.setBounds (732, 4, 80, 26);
    for (int i = 0; i < 4; ++i) ratchet[i].setBounds (72 + i * 62, 62, 56, 26);
    for (int i = 0; i < 3; ++i) bus[i].setBounds (380 + i * 72, 62, 66, 26);
    stepGate.setBounds (604, 62, 106, 26);
    stepVol.setBounds (716, 62, 106, 26);
    const int x0 = 830, w = (getWidth() - x0) ;
    pitch.setBounds (x0, 4, w, 26);
    fadeIn.setBounds (x0, 34, w, 26);
    fade.setBounds (x0, 64, w, 26);
}

// ================================================================== drag handle
void DragHandle::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat().reduced (1);
    const bool hot = isMouseOver() || dragging;
    const auto ctl = controlColour();
    g.setColour (ctl);
    g.fillRoundedRectangle (r, 8.0f);
    g.setGradientFill (ColourGradient (themeA().withAlpha (hot ? 0.16f : 0.07f), r.getX(), r.getY(),
                                       themeB().withAlpha (hot ? 0.16f : 0.07f), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (hot ? themeA().withAlpha (0.8f) : inkOn (ctl).withAlpha (0.12f));
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    // wave glyph
    Path p;
    const float cy = r.getCentreY();
    for (int i = 0; i <= 24; ++i)
    {
        const float x = r.getX() + 12 + 34.0f * i / 24.0f;
        const float y = cy + std::sin (i * 1.1f) * 9.0f * std::exp (-std::abs (i - 12) / 8.0f);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (inkOn (ctl));
    g.strokePath (p, PathStrokeType (1.8f));
    g.setFont (font (13.0f));
    const auto text = r.withTrimmedLeft (54);
    g.drawText (dragging ? "Drop it on a track" : "Drag Audio to DAW", text.withY (r.getCentreY() - 15).withHeight (16), Justification::centredLeft);
    g.setFont (labelFont (9.0f));
    g.setColour (dimOn (ctl));
    g.drawText (String (proc.dragBars) + (proc.dragBars == 1 ? " BAR" : " BARS") + (proc.dragTail ? " + TAIL" : juce::String::fromUTF8 (" \xc2\xb7 LOOPS")),
                text.withY (r.getCentreY() + 2).withHeight (12), Justification::centredLeft);
}

void DragHandle::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    repaint();
    juce::String problem;
    const auto file = proc.renderToFile (proc.dragBars, problem);
    if (! file.existsAsFile())
    {
        if (onProblem) onProblem (problem);
        dragging = false;
        return;
    }
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this,
                                                                [this] { dragging = false; repaint(); });
}

// ================================================================== content
EditorContent::EditorContent (ChopBloomProcessor& p)
    : proc (p),
      dragHandle (p),
      pitchKnob (p.apvts, CbID::pitch, "Pitch", themeA(), "Moves every loop up or down in semitones without changing the tempo."),
      volume (p.apvts, CbID::volume, "Out", themeB(), "Output level."),
      stage (p),
      gate (p.apvts, CbID::gate, "Gate", themeB(), "How much of each step a slice may ring. Lower is choppier."),
      nudge (p.apvts, CbID::nudge, "Nudge", themeB(), "Pushes hits a little late at random for a looser feel."),
      chance (p.apvts, CbID::chance, "Chance", themeB(), "How likely each step is to play. Below 100% some hits drop out."),
      tight (p.apvts, CbID::tighten, "Tight", themeB(), "Skips the quiet bit at the start of each slice so hits land right on the step."),
      randPitch (p.apvts, CbID::randPitch, "Rnd Pitch", themeB(), "How often a hit jumps up or down by an octave, fourth or fifth."),
      wave (p), strip (p), panel (p), keys (p),
      swing (p.apvts, CbID::swing, "Swing", themeA(), "Delays every other step for a shuffle."),
      bits (p.apvts, CbID::crushBits, "Bits", Pal::tone, "Lower bit depth for grit."),
      rate (p.apvts, CbID::crushRate, "Rate", Pal::tone, "Lower sample rate for aliasing crunch."),
      tone (p.apvts, CbID::crushTone, "Tone", Pal::tone, "Low-pass filter on the Crush effect."),
      crushLevel (p.apvts, CbID::crushLevel, "Level", Pal::tone, "Crush effect volume."),
      feedback (p.apvts, CbID::feedback, "Feedback", Pal::space, "How many delay repeats."),
      verb (p.apvts, CbID::verb, "Reverb", Pal::space, "Reverb amount and size."),
      spaceLevel (p.apvts, CbID::spaceLevel, "Level", Pal::space, "Space effect volume.")
{
    auto& s = proc.apvts;
    setWantsKeyboardFocus (true);

    // ---- top bar
    dragHandle.setTooltip ("Drag the beat straight onto a track in your DAW. The file is exactly the bars you pick in the menu, "
                           "with effect tails wrapped to the start so it loops cleanly. A copy is kept in Music > ChopBloom Renders.");
    dragHandle.onProblem = [this] (const juce::String& m) { showMessage (m); };
    addAndMakeVisible (dragHandle);
    styleButton (dragMenu, themeA());
    dragMenu.setTooltip ("Length of the dragged audio, and Save WAV.");
    dragMenu.onClick = [this] {
        juce::PopupMenu m;
        m.addSectionHeader ("LENGTH");
        for (int b : { 1, 2, 4, 8, 16 }) m.addItem (b, juce::String (b) + (b == 1 ? " bar" : " bars"), true, proc.dragBars == b);
        m.addSeparator();
        m.addItem (102, proc.isPreviewing() ? "Stop preview" : "Preview (plays the dragged " + juce::String (proc.dragBars) + (proc.dragBars == 1 ? " bar once)" : " bars once)"));
        m.addSeparator();
        m.addItem (101, "Add tail at the end (one-off ending, won't loop cleanly)", true, proc.dragTail);
        m.addSeparator();
        m.addItem (100, "Save WAV to Music > ChopBloom Renders");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (dragMenu), [this] (int r) {
            if (r >= 1 && r <= 16) { proc.dragBars = r; dragHandle.repaint(); }
            if (r == 101) { proc.dragTail = ! proc.dragTail; dragHandle.repaint(); }
            if (r == 102)
            {
                juce::String problem;
                const bool started = proc.togglePreview (problem);
                if (problem.isNotEmpty()) showMessage (problem);
                else if (started) showMessage ("Previewing the " + juce::String (proc.dragBars) + "-bar file. Open the menu again to stop.");
            }
            if (r == 100)
            {
                juce::String problem;
                const auto f = proc.renderToFile (proc.dragBars, problem);
                if (f.existsAsFile()) { f.revealToUser(); showMessage ("Saved " + f.getFileName()); }
                else showMessage (problem);
            }
        });
    };
    addAndMakeVisible (dragMenu);

    styleButton (randomBtn, themeB());
    randomBtn.setTooltip ("New rhythm, new slice choices. Follows the Guide. Locked steps stay put.");
    randomBtn.onClick = [this] { proc.randomize (ChopBloomProcessor::rndAll); afterPatternChange(); };
    styleButton (rndSamples, themeA());
    rndSamples.setTooltip ("Swap which loop each step uses, keeping the rhythm.");
    rndSamples.onClick = [this] { proc.randomize (ChopBloomProcessor::rndSamples); afterPatternChange(); };
    styleButton (rndSlices, themeA());
    rndSlices.setTooltip ("Pick new slices from the same loops, keeping the rhythm.");
    rndSlices.onClick = [this] { proc.randomize (ChopBloomProcessor::rndSlices); afterPatternChange(); };
    for (auto* b : { &randomBtn, &rndSamples, &rndSlices }) addAndMakeVisible (*b);

    styleButton (playBtn, Pal::width, true);
    playBtn.setTooltip ("Play the beat. It never starts from the DAW's play button; with SYNC on and the DAW playing, it locks to the DAW's beat.");
    addAndMakeVisible (playBtn);
    playAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::play, playBtn);
    tempo.setSliderStyle (juce::Slider::LinearBar);
    tempo.setColour (juce::Slider::trackColourId, Pal::width.withAlpha (0.4f));
    tempo.setColour (juce::Slider::textBoxTextColourId, Pal::text);
    tempo.setTooltip ("Tempo for the beat and the loops. In a DAW with SYNC on, the DAW's tempo is used instead.");
    addAndMakeVisible (tempo);
    tempoAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, CbID::bpm, tempo);
    styleButton (syncBtn, Pal::width, true);
    syncBtn.setTooltip ("On: follow the DAW's tempo. Loops and the beat are stretched to it.\n"
                        "Off: use the tempo in the box.\n"
                        "The beat only plays from PLAY, never from the DAW's play button.");
    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::sync, syncBtn);
    syncBtn.setVisible (proc.inHost());
    addChildComponent (syncBtn);
    hostTempo.setFont (font (14.0f));
    hostTempo.setJustificationType (juce::Justification::centred);
    hostTempo.setColour (juce::Label::textColourId, Pal::text);
    hostTempo.setColour (juce::Label::backgroundColourId, Pal::width.withAlpha (0.18f));
    hostTempo.setColour (juce::Label::outlineColourId, Pal::width.withAlpha (0.5f));
    hostTempo.setTooltip ("Following the DAW's tempo. Turn SYNC off to set your own.");
    addChildComponent (hostTempo);

    auto combo = [&] (juce::ComboBox& b, const char* id, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& a,
                      juce::Colour c, const juce::String& tip) {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id))) b.addItemList (choice->choices, 1);
        b.getProperties().set ("accent", (juce::int64) c.getARGB());
        b.setTooltip (tip);
        addAndMakeVisible (b);
        a = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, b);
    };
    combo (guideBox, CbID::guide, guideAtt, themeA(), "Guide rhythm for Randomize: its main hits always play and get your punchiest slices.");
    combo (keyBox, CbID::keyTarget, keyTargetAtt, themeA(), "Key for Key Match. Auto uses the first loop that has a key. Picking a key turns Key Match on.");
    keyBox.onChange = [this] {
        if (keyBox.getSelectedId() > 1)
            if (auto* km = proc.apvts.getParameter (CbID::keyMatch)) km->setValueNotifyingHost (1.0f);
    };
    songKey.setFont (font (12.0f));
    songKey.setColour (juce::Label::textColourId, Pal::text);
    songKey.setJustificationType (juce::Justification::centredRight);
    songKey.setTooltip ("The key your kit plays in now, after Key Match and Pitch.");
    addAndMakeVisible (songKey);
    addAndMakeVisible (pitchKnob);
    addAndMakeVisible (volume);

    // ---- stage
    stage.onOpen = [this] (int slot) { if (proc.simpleView) selectSlot (slot); else openLoopEditor (slot); };
    stage.onAdd = [this] (int slot) { chooseFileFor (slot); };
    stage.onMenu = [this] (int slot) { openSlotMenu (slot, &stage); };
    stage.onSelectSlot = [this] (int slot) { selectSlot (slot); };
    addAndMakeVisible (stage);
    for (auto* k : { &gate, &nudge, &chance, &tight, &randPitch }) addAndMakeVisible (*k);

    styleButton (backBtn, themeA());
    backBtn.onClick = [this] { closeLoopEditor(); };
    for (auto* b : { &zoomInBtn, &zoomOutBtn, &fitBtn }) { styleButton (*b, themeA()); addChildComponent (*b); }
    zoomInBtn.setTooltip ("Zoom in (or pinch, or Cmd + scroll on the waveform).");
    zoomOutBtn.setTooltip ("Zoom out.");
    fitBtn.setTooltip ("Show the whole loop. Scroll moves along the loop while zoomed in.");
    zoomInBtn.onClick = [this] { wave.zoomBy (2.0f, wave.getWidth() * 0.5f); };
    zoomOutBtn.onClick = [this] { wave.zoomBy (0.5f, wave.getWidth() * 0.5f); };
    fitBtn.onClick = [this] { wave.zoomFit(); };
    styleButton (loopMenuBtn, themeA());
    loopMenuBtn.onClick = [this] { openSlotMenu (proc.selectedSlot, &loopMenuBtn); };
    loopTitle.setFont (font (15.0f));
    loopTitle.setColour (juce::Label::textColourId, Pal::text);
    wave.onSliceClicked = [this] (int slice) {
        if (keys.assignNote >= 0) { assignSlice (proc.selectedSlot, slice); return; }
        auto st = proc.getPattern().steps[(size_t) strip.selected];
        st.loop = proc.selectedSlot; st.slice = slice; st.on = true;
        proc.setStep (strip.selected, st);
    };
    combo (modeBox, CbID::sliceMode, modeAtt, themeA(), "Transient: cut at hits. Loudness: cut where the sound swells back up. "
           "Grid: cut on the beat grid. Equal: a fixed number of equal slices. One Shot: the whole file is one slice (a single hit).\nChanging slicing redoes every loop's markers except ones you moved.");
    combo (gridBox, CbID::grid, gridAtt, themeA(), "Grid size for Grid mode.");
    for (auto* sl : { &sens, &count })
    {
        sl->setSliderStyle (juce::Slider::LinearBar);
        sl->setColour (juce::Slider::trackColourId, themeA().withAlpha (0.4f));
        sl->setColour (juce::Slider::textBoxTextColourId, Pal::text);
        addAndMakeVisible (*sl);
    }
    sens.setTooltip ("Transient and Loudness modes: higher finds more slices.");
    count.setTooltip ("Equal mode: how many slices.");
    sensAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, CbID::sens, sens);
    countAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, CbID::count, count);
    styleButton (scaleBtn, themeA(), true);
    scaleBtn.setTooltip ("Scale: Rnd Pitch only jumps to notes in the song key, so it never sounds off-key.");
    scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::scaleLock, scaleBtn);
    addAndMakeVisible (scaleBtn);
    styleButton (drumBtn, themeA(), true);
    drumBtn.setTooltip ("Drum: tunes Transient and Loudness slicing for drum hits, so each kick, snare and hat gets its own clean cut.");
    drumAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::sliceDrum, drumBtn);
    addChildComponent (drumBtn);
    styleButton (sixBtn, themeA());
    sixBtn.setTooltip ("Split this sample into 6 equal chops, one for each of its keys. Then drag the edges to adjust.");
    sixBtn.onClick = [this] { proc.sixEvenChops (proc.selectedSlot); showMessage ("6 even chops: one per key. Drag the edges to adjust."); };
    styleButton (everyBtn, themeA());
    everyBtn.setTooltip ("Chop this sample on a beat grid.");
    everyBtn.onClick = [this] {
        juce::PopupMenu m;
        m.addSectionHeader ("CHOP EVERY");
        const std::pair<int, const char*> opts[] = { { 1, "1/16" }, { 2, "1/8" }, { 4, "1/4" }, { 8, "1/2" }, { 16, "1 bar" }, { 32, "2 bars" } };
        for (auto& [sixteenths, name] : opts) m.addItem (sixteenths, name);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (everyBtn), [this] (int r) {
            if (r <= 0) return;
            proc.chopEvery (proc.selectedSlot, r / 4.0);
            showMessage ("Chopped on the grid. The keys spread over the chops; Chop length sets how far each plays.");
        });
    };
    addChildComponent (sixBtn);
    addChildComponent (everyBtn);
    styleButton (keyBtn, Pal::width, true);
    keyBtn.setTooltip ("Shifts loops to the chosen key (or the first loop's key on Auto). Drum loops are left alone.");
    keyAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::keyMatch, keyBtn);
    for (juce::Component* c : { (juce::Component*) &backBtn, (juce::Component*) &loopMenuBtn, (juce::Component*) &loopTitle,
                                (juce::Component*) &wave, (juce::Component*) &keyBtn })
        addChildComponent (c);

    // ---- bottom tabs
    const char* tabNames[] = { "Sequence", "Keyboard", "Effects" };
    for (int i = 0; i < 3; ++i)
    {
        tabBtns[i].setButtonText (tabNames[i]);
        styleButton (tabBtns[i], i == 0 ? themeB() : i == 1 ? themeA() : Pal::tone);
        tabBtns[i].getProperties().set ("tab", true);
        tabBtns[i].onClick = [this, i] { showTab (i); };
        addAndMakeVisible (tabBtns[i]);
    }
    rhythmBox.getProperties().set ("accent", (juce::int64) themeB().getARGB());
    feelBox.addItemList ({ "All", "Straight", "Dotted", "Triplet" }, 1);
    feelBox.setSelectedId (1, juce::dontSendNotification);
    feelBox.setTooltip ("Show all patterns, or only straight, dotted or triplet ones. Patterns are listed from fewest hits to most.");
    feelBox.onChange = [this] { fillRhythms(); };
    addAndMakeVisible (feelBox);
    fillRhythms();
    shiftLeft.setButtonText (juce::String::fromUTF8 ("\xe2\x97\x80"));
    shiftRight.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xb6"));
    shiftLeft.setTooltip ("Slide the whole beat one step left. The first step wraps round to the end.");
    shiftRight.setTooltip ("Slide the whole beat one step right. The last step wraps round to the start.");
    shiftLeft.onClick = [this] { proc.shiftPattern (-1); selectStep ((strip.selected + patternLength (proc) - 1) % patternLength (proc)); afterPatternChange(); };
    shiftRight.onClick = [this] { proc.shiftPattern (1); selectStep ((strip.selected + 1) % patternLength (proc)); afterPatternChange(); };
    rhythmBox.setTextWhenNothingSelected (juce::String::fromUTF8 ("Choose\xe2\x80\xa6"));
    rhythmBox.setTooltip ("Pattern library: puts a rhythm on the steps (on/off, ratchets, reverses, fades) and keeps your slice choices.");
    rhythmBox.onChange = [this] {
        const int id = rhythmBox.getSelectedId();
        if (id > 0 && id - 1 != proc.currentRhythm) { proc.applyRhythm (id - 1); afterPatternChange(); }
    };
    prevRhythm.onClick = [this] { stepRhythm (-1); };
    nextRhythm.onClick = [this] { stepRhythm (1); };
    sparkle.setTooltip ("Randomize just the rhythm: which steps play and their ratchets.");
    sparkle.onClick = [this] { proc.randomize (ChopBloomProcessor::rndRhythm); afterPatternChange(); };
    rndClear.setTooltip ("Randomize or clear one part of the sequence.");
    rndClear.onClick = [this] {
        juce::PopupMenu m;
        m.addSectionHeader ("RANDOMIZE");
        m.addItem (1, "Everything");
        m.addItem (2, "Rhythm");
        m.addItem (3, "Slices");
        m.addItem (4, "Samples");
        m.addItem (5, "Pitch");
        m.addItem (6, "Ratchets");
        m.addSectionHeader ("CLEAR");
        m.addItem (11, "Pitch");
        m.addItem (12, "Ratchets");
        m.addItem (13, "Fades");
        m.addItem (14, "Effect sends");
        m.addItem (15, "Reverses");
        m.addItem (16, "Turn every step on");
        m.addSeparator();
        m.addItem (20, "Put steps in slice order");
        m.addItem (21, "Remove empty steps");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rndClear), [this] (int r) {
            if (r >= 1 && r <= 6) proc.randomize (r - 1);
            else if (r >= 11 && r <= 16) proc.clearPart (r - 11);
            else if (r == 20) proc.inOrder();
            else if (r == 21) { proc.removeEmptySteps(); selectStep (0); }
            else return;
            afterPatternChange();
        });
    };
    lockAll.setTooltip ("Lock every step so randomizing leaves them alone.");
    lockAll.onClick = [this] { proc.setAllLocks (true); afterPatternChange(); };
    unlockAll.onClick = [this] { proc.setAllLocks (false); afterPatternChange(); };
    for (auto* b : { &prevRhythm, &nextRhythm, &sparkle, &rndClear, &shiftLeft, &shiftRight }) { styleButton (*b, themeB()); addAndMakeVisible (*b); }
    for (auto* b : { &lockAll, &unlockAll }) { styleButton (*b, Pal::output); addAndMakeVisible (*b); }
    addAndMakeVisible (rhythmBox);
    {
        // listed short to long; the item ID is the parameter's choice + 1
        const std::pair<int, const char*> lens[] = { { 0, "8 steps" }, { 3, "12 steps (3/4)" }, { 5, "14 steps (7/8)" },
                                                     { 1, "16 steps" }, { 4, "24 steps (6/8)" }, { 2, "32 steps" } };
        for (auto& [choice, name] : lens) lengthBox.addItem (name, choice + 1);
        lengthBox.getProperties().set ("accent", (juce::int64) themeB().getARGB());
        lengthBox.setTooltip ("How many steps the sequence has. 12, 14 and 24 are for 3/4, 7/8 and 6/8 grooves.");
        addAndMakeVisible (lengthBox);
        auto* p = s.getParameter (CbID::length);
        lengthAtt = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) {
            lengthBox.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        lengthBox.onChange = [this] {
            if (lengthBox.getSelectedId() > 0) { proc.setListLength (lengthBox.getSelectedId() - 1); afterPatternChange(); }
        };
        lengthAtt->sendInitialUpdate();
    }
    strip.onSelect = [this] (int i) { selectStep (i); };
    strip.onChanged = [this] { afterPatternChange(); };
    addAndMakeVisible (strip);
    addAndMakeVisible (panel);
    keys.onAssignChanged = [this] (int note) {
        if (note < 0) { keyHint.setText ("Click a key to hear it and choose it.", juce::dontSendNotification); return; }
        keyHint.setText ("Now click a slice dot or a waveform slice to put it on " + KeyboardView::macKey (note) + ".", juce::dontSendNotification);
    };
    combo (layoutBox, CbID::keyLayout, layoutAtt, themeA(), "Zones: each sample gets 6 keys laid out for FL's typing keyboard "
           "(sample 1 from Q, sample 2 from 5, sample 3 from Z, sample 4 from G).\nClassic: one run of keys from C5, every key the next slice.");
    combo (chopBox, CbID::chopLength, chopAtt, themeA(), "Chop length: how long a key plays. To next key plays from the key's slice "
           "up to the next key's slice, so the keys cover the whole sample. 1 to 4 slices, or to the end of the loop.");
    chopBox.setVisible (false);
    styleButton (resetKeysBtn, themeA());
    resetKeysBtn.setTooltip ("Go back to automatic slices on every key (spread evenly through each sample).");
    resetKeysBtn.onClick = [this] {
        for (int i = 0; i < cb::maxLoops; ++i) if (proc.getLoops()->loops[(size_t) i]) proc.resetKeySlices (i);
        showMessage ("Keys reset to automatic slices.");
    };
    addChildComponent (resetKeysBtn);
    styleButton (monoBtn, themeA(), true);
    monoBtn.setTooltip ("Mono: a new key cuts off the one before, like a classic sampler. Off: chops can overlap.");
    monoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::monoKeys, monoBtn);
    addChildComponent (monoBtn);
    styleButton (melodyBtn, themeA(), true);
    melodyBtn.setClickingTogglesState (false);
    melodyBtn.setTooltip ("Melody: every key plays the chosen key's chop at a different pitch, so you can play it like an instrument. "
                          "Click a key to choose which chop.");
    melodyBtn.onClick = [this] {
        if (proc.melodyNote.load() >= 0) proc.melodyNote = -1;
        else proc.melodyNote = cb::padFirstNote + selectedChop; // the selected chop on every key
        melodyBtn.setToggleState (proc.melodyNote.load() >= 0, juce::dontSendNotification);
        keys.repaint();
    };
    addChildComponent (melodyBtn);
    keys.onSelected = [this] (int) { refreshKeyFx(); melodyBtn.setToggleState (proc.melodyNote.load() >= 0, juce::dontSendNotification); };
    keyFxLabel.setFont (labelFont (10.5f));
    addChildComponent (keyFxLabel);
    for (auto* sl : { &keyVol, &keyPitch, &keyAtk, &keyRel, &keyFilt })
    {
        sl->setSliderStyle (juce::Slider::LinearBar);
        sl->onValueChange = [this] { commitKeyFx(); };
        addChildComponent (*sl);
    }
    keyVol.setRange (-24, 12, 0.5);  keyVol.setDoubleClickReturnValue (true, 0);
    keyVol.textFromValueFunction = [] (double v) { return "Vol " + juce::String ((v > 0 ? "+" : "") + juce::String (v, 1)) + " dB"; };
    keyPitch.setRange (-24, 24, 1);  keyPitch.setDoubleClickReturnValue (true, 0);
    keyPitch.textFromValueFunction = [] (double v) { return "Pitch " + juce::String (v > 0 ? "+" : "") + juce::String ((int) v) + " st"; };
    keyAtk.setRange (0, 100, 1);     keyAtk.setDoubleClickReturnValue (true, 0);
    keyAtk.textFromValueFunction = [] (double v) { return "Attack " + juce::String (juce::roundToInt (v * 5)) + " ms"; };
    keyRel.setRange (0, 100, 1);     keyRel.setDoubleClickReturnValue (true, 0);
    keyRel.textFromValueFunction = [] (double v) { return "Release " + juce::String (juce::roundToInt (10 + v * 20)) + " ms"; };
    keyFilt.setRange (0, 100, 1);    keyFilt.setDoubleClickReturnValue (true, 100);
    keyFilt.textFromValueFunction = [] (double v) { return v >= 99.5 ? juce::String ("Filter open") : "Filter " + juce::String (juce::roundToInt (v)) + "%"; };
    for (auto* sl : { &keyVol, &keyPitch, &keyAtk, &keyRel, &keyFilt })
    {
        sl->valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("-0123456789.").getDoubleValue(); };
        sl->updateText();
    }
    keyVol.setTooltip ("This key's volume.");
    keyPitch.setTooltip ("This key's pitch in semitones.");
    keyAtk.setTooltip ("Fade this key's chop in (0 to 500 ms).");
    keyRel.setTooltip ("How long the chop fades out after you let go of the key (10 ms to 2 s).");
    keyFilt.setTooltip ("Make this key darker with a low-pass filter. 100% is open.");
    styleButton (keyFxReset, themeA());
    keyFxReset.setTooltip ("Put this key's settings back to neutral.");
    keyFxReset.onClick = [this] { int sl = 0, k = 0; if (keyFxSelected (sl, k)) { proc.setKeyFx (sl, k, {}); refreshKeyFx(); } };
    addChildComponent (keyFxReset);
    styleButton (keyRev, themeA(), true);
    keyRev.setClickingTogglesState (false);
    keyRev.setTooltip ("Play this key's chop backwards.");
    keyRev.onClick = [this] {
        if (proc.simpleView)
        {
            if (auto l = proc.getLoops()->loops[(size_t) proc.selectedSlot])
            {
                const bool on = ! l->cues[(size_t) pads.selected].fx.reverse;
                for (int k : pickedPads()) { auto q = l->cues[(size_t) k]; q.fx.reverse = on; proc.setCue (proc.selectedSlot, k, q, "rev"); }
            }
            cuePadsChanged();
            return;
        }
        int sl = 0, k = 0; if (keyFxSelected (sl, k)) { auto f = proc.getLoops()->loops[(size_t) sl]->keyFx[(size_t) k]; f.reverse = ! f.reverse; proc.setKeyFx (sl, k, f); refreshKeyFx(); pads.repaint(); } };
    addChildComponent (keyRev);
    // ---- Simple view (Serato-style): orbs, overview, big waveform, pads and the selected pad's settings
    styleButton (viewBtn, themeA());
    viewBtn.setTooltip ("Switch between the Simple view (chop and play) and the Advanced view (sequence, effects and everything else). Nothing is lost either way.");
    viewBtn.onClick = [this] { setSimple (! proc.simpleView); };
    addAndMakeVisible (viewBtn);
    styleButton (autoBtn, themeA());
    autoBtn.setTooltip ("Find chops automatically at the hits in this sample, then spread them over its keys.");
    autoBtn.onClick = [this] { proc.resliceLoop (proc.selectedSlot); proc.resetKeySlices (proc.selectedSlot); showMessage ("Chopped at the hits."); };
    addChildComponent (autoBtn);
    styleButton (useZonesBtn, themeA());
    useZonesBtn.setTooltip ("The pads use the Zones key layout (6 keys per sample, from Q, 5, Z and G). Click to switch the keys to Zones.");
    useZonesBtn.onClick = [this] { if (auto* p = proc.apvts.getParameter (CbID::keyLayout)) p->setValueNotifyingHost (1.0f); updateVisibility(); };
    addChildComponent (useZonesBtn);
    pads.onPad = [this] (int k, bool shift) { selectPad (k, shift); };
    pads.setTooltip ("Each pad is one key's chop (Q 2 W 3 E R for sample 1). Click to hear it and edit it on the right.");
    addChildComponent (pads);
    addChildComponent (overview);
    wave.onViewChanged = [this] { overview.repaint(); };
    // ---- Simple view controls (Serato-style)
    auto simpleBtn = [this] (juce::TextButton& b, const juce::String& tip, bool toggle = false) {
        styleButton (b, themeA(), toggle); b.setTooltip (tip); addChildComponent (b); };
    simpleBtn (srcPlayBtn, "Play or pause the sample from the playhead. Click or drag the waveform to move the playhead.");
    srcPlayBtn.onClick = [this] {
        if (proc.isSourcePlaying()) proc.stopSource();
        else proc.playSource (proc.selectedSlot, wave.playhead);
    };
    simpleBtn (freezeBtn, "Freeze: the waveform and playhead stay still so you can edit cues. Clicking a pad only selects it.", true);
    freezeBtn.setClickingTogglesState (true);
    freezeBtn.onClick = [this] { wave.frozen = freezeBtn.getToggleState(); wave.repaint(); };
    simpleBtn (gridBtn, "Grid edit: drag the waveform to line the beat grid up with the sample, set its BPM, then Save.", true);
    gridBtn.onClick = [this] { setGridEdit (! wave.gridEdit, true); };
    simpleBtn (bpmDown, "Lower the sample's BPM (Shift: by 0.1).");
    simpleBtn (bpmUp, "Raise the sample's BPM (Shift: by 0.1).");
    simpleBtn (x2Btn, "Double the sample's BPM.");
    simpleBtn (halfBtn, "Halve the sample's BPM.");
    auto bpmBy = [this] (double mul, double add) {
        if (auto l = proc.getLoops()->loops[(size_t) proc.selectedSlot])
        {
            const double nb = juce::jlimit (20.0, 400.0, l->bpm * mul + add);
            proc.setGrid (proc.selectedSlot, l->gridOffset, nb);
        }
    };
    bpmDown.onClick = [this, bpmBy] { bpmBy (1.0, juce::ModifierKeys::currentModifiers.isShiftDown() ? -0.1 : -1.0); };
    bpmUp.onClick = [this, bpmBy] { bpmBy (1.0, juce::ModifierKeys::currentModifiers.isShiftDown() ? 0.1 : 1.0); };
    x2Btn.onClick = [bpmBy] { bpmBy (2.0, 0.0); };
    halfBtn.onClick = [bpmBy] { bpmBy (0.5, 0.0); };
    simpleBtn (metroBtn, "Metronome: clicks on the beat while the sample plays, so you can check the grid.", true);
    metroBtn.setClickingTogglesState (true);
    metroBtn.onClick = [this] { proc.metronomeOn = metroBtn.getToggleState(); };
    simpleBtn (gridSave, "Keep the grid and BPM.");
    gridSave.onClick = [this] { setGridEdit (false, true); };
    simpleBtn (gridCancel, "Put the grid and BPM back as they were.");
    gridCancel.onClick = [this] { setGridEdit (false, false); };
    for (auto* lb : { &timeLabel, &bpmLabel, &trackInfo }) { lb->setJustificationType (juce::Justification::centred); addChildComponent (*lb); }
    trackInfo.setJustificationType (juce::Justification::centredLeft);
    trackInfo.setFont (font (13.0f));
    timeLabel.setFont (font (13.0f, false));
    bpmLabel.setFont (font (13.0f));
    simpleBtn (holdBtn, "Hold: a cue plays while you hold its key or pad. Off (Trigger): one tap plays the cue through.", true);
    holdAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::cueHold, holdBtn);
    holdBtn.onStateChange = [this] { holdBtn.setButtonText (holdBtn.getToggleState() ? "Hold" : "Trigger"); };
    simpleBtn (velBtn, "Velocity: how hard you play a key sets the cue's level.", true);
    velAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::velocity, velBtn);
    simpleBtn (quantBtn, "Quantize: new cues and dragged cue points snap to the beat grid in 1/8 beats.", true);
    quantAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, CbID::quantize, quantBtn);
    simpleBtn (pntBtn, "Pitch 'n Time: stretch the sample to the tempo without changing its pitch. Off plays it at its own speed.", true);
    pntBtn.setClickingTogglesState (false);
    pntBtn.onClick = [this] { if (auto l = proc.getLoops()->loops[(size_t) proc.selectedSlot]) proc.setStretch (proc.selectedSlot, ! l->stretch); };
    simpleBtn (selAllBtn, "Select every pad that has a cue, so their settings change together.");
    selAllBtn.onClick = [this] {
        if (auto l = proc.getLoops()->loops[(size_t) proc.selectedSlot])
            for (int k = 0; k < cb::numCues; ++k) pads.picked[(size_t) k] = l->cues[(size_t) k].start >= 0;
        pads.repaint();
    };
    simpleBtn (favBtn, "Favorite: Autoset leaves this pad alone.", true);
    favBtn.setClickingTogglesState (false);
    favBtn.onClick = [this] {
        if (auto l = proc.getLoops()->loops[(size_t) proc.selectedSlot])
        {
            const bool on = ! l->cues[(size_t) pads.selected].favorite;
            for (int k : pickedPads()) { auto q = l->cues[(size_t) k]; q.favorite = on; proc.setCue (proc.selectedSlot, k, q, "fav"); }
        }
        cuePadsChanged();
    };
    simpleBtn (lenBtn, "Set how long the selected pads play, from their start: a beat length, or to the end of the sample.");
    lenBtn.onClick = [this] {
        juce::PopupMenu m;
        m.addSectionHeader ("PAD LENGTH");
        const std::pair<int, const char*> opts[] = { { 1, "1/16" }, { 2, "1/8" }, { 4, "1/4" }, { 8, "1/2" }, { 16, "1 bar" }, { 32, "2 bars" } };
        for (auto& [sixteenths, name] : opts) m.addItem (sixteenths, name);
        m.addSeparator();
        m.addItem (100, "To end of sample");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (lenBtn), [this] (int r) {
            auto l = proc.getLoops()->loops[(size_t) juce::jlimit (0, 3, proc.selectedSlot)];
            if (r <= 0 || ! l) return;
            const double beatLen = (double) l->length() / juce::jmax (1, l->beats);
            int done = 0;
            for (int k : pickedPads())
            {
                auto q = l->cues[(size_t) k];
                if (q.start < 0) continue;
                q.end = r == 100 ? -1 : juce::jmin (l->length(), q.start + (int) std::round (beatLen * r / 4.0));
                proc.setCue (proc.selectedSlot, k, q, "len");
                ++done;
            }
            cuePadsChanged();
            if (done > 0) showMessage (juce::String (done) + (done == 1 ? " pad" : " pads") + " set to " + (r == 100 ? juce::String ("play to the end") : juce::String (r == 16 ? "1 bar" : r == 32 ? "2 bars" : "1/" + juce::String (16 / r))) + ".");
        });
    };
    simpleBtn (delBtn, "Delete the cue (and its settings) from the selected pads.");
    delBtn.onClick = [this] { for (int k : pickedPads()) proc.setCue (proc.selectedSlot, k, {}, "del"); cuePadsChanged(); };
    autoModeBox.addItemList ({ "Find samples", "Find drums", "Slice", "Random" }, 1);
    autoModeBox.setSelectedId (1, juce::dontSendNotification);
    autoModeBox.setTooltip ("Autoset mode. Find samples: phrases and hits. Find drums: drum hits. Slice: 16 even pieces. Random: 16 hits at random.");
    addChildComponent (autoModeBox);
    autoBtn.setTooltip ("Autoset: fill the pads with cues. Favorite pads stay as they are. Press again for another go.");
    autoBtn.onClick = [this] {
        if (proc.simpleView) { proc.autoset (proc.selectedSlot, autoModeBox.getSelectedId() - 1); cuePadsChanged(); return; }
        proc.resliceLoop (proc.selectedSlot); proc.resetKeySlices (proc.selectedSlot); showMessage ("Chopped at the hits.");
    };
    pads.onPad = [this] (int k, bool shift) { selectPad (k, shift); };
    pads.onPadUp = [this] (int k) { if (proc.apvts.getRawParameterValue (CbID::cueHold)->load() > 0.5f) proc.padOff = cb::padFirstNote + k; };
    wave.onCueSelected = [this] (int k) { pads.selected = k; pads.picked = {}; refreshKeyFx(); pads.repaint(); };
    wave.onPlayheadMoved = [this] (int smp) { if (proc.isSourcePlaying()) proc.playSource (proc.selectedSlot, smp); overview.repaint(); };
    if (keys.selectedNote < 0) keys.selectedNote = cb::zoneStart[juce::jlimit (0, 3, proc.selectedSlot)];
    keyHint.setFont (font (12.0f, false));
    keyHint.setColour (juce::Label::textColourId, Pal::dimText);
    keyHint.setText ("Click a key to hear it and choose it.", juce::dontSendNotification);
    addChildComponent (keyHint);
    stage.onDot = [this] (int l, int sl) {
        if (keys.assignNote < 0 || tab != 1) return false;
        assignSlice (l, sl);
        return true;
    };
    addChildComponent (keys);
    for (auto* k : { &swing, &bits, &rate, &tone, &crushLevel, &feedback, &verb, &spaceLevel }) addChildComponent (*k);
    combo (timeBox, CbID::delayDiv, timeAtt, Pal::space, "Delay time, synced to the tempo.");
    {
        const juce::String fxTip = "Filter closes a low-pass, Distortion drives, Shaper folds the wave, Dynamics compresses, "
                                   "Glitch repeats tiny bits in time, Grains smears, Delay echoes in 3/16, Reverb adds room.";
        combo (crushFxBox, CbID::crushFx, crushFxAtt, themeA(), "An extra effect after Crush. " + fxTip);
        combo (spaceFxBox, CbID::spaceFx, spaceFxAtt, themeA(), "An extra effect after Space. " + fxTip);
        combo (masterFxBox, CbID::masterFx, masterFxAtt, themeA(), "An effect on everything ChopBloom plays. " + fxTip);
        for (auto* b : { &crushFxBox, &spaceFxBox, &masterFxBox }) b->setVisible (false);
        for (auto* sl : { &crushFxAmt, &spaceFxAmt, &masterFxAmt })
        {
            sl->setSliderStyle (juce::Slider::LinearBar);
            sl->setTooltip ("How much of the extra effect.");
            addChildComponent (*sl);
        }
        crushFxAmtAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, CbID::crushFxAmt, crushFxAmt);
        spaceFxAmtAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, CbID::spaceFxAmt, spaceFxAmt);
        masterFxAmtAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, CbID::masterFxAmt, masterFxAmt);
        for (auto* sl : { &crushFxAmt, &spaceFxAmt, &masterFxAmt })
        {
            sl->textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100)) + "% amount"; };
            sl->updateText();
        }
    }

    // ---- bottom bar
    styleButton (presetBtn, themeA());
    presetBtn.setTooltip ("Presets: slicing, feel, effects and steps. They never load audio.");
    presetBtn.onClick = [this] { openPresetMenu(); };
    addAndMakeVisible (presetBtn);
    filterBox.addItemList ({ "All", "Factory", "User" }, 1);
    filterBox.setSelectedId (1, juce::dontSendNotification);
    filterBox.getProperties().set ("accent", (juce::int64) themeA().getARGB());
    filterBox.setTooltip ("Show factory presets, your own, or both.");
    addAndMakeVisible (filterBox);
    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (1); };
    savePreset.setTooltip ("Save the settings and steps as a preset (no audio).");
    savePreset.onClick = [this] {
        auto* w = new juce::AlertWindow ("Save preset", "Name your preset. It saves the slicing, feel, effects and steps, not the loops.", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentPresetName);
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) {
            if (r == 1 && ! proc.saveUserPreset (w->getTextEditorContents ("name"))) showMessage ("Couldn't save that preset.");
            refreshPresetBox();
        }), true);
    };
    shareBtn.setTooltip ("Save the whole kit, loops included, as one .cbshare file you can send to someone. "
                         "They open it from the preset menu or by dropping it on ChopBloom.");
    shareBtn.onClick = [this] {
        auto* w = new juce::AlertWindow ("Share kit", "Saves your loops, slices, sequence and settings in one file in Music > ChopBloom Shared.",
                                         juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentPresetName);
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) {
            if (r != 1) return;
            juce::String problem;
            const auto f = proc.saveShareFile (w->getTextEditorContents ("name"), problem);
            if (f.existsAsFile()) { f.revealToUser(); showMessage ("Saved " + f.getFileName()); }
            else showMessage (problem);
        }), true);
    };
    undoBtn.setTooltip ("Undo the last sequence change (Cmd+Z).");
    undoBtn.onClick = [this] { if (proc.undo()) afterPatternChange(); };
    redoBtn.setTooltip ("Redo (Cmd+Shift+Z).");
    redoBtn.onClick = [this] { if (proc.redo()) afterPatternChange(); };
    clearAllBtn.setTooltip ("Remove every loop and reset the sequence.");
    clearAllBtn.onClick = [this] {
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Clear all?",
            "This removes every loop and resets the sequence. Your settings stay. Undo won't bring the loops back.",
            "Clear", "Cancel", this, juce::ModalCallbackFunction::create ([this] (int r) {
                if (r == 1) { closeLoopEditor(); proc.clearAll(); afterPatternChange(); }
            }));
    };
    for (auto* b : { &prevPreset, &nextPreset, &savePreset, &shareBtn }) { styleButton (*b, themeA()); addAndMakeVisible (*b); }
    for (auto* b : { &undoBtn, &redoBtn, &clearAllBtn }) { styleButton (*b, Pal::output); addAndMakeVisible (*b); }
    styleButton (colourBtn, themeB());
    colourBtn.setTooltip ("Change ChopBloom's colours. Saved for every ChopBloom.");
    colourBtn.onClick = [this] { colourPanel.setVisible (! colourPanel.isVisible()); colourPanel.toFront (true); };
    addAndMakeVisible (colourBtn);
    colourPanel.onChanged = [this] (const Theme& before) { applyTheme (before); };
    colourPanel.onClose = [this] { colourPanel.setVisible (false); };
    addChildComponent (colourPanel);
    message.setFont (font (12.5f, false));
    message.setColour (juce::Label::textColourId, Pal::width);
    message.setJustificationType (juce::Justification::centredLeft);
    message.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (message);

    // ---- 2.0: one screen
    auto menuBtn = [this] (juce::TextButton& b, const juce::String& tip) { styleButton (b, themeA()); b.setTooltip (tip); addChildComponent (b); };
    menuBtn (randomMenu, "Randomize options: only which loop each step uses, only which chop, and the Guide rhythm.");
    randomMenu.onClick = [this] { openRandomMenu(); };
    menuBtn (chopMenuBtn, "How this loop is chopped: at its hits, into a number of even chops, or every 1/16 to 4 bars.");
    chopMenuBtn.onClick = [this] { openChopMenu(); };
    menuBtn (waveMoreBtn, "Quantize, Freeze, Grid edit and slicing settings.");
    waveMoreBtn.onClick = [this] { openWaveMore(); };
    menuBtn (feelBtn, "Feel: Gate, Nudge, Chance, Tight, Random Pitch and Scale.");
    feelBtn.onClick = [this] { openFeel(); };
    menuBtn (seqMoreBtn, "Pattern filter, slide the beat, lock or unlock steps, remove empty steps.");
    seqMoreBtn.onClick = [this] { openSeqMore(); };
    menuBtn (keysBtn, "Which loop your keys and the pads play. Pick a loop so FL's piano roll always plays the same chops.");
    keysBtn.onClick = [this] { openKeysMenu(); };
    menuBtn (lenBtn, "How long this chop plays: to the next chop, a beat length, or to the end of the loop.");
    keyFxReset.setButtonText ("Reset");
    keyFxReset.setTooltip ("Put this chop's settings back to neutral.");
    keyFxReset.onClick = [this] { if (auto l = proc.getLoops()->loops[(size_t) padsLoop()]) { proc.setChopFx (padsLoop(), selectedChop, {}); refreshKeyFx(); pads.repaint(); } };
    keyRev.onClick = [this] {
        if (auto l = proc.getLoops()->loops[(size_t) padsLoop()])
        {
            auto f = l->chopFx[(size_t) selectedChop]; f.reverse = ! f.reverse;
            proc.setChopFx (padsLoop(), selectedChop, f); refreshKeyFx(); pads.repaint(); wave.repaint();
        }
    };
    lenBtn.onClick = [this] {
        juce::PopupMenu m;
        m.addSectionHeader ("CHOP LENGTH");
        m.addItem (200, "To the next chop");
        const std::pair<int, const char*> opts[] = { { 1, "1/16" }, { 2, "1/8" }, { 4, "1/4" }, { 8, "1/2" }, { 16, "1 bar" }, { 32, "2 bars" } };
        for (auto& [sixteenths, name] : opts) m.addItem (sixteenths, name);
        m.addItem (100, "To the end of the loop");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (lenBtn), [this] (int r) {
            auto l = proc.getLoops()->loops[(size_t) padsLoop()];
            if (r <= 0 || ! l) return;
            auto f = l->chopFx[(size_t) selectedChop];
            f.length = r == 200 ? 0 : r == 100 ? -1 : (int) std::round ((double) l->length() / juce::jmax (1, l->beats) * r / 4.0);
            proc.setChopFx (padsLoop(), selectedChop, f);
            refreshKeyFx(); pads.repaint(); wave.repaint();
        });
    };
    pads.onPad = [this] (int k, bool) { selectChop (k, true); };
    pads.loopToShow = [this] { return padsLoop(); };
    pads.onPadUp = [this] (int k) { if (proc.apvts.getRawParameterValue (CbID::cueHold)->load() > 0.5f) proc.padOff = cb::padFirstNote + k; };
    pads.setTooltip ("Each pad is a chop of the loop, in order, played by Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0. Click to hear it and edit it on the right.");
    wave.onChopClicked = [this] (int chop) { if (padsLoop() == proc.selectedSlot && chop < cb::numPads) selectChop (chop, false); };
    tabBtns[1].setButtonText ("Pads");
    colourBtn.setButtonText ("Theme");
    colourBtn.setTooltip ("Themes and colours.");
    holdBtn.onStateChange = [this] { holdBtn.setButtonText (holdBtn.getToggleState() ? "Hold" : "Trigger"); };
    keyBtn.setButtonText ("MATCH");

    refreshPresetBox();
    refreshRhythmBox();
    selectStep (0);
    showTab (0);
    refreshColours();
    setSize (ChopBloomEditor::baseW, ChopBloomEditor::baseH);
}

int EditorContent::padsLoop() const
{
    const int k = proc.keysLoop.load();
    return k >= 0 && k < cb::maxLoops ? k : juce::jlimit (0, cb::maxLoops - 1, proc.selectedSlot);
}

void EditorContent::selectChop (int chop, bool play)
{
    selectedChop = juce::jlimit (0, cb::numPads - 1, chop);
    pads.selected = selectedChop;
    if (play)
    {
        if (proc.melodyNote.load() >= 0) proc.melodyNote = cb::padFirstNote + selectedChop;
        proc.padOn = cb::padFirstNote + selectedChop; // played like its key, with its settings
    }
    wave.selectedCue = padsLoop() == proc.selectedSlot ? selectedChop : -1;
    refreshKeyFx();
    pads.repaint();
    wave.repaint();
}

void EditorContent::updateChopLabel()
{
    auto l = proc.getLoops()->loops[(size_t) juce::jlimit (0, 3, proc.selectedSlot)];
    juce::String t = "Chop: ";
    if (! l) t << "-";
    else if (l->chopEvery > 0)
    {
        const int e = l->chopEvery;
        t << (e == 16 ? juce::String ("1 bar") : e == 32 ? juce::String ("2 bars") : e == 64 ? juce::String ("4 bars") : "1/" + juce::String (16 / e));
    }
    else t << l->numSlices() << (l->edited ? " (edited)" : " at hits");
    chopMenuBtn.setButtonText (t);
    if (l) loopTitle.setText (juce::String (proc.selectedSlot + 1) + "   " + l->name, juce::dontSendNotification);
    else loopTitle.setText ("Click an empty orb to load a loop", juce::dontSendNotification);
    const int kl = proc.keysLoop.load();
    keysBtn.setButtonText (kl >= 0 && kl < cb::maxLoops ? "Keys play: loop " + juce::String (kl + 1) : juce::String ("Keys play: selected loop"));
}

void EditorContent::openChopMenu()
{
    const int slot = proc.selectedSlot;
    auto l = proc.getLoops()->loops[(size_t) slot];
    if (! l) return;
    juce::PopupMenu every, even, m;
    const std::pair<int, const char*> opts[] = { { 1, "1/16" }, { 2, "1/8" }, { 4, "1/4" }, { 8, "1/2" }, { 16, "1 bar" }, { 32, "2 bars" }, { 64, "4 bars" } };
    m.addSectionHeader ("CHOP EVERY");
    for (auto& [sixteenths, name] : opts) m.addItem (sixteenths, name, true, l->chopEvery == sixteenths);
    m.addSeparator();
    m.addItem (300, "At the hits (Auto)", true, l->chopEvery == 0 && ! l->edited);
    for (int n : { 4, 6, 8, 12, 16, 24, 32 }) even.addItem (400 + n, juce::String (n) + " chops");
    m.addSubMenu ("Even", even);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (chopMenuBtn), [this, slot] (int r) {
        if (r <= 0) return;
        if (r < 100) proc.chopEvery (slot, r / 4.0);
        else if (r == 300) { proc.resliceLoop (slot); }
        else if (r > 400)
        {
            auto l = proc.getLoops()->loops[(size_t) slot];
            if (! l) return;
            std::vector<int> starts;
            const int n = r - 400;
            for (int i = 0; i < n; ++i) starts.push_back (i == 0 ? 0 : cb::analysis::snapToZero (*l->original, (int) ((juce::int64) l->length() * i / n), 150));
            proc.setMarkers (slot, starts);
        }
        updateChopLabel(); wave.repaint(); pads.repaint(); stage.repaint();
    });
}

void EditorContent::openWaveMore()
{
    juce::PopupMenu m, mode;
    const bool q = proc.apvts.getRawParameterValue (CbID::quantize)->load() > 0.5f;
    const bool drum = proc.apvts.getRawParameterValue (CbID::sliceDrum)->load() > 0.5f;
    m.addItem (1, "Quantize (cuts snap to 1/8 beat)", true, q);
    m.addItem (2, "Freeze (the view stays still)", true, wave.frozen);
    m.addItem (3, "Grid edit (line up the beat grid, set BPM)", true, wave.gridEdit);
    m.addSeparator();
    m.addSectionHeader ("AUTO CHOPPING");
    const int cur = (int) proc.apvts.getRawParameterValue (CbID::sliceMode)->load();
    const char* modes[] = { "Hits (transient)", "Swells (loudness)" };
    for (int i = 0; i < 2; ++i) m.addItem (10 + i, modes[i], true, cur == i);
    m.addItem (12, "Tuned for drums", true, drum);
    const int sensPct = juce::roundToInt (proc.apvts.getRawParameterValue (CbID::sens)->load() * 100);
    juce::PopupMenu sm;
    for (int v : { 20, 40, 60, 80, 95 }) sm.addItem (100 + v, juce::String (v) + "%", true, std::abs (sensPct - v) < 3);
    m.addSubMenu ("Sensitivity (more = more chops)", sm);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (waveMoreBtn), [this] (int r) {
        auto setP = [this] (const char* id, float v) { if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
        if (r == 1) setP (CbID::quantize, proc.apvts.getRawParameterValue (CbID::quantize)->load() > 0.5f ? 0.0f : 1.0f);
        else if (r == 2) { wave.frozen = ! wave.frozen; wave.repaint(); }
        else if (r == 3) setGridEdit (! wave.gridEdit, true);
        else if (r == 10 || r == 11) { setP (CbID::sliceMode, (float) (r - 10)); }
        else if (r == 12) setP (CbID::sliceDrum, proc.apvts.getRawParameterValue (CbID::sliceDrum)->load() > 0.5f ? 0.0f : 1.0f);
        else if (r > 100) setP (CbID::sens, (r - 100) / 100.0f);
        if (r >= 10 && r != 2 && r != 3) proc.resliceLoop (proc.selectedSlot);
        updateChopLabel();
    });
}

void EditorContent::openRandomMenu()
{
    juce::PopupMenu m, guide;
    m.addItem (1, "Randomize everything");
    m.addItem (2, "Only which loop each step uses");
    m.addItem (3, "Only which chop each step uses");
    const int g = (int) proc.apvts.getRawParameterValue (CbID::guide)->load();
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (CbID::guide)))
        for (int i = 0; i < p->choices.size(); ++i) guide.addItem (50 + i, p->choices[i], true, g == i);
    m.addSeparator();
    m.addSubMenu ("Guide rhythm", guide);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (randomMenu), [this] (int r) {
        if (r == 1) proc.randomize (ChopBloomProcessor::rndAll);
        else if (r == 2) proc.randomize (ChopBloomProcessor::rndSamples);
        else if (r == 3) proc.randomize (ChopBloomProcessor::rndSlices);
        else if (r >= 50) { if (auto* p = proc.apvts.getParameter (CbID::guide)) p->setValueNotifyingHost (p->convertTo0to1 ((float) (r - 50))); return; }
        else return;
        afterPatternChange();
    });
}

void EditorContent::openSeqMore()
{
    juce::PopupMenu m, feel;
    const int cur = feelBox.getSelectedId();
    const char* names[] = { "All patterns", "Straight", "Dotted", "Triplet" };
    for (int i = 0; i < 4; ++i) feel.addItem (60 + i, names[i], true, cur == i + 1);
    m.addSubMenu ("Pattern list", feel);
    m.addSeparator();
    m.addItem (1, "Slide the beat left");
    m.addItem (2, "Slide the beat right");
    m.addItem (3, "Lock all steps");
    m.addItem (4, "Unlock all steps");
    m.addItem (5, "Remove empty steps");
    m.addItem (6, "Put steps in chop order");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (seqMoreBtn), [this] (int r) {
        const int len = patternLength (proc);
        if (r >= 60) { feelBox.setSelectedId (r - 59); return; }
        if (r == 1) { proc.shiftPattern (-1); selectStep ((strip.selected + len - 1) % len); }
        else if (r == 2) { proc.shiftPattern (1); selectStep ((strip.selected + 1) % len); }
        else if (r == 3) lockAll.triggerClick();
        else if (r == 4) unlockAll.triggerClick();
        else if (r == 5) { proc.removeEmptySteps(); selectStep (0); }
        else if (r == 6) proc.inOrder();
        else return;
        afterPatternChange();
    });
}

namespace
{
    // Feel: the groove knobs, in a pop-up so the main screen stays clean
    struct FeelPanel : public juce::Component
    {
        explicit FeelPanel (ChopBloomProcessor& p)
            : gate (p.apvts, CbID::gate, "Gate", themeB(), "How much of each step a chop may ring. Lower is choppier."),
              nudge (p.apvts, CbID::nudge, "Nudge", themeB(), "Pushes hits a little late at random for a looser feel."),
              chance (p.apvts, CbID::chance, "Chance", themeB(), "How likely each step is to play."),
              tight (p.apvts, CbID::tighten, "Tight", themeB(), "Skips the quiet bit at the start of each chop."),
              randPitch (p.apvts, CbID::randPitch, "Rnd Pitch", themeB(), "How often a hit jumps up or down.")
        {
            for (auto* k : { &gate, &nudge, &chance, &tight, &randPitch }) addAndMakeVisible (*k);
            styleButton (scale, themeA(), true);
            scale.setTooltip ("Random pitch stays in the song key.");
            scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, CbID::scaleLock, scale);
            addAndMakeVisible (scale);
            setSize (5 * 76 + 20, 128);
        }
        void paint (juce::Graphics& g) override { g.fillAll (stageColour()); }
        void resized() override
        {
            int x = 10;
            for (auto* k : { &gate, &nudge, &chance, &tight, &randPitch }) { k->setBounds (x, 8, 76, 88); x += 76; }
            scale.setBounds (getWidth() - 96, 100, 84, 22);
        }
        Knob gate, nudge, chance, tight, randPitch;
        juce::TextButton scale { "Scale" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> scaleAtt;
    };
}

void EditorContent::openFeel()
{
    juce::CallOutBox::launchAsynchronously (std::make_unique<FeelPanel> (proc), feelBtn.getScreenBounds(), nullptr);
}

void EditorContent::openKeysMenu()
{
    juce::PopupMenu m;
    const int kl = proc.keysLoop.load();
    m.addItem (5, "The selected loop", true, kl == 4);
    for (int i = 0; i < cb::maxLoops; ++i) m.addItem (1 + i, "Loop " + juce::String (i + 1), proc.getLoops()->loops[(size_t) i] != nullptr, kl == i);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (keysBtn), [this] (int r) {
        if (r <= 0) return;
        proc.keysLoop = r == 5 ? 4 : r - 1;
        updateChopLabel(); refreshKeyFx(); pads.repaint(); wave.repaint();
    });
}

void EditorContent::assignSlice (int loop, int slice)
{
    const int note = keys.assignNote;
    if (note < 0) return;
    const int zoneLoop = note >= 60 ? (note - 60) / cb::zoneKeys : 2 + (note - 48) / cb::zoneKeys;
    if (zoneLoop != loop)
    {
        showMessage ("Key " + KeyboardView::macKey (note) + " belongs to sample " + juce::String (zoneLoop + 1)
                     + ". Pick a slice from sample " + juce::String (zoneLoop + 1) + ".");
        return;
    }
    proc.setKeySlice (loop, note - cb::zoneStart[loop], slice);
    proc.audition (loop, slice);
    showMessage ("Slice " + juce::String (slice + 1) + " of sample " + juce::String (loop + 1) + " is now on "
                 + KeyboardView::macKey (note) + ".");
    keys.assignNote = -1;
    keys.onAssignChanged (-1);
    keys.repaint();
}

void EditorContent::refreshColours()
{
    const auto bg = backgroundColour(), st = stageColour(), ctl = controlColour(), a = themeA();
    if (auto* lf = dynamic_cast<LookAndFeel*> (&getLookAndFeel())) lf->applyTheme();
    // knobs in the top bar sit on the background
    for (auto* k : { &pitchKnob, &volume }) k->getProperties().set ("onBackground", true);
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        if (auto* s = dynamic_cast<juce::Slider*> (&c))
        {
            if (s->getSliderStyle() == juce::Slider::LinearBar)
            {
                s->setColour (juce::Slider::trackColourId, a.withAlpha (0.45f));
                s->setColour (juce::Slider::backgroundColourId, ctl);
                s->setColour (juce::Slider::textBoxTextColourId, inkOn (ctl));
                s->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
                s->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            }
            else
            {
                const bool onBg = s->getParentComponent() && (bool) s->getParentComponent()->getProperties()["onBackground"];
                s->setColour (juce::Slider::textBoxTextColourId, inkOn (onBg ? bg : st));
            }
        }
        for (auto* child : c.getChildren()) walk (*child);
    };
    walk (*this);
    songKey.setColour (juce::Label::textColourId, inkOn (bg));
    keyHint.setColour (juce::Label::textColourId, dimOn (bg));
    loopTitle.setColour (juce::Label::textColourId, inkOn (st));
    message.setColour (juce::Label::textColourId, inkOn (st));
    hostTempo.setColour (juce::Label::textColourId, inkOn (ctl));
    hostTempo.setColour (juce::Label::backgroundColourId, ctl);
    hostTempo.setColour (juce::Label::outlineColourId, inkOn (ctl).withAlpha (0.10f));
    panel.refreshColours();
    sendLookAndFeelChange();
    repaint();
}

void EditorContent::applyTheme (const Theme& before)
{
    // buttons, boxes and knobs keep their accent as a property: swap the old theme colours for the new ones
    const auto& now = Theme::current();
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        auto& props = c.getProperties();
        if (props.contains ("accent"))
        {
            const auto argb = (juce::uint32) (juce::int64) props["accent"];
            for (int i : { (int) Theme::accentA, (int) Theme::accentB })
                if (argb == before.c[i].getARGB()) props.set ("accent", (juce::int64) now.c[i].getARGB());
        }
        for (auto* child : c.getChildren()) walk (*child);
    };
    walk (*this);
    refreshColours();
    for (auto* child : getChildren()) child->repaint();
}

void EditorContent::updateTempoDisplay()
{
    const bool synced = proc.isSynced();
    const double host = proc.hostBpm.load();
    if (synced == shownSynced && std::abs (host - shownHostBpm) < 0.05) return;
    shownSynced = synced;
    shownHostBpm = host;
    tempo.setVisible (! synced);
    hostTempo.setVisible (synced);
    juce::String t (host, std::abs (host - std::round (host)) < 0.05 ? 0 : 1);
    hostTempo.setText (t + " BPM  " + juce::String::fromUTF8 ("\xc2\xb7") + "  Host", juce::dontSendNotification);
    syncBtn.setVisible (proc.inHost());
    stage.repaint();
}

void EditorContent::afterPatternChange()
{
    refreshRhythmBox();
    // a length made by deleting steps shows as its own count
    const auto custom = proc.getPattern().length;
    if (custom > 0) lengthBox.setText (juce::String (custom) + (custom == 1 ? " step" : " steps"), juce::dontSendNotification);
    else lengthBox.setSelectedId ((int) proc.apvts.getRawParameterValue (CbID::length)->load() + 1, juce::dontSendNotification);
    panel.refresh();
    refreshKeyFx();
    strip.repaint();
    stage.repaint();
    wave.repaint();
    keys.repaint();
}

void EditorContent::showMessage (const juce::String& m)
{
    message.setText (m, juce::dontSendNotification);
    message.toFront (false);
    messageTicks = 150;
}

void EditorContent::showTab (int t)
{
    tab = juce::jlimit (0, 2, t);
    for (int i = 0; i < 3; ++i) tabBtns[i].setToggleState (i == tab, juce::dontSendNotification);
    updateVisibility();
    repaint();
}

void EditorContent::updateVisibility()
{
    // ChopBloom 2.0: one screen. Hide everything, then show the top bar, orbs, waveform, the tab's controls and the footer.
    const bool colourWasOpen = colourPanel.isVisible();
    for (auto* child : getChildren()) child->setVisible (false);
    const bool seq = tab == 0, padsTab = tab == 1, fx = tab == 2, grid = wave.gridEdit;
    for (juce::Component* c : { (juce::Component*) &dragHandle, (juce::Component*) &dragMenu, (juce::Component*) &playBtn,
                                (juce::Component*) &randomBtn, (juce::Component*) &randomMenu, (juce::Component*) &keyBox,
                                (juce::Component*) &keyBtn, (juce::Component*) &songKey, (juce::Component*) &pitchKnob,
                                (juce::Component*) &volume, (juce::Component*) &stage, (juce::Component*) &wave,
                                (juce::Component*) &loopTitle, (juce::Component*) &loopMenuBtn, (juce::Component*) &zoomInBtn,
                                (juce::Component*) &zoomOutBtn, (juce::Component*) &fitBtn, (juce::Component*) &tabBtns[0],
                                (juce::Component*) &tabBtns[1], (juce::Component*) &tabBtns[2], (juce::Component*) &prevPreset,
                                (juce::Component*) &presetBtn, (juce::Component*) &nextPreset, (juce::Component*) &filterBox,
                                (juce::Component*) &savePreset, (juce::Component*) &shareBtn, (juce::Component*) &undoBtn,
                                (juce::Component*) &redoBtn, (juce::Component*) &colourBtn, (juce::Component*) &clearAllBtn,
                                (juce::Component*) &message })
        c->setVisible (true);
    // waveform header: the chop tools, or the grid tools while editing the grid
    chopMenuBtn.setVisible (! grid);
    waveMoreBtn.setVisible (! grid);
    for (juce::Component* c : { (juce::Component*) &bpmDown, (juce::Component*) &bpmLabel, (juce::Component*) &bpmUp,
                                (juce::Component*) &halfBtn, (juce::Component*) &x2Btn, (juce::Component*) &metroBtn,
                                (juce::Component*) &gridSave, (juce::Component*) &gridCancel })
        c->setVisible (grid);
    // Sequence tab
    for (juce::Component* c : { (juce::Component*) &prevRhythm, (juce::Component*) &nextRhythm, (juce::Component*) &sparkle,
                                (juce::Component*) &rndClear, (juce::Component*) &rhythmBox, (juce::Component*) &lengthBox,
                                (juce::Component*) &strip, (juce::Component*) &panel, (juce::Component*) &feelBtn,
                                (juce::Component*) &seqMoreBtn })
        c->setVisible (seq);
    // Pads tab
    for (juce::Component* c : { (juce::Component*) &pads, (juce::Component*) &keysBtn, (juce::Component*) &holdBtn,
                                (juce::Component*) &monoBtn, (juce::Component*) &velBtn, (juce::Component*) &melodyBtn,
                                (juce::Component*) &keyFxLabel, (juce::Component*) &keyVol, (juce::Component*) &keyPitch,
                                (juce::Component*) &keyAtk, (juce::Component*) &keyRel, (juce::Component*) &keyFilt,
                                (juce::Component*) &keyRev, (juce::Component*) &lenBtn, (juce::Component*) &keyFxReset })
        c->setVisible (padsTab);
    // Effects tab
    for (juce::Component* c : { (juce::Component*) &swing, (juce::Component*) &bits, (juce::Component*) &rate, (juce::Component*) &tone,
                                (juce::Component*) &crushLevel, (juce::Component*) &feedback, (juce::Component*) &verb,
                                (juce::Component*) &spaceLevel, (juce::Component*) &timeBox, (juce::Component*) &crushFxBox,
                                (juce::Component*) &spaceFxBox, (juce::Component*) &masterFxBox, (juce::Component*) &crushFxAmt,
                                (juce::Component*) &spaceFxAmt, (juce::Component*) &masterFxAmt })
        c->setVisible (fx);
    melodyBtn.setButtonText ("Keyboard");
    melodyBtn.setToggleState (proc.melodyNote.load() >= 0, juce::dontSendNotification);
    colourPanel.setVisible (colourWasOpen);
    shownSynced = ! proc.isSynced(); // tempo box or host tempo, whichever applies
    updateTempoDisplay();
    if (padsTab) refreshKeyFx();
    updateChopLabel();
}

void EditorContent::openLoopEditor (int slot)
{
    // 2.0: the waveform is always on screen; opening a loop just selects it
    if (! proc.getLoops()->loops[(size_t) juce::jlimit (0, 3, slot)]) return;
    selectSlot (slot);
}

void EditorContent::closeLoopEditor() {}

void EditorContent::refreshEditorHeader()
{
    const auto& l = proc.getLoops()->loops[(size_t) proc.selectedSlot];
    if (! l) { loopTitle.setText ("Loop " + juce::String (proc.selectedSlot + 1) + "  ·  empty: click its orb or drop a file", juce::dontSendNotification); return; }
    static const juce::String dot = juce::String::fromUTF8 ("  \xc2\xb7  ");
    juce::String t;
    t << "Loop " << (proc.selectedSlot + 1) << dot << l->name << dot << juce::roundToInt (l->bpm);
    const double target = proc.targetBpm();
    if (l->stretch && std::abs (l->bpm - target) > 0.5) t << juce::String::fromUTF8 ("\xe2\x86\x92") << juce::roundToInt (target);
    if (l->clamped) t << "!";
    t << " BPM" << dot << cb::analysis::keyName (l->effectiveKey(), l->effectiveMinor());
    const int shift = juce::roundToInt (l->totalShift() + proc.globalShift());
    if (shift != 0) t << "  " << (shift > 0 ? "+" : juce::String::fromUTF8 ("\xe2\x88\x92")) << std::abs (shift);
    if (l->edited) t << dot << "Edited";
    loopTitle.setText (t, juce::dontSendNotification);
    loopTitle.setTooltip ("Drag markers to move them, double-click to add or remove one, click a slice to put it on the selected step."
                          + juce::String (l->clamped ? "\nTempo change limited to 2x; the tempos are far apart." : ""));
}

void EditorContent::refreshRhythmBox()
{
    if (proc.currentRhythm >= 0) rhythmBox.setSelectedId (proc.currentRhythm + 1, juce::dontSendNotification);
    else rhythmBox.setSelectedId (0, juce::dontSendNotification);
    lastRhythm = proc.currentRhythm;
}

void EditorContent::refreshPresetBox()
{
    userPresets = proc.getUserPresets();
    shownPreset = proc.currentPresetName;
    presetBtn.setButtonText (shownPreset);
}

void EditorContent::openPresetMenu()
{
    const int filter = filterBox.getSelectedId();
    userPresets = proc.getUserPresets();
    shareFiles.clear();
    for (const auto& f : ChopBloomProcessor::getShareFolder().findChildFiles (juce::File::findFiles, false, "*.cbshare")) shareFiles.add (f);
    juce::PopupMenu m;
    if (filter != 3)
    {
        m.addSectionHeader ("FACTORY");
        const auto& fp = cb::factoryPresets();
        juce::StringArray cats;
        for (const auto& f : fp) cats.addIfNotAlreadyThere (f.category);
        for (const auto& cat : cats)
        {
            juce::PopupMenu sub;
            for (int i = 0; i < (int) fp.size(); ++i)
                if (juce::String (fp[(size_t) i].category) == cat) sub.addItem (i + 1, fp[(size_t) i].name, true, proc.getCurrentProgram() == i && userIndex < 0);
            m.addSubMenu (cat, sub);
        }
    }
    if (filter != 2)
    {
        m.addSectionHeader ("USER");
        if (userPresets.isEmpty()) m.addItem (-1, "(none yet: press Save)", false);
        for (int i = 0; i < userPresets.size(); ++i) m.addItem (1001 + i, userPresets[i].getFileNameWithoutExtension(), true, userIndex == i);
    }
    m.addSeparator();
    juce::PopupMenu shared;
    for (int i = 0; i < shareFiles.size(); ++i) shared.addItem (5001 + i, shareFiles[i].getFileNameWithoutExtension());
    shared.addItem (5000, "Open share file...");
    m.addSubMenu ("Shared kits (with audio)", shared);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetBtn), [this] (int r) {
        if (r >= 1 && r <= cb::numFactoryPresets()) { userIndex = -1; proc.applyFactoryPreset (r - 1); }
        else if (r > 1000 && r - 1001 < userPresets.size()) { userIndex = r - 1001; proc.loadUserPreset (userPresets[userIndex]); }
        else if (r > 5000 && r - 5001 < shareFiles.size()) loadShare (shareFiles[r - 5001]);
        else if (r == 5000)
        {
            auto chooser = std::make_shared<juce::FileChooser> ("Open a ChopBloom kit", ChopBloomProcessor::getShareFolder(), "*.cbshare");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this, chooser] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) loadShare (fc.getResult()); });
            return;
        }
        else return;
        selectStep (0);
        afterPatternChange();
    });
}

bool EditorContent::loadShare (const juce::File& f)
{
    closeLoopEditor();
    if (! proc.loadShareFile (f)) { showMessage ("That isn't a ChopBloom share file."); return false; }
    userIndex = -1;
    showMessage ("Opened " + f.getFileName());
    selectStep (0);
    afterPatternChange();
    return true;
}

void EditorContent::stepPreset (int delta)
{
    const int filter = filterBox.getSelectedId();
    userPresets = proc.getUserPresets();
    if (filter == 3 || (filter == 1 && userIndex >= 0))
    {
        if (! userPresets.isEmpty())
        {
            userIndex = ((userIndex < 0 ? 0 : userIndex + delta) % userPresets.size() + userPresets.size()) % userPresets.size();
            proc.loadUserPreset (userPresets[userIndex]);
        }
    }
    else
    {
        const int n = cb::numFactoryPresets();
        userIndex = -1;
        proc.applyFactoryPreset (((proc.getCurrentProgram() + delta) % n + n) % n);
    }
    selectStep (0);
    afterPatternChange();
}

void EditorContent::selectSlot (int slot)
{
    const bool changed = slot != proc.selectedSlot;
    proc.selectedSlot = slot;
    proc.padLoop = slot;
    wave.highlightSlice = -1;
    if (changed) { wave.zoomFit(); if (wave.gridEdit) setGridEdit (false, true); }
    refreshEditorHeader();
    updateChopLabel();
    refreshKeyFx();
    pads.repaint();
    wave.repaint();
    stage.repaint();
}

void EditorContent::selectStep (int i)
{
    strip.selected = i;
    stage.selectedStep = i;
    panel.setStepIndex (i);
    const auto st = proc.getPattern().steps[(size_t) i];
    if (proc.getLoops()->loops[(size_t) st.loop] && st.loop != proc.selectedSlot) selectSlot (st.loop);
    wave.highlightSlice = st.loop == proc.selectedSlot ? st.slice : -1;
    wave.highlightStep = i;
    strip.repaint();
    wave.repaint();
    stage.repaint();
}

void EditorContent::chooseFileFor (int slot)
{
    auto chooser = std::make_shared<juce::FileChooser> ("Load a sample", juce::File(), proc.formats.getWildcardForAllFormats());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this, slot, chooser] (const juce::FileChooser& fc) {
                              if (fc.getResult().existsAsFile()) loadInto (slot, fc.getResult());
                          });
}

void EditorContent::setSimple (bool on)
{
    juce::ignoreUnused (on);
    on = false; // 2.0: one screen
    proc.simpleView = on;
    proc.simplePadsOn = on;
    proc.padLoop = proc.selectedSlot;
    if (! on) { proc.stopSource(); if (wave.gridEdit) setGridEdit (false, true); }
    if (on) for (int i = 0; i < cb::maxLoops; ++i) proc.ensureCues (i);
    if (on && loopEditor) closeLoopEditor();
    if (on && keys.selectedNote < 0) keys.selectedNote = cb::zoneStart[juce::jlimit (0, 3, proc.selectedSlot)] + pads.selected;
    wave.zoomFit();
    resized();
    updateVisibility();
    repaint();
}

std::vector<int> EditorContent::pickedPads() const
{
    std::vector<int> out;
    for (int k = 0; k < cb::numCues; ++k) if (pads.picked[(size_t) k] || k == pads.selected) out.push_back (k);
    return out;
}

void EditorContent::cuePadsChanged()
{
    refreshKeyFx();
    pads.repaint();
    wave.repaint();
    overview.repaint();
}

void EditorContent::setGridEdit (bool on, bool keep)
{
    auto l = proc.getLoops()->loops[(size_t) juce::jlimit (0, 3, proc.selectedSlot)];
    if (on && l) { gridBackupOffset = l->gridOffset; gridBackupBpm = l->bpm; }
    if (! on && ! keep && l) proc.setGrid (proc.selectedSlot, gridBackupOffset, gridBackupBpm);
    if (! on) { proc.metronomeOn = false; metroBtn.setToggleState (false, juce::dontSendNotification); }
    wave.gridEdit = on && l != nullptr;
    gridBtn.setToggleState (wave.gridEdit, juce::dontSendNotification);
    updateVisibility();
    wave.repaint();
}

void EditorContent::selectPad (int k, bool shift)
{
    const int slot = juce::jlimit (0, cb::maxLoops - 1, proc.selectedSlot);
    auto l = proc.getLoops()->loops[(size_t) slot];
    if (shift) pads.picked[(size_t) k] = ! pads.picked[(size_t) k];
    else pads.picked = {};
    pads.selected = k;
    wave.selectedCue = k;
    if (l && ! shift)
    {
        auto cue = l->cues[(size_t) k];
        if (cue.start < 0)
        {
            // an empty pad: set a cue where the playhead is, like Serato
            cue = {};
            cue.start = proc.apvts.getRawParameterValue (CbID::quantize)->load() > 0.5f ? proc.snapToGrid (slot, wave.playhead) : wave.playhead;
            proc.setCue (slot, k, cue);
        }
        else if (! wave.frozen)
            proc.padOn = cb::padFirstNote + k; // play it like its key
        // jump the view to the cue
        if (wave.isZoomed()) wave.setViewCentre ((double) cue.start / juce::jmax (1, l->length()));
    }
    if (proc.melodyNote.load() >= 0) proc.melodyNote = cb::padFirstNote + k;
    cuePadsChanged();
}

void EditorContent::layoutSimple()
{
    trackInfo.setBounds (472, 14, 500, 40);
    stage.setBounds (20, 72, 330, 330);
    overview.setBounds (360, 72, 800, 26);
    wave.setBounds (360, 102, 800, 268);
    srcPlayBtn.setBounds (360, 374, 70, 26);
    timeLabel.setBounds (434, 374, 90, 26);
    bpmDown.setBounds (530, 374, 26, 26);
    bpmLabel.setBounds (558, 374, 90, 26);
    bpmUp.setBounds (650, 374, 26, 26);
    halfBtn.setBounds (680, 374, 34, 26);
    x2Btn.setBounds (716, 374, 34, 26);
    metroBtn.setBounds (754, 374, 72, 26);
    gridSave.setBounds (830, 374, 46, 26);
    gridCancel.setBounds (880, 374, 46, 26);
    freezeBtn.setBounds (932, 374, 62, 26);
    gridBtn.setBounds (998, 374, 56, 26);
    zoomOutBtn.setBounds (1058, 374, 30, 26);
    zoomInBtn.setBounds (1092, 374, 30, 26);
    fitBtn.setBounds (1126, 374, 34, 26);
    holdBtn.setBounds (20, 410, 76, 28);
    monoBtn.setBounds (100, 410, 62, 28);
    velBtn.setBounds (166, 410, 80, 28);
    quantBtn.setBounds (250, 410, 84, 28);
    melodyBtn.setBounds (338, 410, 86, 28);
    pntBtn.setBounds (428, 410, 112, 28);
    autoModeBox.setBounds (780, 410, 130, 28);
    autoBtn.setBounds (914, 410, 84, 28);
    selAllBtn.setBounds (1002, 410, 86, 28);
    pads.setBounds (32, 456, 712, 194);
    keyFxLabel.setBounds (756, 452, 392, 22);
    { int y = 478; for (auto* sl : { &keyVol, &keyPitch, &keyAtk, &keyRel, &keyFilt }) { sl->setBounds (756, y, 392, 24); y += 28; } }
    keyRev.setBounds (756, 622, 94, 26);
    lenBtn.setBounds (854, 622, 94, 26);
    favBtn.setBounds (952, 622, 94, 26);
    delBtn.setBounds (1050, 622, 98, 26);
    viewBtn.setBounds (776, 676, 66, 32);
}

bool EditorContent::keyFxSelected (int& slot, int& key) const
{
    if (proc.simpleView)
    {
        // Simple view: the selected orb's selected pad
        slot = juce::jlimit (0, cb::maxLoops - 1, proc.selectedSlot);
        key = 0;
        return proc.getLoops()->loops[(size_t) slot] != nullptr;
    }
    const int note = keys.selectedNote;
    if (note < 0 || proc.keyLayout() != cb::layoutZones) return false;
    for (int i = 0; i < cb::maxLoops; ++i)
    {
        const int k = note - cb::zoneStart[i];
        if (k >= 0 && k < cb::zoneKeys) { slot = i; key = k; return proc.getLoops()->loops[(size_t) i] != nullptr; }
    }
    return false;
}

void EditorContent::refreshKeyFx()
{
    const int slot = padsLoop();
    auto l = proc.getLoops()->loops[(size_t) slot];
    const bool show = tab == 1 && l != nullptr;
    for (juce::Component* comp : { (juce::Component*) &keyFxLabel, (juce::Component*) &keyVol, (juce::Component*) &keyPitch,
                                   (juce::Component*) &keyAtk, (juce::Component*) &keyRel, (juce::Component*) &keyFilt,
                                   (juce::Component*) &keyRev, (juce::Component*) &lenBtn, (juce::Component*) &keyFxReset })
        comp->setVisible (show);
    if (! show) return;
    const bool exists = selectedChop < l->numSlices();
    const auto& f = l->chopFx[(size_t) selectedChop];
    keyFxLabel.setText ("CHOP " + juce::String (selectedChop + 1) + "   KEY " + KeyboardView::macKey (cb::padFirstNote + selectedChop)
                        + "   LOOP " + juce::String (slot + 1) + (exists ? juce::String() : juce::String ("   (no chop here)")), juce::dontSendNotification);
    keyFxLabel.setColour (juce::Label::textColourId, inkOn (stageColour()));
    keyVol.setValue (f.gainDb, juce::dontSendNotification);
    keyPitch.setValue (f.pitch, juce::dontSendNotification);
    keyAtk.setValue (juce::roundToInt (f.attack * 100), juce::dontSendNotification);
    keyRel.setValue (juce::roundToInt (f.release * 100), juce::dontSendNotification);
    keyFilt.setValue (juce::roundToInt (f.filter * 100), juce::dontSendNotification);
    keyRev.setToggleState (f.reverse, juce::dontSendNotification);
    juce::String len = "Length: next chop";
    if (f.length < 0) len = "Length: to end";
    else if (f.length > 0)
    {
        const double beats = f.length / ((double) l->length() / juce::jmax (1, l->beats));
        const int sixteenths = juce::roundToInt (beats * 4.0);
        len = "Length: " + (sixteenths == 16 ? juce::String ("1 bar") : sixteenths == 32 ? juce::String ("2 bars") : "1/" + juce::String (16 / juce::jmax (1, sixteenths)));
    }
    lenBtn.setButtonText (len);
    for (auto* sl : { &keyVol, &keyPitch, &keyAtk, &keyRel, &keyFilt }) sl->setEnabled (exists);
}

void EditorContent::commitKeyFx()
{
    const int slot = padsLoop();
    auto l = proc.getLoops()->loops[(size_t) slot];
    if (! l) return;
    auto f = l->chopFx[(size_t) selectedChop];
    f.gainDb = (float) keyVol.getValue();
    f.pitch = (int) keyPitch.getValue();
    f.attack = (float) keyAtk.getValue() / 100.0f;
    f.release = (float) keyRel.getValue() / 100.0f;
    f.filter = (float) keyFilt.getValue() / 100.0f;
    proc.setChopFx (slot, selectedChop, f, "chop" + juce::String (selectedChop));
    pads.repaint();
}

void EditorContent::fillRhythms()
{
    // filtered by feel, listed from fewest hits to most
    const int feel = feelBox.getSelectedId() - 2; // -1 = all
    std::vector<std::pair<int, int>> list;
    for (int i = 0; i < cb::numRhythms; ++i)
    {
        if (feel >= 0 && cb::rhythms[i].feel != feel) continue;
        int hits = 0;
        for (const char* p = cb::rhythms[i].steps; *p; ++p) if (*p != '.') hits += (*p >= '2' && *p <= '4') ? *p - '0' : 1;
        list.push_back ({ hits, i });
    }
    std::stable_sort (list.begin(), list.end());
    rhythmBox.clear (juce::dontSendNotification);
    for (auto& [hits, i] : list) rhythmBox.addItem (juce::String (cb::rhythms[i].name) + "  (" + juce::String (hits) + ")", i + 1);
    rhythmBox.setSelectedId (proc.currentRhythm + 1, juce::dontSendNotification);
}

void EditorContent::stepRhythm (int dir)
{
    const int n = rhythmBox.getNumItems();
    if (n == 0) return;
    int at = -1;
    for (int k = 0; k < n; ++k) if (rhythmBox.getItemId (k) == proc.currentRhythm + 1) at = k;
    at = at < 0 ? (dir > 0 ? 0 : n - 1) : (at + dir + n) % n;
    proc.applyRhythm (rhythmBox.getItemId (at) - 1);
    afterPatternChange();
}

void EditorContent::openSlotMenu (int slot, juce::Component* target)
{
    const auto l = proc.getLoops()->loops[(size_t) slot];
    juce::PopupMenu m;
    m.addSectionHeader ("LOOP " + juce::String (slot + 1));
    m.addItem (1, l ? "Replace audio..." : "Load audio...");
    if (l)
    {
        m.addItem (3, "Show in the waveform", slot != proc.selectedSlot);
        juce::PopupMenu vol;
        for (int i = 0; i < 9; ++i)
        {
            const float db = 6.0f - 3.0f * i;
            vol.addItem (500 + i, (db > 0 ? "+" : "") + juce::String ((int) db) + " dB", true, std::abs (l->volumeDb - db) < 0.1f);
        }
        m.addSubMenu ("Volume: " + juce::String (l->volumeDb, 0) + " dB", vol);
        m.addSeparator();
        m.addItem (20, "Solo (only this loop plays in the beat)", true, l->solo);
        m.addItem (21, "Mute (this loop is silent in the beat)", true, l->mute);
        m.addSeparator();
        m.addItem (10, "Stretch to song tempo", true, l->stretch);
        m.addItem (11, "Set loop tempo... (now " + juce::String (l->bpm, 1) + " BPM)");
        m.addItem (12, "Double loop tempo");
        m.addItem (13, "Half loop tempo");
        juce::PopupMenu keyMenu;
        keyMenu.addItem (300, "Auto (detected: " + cb::analysis::keyName (l->key, l->minor) + ")", true, l->keyOverride < 0);
        keyMenu.addSeparator();
        for (int k = 0; k < 24; ++k) keyMenu.addItem (400 + k, cb::analysis::keyName (k % 12, k >= 12), true, l->keyOverride == k);
        m.addSubMenu ("Key: " + cb::analysis::keyName (l->effectiveKey(), l->effectiveMinor()), keyMenu);
        m.addItem (14, "Shift up 1 semitone", l->userShift < 12);
        m.addItem (15, "Shift down 1 semitone", l->userShift > -12);
        m.addItem (16, "Reset my shift", l->userShift != 0);
        m.addItem (17, "Re-slice this loop (undo marker edits)", l->edited);
    }
    m.addSeparator();
    m.addItem (2, "Clear", l != nullptr);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [this, slot, l] (int r) {
        if (r == 1) chooseFileFor (slot);
        else if (r == 2) { if (loopEditor && slot == proc.selectedSlot) closeLoopEditor(); proc.clearSlot (slot); }
        else if (r == 3) openLoopEditor (slot);
        else if (r == 20 && l) proc.setSolo (slot, ! l->solo);
        else if (r == 21 && l) proc.setMute (slot, ! l->mute);
        else if (r == 10 && l) proc.setStretch (slot, ! l->stretch);
        else if (r == 11 && l)
        {
            auto* w = new juce::AlertWindow ("Loop tempo", "The tempo this loop was recorded at. ChopBloom stretches it from this to the song tempo.",
                                             juce::MessageBoxIconType::NoIcon);
            w->addTextEditor ("bpm", juce::String (l->bpm, 1));
            w->addButton ("Set", 1, juce::KeyPress (juce::KeyPress::returnKey));
            w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w, slot] (int res) {
                const double v = w->getTextEditorContents ("bpm").getDoubleValue();
                if (res == 1 && v >= 40 && v <= 300) proc.setLoopBpm (slot, v);
                else if (res == 1) showMessage ("Enter a tempo from 40 to 300 BPM.");
            }), true);
        }
        else if (r == 12 && l) proc.setLoopBpm (slot, l->bpm * 2);
        else if (r == 13 && l) proc.setLoopBpm (slot, l->bpm / 2);
        else if (r == 14 && l) proc.setUserShift (slot, l->userShift + 1);
        else if (r == 15 && l) proc.setUserShift (slot, l->userShift - 1);
        else if (r == 16) proc.setUserShift (slot, 0);
        else if (r == 17) proc.resliceLoop (slot);
        else if (r == 300) proc.setKeyOverride (slot, -1);
        else if (r >= 400 && r < 424) proc.setKeyOverride (slot, r - 400);
        else if (r >= 500 && r < 509) { proc.setLoopVolume (slot, 6.0f - 3.0f * (r - 500)); stage.repaint(); }
    });
}

void EditorContent::loadInto (int slot, const juce::File& f)
{
    const auto problem = proc.loadFile (slot, f);
    if (problem.isNotEmpty()) showMessage (problem);
    selectSlot (slot);
}

int EditorContent::slotAt (juce::Point<int> p) const
{
    if (loopEditor) return proc.selectedSlot;
    const auto local = (p - stage.getPosition()).toFloat();
    int best = proc.selectedSlot;
    float bestD = 1e9f;
    if (stage.getLocalBounds().toFloat().contains (local))
        for (int i = 0; i < cb::maxLoops; ++i)
            if (const float d = local.getDistanceFrom (stage.orbCentre (i)); d < bestD) { bestD = d; best = i; }
    return best;
}

bool EditorContent::keyPressed (const juce::KeyPress& k)
{
    const bool cmd = k.getModifiers().isCommandDown();
    if (cmd && k.getKeyCode() == 'Z' && k.getModifiers().isShiftDown()) { if (proc.redo()) afterPatternChange(); return true; }
    if (cmd && k.getKeyCode() == 'Z') { if (proc.undo()) afterPatternChange(); return true; }
    if (k == juce::KeyPress::escapeKey && loopEditor) { closeLoopEditor(); return true; }
    if ((k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) && tab == 0 && ! loopEditor)
    {
        proc.deleteStep (strip.selected);
        selectStep (juce::jmin (strip.selected, patternLength (proc) - 1));
        afterPatternChange();
        return true;
    }
    return false;
}

void EditorContent::tick()
{
    const int step = proc.uiStep.load();
    if (step != lastStep) { lastStep = step; strip.playing = step; stage.playing = step; strip.repaint(); stage.repaint(); }
    const float pos = proc.uiPos.load();
    if (std::abs (pos - lastPos) > 0.0005f) { lastPos = pos; wave.repaint(); }
    if (tab == 1) pads.repaint();
    const int note = proc.uiNote.load();
    if (note != lastNote) { lastNote = note; keys.litNote = note; keys.repaint(); }
    const int v = proc.patternVersion.load();
    if (v != lastPatternVersion) { lastPatternVersion = v; strip.repaint(); stage.repaint(); panel.refresh(); }
    if (proc.currentRhythm != lastRhythm) refreshRhythmBox();
    if (proc.keyLayout() != lastLayout)
    {
        lastLayout = proc.keyLayout();
        keys.assignNote = -1;
        keys.onAssignChanged (-1);
        updateVisibility();
        keys.repaint();
        panel.refresh();
    }
    const auto loops = proc.getLoops();
    if (loops.get() != lastLoops)
    {
        lastLoops = loops.get();
        panel.refresh();
        refreshEditorHeader();
        updateChopLabel();
        refreshKeyFx();
        pads.repaint();
        const auto st = proc.getPattern().steps[(size_t) strip.selected];
        wave.highlightSlice = st.loop == proc.selectedSlot ? st.slice : -1;
        wave.highlightStep = strip.selected;
        wave.repaint(); stage.repaint(); strip.repaint(); keys.repaint();
    }
    const auto lo = proc.heldLow.load(), hi = proc.heldHigh.load();
    if (lo != lastHeldLo || hi != lastHeldHi)
    {
        lastHeldLo = lo; lastHeldHi = hi;
        keys.repaint();
        stage.repaint();
        wave.repaint();
        pads.repaint();
    }
    updateTempoDisplay();
    undoBtn.setEnabled (proc.canUndo());
    redoBtn.setEnabled (proc.canRedo());
    if (proc.currentPresetName != shownPreset) refreshPresetBox();
    const auto k = proc.songKey();
    if (k != shownKey) { shownKey = k; songKey.setText (k, juce::dontSendNotification); refreshEditorHeader(); }
    if (proc.sliceNoticeVersion.load() != lastNotice) { lastNotice = proc.sliceNoticeVersion.load(); showMessage (proc.sliceNotice); }
    if (std::abs (proc.targetBpm() - lastTarget) > 0.5) { lastTarget = proc.targetBpm(); refreshEditorHeader(); }
    if (messageTicks > 0 && --messageTicks == 0) message.setText ({}, juce::dontSendNotification);
}

void EditorContent::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto bg = Theme::current().c[Theme::background];
    g.setGradientFill (ColourGradient (bg.brighter (0.04f), 0, 0, bg.darker (0.08f), 0, (float) getHeight(), false));
    g.fillAll();
    const auto stc = stageColour();
    const auto hair = inkOn (bg).withAlpha (0.08f);

    // header and footer bands with hairlines, like a hardware faceplate
    g.setColour (bg.brighter (0.035f));
    g.fillRect (0, 0, getWidth(), 66);
    g.fillRect (0, 668, getWidth(), getHeight() - 668);
    g.setColour (Colours::black.withAlpha (0.18f));
    g.fillRect (0, 66, getWidth(), 1);
    g.setColour (hair);
    g.fillRect (0, 667, getWidth(), 1);
    for (int x : { 265, 470, 672, 916 }) g.fillRect (x, 12, 1, 44);

    // top bar labels
    g.setFont (labelFont());
    g.setColour (dimOn (bg));
    g.drawText ("TEMPO", 272, 8, 50, 14, Justification::centredLeft);
    g.drawText ("KEY", 692, 8, 60, 14, Justification::centredLeft);

    // two panels: the orbs, and the selected loop's waveform
    auto panelAt = [&] (Rectangle<float> r)
    {
        softShadow (g, r, panelRadius);
        g.setColour (themeStage());
        g.fillRoundedRectangle (r, panelRadius);
        g.setGradientFill (ColourGradient (themeA().withAlpha (0.03f), r.getX(), r.getY(), themeB().withAlpha (0.03f), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, panelRadius);
        g.setColour (inkOn (stc).withAlpha (0.08f));
        g.drawRoundedRectangle (r.reduced (0.5f), panelRadius, 1.0f);
    };
    panelAt ({ 20, 72, 362, 330 });
    panelAt ({ 390, 72, 770, 330 });
    g.setColour (dimOn (stc));
    g.setFont (labelFont (9.0f));
    g.drawText ("LOOPS", 34, 80, 100, 14, Justification::centredLeft);

    // bottom panel
    const Rectangle<float> bp (20, 444, 1140, 218);
    softShadow (g, bp, panelRadius);
    g.setColour (stc);
    g.fillRoundedRectangle (bp, panelRadius);
    g.setColour (inkOn (stc).withAlpha (0.08f));
    g.drawRoundedRectangle (bp.reduced (0.5f), panelRadius, 1.0f);
    // segmented track behind the tabs
    const Rectangle<float> tabsTrack (20, 410, 336, 28);
    g.setColour (controlColour());
    g.fillRoundedRectangle (tabsTrack, ctlRadius);
    g.setColour (inkOn (controlColour()).withAlpha (0.10f));
    g.drawRoundedRectangle (tabsTrack.reduced (0.5f), ctlRadius, 1.0f);
    if (tab == 2)
    {
        g.setFont (labelFont (11.0f));
        g.setColour (inkOn (stc));
        g.drawText ("GROOVE", 40, 456, 120, 16, Justification::centredLeft);
        g.drawText ("CRUSH", 190, 456, 120, 16, Justification::centredLeft);
        g.drawText ("SPACE", 600, 456, 120, 16, Justification::centredLeft);
        g.drawText ("MASTER", 990, 456, 150, 16, Justification::centredLeft);
        g.setColour (dimOn (stc));
        g.setFont (labelFont());
        g.drawText ("TIME", 604, 496, 90, 16, Justification::centred);
        g.drawText ("EXTRA EFFECT", 190, 576, 200, 14, Justification::centredLeft);
        g.drawText ("EXTRA EFFECT", 604, 576, 200, 14, Justification::centredLeft);
        g.drawText ("EFFECT ON EVERYTHING", 990, 480, 160, 14, Justification::centredLeft);
        g.setFont (font (11.0f, false));
        g.drawText ("Send steps to Crush or Space from the Sequence tab.", 40, 630, 600, 18, Justification::centredLeft);
        g.setColour (inkOn (stc).withAlpha (0.15f));
        g.drawVerticalLine (170, 460, 620);
        g.drawVerticalLine (580, 460, 620);
        g.drawVerticalLine (972, 460, 620);
    }

    paintFooter (g, bg);
}

void EditorContent::paintFooter (juce::Graphics& g, juce::Colour bg)
{
    using namespace juce;
    // bottom bar: logo and version
    g.setFont (font (19.0f).withExtraKerningFactor (0.16f));
    if (contrastRatio (themeA(), bg) >= 3.0f && contrastRatio (themeB(), bg) >= 3.0f)
        g.setGradientFill (ColourGradient (themeA(), 20, 0, themeB(), 190, 0, false));
    else
        g.setColour (inkOn (bg));
    g.drawText ("CHOPBLOOM", 20, 676, 220, 20, Justification::centredLeft);
    g.setColour (dimOn (bg));
    g.setFont (labelFont (8.5f));
    g.drawText ("HOTWHEELZ AUDIO     V" CHOPBLOOM_VERSION, 21, 696, 220, 12, Justification::centredLeft);
}

void EditorContent::resized()
{
    // top bar
    dragHandle.setBounds (20, 12, 190, 48);
    dragMenu.setBounds (216, 14, 44, 44);
    tempo.setBounds (270, 26, 100, 30);
    hostTempo.setBounds (270, 26, 100, 30);
    syncBtn.setBounds (322, 6, 48, 18);
    playBtn.setBounds (380, 12, 84, 48);
    randomBtn.setBounds (474, 12, 150, 48);
    randomMenu.setBounds (626, 12, 30, 48);
    keyBox.setBounds (690, 26, 116, 30);
    keyBtn.setBounds (810, 26, 74, 30);
    songKey.setBounds (760, 6, 124, 18);
    pitchKnob.setBounds (930, 2, 76, 66);
    volume.setBounds (1010, 2, 76, 66);

    // orbs (left) and the selected loop's waveform (right)
    stage.setBounds (20, 74, 360, 328);
    loopTitle.setBounds (402, 80, 300, 26);
    chopMenuBtn.setBounds (706, 80, 150, 26);
    waveMoreBtn.setBounds (860, 80, 70, 26);
    bpmDown.setBounds (706, 80, 26, 26);
    bpmLabel.setBounds (734, 80, 86, 26);
    bpmUp.setBounds (822, 80, 26, 26);
    halfBtn.setBounds (852, 80, 34, 26);
    x2Btn.setBounds (888, 80, 34, 26);
    metroBtn.setBounds (926, 80, 56, 26);
    gridSave.setBounds (986, 80, 50, 26);
    gridCancel.setBounds (1040, 80, 60, 26);
    zoomOutBtn.setBounds (936, 80, 28, 26);
    zoomInBtn.setBounds (966, 80, 28, 26);
    fitBtn.setBounds (996, 80, 40, 26);
    loopMenuBtn.setBounds (1040, 80, 110, 26);
    wave.setBounds (396, 110, 758, 286);
    message.setBounds (402, 376, 600, 18);

    // tabs and their toolbars
    for (int i = 0; i < 3; ++i) tabBtns[i].setBounds (22 + i * 111, 412, 110, 24);
    prevRhythm.setBounds (366, 410, 28, 28);
    rhythmBox.setBounds (396, 410, 190, 28);
    nextRhythm.setBounds (588, 410, 28, 28);
    sparkle.setBounds (620, 410, 30, 28);
    rndClear.setBounds (654, 410, 96, 28);
    feelBtn.setBounds (754, 410, 76, 28);
    seqMoreBtn.setBounds (834, 410, 70, 28);
    lengthBox.setBounds (1010, 410, 150, 28);
    keysBtn.setBounds (366, 410, 190, 28);
    holdBtn.setBounds (560, 410, 76, 28);
    monoBtn.setBounds (640, 410, 62, 28);
    velBtn.setBounds (706, 410, 80, 28);
    melodyBtn.setBounds (790, 410, 90, 28);

    // bottom panel
    strip.setBounds (32, 454, 1116, 100);
    panel.setBounds (32, 562, 1116, 96);
    pads.setBounds (32, 456, 712, 194);
    keyFxLabel.setBounds (756, 452, 392, 22);
    { int y = 478; for (auto* sl : { &keyVol, &keyPitch, &keyAtk, &keyRel, &keyFilt }) { sl->setBounds (756, y, 392, 24); y += 28; } }
    keyRev.setBounds (756, 622, 126, 26);
    lenBtn.setBounds (886, 622, 126, 26);
    keyFxReset.setBounds (1016, 622, 132, 26);
    const int ky = 476, kh = 96, ew = 86;
    swing.setBounds (52, ky, ew, kh);
    bits.setBounds (190, ky, ew, kh); rate.setBounds (190 + ew, ky, ew, kh); tone.setBounds (190 + 2 * ew, ky, ew, kh);
    crushLevel.setBounds (190 + 3 * ew, ky, ew, kh);
    timeBox.setBounds (604, ky + 36, 90, 26);
    feedback.setBounds (704, ky, ew, kh); verb.setBounds (704 + ew, ky, ew, kh); spaceLevel.setBounds (704 + 2 * ew, ky, ew, kh);
    crushFxBox.setBounds (190, 592, 140, 26); crushFxAmt.setBounds (336, 592, 196, 26);
    spaceFxBox.setBounds (604, 592, 140, 26); spaceFxAmt.setBounds (750, 592, 206, 26);
    masterFxBox.setBounds (990, 500, 150, 26); masterFxAmt.setBounds (990, 536, 150, 26);

    // footer
    prevPreset.setBounds (250, 676, 30, 32);
    presetBtn.setBounds (284, 676, 220, 32);
    nextPreset.setBounds (508, 676, 30, 32);
    filterBox.setBounds (544, 676, 96, 32);
    savePreset.setBounds (650, 676, 64, 32);
    shareBtn.setBounds (720, 676, 70, 32);
    undoBtn.setBounds (830, 676, 64, 32);
    redoBtn.setBounds (898, 676, 64, 32);
    colourBtn.setBounds (980, 676, 76, 32);
    clearAllBtn.setBounds (1062, 676, 98, 32);
    colourPanel.setBounds (700, 330, 460, 340);
}
// ================================================================== colour editor
ColourPanel::ColourPanel()
{
    for (int i = 0; i < Theme::numColours; ++i)
    {
        swatches[i].setTooltip ("Change " + juce::String (Theme::names[i]).toLowerCase() + ".");
        swatches[i].onClick = [this, i] { pick (i); };
        addAndMakeVisible (swatches[i]);
    }
    for (int i = 0; i < Theme::numPresets; ++i) presetBox.addItem (Theme::presetNames[i], i + 1);
    presetBox.setTextWhenNothingSelected ("Themes");
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) set (Theme::preset (presetBox.getSelectedId() - 1)); };
    addAndMakeVisible (presetBox);
    styleButton (resetBtn, Pal::output);
    resetBtn.setTooltip ("Back to ChopBloom's own colours.");
    resetBtn.onClick = [this] { set (Theme::preset (0)); presetBox.setSelectedId (0, juce::dontSendNotification); };
    styleButton (closeBtn, Pal::output);
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (resetBtn);
    addAndMakeVisible (closeBtn);
}

void ColourPanel::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xf2100d26));
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (Colour (0x40ffffff));
    g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);
    g.setColour (Pal::text);
    g.setFont (font (15.0f));
    g.drawText ("COLORS", 18, 10, 200, 26, Justification::centredLeft);
    g.setFont (font (12.0f, false));
    const auto& t = Theme::current();
    for (int i = 0; i < Theme::numColours; ++i)
    {
        const auto b = swatches[i].getBounds().toFloat();
        g.setColour (Pal::text);
        g.drawText (Theme::names[i], 18 + (i % 2) * 220, (int) b.getY(), 100, (int) b.getHeight(), Justification::centredLeft);
        g.setColour (t.c[i]);
        g.fillRoundedRectangle (b.reduced (2.0f), 6.0f);
        g.setColour (Colour (0x60ffffff));
        g.drawRoundedRectangle (b.reduced (2.0f), 6.0f, 1.0f);
    }
}

void ColourPanel::resized()
{
    for (int i = 0; i < Theme::numColours; ++i)
        swatches[i].setBounds (120 + (i % 2) * 220, 50 + (i / 2) * 52, 96, 40);
    presetBox.setBounds (18, getHeight() - 52, 150, 34);
    resetBtn.setBounds (getWidth() - 200, getHeight() - 52, 84, 34);
    closeBtn.setBounds (getWidth() - 104, getHeight() - 52, 86, 34);
    for (auto& s : swatches) s.setAlpha (0.01f); // the swatch colour is painted by the panel
}

void ColourPanel::pick (int which)
{
    editing = which;
    auto sel = std::make_unique<juce::ColourSelector> (juce::ColourSelector::showColourAtTop | juce::ColourSelector::editableColour
                                                       | juce::ColourSelector::showSliders | juce::ColourSelector::showColourspace);
    sel->setSize (300, 360);
    sel->setCurrentColour (Theme::current().c[which], juce::dontSendNotification);
    sel->addChangeListener (this);
    selector = sel.get();
    juce::CallOutBox::launchAsynchronously (std::move (sel), swatches[which].getScreenBounds(), nullptr);
}

void ColourPanel::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    auto* sel = dynamic_cast<juce::ColourSelector*> (source);
    if (sel == nullptr || editing < 0) return;
    auto t = Theme::current();
    t.c[editing] = sel->getCurrentColour().withAlpha (1.0f);
    set (t);
}

void ColourPanel::set (const Theme& t)
{
    const Theme before = Theme::current();
    Theme::current() = t;
    Theme::current().save();
    if (onChanged) onChanged (before);
    repaint();
}

} // namespace cbui

// ================================================================== editor
ChopBloomEditor::ChopBloomEditor (ChopBloomProcessor& p) : AudioProcessorEditor (&p), proc (p), content (p)
{
    const int initialW = juce::jlimit (800, 2400, proc.editorWidth);
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (800, 488, 2400, 1464);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    setSize (initialW, juce::roundToInt (initialW * (double) baseH / baseW));
    startTimerHz (30);
}

ChopBloomEditor::~ChopBloomEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ChopBloomEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    content.setBounds (0, 0, baseW, baseH);
    content.setTransform (juce::AffineTransform::scale (scale));
    proc.editorWidth = getWidth();
    proc.editorHeight = getHeight();
}

void ChopBloomEditor::timerCallback() { content.tick(); }

bool ChopBloomEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a;caf;cbshare")) return true;
    return false;
}

void ChopBloomEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    const float scale = (float) getWidth() / (float) baseW;
    int slot = content.slotAt ({ juce::roundToInt (x / scale), juce::roundToInt (y / scale) });
    for (auto& f : files)
    {
        const juce::File file (f);
        if (file.hasFileExtension ("cbshare")) { content.loadShare (file); return; }
        if (slot >= cb::maxLoops) break;
        if (file.existsAsFile()) content.loadInto (slot++, file);
    }
}
