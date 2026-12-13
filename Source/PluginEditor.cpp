#include "PluginEditor.h"
#include "Palette.h"

using namespace myr;

namespace
{
juce::Colour toColour (std::uint32_t c) { return juce::Colour (0xff000000u | c); }

struct Panel { int x; const char* title; const char* sub; int onParam; };
constexpr Panel kPanels[] = { { 3,   "1 RUST", "CRUNCH",    p_rustOn },
                              { 115, "2 TAPE", "WORN REEL", p_tapeOn },
                              { 227, "3 SWAY", "DOUBLE",    p_swayOn },
                              { 339, "4 HAZE", "ECHO+ROOM", p_hazeOn } };
} // namespace

MoyariEditor::MoyariEditor (MoyariProcessor& p) : juce::AudioProcessorEditor (p), processor (p)
{
    // ── 部品の配置(450×380 の座標) ──
    auto knob = [this] (int param, int cx, int cy, int r, const char* label)
    { controls.push_back ({ Type::knob, param, { cx - 20, cy - r - 2, 40, r * 2 + 14 }, r, label }); };

    const int knobParams[4][4] = { { p_drive, p_tone, p_level, -1 }, { p_wobble, p_rot, p_muffle, p_hiss },
                                   { p_rate, p_depth, p_swayMix, -1 }, { p_time, p_repeat, p_space, p_hazeMix } };
    const char* knobLabels[4][4] = { { "DRIVE", "TONE", "LEVEL", "" }, { "WOBBLE", "ROT", "MUFFLE", "HISS" },
                                     { "RATE", "DEPTH", "MIX", "" }, { "TIME", "REPEAT", "SPACE", "MIX" } };
    for (int s = 0; s < 4; ++s)
    {
        for (int k = 0; k < 4; ++k)
            if (knobParams[s][k] >= 0)
                knob (knobParams[s][k], kPanels[s].x + (k % 2 == 0 ? 29 : 79), 230 + (k / 2) * 39, 11, knobLabels[s][k]);
        controls.push_back ({ Type::footswitch, kPanels[s].onParam, { kPanels[s].x + 40, 292, 30, 30 }, 13, "" });
    }
    controls.push_back ({ Type::choice, p_swayMode, { 285, 261, 46, 15 }, 0, "" });
    knob (p_input, 26, 348, 11, "INPUT");
    knob (p_fade, 225, 347, 13, "FADE");
    knob (p_output, 420, 348, 11, "OUTPUT");
    controls.push_back ({ Type::choice, p_inSource, { 122, 343, 46, 15 }, 0, "" });

    controls.push_back ({ Type::presetPrev, kTargetPrev, { 260, 7, 14, 14 }, 0, "" });
    controls.push_back ({ Type::presetName, -1,          { 275, 7, 90, 14 }, 0, "" });
    controls.push_back ({ Type::presetNext, kTargetNext, { 366, 7, 14, 14 }, 0, "" });
    controls.push_back ({ Type::learn,      -1,          { 388, 7, 54, 14 }, 0, "" });

    look.setColour (juce::PopupMenu::backgroundColourId, toColour (colour::lcd));
    look.setColour (juce::PopupMenu::textColourId, toColour (colour::lcdText));
    look.setColour (juce::PopupMenu::headerTextColourId, toColour (colour::title));
    look.setColour (juce::PopupMenu::highlightedBackgroundColourId, toColour (colour::knobDark));
    look.setColour (juce::PopupMenu::highlightedTextColourId, toColour (colour::title));
    setLookAndFeel (&look);

    setResizable (true, true);
    setResizeLimits (kCanvasW + 90, kCanvasH + 76, kCanvasW * 4, kCanvasH * 4);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (kCanvasW) / kCanvasH);
    setSize (kCanvasW * 2, kCanvasH * 2);
    render();
    startTimerHz (24);
}

MoyariEditor::~MoyariEditor()
{
    stopTimer();
    juce::PopupMenu::dismissAllActiveMenus();
    if (dragged >= 0) processor.param (controls[static_cast<size_t> (dragged)].target).endChangeGesture();
    processor.setLearnTarget (-1);
    setLookAndFeel (nullptr);
}

void MoyariEditor::timerCallback()
{
    time += 1.0f / 24.0f;
    inMeter = juce::jmax (processor.takeInputPeak(), inMeter * 0.82f);
    outMeter = juce::jmax (processor.takeOutputPeak(), outMeter * 0.82f);

    // 音の処理側で割り当てが終わったら、少しのあいだ結果を表示する
    if (waiting >= 0 && processor.getLearnTarget() < 0) { assigned = waiting; assignedTicks = 48; waiting = -1; }
    if (assignedTicks > 0) --assignedTicks;

    render();
    repaint();
}

