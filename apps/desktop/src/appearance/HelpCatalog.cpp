#include "HelpCatalog.h"
#include <BinaryData.h>
#include <algorithm>
#include <array>
#include <stdexcept>

namespace desktop {
namespace {

const juce::Array<juce::var>& array(const juce::var& value) {
    if (const auto* items = value.getArray())
        return *items;
    throw std::runtime_error("Expected an array in the help catalog");
}

juce::String string(const juce::var& object, const char* key, bool optional = false) {
    if (object.isObject()) {
        const auto item = object.getProperty(key, {});
        if (optional && item.isVoid())
            return {};
        if (item.isString() && (optional || item.toString().isNotEmpty()))
            return item.toString();
    }
    throw std::runtime_error(std::string("Invalid help catalog field: ") + key);
}

juce::StringArray strings(const juce::var& value) {
    juce::StringArray result;
    for (const auto& entry : array(value)) {
        if (!entry.isString() || entry.toString().isEmpty())
            throw std::runtime_error("Expected nonempty text in the help catalog");
        result.add(entry.toString());
    }
    return result;
}

HelpBlock parseBlock(const juce::var& value) {
    using Type = HelpBlock::Type;
    static constexpr std::array types{
        std::pair{"paragraph", Type::paragraph}, std::pair{"heading", Type::heading},
        std::pair{"list", Type::list}, std::pair{"table", Type::table}, std::pair{"link", Type::link}
    };
    const auto name = string(value, "type");
    const auto type = std::ranges::find_if(types, [&name](const auto& entry) { return name == entry.first; });
    if (type == types.end())
        throw std::runtime_error("Unknown help block type: " + name.toStdString());

    HelpBlock block{type->second, {}, {}, {}, {}};
    switch (block.type) {
        case Type::heading:
            block.anchor = string(value, "anchor");
            block.text = string(value, "text");
            break;
        case Type::link:
            block.target = string(value, "target");
            block.text = string(value, "text");
            break;
        case Type::paragraph:
            block.text = string(value, "text");
            break;
        case Type::list:
            block.rows.push_back(strings(value.getProperty("items", {})));
            if (block.rows.front().isEmpty())
                throw std::runtime_error("Empty help list");
            break;
        case Type::table:
            for (const auto& row : array(value.getProperty("rows", {})))
                block.rows.push_back(strings(row));
            if (block.rows.size() < 2 || !std::ranges::all_of(block.rows, [](const auto& row) { return row.size() == 2; }))
                throw std::runtime_error("Help tables must have two columns and at least one data row");
            break;
    }
    return block;
}

bool validId(const juce::String& text) {
    return text.isNotEmpty() && text.containsOnly("abcdefghijklmnopqrstuvwxyz0123456789-");
}

}

HelpCatalog HelpCatalog::parse(const juce::String& json) {
    juce::var content;
    if (const auto status = juce::JSON::parse(json, content); status.failed())
        throw std::runtime_error(status.getErrorMessage().toStdString());

    HelpCatalog catalog;
    for (const auto& entry : array(content)) {
        HelpTopic topic{
            string(entry, "id"), string(entry, "parent", true), string(entry, "title"),
            strings(entry.getProperty("keywords", {})), {}, {}
        };
        if (!validId(topic.id) || !catalog.ids_.emplace(topic.id, catalog.topics_.size()).second)
            throw std::runtime_error("Invalid or duplicate help topic: " + topic.id.toStdString());
        juce::StringArray anchors;
        for (const auto& value : array(entry.getProperty("body", {}))) {
            auto block = parseBlock(value);
            if (block.type == HelpBlock::Type::heading) {
                if (!validId(block.anchor) || anchors.contains(block.anchor))
                    throw std::runtime_error("Invalid or duplicate help anchor in " + topic.id.toStdString());
                anchors.add(block.anchor);
            }
            topic.searchableText += "\n" + block.text;
            for (const auto& row : block.rows)
                topic.searchableText += "\n" + row.joinIntoString(" ");
            topic.body.push_back(std::move(block));
        }
        if (topic.body.empty())
            throw std::runtime_error("Empty help topic: " + topic.id.toStdString());
        catalog.topics_.push_back(std::move(topic));
    }

    const auto* home = catalog.find("home");
    if (home == nullptr || home->parent.isNotEmpty())
        throw std::runtime_error("Expected a root help topic named home");
    for (const auto& topic : catalog.topics_) {
        auto* ancestor = &topic;
        for (std::size_t depth = 0; ancestor != home; ++depth) {
            ancestor = catalog.find(ancestor->parent);
            if (ancestor == nullptr || depth >= catalog.topics_.size())
                throw std::runtime_error("Help topic is outside the contents tree: " + topic.id.toStdString());
        }
        for (const auto& block : topic.body) {
            if (block.type == HelpBlock::Type::link && !catalog.containsTarget(block.target))
                throw std::runtime_error("Unresolved help link: " + block.target.toStdString());
        }
    }
    return catalog;
}

const HelpCatalog& HelpCatalog::bundled(bool japanese) {
    static const auto english = parse(juce::String::fromUTF8(ProducerHelpData::catalog_json,
                                                            ProducerHelpData::catalog_jsonSize));
    if (!japanese)
        return english;

    static const auto translated = [] {
        auto catalog = parse(juce::String::fromUTF8(ProducerHelpData::catalog_ja_json,
                                                   ProducerHelpData::catalog_ja_jsonSize));
        for (auto& topic : catalog.topics_) {
            if (const auto* source = english.find(topic.id)) {
                topic.keywords.add(source->title);
                topic.keywords.addArray(source->keywords);
                topic.keywords.removeDuplicates(true);
            }
        }
        return catalog;
    }();
    return translated;
}

const HelpTopic* HelpCatalog::find(const juce::String& id) const {
    const auto found = ids_.find(id);
    return found == ids_.end() ? nullptr : &topics_[found->second];
}

bool HelpCatalog::containsTarget(const juce::String& reference) const {
    const auto* topic = find(reference.upToFirstOccurrenceOf("#", false, false));
    if (topic == nullptr)
        return false;
    if (!reference.containsChar('#'))
        return true;
    const auto anchor = reference.fromFirstOccurrenceOf("#", false, false);
    return std::ranges::any_of(topic->body, [&anchor](const auto& block) {
        return block.type == HelpBlock::Type::heading && block.anchor == anchor;
    });
}

std::vector<const HelpTopic*> HelpCatalog::matching(const juce::String& input, bool includeBody) const {
    const auto query = input.trim();
    if (includeBody && query.isEmpty())
        return {};
    auto words = juce::StringArray::fromTokens(query, " \t\r\n", "\"");
    for (auto& word : words)
        word = word.unquoted();
    words.removeEmptyStrings();

    std::vector<std::pair<int, const HelpTopic*>> matches;
    for (const auto& topic : topics_) {
        if (topic.id == "home")
            continue;
        const auto terms = topic.title + "\n" + topic.keywords.joinIntoString("\n");
        const auto matchesTerms = [&terms](const auto& word) { return terms.containsIgnoreCase(word); };
        if (!std::ranges::all_of(words, [&](const auto& word) {
                return matchesTerms(word) || (includeBody && topic.searchableText.containsIgnoreCase(word));
            }))
            continue;
        int score = 7;
        if (topic.title.equalsIgnoreCase(query))
            score = 0;
        else if (topic.title.startsWithIgnoreCase(query))
            score = 1;
        else if (topic.title.containsIgnoreCase(query))
            score = 2;
        else if (topic.keywords.contains(query, true))
            score = 3;
        else if (terms.containsIgnoreCase(query))
            score = 4;
        else if (std::ranges::all_of(words, matchesTerms))
            score = 5;
        else if (topic.searchableText.containsIgnoreCase(query))
            score = 6;
        matches.emplace_back(score, &topic);
    }
    std::ranges::sort(matches, [](const auto& left, const auto& right) {
        if (left.first != right.first)
            return left.first < right.first;
        if (left.first == 1 && left.second->title.length() != right.second->title.length())
            return left.second->title.length() < right.second->title.length();
        const auto order = left.second->title.compareIgnoreCase(right.second->title);
        return order == 0 ? left.second->id < right.second->id : order < 0;
    });
    std::vector<const HelpTopic*> result;
    result.reserve(matches.size());
    for (const auto& match : matches)
        result.push_back(match.second);
    return result;
}

}
