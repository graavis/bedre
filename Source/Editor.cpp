#include "Editor.h"
#include <BinaryData.h>

using juce::Graphics; using juce::Colour; using juce::String; using juce::Justification; using Rect = juce::Rectangle<float>;
static constexpr juce::uint32 ON = 0xfff3f4f6, INK = 0xff14161a, OFF = 0xff23272d, GREY = 0xffa7aeb8, SOFT = 0xffd5d9df, PILL = 0xff2b3037, STOP = 0xfff2aaa5, LINE = 0xff262a31, CARD = 0xff1b1e23;
static constexpr int W = 1200, H = 604;
static const Drum order[numDrums] = { kick, snare, hat, tom, cym, perc };
static const char* const letters = "KSHTCE";                        // by Drum
static const float ringOf[numDrums] = { 40, 85, 115, 55, 100, 70 }, rowOf[numDrums] = { 5, 4, 1, 3, 0, 2 };
struct Tempo { const char* name; int lo, hi; };
static const Tempo tempos[] = { { "Any tempo", 0, 999 }, { "Under 90", 0, 89 }, { "90 to 119", 90, 119 }, { "120 to 149", 120, 149 }, { "150 and up", 150, 999 } };

String dragName (const juce::File& f)
{
   #if JUCE_LINUX                                                       // DAWs here want an address, where a space or a letter like ļ is written as %20 or %C4%BC
    String r ("file://"); const auto path = f.getFullPathName();
    for (auto* c = path.toRawUTF8(); *c != 0; ++c) { const auto b = (juce::uint8) *c; if (b < 128 && (juce::CharacterFunctions::isLetterOrDigit (*c) || String ("/-_.~").containsChar (*c))) r << String::charToString (*c); else r << "%" << String::toHexString ((int) b).paddedLeft ('0', 2).toUpperCase(); }
    return r;
   #else
    return f.getFullPathName();
   #endif
}
juce::Font font (float px, Weight w)
{
    struct Faces { juce::Typeface::Ptr f[3] { juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratMedium_ttf, BinaryData::MontserratMedium_ttfSize),
                                              juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratSemiBold_ttf, BinaryData::MontserratSemiBold_ttfSize),
                                              juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratBold_ttf, BinaryData::MontserratBold_ttfSize) }; };
    static juce::SharedResourcePointer<Faces> faces;
    return juce::Font (juce::FontOptions (faces->f[w]).withPointHeight (px));
}
void txt (Graphics& g, const String& s, float x, float y, float w, float lh, float px, Weight wt, juce::uint32 c, Justification j)
{
    g.setColour (Colour (c)); g.setFont (font (px, wt));
    g.drawText (s, Rect (x, y, w, lh), j.getOnlyHorizontalFlags() | Justification::verticallyCentred, true);
}
static float widthOf (const String& s, float px, Weight w) { return juce::GlyphArrangement::getStringWidth (font (px, w), s); }
static void pill (Graphics& g, Rect r, juce::uint32 c, float radius = -1) { g.setColour (Colour (c)); g.fillRoundedRectangle (r, radius < 0 ? r.getHeight() / 2 : radius); }
static void dot (Graphics& g, float x, float y, float r, juce::uint32 c) { g.setColour (Colour (c)); g.fillEllipse (x - r, y - r, r * 2, r * 2); }
static void line (Graphics& g, std::initializer_list<juce::Point<float>> pts, float thick, juce::uint32 c)
{
    juce::Path p; bool first = true; for (auto q : pts) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; }
    g.setColour (Colour (c)); g.strokePath (p, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
static void arrow (Graphics& g, Rect r, int dir, float s)           // a round button with an arrow
{
    pill (g, r, PILL); const auto c = r.getCentre(); const float d = (float) dir;
    line (g, { { c.x - s, c.y }, { c.x + s, c.y } }, 1.6f, ON); line (g, { { c.x + d * (s - 3.2f), c.y - 3.2f }, { c.x + d * s, c.y }, { c.x + d * (s - 3.2f), c.y + 3.2f } }, 1.6f, ON);
}
static void padlock (Graphics& g, float x, float y, bool shut)
{
    const auto c = Colour (shut ? ON : 0xff7d8592); juce::Path p; p.startNewSubPath (4, 7); p.lineTo (4, 4.5f); p.addCentredArc (7, 4.5f, 3, 3, 0, -juce::MathConstants<float>::halfPi, shut ? juce::MathConstants<float>::halfPi : 1.2f);
    if (shut) p.lineTo (10, 7);
    const auto t = juce::AffineTransform::scale (12 / 14.f).translated (x, y);
    juce::Path body; body.addRoundedRectangle (1.5f, 7, 11, 8, 1.5f);
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.6f), t); if (shut) g.fillPath (body, t); g.strokePath (body, juce::PathStrokeType (1.6f), t);
}
static String minus (int n) { return n < 0 ? U ("−") + String (-n) : String (n); }
static String signedText (int n) { return (n > 0 ? "+" : "") + minus (n); }

Slide::Slide (juce::RangedAudioParameter& q, const String& label) : param (q), link (q, *this)
{
    setSliderStyle (LinearHorizontal); setTextBoxStyle (NoTextBox, true, 0, 0); setSliderSnapsToMousePosition (false); setScrollWheelEnabled (false);
    setDoubleClickReturnValue (true, q.convertFrom0to1 (q.getDefaultValue())); setTitle (label); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); setTooltip ("Double-click to reset");
}

Look::Look()
{
    setDefaultSansSerifTypeface (font (13, medium).getTypefacePtr());
    setColour (juce::PopupMenu::backgroundColourId, Colour (PILL)); setColour (juce::PopupMenu::textColourId, Colour (ON)); setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (ON)); setColour (juce::PopupMenu::highlightedTextColourId, Colour (INK));
    setColour (juce::ComboBox::textColourId, Colour (ON)); setColour (juce::TextEditor::textColourId, Colour (ON)); setColour (juce::TextEditor::highlightColourId, Colour (0xff5b636e)); setColour (juce::CaretComponent::caretColourId, Colour (ON));
}
void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) { pill (g, { 0, 0, (float) w, (float) h }, PILL, 6); const float x = (float) w - 14, y = (float) h / 2; line (g, { { x - 3, y - 1.5f }, { x, y + 1.5f }, { x + 3, y - 1.5f } }, 1.4f, ON); }
void Look::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (2, 0, b.getWidth() - 22, b.getHeight()); l.setFont (font (12, medium)); }
void Look::fillTextEditorBackground (Graphics& g, int w, int h, juce::TextEditor&) { pill (g, { 0, 0, (float) w, (float) h }, PILL, 8); }
void Look::drawScrollbar (Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool, int start, int size, bool, bool) { juce::ignoreUnused (y, h); pill (g, { (float) x + (float) w - 5, (float) start, 4, (float) size }, 0xff5b636e); }

