#include "IconAssets.h"
#include "ReskiaRaster.h"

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

juce::Image rasteriseIcon(const juce::String& name, juce::Point<int> size, int scale,
                         const std::function<void(juce::Graphics&)>& draw)
{
    const juce::Rectangle<int> bounds{size.x, size.y};
#if PRODUCER_DESKTOP_RESKIA
    static const bool useReskia =
        juce::SystemStats::getEnvironmentVariable("PRODUCER_RESKIA_CONTROLS", {}) == "1";
    if (useReskia)
    {
        juce::Image image;
        const auto* failure = rasteriseReskiaImage(image, bounds, static_cast<float>(scale), draw);
        if (failure == nullptr)
        {
            juce::Logger::writeToLog("Icon " + name + ": Reskia CPU raster");
            return image;
        }
        juce::Logger::writeToLog("Icon " + name + ": using JUCE after Reskia failure: " + failure);
    }
#else
    juce::ignoreUnused(name);
#endif
    juce::Image image(juce::Image::ARGB, bounds.getWidth() * scale, bounds.getHeight() * scale, true);
    juce::Graphics graphics(image);
    graphics.addTransform(juce::AffineTransform::scale(static_cast<float>(scale)));
    draw(graphics);
    return image;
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

juce::Image createWindowMenuIcon(const juce::String& name, juce::Colour ink)
{
    return rasteriseIcon(name, {12, 12}, 2, [&](juce::Graphics& graphics) {
        drawControlIcon(graphics, name, 1, 1, ink);
    });
}

juce::MouseCursor createIconCursor(const juce::String& name, juce::Point<int> size, juce::Point<int> hotspot)
{
    constexpr int scale = 2;
    const auto* icon = cachedIcon("cursors", name);
    if (icon == nullptr)
        return juce::MouseCursor::NormalCursor;

    const auto image = rasteriseIcon(name, size, scale, [icon](juce::Graphics& graphics) {
        icon->drawAt(graphics, 0, 0, 1);
    });
    return juce::MouseCursor(juce::ScaledImage(image, scale), hotspot);
}

}
