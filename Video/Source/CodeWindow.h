#pragma once
#include "VideoProcessor.h"
#include "Render.h"
#include "Ui.h"
namespace tv
{
class CodeWindow : public juce::DocumentWindow // where the code of Hydra clips is written. It shows the one that is chosen
{
public:
    CodeWindow (VideoProcessor&, Renderer&); ~CodeWindow() override; void closeButtonPressed() override { setVisible (false); } void open (int clip); struct Body; Body* body = nullptr;
    void run(); void type (const String&); String text() const, status() const; // for the tests: as if by hand
private:
    Look look;
};
} // namespace tv