//==============================================================================
// One groove block: click to hear, drag to take it into the DAW.
struct Tile : Btn
{
    Tile (BedreEditor& ed, int s, int v) : Btn (String (sectionNames[s]) + " " + String (v + 1) + ", click to hear, drag into your DAW", [this] { click(); }), e (ed), section (s), variation (v)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        const auto* b = e.p.block (s, v); if (b == nullptr) return;
        for (auto& n : b->notes) if (const int slot = slotForNote (n.note); slot >= 0) notes.addWithoutMerging ({ 6 + (float) n.tick / (float) b->length * 41.5f, 24 + rowOf[slotDrum[slot]] * 4, 1, 3 });
    }
    void click()
    {
        if (dragged) return; auto& p = e.p;
        if (p.isPlaying() && p.section == section && p.variation == variation) p.stopGroove();
        else { p.section = section; p.variation = variation; p.startGroove(); }
    }
    void mouseDown (const juce::MouseEvent& m) override { dragged = false; Btn::mouseDown (m); }
    void mouseDrag (const juce::MouseEvent& m) override
    {
        Btn::mouseDrag (m);
        if (dragged || m.getDistanceFromDragStart() < 6) return;
        dragged = true; setState (buttonNormal);
        const auto f = e.p.writeBlock (section, variation);
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ dragName (f) }, false, this);
    }
    void mouseUp (const juce::MouseEvent& m) override { if (! dragged) Btn::mouseUp (m); else setState (buttonNormal); }
    void paintButton (Graphics& g, bool, bool) override
    {
        const bool on = e.p.section == section && e.p.variation == variation;
        pill (g, getLocalBounds().toFloat(), on ? ON : OFF, 7);
        txt (g, String (variation + 1), 6, 4, 40, 16, 13, semi, on ? INK : SOFT);
        g.setColour (Colour (on ? INK : SOFT)); g.fillRectList (notes);
        if (on && e.p.isPlaying()) { g.reduceClipRegion (getLocalBounds()); g.setColour (Colour (INK)); g.fillRect (Rect (0, 51, 54 * e.p.progress(), 3)); }
    }
    BedreEditor& e; int section, variation; bool dragged = false; juce::RectangleList<float> notes;
};

