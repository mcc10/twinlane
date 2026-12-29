#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
// Everything in a menu, at any depth, as one list that narrows as you type. Used for instruments: New and Replace.
struct InstFinder : juce::Component, juce::ListBoxModel, juce::KeyListener
{
    struct Item { juce::String title, group, about; std::function<void()> act; juce::Colour colour; bool head = false, asks = false; }; // asks: it opens something else, so the search closes
    InstFinder (juce::Component& owner, const juce::String& where, const juce::PopupMenu& from, std::function<void()> menu, std::function<void()> closed, std::function<void()> heard); // where: what it fills. heard: play a note of what was chosen
    void add (Item i) { all.push_back (std::move (i)); } void begin() { fill(); find.grabKeyboardFocus(); }
    void soundsFrom (const juce::File& folder, std::function<void (juce::File)> chosen); // reads the names in the background
    static void flatten (const juce::PopupMenu&, const juce::String& path, std::vector<Item>&); std::vector<Item> look (const juce::String& words) const; int count() const { return (int) all.size(); } bool remembers = true; juce::String hint { "Find an instrument or a sound" }; // remembers: what is chosen comes back under Lately
    void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&, juce::Component*) override; int getNumRows() override { return (int) items.size(); } void listBoxItemClicked (int k, const juce::MouseEvent&) override { go (k, false); } void paintListBoxItem (int, juce::Graphics&, int w, int h, bool on) override;
private:
    void fill(), go (int k, bool close), leave(); juce::Component& owner; juce::String title, info; juce::TextEditor find; juce::ListBox list; juce::TextButton shut { "Done" }, tree { "Menu" }; std::vector<Item> all, sounds, items; std::function<void()> onClosed, onHeard; juce::String last;
};
