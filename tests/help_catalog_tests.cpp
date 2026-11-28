#include "../apps/desktop/src/appearance/HelpCatalog.h"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {

void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

void rejects(const juce::String& source, const char* expected) {
    try {
        (void) desktop::HelpCatalog::parse(source);
    } catch (const std::runtime_error& e) {
        check(std::string(e.what()).find(expected) != std::string::npos, e.what());
        return;
    }
    throw std::runtime_error("Invalid help data parsed successfully");
}

void checkInventory(const desktop::HelpCatalog& catalog, const juce::File& inventory) {
    juce::StringArray lines;
    inventory.readLines(lines);
    check(!lines.isEmpty() && lines[0].endsWith("\tarticle\tcoverage\tverification"), "Missing help inventory metadata");
    std::set<juce::String> sources;
    for (int line = 1; line < lines.size(); ++line) {
        if (lines[line].isEmpty())
            continue;
        const auto columns = juce::StringArray::fromTokens(lines[line], "\t", {});
        check(columns.size() == 9 && sources.insert(columns[0]).second, "Invalid or repeated source inventory row");
        check(columns[7] == "article" || columns[7] == "integrated" || columns[7] == "compatibility",
              "Unclassified source topic in help inventory");
        if (!catalog.containsTarget(columns[6]))
            throw std::runtime_error("Unresolved help inventory entry: " + columns[0].toStdString());
        const auto* article = catalog.find(columns[6].upToFirstOccurrenceOf("#", false, false));
        if (article->id != "home" && !article->title.equalsIgnoreCase(columns[1]) &&
            !article->keywords.contains(columns[1], true))
            throw std::runtime_error("Missing index alias for source topic: " + columns[0].toStdString());
    }
    check(sources.size() == 586, "The inventory must retain all HTML pages from the fixed CHM");
    std::cout << sources.size() << " source topics have bundled targets and index titles\n";
}

void checkJapanese(const desktop::HelpCatalog& english, const desktop::HelpCatalog& japanese) {
    check(japanese.topics().size() == english.topics().size(), "Help languages have different topic counts");
    for (const auto& topic : english.topics()) {
        const auto* translated = japanese.find(topic.id);
        check(translated && translated->parent == topic.parent, "Japanese topic missing from its contents section");
        check(translated->body.size() == topic.body.size(), "Japanese topic has a different block count");
        for (std::size_t index = 0; index < topic.body.size(); ++index) {
            const auto& source = topic.body[index];
            const auto& target = translated->body[index];
            check(target.type == source.type && target.anchor == source.anchor && target.target == source.target,
                  "Japanese topic structure or link differs from English");
            check(target.rows.size() == source.rows.size(), "Japanese list or table has a different number of rows");
        }
    }

    const auto* properties = japanese.find("pattern-track-properties");
    const auto title = juce::String::fromUTF8("パターントラックのプロパティ");
    check(properties && properties->title == title, "Expected a localized article title");
    check(japanese.containsTarget("pattern-track-properties#part"), "Localized context anchor was not found");
    const auto localizedIndex = japanese.matching(title, false);
    check(!localizedIndex.empty() && localizedIndex.front() == properties, "Japanese title was not indexed");
    const auto englishIndex = japanese.matching("Pattern Track Properties", false);
    check(!englishIndex.empty() && englishIndex.front() == properties, "English title alias was not retained");
    const auto query = juce::String::fromUTF8("発音中の音を解放する");
    const auto body = japanese.matching(query, true);
    check(!body.empty() && body.front()->id == "transport-transitions", "Japanese article body is not searchable");
    check(japanese.matching(query, false).empty(), "Japanese index returned a body-only match");
}

}

int main(int argc, char** argv) try {
    const auto& catalog = desktop::HelpCatalog::bundled();
    check(argc == 2, "Pass the original help inventory path");
    const juce::File inventory(juce::String::fromUTF8(argv[1]));
    const auto& japanese = desktop::HelpCatalog::bundled(true);
    checkInventory(catalog, inventory);
    checkInventory(japanese, inventory);
    checkJapanese(catalog, japanese);
    const auto* pattern = catalog.find("pattern-track");
    const auto* properties = catalog.find("pattern-track-properties");
    check(pattern && pattern->parent == "segment", "Pattern Track is outside the Segment topics");
    check(properties && properties->parent == pattern->id, "Pattern Track Properties is outside its topic");
    const auto exact = catalog.matching("Pattern Track Properties", false);
    check(!exact.empty() && exact.front() == properties, "Exact index title did not rank first");
    const auto prefix = catalog.matching("pattern", true);
    check(!prefix.empty() && prefix.front() == pattern, "Title prefix should rank above more general index aliases");
    const auto alias = catalog.matching(juce::String::fromUTF8("パターントラックのプロパティ"), false);
    check(!alias.empty() && alias.front() == properties, "Japanese index alias was not found");
    const auto body = catalog.matching("numbered copies", true);
    check(!body.empty() && body.front()->id == "file-output", "Existing FileOutput body is no longer searchable");
    check(catalog.matching("numbered copies", false).empty(), "Index returned a body-only match");
    check(catalog.matching("no-matching-help-topic", true).empty(), "Unknown query returned an article");
    check(catalog.matching("  ", true).empty(), "An empty search returned articles");
    const auto setting = catalog.matching("pitch range for relative notes", true);
    check(!setting.empty() && setting.front() == properties, "Help table text is not searchable");

    const auto duplicateTitles = desktop::HelpCatalog::parse(R"([
        {"id":"home","title":"Home","keywords":[],"body":[{"type":"paragraph","text":"Read"}]},
        {"id":"b","parent":"home","title":"Settings","keywords":[],"body":[{"type":"paragraph","text":"Track"}]},
        {"id":"a","parent":"home","title":"Settings","keywords":[],"body":[{"type":"paragraph","text":"Segment"}]}
    ])");
    const auto duplicates = duplicateTitles.matching("Settings", false);
    check(duplicates.size() == 2 && duplicates[0]->id == "a" && duplicates[1]->id == "b",
          "Same-title index results must retain both article IDs in stable order");

    rejects(R"([{"id":"home","title":"Home","keywords":[],"body":[{"type":"link","text":"Open","target":"home#missing"}]}])", "Unresolved help link");
    rejects(R"([{"id":"home","title":"Home","keywords":[],"body":[{"type":"paragraph","text":"Read"}]},
                 {"id":"orphan","parent":"orphan","title":"Cycle","keywords":[],"body":[{"type":"paragraph","text":"Read"}]}])", "outside the contents tree");
    rejects(R"([{"id":"home","title":"Home","keywords":[],"body":[{"type":"table","rows":[["A","B"],["C"]]}]}])", "two columns");
    std::cout << catalog.topics().size() << " bundled help topics verified\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