//==============================================================================
class MainView : public juce::Component
{
public:
    explicit MainView (BedreEditor& ed) : e (ed), p (ed.p)
    {
        setSize (W, H);
        for (int side = 0; side < 2; ++side)
            for (int dir : { -1, 1 })
            {
                auto* b = add (String (dir < 0 ? "Previous " : "Next ") + (side ? "groove" : "drum kit"), [this, side, dir] { if (side) e.stepGroove (dir); else p.step (dir); }, 368 + side * 240 + (dir < 0 ? 4 : 194), 20, 26, 26);
                b->draw = [dir] (Graphics& g, Btn& t) { arrow (g, t.getLocalBounds().toFloat(), dir, 5); };
            }
        auto* k = add ("Browse drum kits", [this] { e.open (Panel::kits); }, 400, 16, 160, 34);
        k->draw = [this] (Graphics& g, Btn&)
        {
            const auto& c = p.current; const int kept = p.kept();
            String sub = c == "mix" ? "Changed " + p.mixFrom() + ", save it" : (c[0] == 'm' ? "Your drum kit" : "Drum kit") + (kept ? ", " + String (kept) + (kept > 1 ? " drums kept" : " drum kept") : String());
            twoLines (g, p.title(), sub);
        };
        auto* q = add ("Browse all grooves", [this] { e.open (Panel::grooves); }, 640, 16, 160, 34);
        q->draw = [this] (Graphics& g, Btn&) { const auto& f = family(); twoLines (g, f.name, "Groove, " + String (f.bpm) + " bpm" + (f.signature() == "4/4" ? String() : ", " + f.signature()) + (e.query.isNotEmpty() || e.style >= 0 || e.tempo ? ", filtered" : "")); };
        add ("Settings", [this] { e.open (Panel::settings); }, 994, 18, 86, 30)->draw = [] (Graphics& g, Btn& b) { g.setColour (Colour (ON)); g.drawRoundedRectangle (b.getLocalBounds().toFloat().reduced (.5f), 14.5f, 1); txt (g, "Settings", 0, 0, 86, 30, 12.5f, semi, ON, Justification::centred); };
        add ("Play or stop", [this] { p.isPlaying() ? p.stopGroove() : p.startGroove(); }, 1088, 18, 72, 30)->draw = [this] (Graphics& g, Btn& b) { pill (g, b.getLocalBounds().toFloat(), p.isPlaying() ? STOP : ON); txt (g, p.isPlaying() ? "Stop" : "Play", 0, 0, 72, 30, 12.5f, semi, INK, Justification::centred); };
        add ("Dice, random mix of every drum that is not locked", [this] { p.dice(); }, 266, 90, 64, 26)->draw = [] (Graphics& g, Btn& b)
        {
            pill (g, b.getLocalBounds().toFloat(), OFF); { Graphics::ScopedSaveState s (g); g.addTransform (juce::AffineTransform::rotation (-.175f, 16, 13)); g.setColour (Colour (ON)); g.drawRoundedRectangle (9.9f, 6.9f, 12.2f, 12.2f, 3, 1.3f); for (auto o : { juce::Point<float> (-2.7f, -2.7f), { 2.7f, -2.7f }, { 0, 0 }, { -2.7f, 2.7f }, { 2.7f, 2.7f } }) dot (g, 16 + o.x, 13 + o.y, 1.25f, ON); }
            txt (g, "Dice", 29, 0, 34, 26, 12, semi, ON);
        };
        add ("Reset the master effects", [this] { p.resetFx(); }, 1104, 90, 56, 26)->draw = [] (Graphics& g, Btn& b) { pill (g, b.getLocalBounds().toFloat(), OFF); txt (g, "Reset", 0, 0, 56, 26, 12, semi, ON, Justification::centred); };
        for (int i = 0; i < numDrums; ++i) addRow (i);
        for (int i = 0; i < numKits; ++i)
        {
            const auto a = at (i, 129); const int side = i % 6 == 0 ? 0 : i < 6 ? 1 : -1;
            auto* b = add (kitName (i) + " kit", [this, i] { p.load ("k" + String (i), p.library->settings.getBoolValue ("taste", true)); }, juce::roundToInt (a.x - (side ? (side > 0 ? 0 : 88) : 44)), juce::roundToInt (a.y - (i == 0 ? 17 : i == 6 ? 5 : 12)), 88, 24);
            b->draw = [this, i, side] (Graphics& g, Btn&) { bool used = false; for (auto* c : p.kit) used = used || c->getIndex() == i; txt (g, kitName (i), 0, 0, 88, 24, 12, semi, used ? 0xffffffff : GREY, side == 0 ? Justification::centred : side > 0 ? Justification::left : Justification::right); };
        }
        for (int d = 0; d < numDrums; ++d) { pucks.push_back (std::make_unique<Puck> (*this, d)); addAndMakeVisible (*pucks.back()); }
        for (int i = 0; i < numFx; ++i) addFx (i);
        macro = std::make_unique<Slide> (*p.fx[fxBedre], "Bedre");
        macro->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); macro->setMouseDragSensitivity (200); macro->setMouseCursor (juce::MouseCursor::UpDownResizeCursor); macro->setBounds (570, 192, 60, 60);
        macro->draw = [] (Graphics& g, Slide& s) { const float r = 24 + s.part() * 6; dot (g, 30, 30, r, 0xff000000); g.setColour (Colour (ON)); g.drawEllipse (30 - r, 30 - r, r * 2, r * 2, 1.5f); txt (g, String (juce::roundToInt (s.part() * 100)), 0, 17, 60, 14, 13, bold, ON, Justification::centred); txt (g, "Bedre", 0, 31, 60, 11, 10.5f, semi, ON, Justification::centred); };
        macro->moved = [this] { p.touched(); }; addAndMakeVisible (*macro);
        for (int d = 0; d < numDrums; ++d) hits[d] = p.hitCount (d);
        get = add ("Download the new version", [] { Updates::openDownload(); }, 0, 0, 10, 24); get->draw = [] (Graphics& g, Btn& b) { pill (g, b.getLocalBounds().toFloat(), ON); txt (g, "Download", 0, 0, (float) b.getWidth(), 24, 12, semi, INK, Justification::centred); };
        skip = add ("Skip this version", [this] { Updates::skip (p.library->settings); showUpdate(); }, 0, 0, 30, 30); skip->draw = [] (Graphics& g, Btn&) { line (g, { { 11.5f, 11.5f }, { 18.5f, 18.5f } }, 1.6f, GREY); line (g, { { 18.5f, 11.5f }, { 11.5f, 18.5f } }, 1.6f, GREY); };
        showUpdate();
        refresh();
    }

    void refresh()
    {
        if (p.family != shownFamily)
        {
            shownFamily = p.family; tiles.clear(); static const int cols[6] = { 2, 4, 4, 4, 2, 2 }; float x = 40;
            for (int s = 0; s < 6; ++s)
            {
                partX[s] = x; const int n = (int) family().parts[(size_t) s].size();
                for (int v = 0; v < juce::jmin (n, cols[s] * 2); ++v) { tiles.push_back (std::make_unique<Tile> (e, s, v)); addAndMakeVisible (*tiles.back()); tiles.back()->setBounds ((int) x + v % cols[s] * 58, 444 + v / cols[s] * 58, 54, 54); }
                x += (float) cols[s] * 58 - 4 + 20;
            }
        }
        for (auto& k : pucks) k->place();
        repaint();
    }
    void showUpdate()                                              // the notice takes the place of the hint in the bottom line
    {
        const auto v = Updates::offered (p.library->settings); notice = v.isEmpty() ? String() : "Bedre " + v + " is out";
        const float t = widthOf (notice, 12.5f, semi), d = 24 + widthOf ("Download", 12, semi), w = 16 + t + 12 + d + 4 + 30 + 2; noticeBox = { 600 - w / 2, 563, w, 32 };
        get->setBounds (juce::Rectangle<float> (noticeBox.getX() + 28 + t, 567, d, 24).toNearestInt()); skip->setBounds (juce::roundToInt (noticeBox.getRight()) - 32, 564, 30, 30);
        get->setVisible (v.isNotEmpty()); skip->setVisible (v.isNotEmpty()); repaint (0, 560, W, 44);
    }
    void tick()                                                    // lights and the progress bar
    {
        bool ring = false; const auto now = juce::Time::getMillisecondCounter();
        for (int d = 0; d < numDrums; ++d)
        {
            const int h = p.hitCount (d); if (h != hits[d]) { hits[d] = h; litAt[d] = now; }
            const bool on = litAt[d] > 0 && now - litAt[d] < 110; if (on != lit[d]) { lit[d] = on; ring = true; pucks[(size_t) d]->repaint(); for (int i = 0; i < numDrums; ++i) if (order[i] == d) repaint (30, 124 + i * 34, 60, 34); }
        }
        if (ring) repaint (470, 92, 260, 260);
        const bool playing = p.isPlaying(); if (playing || wasPlaying) for (auto& t : tiles) if (t->section == p.section && t->variation == p.variation) t->repaint();
        if (playing != wasPlaying) { wasPlaying = playing; repaint (1080, 10, 90, 45); }
    }

    void paint (Graphics& g) override
    {
        g.fillAll (Colour (INK));
        { float x = 40; for (auto c : String ("BEDRE")) { const auto s = String::charToString (c); txt (g, s, x, 16, 40, 34, 16, semi, ON); x += widthOf (s, 16, semi) + 7; } }
        pill (g, { 368, 16, 224, 34 }, 0xff1c1f24); pill (g, { 608, 16, 224, 34 }, 0xff1c1f24);
        g.setColour (Colour (LINE)); g.fillRect (40, 66, 1120, 1); g.fillRect (40, 404, 1120, 1);
        txt (g, "Drums", 40, 90, 200, 26, 13, semi, GREY); txt (g, "Master effects rack", 870, 90, 220, 26, 13, semi, GREY);
        txt (g, "Click a drum for pitch, length and more", 40, 338, 290, 16, 12, medium, GREY);
        txt (g, "Click a kit name, or drag a letter to mix kits", 400, 376, 400, 16, 12, medium, GREY, Justification::centred);
        g.setColour (Colour (OFF)); for (int i = 0; i < numKits; ++i) g.drawLine ({ at (i, 34), at (i, 120) }, 1);
        for (int d = 0; d < numDrums; ++d) { g.setColour (Colour (lit[d] ? ON : 0xff333942)); g.drawEllipse (600 - ringOf[d], 222 - ringOf[d], ringOf[d] * 2, ringOf[d] * 2, 1.2f); }
        for (int s = 0; s < 6; ++s) txt (g, sectionNames[s], partX[s], 416, 120, 20, 14, semi, ON);
        if (notice.isNotEmpty()) { pill (g, noticeBox, OFF); txt (g, notice, noticeBox.getX() + 16, 563, noticeBox.getWidth(), 32, 12.5f, semi, ON); return; }
        const String hint = "Click a block to hear it. Drag it onto a track in your DAW to use it."; const float w = widthOf (hint, 12, medium), x = 600 - (w + 21) / 2;
        line (g, { { x + 6.5f, 573 }, { x + 6.5f, 580 } }, 1.5f, GREY); line (g, { { x + 3.5f, 577.5f }, { x + 6.5f, 580.5f }, { x + 9.5f, 577.5f } }, 1.5f, GREY); line (g, { { x + 1, 581.5f }, { x + 1, 584 }, { x + 12, 584 }, { x + 12, 581.5f } }, 1.5f, GREY);
        txt (g, hint, x + 21, 570, w + 10, 18, 12, medium, GREY);
    }

