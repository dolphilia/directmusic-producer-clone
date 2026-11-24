#include "IconAssets.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>
#include <tuple>

namespace desktop {
namespace {

juce::File iconRoot()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation(juce::File::currentExecutableFile)
        .getParentDirectory().getSiblingFile("Resources").getChildFile("icons");
   #else
    return juce::File(PRODUCER_ICON_DIRECTORY);
   #endif
}

void applyIconPalette(juce::XmlElement& element, const char* fill, const char* stroke)
{
    if (element.hasAttribute(fill))
        element.setAttribute("fill", element.getStringAttribute(fill));
    if (element.hasAttribute(stroke))
        element.setAttribute("stroke", element.getStringAttribute(stroke));

    for (auto* child : element.getChildIterator())
        applyIconPalette(*child, fill, stroke);
}

std::unique_ptr<juce::Drawable> loadIcon(const char* group, const juce::String& name,
                                        IconState state, bool showOpenFlap)
{
    const auto file = iconRoot().getChildFile(group).getChildFile(name + ".svg");
    if (state == IconState::normal && !showOpenFlap)
        return juce::Drawable::createFromSVGFile(file);

    auto svg = juce::parseXML(file);
    if (svg == nullptr)
        return {};

    if (state == IconState::disabled)
        applyIconPalette(*svg, "data-disabled-fill", "data-disabled-stroke");
    else if (state == IconState::disabledWithColour)
        applyIconPalette(*svg, "data-retained-fill", "data-retained-stroke");

    if (showOpenFlap)
        if (auto* flap = svg->getChildByAttribute("id", "open-flap"))
            flap->removeAttribute("display");

    return juce::Drawable::createFromSVGString(svg->toString());
}

const juce::Drawable* cachedIcon(const char* group, const juce::String& name,
                                 IconState state = IconState::normal, bool showOpenFlap = false,
                                 juce::Colour ink = juce::Colours::black)
{
    // These assets are drawn on the message thread and shared between instances.
    using Key = std::tuple<juce::String, juce::String, IconState, bool, juce::uint32>;
    static std::map<Key, std::unique_ptr<juce::Drawable>> icons;
    auto [entry, inserted] = icons.try_emplace(Key{group, name, state, showOpenFlap, ink.getARGB()});
    if (inserted)
    {
        entry->second = loadIcon(group, name, state, showOpenFlap);
        jassert(entry->second != nullptr);
        if (entry->second != nullptr && ink != juce::Colours::black)
            entry->second->replaceColour(juce::Colours::black, ink);
    }

    return entry->second.get();
}

}

void drawIcon(juce::Graphics& g, IconGroup group, const juce::String& name, int x, int y,
              IconState state, bool showOpenFlap)
{
    if (name.isEmpty())
        return;

    if (const auto* icon = cachedIcon(group == IconGroup::toolbar ? "toolbar" : "tree", name, state, showOpenFlap))
        icon->drawAt(g, static_cast<float>(x), static_cast<float>(y), 1.0f);
}

void drawControlIcon(juce::Graphics& g, const juce::String& name, float x, float y, juce::Colour ink)
{
    if (const auto* icon = cachedIcon("controls", name, IconState::normal, false, ink))
        icon->drawAt(g, x, y, 1.0f);
}

juce::Path controlIconOutline(const juce::String& name)
{
    if (const auto* icon = cachedIcon("controls", name))
        return icon->getOutlineAsPath();
    return {};
}

juce::MouseCursor createIconCursor(const juce::String& name, juce::Point<int> size, juce::Point<int> hotspot)
{
    constexpr int scale = 2;
    const auto* icon = cachedIcon("cursors", name);
    if (icon == nullptr)
        return juce::MouseCursor::NormalCursor;

    juce::Image image(juce::Image::ARGB, size.x * scale, size.y * scale, true);
    juce::Graphics g(image);
    icon->draw(g, 1.0f, juce::AffineTransform::scale(scale));
    return juce::MouseCursor(juce::ScaledImage(image, scale), hotspot);
}

}
