#include "Editor.h"
using juce::String; using juce::Rectangle;

// The list of keys: Windows > Keys, or F1.
struct KeysList : juce::Component
{
    struct Row { const char* key; const char* does; }; static const std::vector<Row>& rows()
    {
        static const std::vector<Row> r {
            { nullptr, "Views" }, { "Tab + 1 to 5", "Channel, Sound, Effects, Files, LFO" }, { "Tab + 6", "Code clips, and back to the grid" }, { "Tab + 7", "Code terminal" }, { "Tab + P", "Patterns: code that plays the instruments" }, { "Tab + 8", "Sample editor" }, { "Tab + 9", "Sheet music" }, { "Tab + 0", "SuperCollider help" }, { "Tab + M", "Mixer, and back to the grid" }, { "Tab + V", "Video, and back to the grid" }, { "Alt + number, M or V", "The same, also while you type code" }, { "F1", "This list" },
            { nullptr, "Playing" }, { "Space", "Play or stop" }, { "F12", "Stop all sound, in every window" }, { "Shift + Space", "Play from the cursor" }, { "Esc or /", "Rec / edit on or off" }, { "Z row, Q row", "Notes, two octaves" }, { "Alt + up, down", "Select the instrument above or below" }, { "Alt + Shift + up, down", "Move the instrument up or down the list" }, { "[  ]", "Octave down, up" }, { "A", "Note off" },
            { nullptr, "The grid" }, { "Arrows, Page Up / Down", "Move" }, { "Tab, Shift + Tab", "Next track, the one before" }, { ",  .", "Velocity down, up" }, { ";  '", "Chance down, up" }, { "-  =", "Advance: fewer or more steps after each note" }, { "Shift + arrows", "Select" }, { "Ctrl + A, C, X, V", "Select all, copy, cut, paste" }, { "Delete", "Clear and move on" }, { "Insert, Shift + Backspace", "Push the steps down, pull them up" }, { "Ctrl + Z, Ctrl + Y", "Undo, redo" },
            { nullptr, "The song" }, { "Ctrl + left, right", "Block before, after. With Shift: select" }, { "Ctrl + D", "Duplicate the selected blocks" }, { "Ctrl + G", "Group the picked tracks. With Shift: ungroup" }, { "Ctrl + S, Ctrl + O", "Save, open" },
            { nullptr, "The terminal" }, { "Ctrl + Enter", "Run the selection, block or line" }, { "Ctrl + .", "Stop all code" }, { "Ctrl + D", "Help on the word under the cursor" }, { "Ctrl + N, O, S, W", "New, open, save, close a document" }, { "Ctrl + Tab", "Next document" },
            { nullptr, "The sample editor" }, { "Space", "Play the selection" }, { "Delete, Ctrl + T", "Take the selection out, keep only it" }, { "+  -", "Zoom" } };
        return r;
    }
    struct Page : juce::Component
    {
        void paint (juce::Graphics& g) override
        {
            int y = 6; for (auto& r : rows())
            {
                if (r.key == nullptr) { y += 8; g.setFont (sans (15, true)); g.setColour (col::blue); g.drawText (r.does, 14, y, getWidth() - 28, 22, juce::Justification::centredLeft); y += 24; continue; }
                g.setColour (col::bg); g.fillRect (12, y, getWidth() - 24, 20); g.setFont (sans (13, true)); g.setColour (juce::Colours::white); g.drawText (r.key, 20, y, 200, 20, juce::Justification::centredLeft); g.setFont (sans (13)); g.setColour (col::text); g.drawText (r.does, 226, y, getWidth() - 246, 20, juce::Justification::centredLeft); y += 21;
            }
        }
        static int tall() { int y = 16; for (auto& r : rows()) y += r.key == nullptr ? 32 : 21; return y; }
    };
    KeysList() { addAndMakeVisible (port); port.setViewedComponent (&page, false); port.setScrollBarsShown (true, false); }
    void resized() override { port.setBounds (getLocalBounds()); page.setSize (port.getMaximumVisibleWidth(), Page::tall()); } void paint (juce::Graphics& g) override { g.fillAll (col::panel); }
    juce::Viewport port; Page page;
};
juce::Component* makeKeysView() { return new KeysList(); }