private:
    struct Puck : juce::Component, juce::SettableTooltipClient     // a drum on its ring; drag it to another kit
    {
        Puck (MainView& v, int dr) : m (v), d (dr) { setSize (20, 20); setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle (drumName (d) + ", drag around to change kit, click to open"); place(); }
        void place() { const auto q = at (m.p.kit[(size_t) d]->getIndex(), ringOf[d]); setCentrePosition (juce::roundToInt (q.x), juce::roundToInt (q.y)); }
        void paint (Graphics& g) override { dot (g, 10, 10, 8, m.lit[d] ? 0xffffffff : 0xffc3c8d0); txt (g, String::charToString (letters[d]), 0, 2, 20, 16, 10, bold, INK, Justification::centred); }
        void mouseDown (const juce::MouseEvent&) override { moved = false; if (! m.p.isPlaying()) m.p.tap (d); }
        void mouseDrag (const juce::MouseEvent& ev) override
        {
            if (! moved && ev.getDistanceFromDragStart() < 5) return; moved = true;
            const auto q = ev.getEventRelativeTo (&m).position; const int n = (juce::roundToInt (std::atan2 (q.x - 600, 222 - q.y) / (juce::MathConstants<float>::pi / 6)) + 12) % 12;
            if (n != m.p.kit[(size_t) d]->getIndex()) { m.p.setKit (d, n); m.refresh(); }
        }
        void mouseUp (const juce::MouseEvent&) override { if (! moved) m.e.open (Panel::drum, d); }
        MainView& m; int d; bool moved = false;
    };
    static juce::Point<float> at (int i, float r) { const float a = (float) (i * 30 - 90) * juce::MathConstants<float>::pi / 180; return { 600 + std::cos (a) * r, 222 + std::sin (a) * r }; }
    const Family& family() const { return p.library->families[(size_t) p.family]; }
    static void twoLines (Graphics& g, const String& a, const String& b)
    {
        txt (g, a, 0, 3, 160, 15, 13, semi, ON, Justification::centred);
        const float w = juce::jmin (146.f, widthOf (b, 11, medium)), x = 80 - (w + 10) / 2; txt (g, b, x, 18, w + 2, 13, 11, medium, GREY);
        juce::Path t; t.addTriangle (x + w + 4, 23, x + w + 10, 23, x + w + 7, 27); g.setColour (Colour (GREY)); g.fillPath (t);
    }
    Btn* add (const String& name, std::function<void()> f, int x, int y, int w, int h) { buttons.push_back (std::make_unique<Btn> (name, std::move (f))); auto* b = buttons.back().get(); b->setBounds (x, y, w, h); addAndMakeVisible (b); return b; }
    void addRow (int i)
    {
        const int d = order[i], y = 124 + i * 34;
        add ("Open " + drumName (d) + " settings", [this, d] { if (! p.isPlaying()) p.tap (d); e.open (Panel::drum, d); }, 30, y, 200, 34)->draw = [this, d] (Graphics& g, Btn& b)
        {
            if (b.isOver()) { g.setColour (Colour (0xff1f2329)); g.fillRoundedRectangle (0, 0, 200, 34, 8); }
            dot (g, 20, 17, 10, lit[d] ? ON : 0xff3a4048); txt (g, String::charToString (letters[d]), 10, 7, 20, 20, 11, bold, lit[d] ? INK : ON, Justification::centred);
            const auto n = drumName (d); txt (g, n, 40, 0, 80, 34, 13, semi, ON); const float x = 40 + widthOf (n, 13, semi) + 8; line (g, { { x, 13 }, { x + 4, 17 }, { x, 21 } }, 1.6f, ON);
            txt (g, p.kit[(size_t) d]->getCurrentChoiceName(), 118, 0, 82, 34, 11.5f, medium, GREY);
        };
        auto s = std::make_unique<Slide> (*p.dp[(size_t) d][dVol], drumName (d) + " volume"); s->setBounds (231, y + 2, 88, 30);
        s->draw = [] (Graphics& g, Slide& v) { const float x = 6 + v.part() * 76; g.setColour (Colour (0xff3f464f)); g.fillRect (Rect (6, 14, 76, 2)); g.setColour (Colour (0xffc3c8d0)); g.fillRect (Rect (6, 14, x - 6, 2)); dot (g, x, 15, 5, ON); };
        s->released = [this, d] { if (! p.isPlaying()) p.tap (d); }; addAndMakeVisible (*s); slides.push_back (std::move (s));
        add ("Lock " + drumName (d) + ", keep it when the kit changes", [this, d] { p.locked[(size_t) d] = ! p.locked[(size_t) d]; ++p.version; }, 318, y, 24, 34)->draw = [this, d] (Graphics& g, Btn&) { padlock (g, 6, 10, p.locked[(size_t) d]); };
    }
    void addFx (int i)
    {
        auto s = std::make_unique<Slide> (*p.fx[(size_t) i], String (fxParams[i].name) + ", " + fxParams[i].what); s->setBounds (864 + i % 2 * 155, 124 + i / 2 * 51, 147, 51);
        s->draw = [i] (Graphics& g, Slide& v)
        {
            txt (g, fxParams[i].name, 6, 5, 100, 16, 13, semi, ON); txt (g, String (juce::roundToInt (v.part() * 100)), 90, 6, 51, 14, 11, medium, ON, Justification::right); txt (g, fxParams[i].what, 6, 21, 140, 14, 11, medium, GREY);
            const float x = 6 + v.part() * 135; g.setColour (Colour (0xff3a4048)); g.fillRect (Rect (6, 42, 135, 2)); g.setColour (Colour (ON)); g.fillRect (Rect (6, 42, x - 6, 2)); dot (g, x, 43, 5, ON);
        };
        s->moved = [this] { p.touched(); }; addAndMakeVisible (*s); slides.push_back (std::move (s));
    }
    BedreEditor& e; BedreProcessor& p;
    std::vector<std::unique_ptr<Btn>> buttons; std::vector<std::unique_ptr<Slide>> slides; std::vector<std::unique_ptr<Tile>> tiles; std::vector<std::unique_ptr<Puck>> pucks; std::unique_ptr<Slide> macro;
    Btn* get = nullptr; Btn* skip = nullptr; String notice; Rect noticeBox;
    int shownFamily = -1; float partX[6] {}; int hits[numDrums] {}; bool lit[numDrums] {}, wasPlaying = false; juce::uint32 litAt[numDrums] {};
};

