#pragma once
#include "Editor.h"
#include "PdDoc.h"
// The Pd patch editor: a row of buttons over the patch itself.
struct PdPane : juce::Component
{
    explicit PdPane (tl::PatchPlug&); ~PdPane() override; void show (const juce::String& file); juce::String text() const; std::function<void (const juce::String&)> onChange; // onChange: play this from now on
    void resized() override; void paint (juce::Graphics&) override;
private:
    struct Sheet; friend struct Sheet; tl::PatchPlug& plug; std::unique_ptr<Sheet> sheet; juce::Viewport view; Btn obj { "+ Object" }, msg { "+ Message" }, num { "+ Number" }, note { "+ Comment" }, undoB { "Undo" }, redoB { "Redo" }, up { "Back up" }; juce::Rectangle<int> hint; std::vector<juce::String> past; int at = -1;
    void ask(), keep(), commit(), step (int by), refresh();
};