void MoyariEditor::drawKnob (const Control& c)
{
    auto& r = raster;
    const float cx = static_cast<float> (c.area.getCentreX()), cy = static_cast<float> (c.area.getY() + c.radius + 2);
    const float radius = static_cast<float> (c.radius);
    const float v = processor.param (c.target).getValue();
    r.octagon (cx + 1, cy + 2, radius + 2, colour::edge);
    r.octagon (cx, cy, radius + 1, colour::knobDark);
    r.octagon (cx, cy - 1, radius - 1, colour::knob);
    r.octagon (cx - 2, cy - 3, radius * 0.35f, colour::knobLit);
    const float a = juce::degreesToRadians (135.0f + 270.0f * v);
    r.line (cx - 0.5f, cy - 1.5f, cx + std::cos (a) * (radius - 2) - 0.5f, cy - 1.5f + std::sin (a) * (radius - 2), colour::pointer, 2);
    r.text (static_cast<int> (cx), static_cast<int> (cy + radius) + 3, c.label, colour::ink, 0);
}

juce::String MoyariEditor::describe (int target) const
{
    if (target == kTargetPrev) return "PRESET <";
    if (target == kTargetNext) return "PRESET >";
    return kParams[target].label;
}

void MoyariEditor::render()
{
    auto& r = raster;
    scene.draw (sceneRaster, time, outMeter, processor.value (p_hazeOn) > 0.5f ? processor.value (p_hazeMix) : 0.0f,
                processor.value (p_fade));
    std::copy (sceneRaster.px.begin(), sceneRaster.px.end(), r.px.begin());

    r.rect (0, Scene::kHeight, kCanvasW, kCanvasH - Scene::kHeight, colour::body);
    r.rect (0, Scene::kHeight, kCanvasW, 2, colour::edge);
    r.text (10, 8, "MOYARI", colour::title, -1, 2);
    r.text (11, 27, "ANEMOIA GUITAR EFFECTS", colour::title);

    for (const auto& panel : kPanels)
    {
        const float x = static_cast<float> (panel.x);
        r.poly ({ { x + 4, 190 }, { x + 105, 190 }, { x + 109, 194 }, { x + 109, 331 }, { x, 331 }, { x, 194 } }, colour::edge);
        r.poly ({ { x + 4, 191 }, { x + 104, 191 }, { x + 108, 195 }, { x + 108, 330 }, { x + 1, 330 }, { x + 1, 195 } }, colour::panel);
        r.text (panel.x + 54, 195, panel.title, colour::ink, 0);
        r.text (panel.x + 54, 205, panel.sub, colour::dim, 0);
    }

    auto lcdBox = [&r] (juce::Rectangle<int> a, const juce::String& text, bool lit)
    {
        r.rect (a.getX(), a.getY(), a.getWidth(), a.getHeight(), lit ? colour::knobDark : colour::lcd);
        r.text (a.getCentreX(), a.getY() + (a.getHeight() - 7) / 2, text.toRawUTF8(), lit ? colour::title : colour::lcdText, 0);
    };

    for (const auto& c : controls)
    {
        switch (c.type)
        {
            case Type::knob: drawKnob (c); break;
            case Type::footswitch:
            {
                const bool on = processor.value (c.target) > 0.5f;
                const float cx = static_cast<float> (c.area.getCentreX()), cy = static_cast<float> (c.area.getCentreY());
                r.octagon (cx, cy + 1, 14, colour::edge);
                r.octagon (cx, cy, 12, on ? colour::capOn : colour::capOff);
                r.octagon (cx, cy, 7, colour::body);
                r.rect (c.area.getRight() + 7, static_cast<int> (cy) - 3, 6, 6, on ? colour::lampOn : colour::lampOff);
                r.text (c.area.getX() - 8, static_cast<int> (cy) - 3, on ? "ON" : "OFF", colour::dim, 1);
                break;
            }
            case Type::choice:
                lcdBox (c.area, processor.param (c.target).getCurrentValueAsText().toUpperCase(), false);
                break;
            case Type::presetPrev: lcdBox (c.area, "<", false); break;
            case Type::presetNext: lcdBox (c.area, ">", false); break;
            case Type::presetName: lcdBox (c.area, kPresets[processor.getCurrentProgram()].name, false); break;
            case Type::learn:      lcdBox (c.area, "LEARN", learnMode); break;
        }
    }

    // メーター
    auto meter = [&r] (int x, float level)
    {
        const float db = juce::Decibels::gainToDecibels (level, -60.0f);
        const int lit = juce::jlimit (0, 12, juce::roundToInt ((db + 48.0f) / 4.0f));
        for (int i = 0; i < 12; ++i)
            r.rect (x + i * 4, 347, 3, 7, i < lit ? (i > 9 ? colour::lampOn : colour::knobDark) : colour::meterOff);
    };
    meter (50, inMeter);
    r.text (100, 347, "IN", colour::dim);
    meter (350, outMeter);
    r.text (346, 347, "OUT", colour::dim, 1);

    // 右上の小さな表示窓: つまみの値、または MIDI LEARN の案内
    juce::String message;
    const int focus = dragged >= 0 ? dragged : hovered;
    if (waiting >= 0)
        message = describe (waiting) + (acceptsNote (waiting) ? ": PRESS A PAD / CC" : ": MOVE A KNOB");
    else if (assignedTicks > 0)
    {
        const auto& map = processor.getMidiMap();
        const int cc = map.ccFor (assigned), note = map.noteFor (assigned);
        message = describe (assigned) + (cc >= 0 ? " = CC " + juce::String (cc) : note >= 0 ? " = NOTE " + juce::String (note) : juce::String (" CLEARED"));
    }
    else if (learnMode)
        message = "CLICK A CONTROL TO LEARN";
    else if (focus >= 0 && controls[static_cast<size_t> (focus)].type == Type::knob)
    {
        const int i = controls[static_cast<size_t> (focus)].target;
        message = juce::String (kParams[i].label) + " " + processor.param (i).getCurrentValueAsText().toUpperCase();
    }
    if (message.isNotEmpty())
    {
        const int width = Raster::textWidth (message.toRawUTF8()) + 8;
        lcdBox ({ 442 - width, 24, width, 13 }, message, false);
    }

    if (learnMode) drawLearnMarks();

    juce::Image::BitmapData bits (image, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < kCanvasH; ++y)
        for (int x = 0; x < kCanvasW; ++x)
            bits.setPixelColour (x, y, toColour (r.px[static_cast<size_t> (y * kCanvasW + x)]));
}

