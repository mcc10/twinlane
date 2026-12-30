#pragma once
#include <juce_graphics/juce_graphics.h>

// Sheet music as pictures: MusicXML goes in, pages of shapes and words come out. Verovio engraves it; what draws and saves the pages is here.
namespace tl
{
struct EngravedPage
{
    struct Shape { juce::Path path; juce::Rectangle<float> area; };
    struct Word { juce::String text; float x = 0, y = 0, size = 10; bool bold = false, italic = false; }; // y is the line it stands on
    std::vector<Shape> shapes; std::vector<Word> words;
};
struct Engraved
{
    float w = 2159, h = 2794;                                                      // of a page, in tenths of a millimetre
    std::vector<EngravedPage> pages; juce::String problem;
    struct Moment { double at = 0; int page = 0; float x = 0, top = 0, bottom = 0; bool bar = false; }; std::vector<Moment> moments; // where the notes and bars stand; at in quarters
    struct Head { int page = 0; juce::Rectangle<float> area; juce::String id; }; std::vector<Head> heads; struct Lines { int page = 0, staff = 0; juce::Rectangle<float> area; }; std::vector<Lines> lines; // note heads, and the five lines of every staff in every bar; staff: counted from 0 down the page
    double timeBetween (int page, float x, float y) const; /* as timeAt, but also between the notes */ struct Place { int page = -1; float x = 0, top = 0, bottom = 0; }; Place placeOf (double quarters) const;
    double timeAt (int page, float x, float y) const;                              // of the nearest note, or -1
};
struct EngraveStyle { bool hand = false, letter = true, landscape = false; int size = 100; /* percent */ bool operator== (const EngraveStyle&) const = default; };
std::shared_ptr<const Engraved> engrave (const juce::String& musicXml, const EngraveStyle&); // takes a moment: not for the message thread
void drawPage (juce::Graphics&, const Engraved&, int page, float scale);           // black on whatever is there; scale: points for a tenth of a millimetre
bool savePdf (const Engraved&, const juce::File&, const juce::String& title);
} // namespace tl
