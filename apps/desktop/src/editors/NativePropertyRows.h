#pragma once

#include "../appearance/AppKitPropertiesContent.h"
#include "../sequence/SequenceRaster.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class NativePropertyRows final : public AppKitPropertiesContent {
public:
    struct Tab {
        std::string title;
        int width;
        bool operator==(const Tab&) const = default;
    };
    struct SequencePartLabels {
        std::array<std::string, 2> captions, fields;
        std::string frameTitle, change, changeTitle;
        bool operator==(const SequencePartLabels&) const = default;
    };
    struct Labels {
        std::vector<Tab> tabs;
        std::size_t selectedTab = 0;
        bool arrowNavigation = false;
        std::string scrollbar;
        int bottomInset = 0;
        std::optional<SequencePartLabels> sequencePart;
        std::string filesAction;
        std::string referenceCaption;
        bool operator==(const Labels&) const = default;
    };
    struct Choice {
        std::string value, caption;
        bool operator==(const Choice&) const = default;
    };
    struct Row {
        std::string key, title, value;
        std::vector<Choice> choices{};
        bool enabled = true;
        bool compactText = false;
        std::optional<std::string> unlistedChoiceCaption{};
    };
    struct SingleTrackGroup {
        std::string frameTitle, caption;
        bool parameter = false, commitOnSelectionChange = false;
        bool operator==(const SingleTrackGroup&) const = default;
    };
    struct SequencePart {
        std::string name, channel, pickup, extension;
    };
    struct State {
        std::string notice;
        std::vector<Row> rows;
        std::optional<std::size_t> track;
        std::optional<SingleTrackGroup> singleTrackGroup;
        bool parameterObjectReadouts = false;
        int firstRowY = 52;
        std::optional<SequencePart> sequencePart;
        bool restoreDraftOnEscape = false;
        bool focusFilesOnActivation = false;
    };
    struct Actions {
        std::function<void(const std::string& key, const std::string& value)> edit;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
        std::function<void(void* owner)> openExtraBars;
        std::function<void()> openFiles;
    };

    class UpperSection {
    public:
        virtual ~UpperSection() = default;
        virtual void attach(void* parent, sequence::Rect bounds) = 0;
        virtual void detach() = 0;
        virtual bool focusFirstOrLast(bool backwards) = 0;
        virtual bool advanceFocused(bool backwards) = 0;
        virtual bool editing() const = 0;
    };

    NativePropertyRows(Labels, Actions, UpperSection* = nullptr);
    ~NativePropertyRows() override;
    void update(State, bool reset);
    void focusFirst();
    void focusFilesOnActivation();
    void focusAfterUpperSection(bool backwards);
    bool snapshotChoices(const char* path) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