void MoyariEditor::drawLearnMarks()
{
    const auto& map = processor.getMidiMap();
    for (const auto& c : controls)
    {
        if (c.target < 0) continue;
        const bool isWaiting = c.target == waiting;
        auto a = c.area;
        raster.frame (a.getX(), a.getY(), a.getWidth(), a.getHeight(), isWaiting ? colour::lampOn : colour::knobDark);
        if (isWaiting) raster.frame (a.getX() - 1, a.getY() - 1, a.getWidth() + 2, a.getHeight() + 2, colour::lampOn);

        const int cc = map.ccFor (c.target), note = map.noteFor (c.target);
        if (cc < 0 && note < 0) continue;
        const juce::String tag = (cc >= 0 ? "C" : "N") + juce::String (cc >= 0 ? cc : note);
        const int width = Raster::textWidth (tag.toRawUTF8()) + 3;
        raster.rect (a.getCentreX() - width / 2, a.getY() - 3, width, 9, colour::lcd);
        raster.text (a.getCentreX(), a.getY() - 2, tag.toRawUTF8(), colour::lcdText, 0);
    }
}

void MoyariEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    g.drawImage (image, getLocalBounds().toFloat());
}

int MoyariEditor::controlAt (juce::Point<float> screen) const
{
    const juce::Point<int> p (static_cast<int> (screen.x * kCanvasW / static_cast<float> (getWidth())),
                              static_cast<int> (screen.y * kCanvasH / static_cast<float> (getHeight())));
    for (size_t i = 0; i < controls.size(); ++i)
        if (controls[i].area.contains (p)) return static_cast<int> (i);
    return -1;
}

void MoyariEditor::setParam (int index, float normalised)
{
    auto& p = processor.param (index);
    p.beginChangeGesture();
    p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
    p.endChangeGesture();
}

