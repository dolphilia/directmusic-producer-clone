#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include <vector>

namespace desktop {

struct HelpBlock {
    enum class Type { paragraph, heading, list, table, link };

    Type type;
    juce::String text, anchor, target;
    std::vector<juce::StringArray> rows;
};

struct HelpTopic {
    juce::String id, parent, title;
    juce::StringArray keywords;
    std::vector<HelpBlock> body;
    juce::String searchableText;
};

class HelpCatalog {
public:
    static HelpCatalog parse(const juce::String& json);
    static const HelpCatalog& bundled(bool japanese = false);
    const HelpTopic* find(const juce::String& id) const;
    bool containsTarget(const juce::String& reference) const;
    const std::vector<HelpTopic>& topics() const { return topics_; }
    std::vector<const HelpTopic*> matching(const juce::String& query, bool includeBody) const;

private:
    std::vector<HelpTopic> topics_;
    std::map<juce::String, std::size_t> ids_;
};

}