//==============================================================================
// The windows that open over the frosted plugin.
class Window : public juce::Component
{
public:
    Window (BedreEditor& ed, Panel kind, int dr) : e (ed), p (ed.p), panel (kind), drum (dr)
    {
        setSize (W, H); setOpaque (true); setWantsKeyboardFocus (true); addAndMakeVisible (card);
        if (panel == Panel::drum) buildDrum(); else if (panel == Panel::kits) buildKits(); else if (panel == Panel::grooves) buildGrooves(); else buildSettings();
        auto* x = add ("Close", [this] { e.close(); }, card.getWidth() - 46, 14, 32, 32); x->draw = [] (Graphics& g, Btn&) { pill (g, { 0, 0, 32, 32 }, PILL); line (g, { { 11.5f, 11.5f }, { 20.5f, 20.5f } }, 1.8f, ON); line (g, { { 20.5f, 11.5f }, { 11.5f, 20.5f } }, 1.8f, ON); };
        frost();
    }
    void frost()                                                   // a blurred picture of the plugin behind the window
    {
        auto im = e.view().createComponentSnapshot (e.view().getLocalBounds(), true, .5f).convertedToFormat (juce::Image::RGB); const int w = im.getWidth(), h = im.getHeight();
        {
            juce::Image::BitmapData b (im, juce::Image::BitmapData::readWrite); std::vector<juce::uint8> buf ((size_t) juce::jmax (w, h));
            const auto pass = [&] (juce::uint8* s, int step, int n) { constexpr int R = 3; for (int i = 0; i < n; ++i) buf[(size_t) i] = s[i * step]; int sum = 0; for (int i = -R; i <= R; ++i) sum += buf[(size_t) juce::jlimit (0, n - 1, i)]; for (int i = 0; i < n; ++i) { s[i * step] = (juce::uint8) (sum / (2 * R + 1)); sum += buf[(size_t) juce::jmin (n - 1, i + R + 1)] - buf[(size_t) juce::jmax (0, i - R)]; } };
            for (int k = 0; k < 2; ++k) for (int c = 0; c < 3; ++c) { for (int y = 0; y < h; ++y) pass (b.getLinePointer (y) + c, b.pixelStride, w); for (int x = 0; x < w; ++x) pass (b.getLinePointer (0) + x * b.pixelStride + c, b.lineStride, h); }
        }
        behind = im; repaint();
    }
    void refresh() { frost(); if (update) update(); }
    void paint (Graphics& g) override { g.drawImage (behind, getLocalBounds().toFloat()); g.fillAll (Colour (0x76060709)); pill (g, card.getBounds().toFloat(), CARD, 14); g.setColour (Colour (0xff333942)); g.drawRoundedRectangle (card.getBounds().toFloat().reduced (.5f), 13.5f, 1); }
    void mouseDown (const juce::MouseEvent& m) override { if (! card.getBounds().contains (m.getPosition())) e.close(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { e.close(); return true; } return false; }
    BedreEditor& e; BedreProcessor& p; const Panel panel; const int drum;

private:
    struct Card : juce::Component { std::function<void (Graphics&)> draw; void paint (Graphics& g) override { if (draw) draw (g); } } card;
    void size (int w, int h) { card.setBounds ((W - w) / 2, (H - h) / 2, w, h); }
    Btn* add (const String& n, std::function<void()> f, int x, int y, int w, int h, juce::Component* in = nullptr) { buttons.push_back (std::make_unique<Btn> (n, std::move (f))); auto* b = buttons.back().get(); b->setBounds (x, y, w, h); (in ? in : &card)->addAndMakeVisible (b); return b; }
    // a rounded button whose colours follow whether it is chosen
    Btn* chip (const String& n, std::function<bool()> on, std::function<void()> f, int x, int y, int w, int h, float px, float radius, bool centre = true, juce::Component* in = nullptr)
    {
        auto* b = add (n, std::move (f), x, y, w, h, in); b->draw = [n, on, px, radius, centre] (Graphics& g, Btn& t) { const bool o = on(); pill (g, t.getLocalBounds().toFloat(), o ? ON : OFF, radius); txt (g, n, centre ? 0.f : 11.f, 0, (float) t.getWidth() - (centre ? 0 : 11), (float) t.getHeight(), px, semi, o ? INK : SOFT, centre ? Justification::centred : Justification::left); };
        return b;
    }
    Btn* solid (const String& n, std::function<void()> f, int x, int y, int w, juce::uint32 bg, juce::uint32 fg) { auto* b = add (n, std::move (f), x, y, w, 30); b->draw = [n, bg, fg] (Graphics& g, Btn& t) { pill (g, t.getLocalBounds().toFloat(), bg); txt (g, n, 0, 0, (float) t.getWidth(), 30, 12.5f, semi, fg, Justification::centred); }; return b; }
    static void toggle (Graphics& g, float x, float y, bool on) { pill (g, { x, y, 34, 18 }, on ? ON : 0xff3a4048); dot (g, x + (on ? 25 : 9), y + 9, 6, on ? INK : ON); }
    void repaintAll() { card.repaint(); }

    void buildDrum()
    {
        size (700, 408); const int d = drum;
        for (int i = 0; i < numDrums; ++i) { const int o = order[i]; add (drumName (o), [this, o] { if (! p.isPlaying()) p.tap (o); e.open (Panel::drum, o); }, 26 + i * 32, 17, 26, 26)->draw = [o, d] (Graphics& g, Btn&) { pill (g, { 0, 0, 26, 26 }, o == d ? ON : PILL); txt (g, String::charToString (letters[o]), 0, 0, 26, 26, 12, bold, o == d ? INK : ON, Justification::centred); }; }
        for (int dir : { -1, 1 }) add (String (dir < 0 ? "Previous " : "Next ") + drumName (d), [this, d, dir] { p.setKit (d, p.kit[(size_t) d]->getIndex() + dir); }, dir < 0 ? 180 : 486, 62, 34, 34)->draw = [dir] (Graphics& g, Btn& b) { arrow (g, b.getLocalBounds().toFloat(), dir, 6); };
        add ("Hear it", [this, d] { p.tap (d); }, 225, 58, 250, 42)->draw = [this, d] (Graphics& g, Btn&) { txt (g, drumName (d), 0, 0, 250, 24, 20, bold, ON, Justification::centred); txt (g, "from " + p.kit[(size_t) d]->getCurrentChoiceName(), 0, 24, 250, 17, 12.5f, medium, 0xffb9bfc8, Justification::centred); };
        for (int i = 0; i < numDrumParams; ++i)
        {
            const auto& q = drumParams[i]; const int x = 26 + q.group * 231, y = 140 + i % 5 * 40; auto& par = *p.dp[(size_t) d][(size_t) i];
            if (i == dBack) { add (drumName (d) + " backwards", [this, d, &par] { p.set (&par, p.get (&par) > .5f ? 0.f : 1.f); if (! p.isPlaying()) p.tap (d); }, x, y, 186, 40)->draw = [this, &par] (Graphics& g, Btn&) { txt (g, "Backwards", 0, 0, 120, 40, 13, semi, ON); toggle (g, 152, 11, p.get (&par) > .5f); }; continue; }
            auto s = std::make_unique<Slide> (par, drumName (d) + " " + q.name); s->setBounds (x - 6, y, 198, 40);
            s->draw = [i, &q] (Graphics& g, Slide& v)
            {
                const float z = (float) v.getValue(), w = v.part(); const int n = juce::roundToInt (z * 100); const bool two = q.min < 0;
                const String val = i == dPitch ? signedText (juce::roundToInt (z)) : i == dPan ? (n ? (n < 0 ? "L" : "R") + String (std::abs (n)) : String ("centre")) : i == dTime ? signedText (juce::roundToInt (z)) + " ms" : i == dStutter ? (z > .5f ? U ("×") + String (juce::roundToInt (z) + 1) : String ("off")) : two ? signedText (n) : String (n);
                txt (g, q.name, 6, 5, 100, 16, 13, semi, ON); txt (g, q.hint, 12 + widthOf (q.name, 13, semi), 5, 100, 16, 11.5f, medium, GREY); txt (g, val, 120, 5, 72, 16, 11.5f, medium, ON, Justification::right);
                const float x0 = 6 + (two ? juce::jmin (.5f, w) : 0) * 186, x1 = 6 + (two ? juce::jmax (.5f, w) : w) * 186; g.setColour (Colour (0xff434a54)); g.fillRect (Rect (6, 28, 186, 2));
                if (two) { g.setColour (Colour (0xff5b636e)); g.fillRect (Rect (98, 25, 2, 8)); } g.setColour (Colour (ON)); g.fillRect (Rect (x0, 28, x1 - x0, 2)); dot (g, 6 + w * 186, 29, 5, ON);
            };
            s->released = [this, d] { if (! p.isPlaying()) p.tap (d); }; card.addAndMakeVisible (*s); slides.push_back (std::move (s));
        }
        solid ("Reset this drum", [this, d] { p.resetDrum (d); }, 26, 356, 128, PILL, ON);
        add ("Play or stop the groove", [this] { p.isPlaying() ? p.stopGroove() : p.startGroove(); }, 458, 356, 136, 30)->draw = [this] (Graphics& g, Btn& b) { const bool on = p.isPlaying(); pill (g, b.getLocalBounds().toFloat(), on ? STOP : PILL); txt (g, on ? "Stop" : "Play the groove", 0, 0, 136, 30, 12.5f, semi, on ? INK : ON, Justification::centred); };
        solid ("Done", [this] { e.close(); }, 602, 356, 72, ON, INK);
        card.draw = [this, d] (Graphics& g) { const String cap[] = { "only for " + p.kit[(size_t) d]->getCurrentChoiceName(), "stays when you swap", "stays when you swap" }; const char* n[] = { "Sound", "Mix", "Goofy" }; for (int c = 0; c < 3; ++c) { const float x = 26 + (float) c * 231; txt (g, n[c], x, 116, 80, 20, 13, semi, ON); txt (g, cap[c], x + widthOf (n[c], 13, semi) + 7, 116, 150, 20, 11.5f, medium, GREY); } };
        update = [this] { repaintAll(); };
    }

    void buildKits()
    {
        size (740, 354);
        for (int i = 0; i < numKits; ++i)
        {
            const String id = "k" + String (i); add (kitName (i), [this, id] { choose (id); }, 26 + i % 3 * 231, 75 + i / 3 * 54, 225, 48)->draw = [this, i, id] (Graphics& g, Btn&) { const bool on = p.current == id; pill (g, { 0, 0, 225, 48 }, on ? ON : OFF, 8); txt (g, kitName (i), 12, 8, 205, 17, 13, semi, on ? INK : SOFT); txt (g, kitInfo (i), 12, 25, 205, 15, 11.5f, medium, on ? INK : SOFT); };
        }
        name.setTextToShowWhenEmpty ("Name it", Colour (GREY)); style (name); name.setBounds (446, 302, 120, 30); card.addChildComponent (name); name.onReturnKey = [this] { p.saveMix (name.getText()); name.clear(); };
        save = solid ("Save your mix", [this] { p.saveMix (name.getText()); name.clear(); }, 572, 302, 116, ON, INK);
        shelf.setViewedComponent (&row, false); shelf.setScrollBarsShown (false, true); shelf.setScrollBarThickness (6); card.addAndMakeVisible (shelf);
        card.draw = [] (Graphics& g) { txt (g, "Drum kits", 26, 20, 300, 20, 15, bold, ON); txt (g, U ("Changes every drum you haven’t locked, and the effects."), 26, 41, 500, 18, 12, medium, GREY); txt (g, "Yours", 26, 302, 60, 30, 13, semi, ON); };
        update = [this]
        {
            const bool can = p.current == "mix" || p.kept() > 0; name.setVisible (can); save->setVisible (can); shelf.setBounds (78, 302, can ? 360 : 636, 40);
            mine.clear(); int x = 0;
            for (auto& id : p.presets()) if (id[0] == 'm')
            {
                const auto n = p.title (id); const int w = juce::roundToInt (widthOf (n, 12.5f, semi)) + 22; auto b = std::make_unique<Btn> (n, [this, id] { choose (id); }); b->setBounds (x, 0, w, 30); x += w + 6;
                b->draw = [this, n, id, w] (Graphics& g, Btn&) { const bool on = p.current == id; pill (g, { 0, 0, (float) w, 30 }, on ? ON : OFF, 8); txt (g, n, 0, 0, (float) w, 30, 12.5f, semi, on ? INK : SOFT, Justification::centred); }; row.addAndMakeVisible (*b); mine.push_back (std::move (b));
            }
            row.setSize (juce::jmax (1, x), 30); repaintAll();
        };
        update();
    }
    void choose (const String& id) { auto& pr = p; juce::MessageManager::callAsync ([&pr, id, safe = SafePointer<Window> (this)] { if (safe) pr.load (id, pr.library->settings.getBoolValue ("taste", true)); }); }     // later, because loading rebuilds the button that was clicked

    void style (juce::TextEditor& t) { t.setFont (font (12.5f, medium)); t.setIndents (10, 7); }

    void buildGrooves()
    {
        size (860, 474); style (name); name.setTextToShowWhenEmpty ("Name or style", Colour (GREY)); name.setText (e.query, false); name.setBounds (120, 20, 220, 30); name.onTextChange = [this] { e.query = name.getText(); list(); }; card.addAndMakeVisible (name);
        int x = 26, y = 60; auto wide = [] (const String& t) { return juce::roundToInt (widthOf (t, 11.5f, semi)) + 20; };
        auto place = [&] (const String& n, std::function<bool()> on, std::function<void()> f) { const int w = wide (n); if (x + w > 834) { x = 26; y += 31; } chip (n, std::move (on), std::move (f), x, y, w, 26, 11.5f, 13); x += w + 5; };
        for (int i = -1; i < p.library->groups.size(); ++i) place (i < 0 ? String ("All styles") : p.library->groups[i], [this, i] { return e.style == i; }, [this, i] { e.style = i; list(); });
        x = 26; y += 36; for (int i = 0; i < 5; ++i) place (tempos[i].name, [this, i] { return e.tempo == i; }, [this, i] { e.tempo = i; list(); });
        shelf.setViewedComponent (&row, false); shelf.setScrollBarsShown (true, false); shelf.setScrollBarThickness (10); shelf.setBounds (26, y + 38, 808, 284); card.addAndMakeVisible (shelf);
        card.draw = [this] (Graphics& g) { txt (g, "Grooves", 26, 20, 90, 30, 15, bold, ON); txt (g, String (shown) + " of " + String ((int) p.library->families.size()) + " grooves", 352, 20, 200, 30, 12, medium, GREY); };
        update = [this] { repaintAll(); }; list();
    }
    void list()
    {
        mine.clear(); int i = 0;
        for (int f : e.found())
        {
            const auto& fam = p.library->families[(size_t) f]; auto b = std::make_unique<Btn> (fam.name, [this, f] { e.pickFamily (f, true); }); b->setBounds (i % 4 * 199, i / 4 * 39, 194, 34); ++i;
            b->draw = [this, f, &fam] (Graphics& g, Btn&) { const bool on = p.family == f; pill (g, { 0, 0, 194, 34 }, on ? ON : OFF, 7); txt (g, fam.name, 11, 0, 145, 34, 12.5f, semi, on ? INK : SOFT); txt (g, (fam.signature() == "4/4" ? String() : fam.signature() + "   ") + String (fam.bpm), 100, 0, 83, 34, 11.5f, medium, on ? INK : SOFT, Justification::right); };
            row.addAndMakeVisible (*b); mine.push_back (std::move (b));
        }
        shown = i; row.setSize (794, juce::jmax (1, (i + 3) / 4 * 39)); shelf.setViewPosition (0, 0); repaintAll(); e.view().repaint();
    }

    // ---- settings ----
    struct Row { String name; std::function<void (Graphics&, float, float)> paint; };
    void buildSettings()
    {
        size (940, p.multi->get() ? 420 : 300); auto& s = p.library->settings;
        const auto redo = [this] { juce::MessageManager::callAsync ([safe = SafePointer<Window> (this)] { if (safe) safe->e.open (Panel::settings); }); };
        struct Col { int x, y; }; Col c { 26, 82 };
        auto labels = std::make_shared<std::vector<std::pair<String, juce::Point<int>>>>();
        auto label = [&] (const String& n) { labels->push_back ({ n, { c.x, c.y } }); };
        auto seg = [&] (const String& n, juce::StringArray names, std::function<int()> now, std::function<void (int)> go)
        {
            label (n); int w = 0; for (auto& t : names) w += juce::roundToInt (widthOf (t, 12, semi)) + 20; int x = c.x + 270 - w; const int x0 = x;
            backs.push_back ({ (float) x0, (float) c.y + 2, (float) w, 23 });
            for (int i = 0; i < names.size(); ++i) { const auto t = names[i]; const int ww = juce::roundToInt (widthOf (t, 12, semi)) + 20; add (n + ": " + t, [this, go, i] { go (i); repaintAll(); }, x, c.y + 2, ww, 23)->draw = [t, ww, now, i] (Graphics& g, Btn&) { const bool on = now() == i; if (on) pill (g, { 0, 0, (float) ww, 23 }, ON); txt (g, t, 0, 0, (float) ww, 23, 12, semi, on ? INK : SOFT, Justification::centred); }; x += ww; }
            c.y += 27;
        };
        auto pick = [&] (const String& n, juce::StringArray names, int now, std::function<void (int)> go, int w = 124)
        {
            label (n); auto b = std::make_unique<juce::ComboBox> (n); b->addItemList (names, 1); b->setSelectedItemIndex (now, juce::dontSendNotification); b->setTitle (n); b->setBounds (c.x + 270 - w, c.y + 2, w, 23); auto* raw = b.get(); b->onChange = [raw, go] { go (raw->getSelectedItemIndex()); }; b->setWantsKeyboardFocus (false);
            card.addAndMakeVisible (*b); combos.push_back (std::move (b)); c.y += 27;
        };
        auto onOff = [&] (const String& n, std::function<bool()> now, std::function<void (bool)> go) { lines.push_back (c.y); add (n, [this, now, go] { go (! now()); repaintAll(); }, c.x, c.y, 270, 27)->draw = [n, now] (Graphics& g, Btn&) { txt (g, n, 0, 0, 230, 27, 12.5f, medium, ON); toggle (g, 236, 4, now()); }; linesX.push_back (c.x); c.y += 27; };
        auto note = [&] (const String& t) { notes.push_back ({ t, { (float) c.x, (float) c.y + 8, 270, 120 } }); };

        const bool m = p.multi->get();
        seg ("Mode", { "Stereo", "Multi-output" }, [this] { return p.multi->get() ? 1 : 0; }, [this, redo] (int i) { p.set (p.multi, (float) i); redo(); });
        if (m)
        {
            juce::StringArray pairs; for (int i = 0; i < numPairs; ++i) pairs.add (String (i * 2 + 1) + U ("–") + String (i * 2 + 2) + (i ? "" : " (main)"));
            for (int i = 0; i <= numDrums; ++i) { const int d = i < numDrums ? order[i] : numDrums; pick (d < numDrums ? drumName (d) : String ("Too Much (reverb)"), pairs, p.out[(size_t) d]->getIndex(), [this, d] (int v) { p.set (p.out[(size_t) d], (float) v); }); }
            onOff ("Send drums clean, no effects", [this] { return p.clean->get(); }, [this] (bool v) { p.set (p.clean, v); });
        }
        note (m ? "Load the multi-output version of Bedre in your DAW first, or you will only hear what is set to 1-2." : "Everything comes out on one channel.");
        c = { 335, 82 };
        seg ("Drag into DAW as", { "MIDI", "Audio" }, [&s] { return s.getValue ("drag", "midi") == "audio" ? 1 : 0; }, [&s] (int i) { s.setValue ("drag", i ? "audio" : "midi"); });
        seg ("Tempo", { U ("DAW’s"), U ("Groove’s own") }, [&s] { return s.getValue ("tempo", "host") == "own" ? 1 : 0; }, [&s] (int i) { s.setValue ("tempo", i ? "own" : "host"); });
        label (p.library->replaced ? "Your own sounds: " + String (p.library->replaced) : String ("Your own sounds"));
        for (int i = 0; i < 2; ++i) { const String t = i ? "Reload" : "Open folder"; const int w = i ? 60 : 88; add (t, [this, i, redo] { if (i) { p.reloadSounds(); redo(); } else { Library::prepareSoundsFolder(); Library::soundsFolder().startAsProcess(); } }, c.x + 270 - (i ? 60 : 154), c.y + 2, w, 23)->draw = [t, w] (Graphics& g, Btn&) { pill (g, { 0, 0, (float) w, 23 }, PILL); txt (g, t, 0, 0, (float) w, 23, 12, semi, ON, Justification::centred); }; }
        c.y += 27;
        note (U ("Drop your own WAVs into a drum’s folder and press Reload to swap a sound.\n\nMany grooves come from the Groove MIDI Dataset by Google LLC, CC BY 4.0, edited here."));
        c = { 644, 82 };
        pick ("Keyboard feel", { "Light touch", "Normal", "Heavy touch", "Always full" }, p.feel->getIndex(), [this] (int i) { p.set (p.feel, (float) i); });
        onOff ("Closed hat cuts the open hat", [this] { return p.choke->get(); }, [this] (bool v) { p.set (p.choke, v); });
        onOff ("Play a taste when I switch kits", [&s] { return s.getBoolValue ("taste", true); }, [&s] (bool v) { s.setValue ("taste", v); });
        juce::StringArray kits; for (int k = 0; k < numKits; ++k) kits.add (kitName (k));
        pick ("Open Bedre with", kits, s.getIntValue ("first", 2), [&s] (int i) { s.setValue ("first", i); });
        const int sizes[] = { 75, 100, 130 }, z = s.getIntValue ("size", 100);
        pick ("Window size", { "Small", "Normal", "Large" }, z < 90 ? 0 : z > 115 ? 2 : 1, [this] (int i) { const int q[] = { 75, 100, 130 }; e.setZoom (q[i]); }); juce::ignoreUnused (sizes);
        note (U ("Studija, Garāža’s toms and Mauss’s cymbals use Naked Drums by Wilkinson Audio, CC BY 4.0, edited here."));
        c = m ? Col { 644, 290 } : Col { 26, 160 }; const Col head = c; c.y += 22;
        onOff ("Tell me about new versions", [&s] { return Updates::on (s); }, [this, &s, redo] (bool v) { e.updates->setOn (s, v); e.showUpdate(); redo(); });
        if (const auto v = Updates::available (s); v.isNotEmpty())
        {
            label ("Bedre " + v + " is out");
            add ("Download the new version", [] { Updates::openDownload(); }, c.x + 186, c.y + 2, 84, 23)->draw = [] (Graphics& g, Btn&) { pill (g, { 0, 0, 84, 23 }, ON); txt (g, "Download", 0, 0, 84, 23, 12, semi, INK, Justification::centred); };
            c.y += 27;
        }
        note ("Looks at GitHub at most once a day.");
        card.draw = [this, labels, head] (Graphics& g)
        {
            txt (g, "Updates", (float) head.x, (float) head.y - 4, 270, 20, 12.5f, semi, GREY);
            txt (g, "Settings", 26, 20, 200, 20, 15, bold, ON); txt (g, "Bedre " JucePlugin_VersionString, 110, 21, 120, 20, 11.5f, medium, GREY); const char* n[] = { "Outputs", "Grooves and sounds", "Playing and window" }; for (int i = 0; i < 3; ++i) txt (g, n[i], 26 + (float) i * 309, 56, 270, 20, 12.5f, semi, GREY);
            g.setColour (Colour (0xff2e333b)); for (auto& l : *labels) g.fillRect (l.second.x, l.second.y, 270, 1); for (size_t i = 0; i < lines.size(); ++i) g.fillRect (linesX[i], lines[i], 270, 1);
            for (auto& l : *labels) txt (g, l.first, (float) l.second.x, (float) l.second.y, 200, 27, 12.5f, medium, ON);
            for (auto& b : backs) pill (g, b, PILL);
            for (auto& t : notes) { juce::AttributedString a; a.append (t.first, font (11.5f, medium), Colour (GREY)); a.setLineSpacing (2); a.draw (g, t.second); }
        };
        update = [this] { repaintAll(); };
    }

    juce::Image behind; std::function<void()> update;
    juce::Component row; juce::Viewport shelf; juce::TextEditor name; Btn* save = nullptr; int shown = 0;
    std::vector<std::unique_ptr<Btn>> buttons, mine; std::vector<std::unique_ptr<Slide>> slides; std::vector<std::unique_ptr<juce::ComboBox>> combos;
    std::vector<Rect> backs; std::vector<int> lines, linesX; std::vector<std::pair<String, Rect>> notes;
};

//==============================================================================
BedreEditor::BedreEditor (BedreProcessor& q) : AudioProcessorEditor (q), p (q)
{
    setLookAndFeel (&look); main = std::make_unique<MainView> (*this); addAndMakeVisible (*main);
    setOpaque (true); setResizable (true, false); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    const int z = juce::jlimit (50, 200, p.library->settings.getIntValue ("size", 100)); setSize (W * z / 100, H * z / 100);
    updates->look (p.library->settings); startTimerHz (30);
}
BedreEditor::~BedreEditor() { stopTimer(); window.reset(); main.reset(); setLookAndFeel (nullptr); }
void BedreEditor::setZoom (int z) { p.library->settings.setValue ("size", z); setSize (W * z / 100, H * z / 100); }
void BedreEditor::resized() { const auto t = juce::AffineTransform::scale ((float) getWidth() / W); if (main) main->setTransform (t); if (window) window->setTransform (t); }
void BedreEditor::open (Panel k, int d)
{
    if (d >= 0) drum = d;
    // built a moment later: the click that asked for it may come from the window that goes away
    juce::MessageManager::callAsync ([safe = SafePointer<BedreEditor> (this), k]
    {
        if (safe == nullptr) return; auto& s = *safe; s.window.reset(); s.panel = k; if (k == Panel::none) return;
        s.window = std::make_unique<Window> (s, k, s.drum); s.addAndMakeVisible (*s.window); s.resized(); s.window->grabKeyboardFocus();
    });
}
void BedreEditor::showUpdate() { main->showUpdate(); }
void BedreEditor::timerCallback()
{
    if (const int v = p.version.load(); v != seen) { seen = v; main->refresh(); if (window) window->refresh(); }
    main->tick();
    if (updates->collect (p.library->settings)) { showUpdate(); if (panel == Panel::settings) open (panel); }
}
std::vector<int> BedreEditor::found() const
{
    std::vector<int> r; const auto q = query.trim(); const auto& l = *p.library;
    for (size_t i = 0; i < l.families.size(); ++i) { const auto& f = l.families[i]; if ((style < 0 || f.group == style) && f.bpm >= tempos[tempo].lo && f.bpm <= tempos[tempo].hi && (q.isEmpty() || (f.name + " " + l.groups[f.group] + " " + f.signature()).containsIgnoreCase (q))) r.push_back ((int) i); }
    return r;
}
void BedreEditor::stepGroove (int by)
{
    const auto l = found(); if (l.empty()) return; const auto it = std::find (l.begin(), l.end(), p.family); const int n = (int) l.size();
    pickFamily (l[(size_t) (it == l.end() ? 0 : ((int) (it - l.begin()) + by + n) % n)], false);
}
void BedreEditor::pickFamily (int f, bool play) { const bool was = p.isPlaying(); p.family = f; p.section = 1; p.variation = 0; if (play || was) p.startGroove(); ++p.version; }
