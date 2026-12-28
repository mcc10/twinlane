#include "Help.h"
#include "Core.h"
#include "HelpData.h"
namespace tv
{
using juce::String;
const std::vector<HelpPage>& helpPages()
{
    static const auto all = []
    {
        std::vector<HelpPage> v; const auto lines = juce::StringArray::fromLines (String::fromUTF8 (HelpData::help_md, HelpData::help_mdSize)); for (auto& l : lines) if (l.startsWith ("# ")) v.push_back ({ l.substring (2).trim(), {} }); else if (! v.empty()) v.back().text << l << "\n";
        HelpPage s { "Every setting", "All the settings a clip can have, in the order they stand in. **A** beside a setting automates it, a right-click gives it an LFO, a double-click resets it.\n" }; auto part = [&s] (const char* n, int from, int to) { s.text << "\n## " << n << "\n"; for (int p = from; p <= to; ++p) s.text << "- **" << info (p).name << ".** " << info (p).help << "\n"; }; part ("Picture", pOpacity, pRotate); part ("Colour", pHue, pKey); part ("Moves with the music", pPulseSize, pPulseWarp); part ("Sound", pSound, pSound); part ("Text", pTextSize, pOutline); part ("Video synth", pFreqX, pPixel); part ("Hydra", pKnob1, pKnob4); v.push_back (s); for (auto& p : v) p.text = p.text.trim(); return v;
    }(); return all;
}
struct HelpWindow::Body : juce::Component, juce::ListBoxModel
{
    struct Page : juce::Component
    {
        std::vector<std::pair<juce::TextLayout, int>> parts; void set (const HelpPage& p, int w, const String& find)
        {
            parts.clear(); int y = 14; auto add = [&] (const String& t, float size, bool bold, int left, int after) { juce::AttributedString a; a.setWordWrap (juce::AttributedString::byWord); a.setLineSpacing (3); bool b = false; for (String rest = t; rest.isNotEmpty();) { const int i = rest.indexOf ("**"); const auto x = i < 0 ? rest : rest.substring (0, i); auto put = [&] (const String& s, bool hit) { a.append (s, sans (size, bold || b), hit ? juce::Colour (0xffffd75e) : bold || b ? col::text : juce::Colour (0xffc8cace)); }; for (String u = x; u.isNotEmpty();) { const int h = find.length() > 1 ? u.indexOfIgnoreCase (find) : -1; if (h < 0) { put (u, false); break; } put (u.substring (0, h), false); put (u.substring (h, h + find.length()), true); u = u.substring (h + find.length()); } rest = i < 0 ? String() : rest.substring (i + 2); if (i >= 0) b = ! b; } juce::TextLayout l; l.createLayout (a, (float) (w - 40 - left)); parts.push_back ({ l, y | left << 20 }); y += (int) l.getHeight() + after; };
            add (p.title, 22, true, 0, 10); for (auto line : juce::StringArray::fromLines (p.text)) { line = line.trimEnd(); if (line.isEmpty()) { y += 4; continue; } if (line.startsWith ("## ")) { y += 8; add (line.substring (3), 16, true, 0, 5); } else if (line.startsWith ("- ")) add (String::charToString (0x2022) + "  " + line.substring (2), 15, false, 10, 5); else add (line, 15, false, line[0] >= '0' && line[0] <= '9' ? 10 : 0, 6); } setSize (w, y + 20); repaint();
        }
        void paint (juce::Graphics& g) override { for (auto& [l, at] : parts) { const int y = at & 0xfffff, x = at >> 20; l.draw (g, { 20.0f + (float) x, (float) y, l.getWidth() + 4, l.getHeight() + 4 }); } }
    };
    Body() { addAndMakeVisible (find); find.setTextToShowWhenEmpty ("Search", col::dim); find.setFont (sans (15)); find.onTextChange = [this] { search(); }; addAndMakeVisible (list); list.setModel (this); list.setRowHeight (28); list.setColour (juce::ListBox::backgroundColourId, col::panel); addAndMakeVisible (port); port.setViewedComponent (&page, false); port.setScrollBarsShown (true, false); search(); }
    void search() { const auto t = find.getText().trim(); rows.clear(); const auto& all = helpPages(); for (int k = 0; k < 2; ++k) for (int i = 0; i < (int) all.size(); ++i) { const bool name = all[(size_t) i].title.containsIgnoreCase (t), in = all[(size_t) i].text.containsIgnoreCase (t); if (t.isEmpty() ? k == 0 : k == 0 ? name : ! name && in) rows.push_back (i); } list.updateContent(); list.deselectAllRows(); if (! rows.empty()) list.selectRow (0); list.repaint(); if (rows.empty()) { page.set ({ "Nothing found", "Try a shorter word." }, port.getWidth() - 12, {}); } }
    void go (const String& title) { find.setText ({}, false); search(); for (int i = 0; i < (int) rows.size(); ++i) if (helpPages()[(size_t) rows[(size_t) i]].title == title) list.selectRow (i); }
    int getNumRows() override { return (int) rows.size(); } void paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool on) override { if (r >= (int) rows.size()) return; if (on) { g.setColour (col::blue); g.fillRect (0, 0, w, h - 1); } g.setColour (on ? col::bg : col::text); g.setFont (sans (14)); g.drawText (helpPages()[(size_t) rows[(size_t) r]].title, 12, 0, w - 16, h, juce::Justification::centredLeft); } void selectedRowsChanged (int r) override { if (r >= 0 && r < (int) rows.size()) { now = rows[(size_t) r]; draw(); port.setViewPosition (0, 0); } }
    void draw() { if (port.getWidth() > 60) page.set (helpPages()[(size_t) now], port.getWidth() - 12, find.getText().trim()); }
    void resized() override { auto r = getLocalBounds(); auto l = r.removeFromLeft (230); find.setBounds (l.removeFromTop (40).reduced (8, 6)); list.setBounds (l); port.setBounds (r); draw(); } void paint (juce::Graphics& g) override { g.fillAll (col::bg); g.setColour (col::panel); g.fillRect (0, 0, 230, getHeight()); }
    juce::TextEditor find; juce::ListBox list; juce::Viewport port; Page page; std::vector<int> rows; int now = 0;
};
HelpWindow::HelpWindow() : juce::DocumentWindow ("Twinlane Video help", col::panel, closeButton) { setLookAndFeel (&look); setUsingNativeTitleBar (true); body = new Body(); body->setLookAndFeel (&look); body->setSize (860, 620); setContentOwned (body, true); setResizable (true, false); setResizeLimits (560, 360, 2000, 1600); centreWithSize (getWidth(), getHeight()); }
HelpWindow::~HelpWindow() { body->setLookAndFeel (nullptr); clearContentComponent(); setLookAndFeel (nullptr); }
void HelpWindow::show (const String& t) { body->go (t); setVisible (true); plainDrawing (*this); toFront (true); }
void openHelp (std::unique_ptr<HelpWindow>& w, const String& t) { if (! w) w = std::make_unique<HelpWindow>(); w->show (t); }
} // namespace tv
