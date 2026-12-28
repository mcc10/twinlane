#pragma once
#include "Ui.h"
namespace tv
{
struct HelpPage { juce::String title, text; }; const std::vector<HelpPage>& helpPages(); // text: ## a heading, - a point, **bold**
class HelpWindow : public juce::DocumentWindow // everything in it is part of the program: it works without the internet
{
public:
    HelpWindow(); ~HelpWindow() override; void closeButtonPressed() override { setVisible (false); } void show (const juce::String& title); struct Body;
private:
    Look look; Body* body = nullptr;
};
void openHelp (std::unique_ptr<HelpWindow>&, const juce::String& title);
} // namespace tv