void MoyariEditor::mouseDown (const juce::MouseEvent& e)
{
    const int i = controlAt (e.position);
    if (i < 0) return;
    const auto c = controls[static_cast<size_t> (i)];

    if (e.mods.isPopupMenu()) { if (c.target >= 0) showLearnMenu (c.target); return; }

    if (c.type == Type::learn)
    {
        learnMode = ! learnMode;
        waiting = -1;
        assignedTicks = 0;
        processor.setLearnTarget (-1);
    }
    else if (learnMode && c.target >= 0)
    {
        waiting = c.target;
        assignedTicks = 0;
        processor.setLearnTarget (waiting);
    }
    else if (c.type == Type::knob)
    {
        dragged = i;
        dragValue = processor.param (c.target).getValue();
        lastDragY = e.y;
        processor.param (c.target).beginChangeGesture();
    }
    else if (c.type == Type::footswitch || c.type == Type::choice)
    {
        auto& p = processor.param (c.target);
        const int steps = juce::jmax (2, p.getNumSteps());
        const int current = juce::roundToInt (p.getValue() * static_cast<float> (steps - 1));
        setParam (c.target, static_cast<float> ((current + 1) % steps) / static_cast<float> (steps - 1));
    }
    else if (c.type == Type::presetPrev) processor.stepPreset (-1);
    else if (c.type == Type::presetNext) processor.stepPreset (1);
    else if (c.type == Type::presetName) showPresetMenu();

    render();
    repaint();
}

void MoyariEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged < 0) return;
    // 上下にドラッグ。Shift を押すと細かく動く
    const float speed = e.mods.isShiftDown() ? 0.0008f : 0.005f;
    dragValue = juce::jlimit (0.0f, 1.0f, dragValue + static_cast<float> (lastDragY - e.y) * speed);
    lastDragY = e.y;
    processor.param (controls[static_cast<size_t> (dragged)].target).setValueNotifyingHost (dragValue);
    render();
    repaint();
}

void MoyariEditor::mouseUp (const juce::MouseEvent&)
{
    if (dragged < 0) return;
    processor.param (controls[static_cast<size_t> (dragged)].target).endChangeGesture();
    dragged = -1;
}

void MoyariEditor::mouseMove (const juce::MouseEvent& e) { hovered = controlAt (e.position); }
void MoyariEditor::mouseExit (const juce::MouseEvent&)   { hovered = -1; }

// ダブルクリックで、今のプリセットの値に戻す
void MoyariEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = controlAt (e.position);
    if (i < 0 || learnMode || controls[static_cast<size_t> (i)].type != Type::knob) return;
    const int t = controls[static_cast<size_t> (i)].target;
    auto& p = processor.param (t);
    setParam (t, t < kNumPresetParams ? p.convertTo0to1 (kPresets[processor.getCurrentProgram()].values[t]) : p.getDefaultValue());
}

void MoyariEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const int i = controlAt (e.position);
    if (i < 0 || learnMode || dragged >= 0 || controls[static_cast<size_t> (i)].type != Type::knob) return;
    const int t = controls[static_cast<size_t> (i)].target;
    setParam (t, processor.param (t).getValue() + (wheel.deltaY > 0 ? 0.02f : -0.02f));
}

void MoyariEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const int current = processor.getCurrentProgram();
    for (int c = 0; c < kNumCategories; ++c)
    {
        juce::PopupMenu sub;
        for (int k = 0; k < kPresetsPerCategory; ++k)
        {
            const int index = c * kPresetsPerCategory + k;
            sub.addItem (index + 1, kPresets[index].name, true, index == current);
        }
        menu.addSubMenu (kCategoryNames[c], sub, true, nullptr, current / kPresetsPerCategory == c);
    }
    menu.setLookAndFeel (&look);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                        [safe = juce::Component::SafePointer<MoyariEditor> (this)] (int result)
                        {
                            if (safe != nullptr && result > 0) safe->processor.loadPreset (result - 1);
                        });
}

void MoyariEditor::showLearnMenu (int target)
{
    const auto& map = processor.getMidiMap();
    const int cc = map.ccFor (target), note = map.noteFor (target);
    juce::PopupMenu menu;
    menu.addSectionHeader (describe (target) + (cc >= 0 ? "  (CC " + juce::String (cc) + ")" : note >= 0 ? "  (NOTE " + juce::String (note) + ")" : juce::String()));
    menu.addItem (1, "MIDI LEARN");
    menu.addItem (2, "Remove assignment", cc >= 0 || note >= 0);
    menu.addItem (3, "Clear all assignments");
    menu.setLookAndFeel (&look);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                        [safe = juce::Component::SafePointer<MoyariEditor> (this), target] (int result)
                        {
                            if (safe == nullptr || result == 0) return;
                            if (result == 1) { safe->waiting = target; safe->processor.setLearnTarget (target); }
                            else
                            {
                                if (result == 2) safe->processor.getMidiMap().remove (target);
                                else safe->processor.getMidiMap().clear();
                                safe->waiting = -1;
                                safe->processor.setLearnTarget (-1);
                                safe->assigned = target;
                                safe->assignedTicks = 36;
                            }
                        });
}
