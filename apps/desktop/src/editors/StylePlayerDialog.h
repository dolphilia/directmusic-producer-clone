#pragma once

#include <juce_events/juce_events.h>
#include <array>
#include <optional>
#include <span>

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/StylePlayerContent.h"

namespace desktop {

class StylePlayerDialog final : private juce::Timer {
    using Field = StylePlayerContent::Field;
    StylePlayerContent content_;

    struct TextField {
        StylePlayerContent& content;
        Field field;
        juce::String getText() const { return content.text(field); }
        juce::String getTitle() const { return content.label(field); }
        void setText(const juce::String& text, bool) { content.setText(field, text.toStdString()); }
    };
    struct LengthField : TextField { std::function<void()> onTab; };
    struct Choice {
        StylePlayerContent& content;
        Field field;
        std::function<void()> onChange;
        int getSelectedId() const { return content.selectedChoice(field); }
        int indexOfItemId(int id) const { return content.choiceIndex(field, id); }
        void addItem(const juce::String&, int id);
        void addItemList(const juce::StringArray&, int firstId);
        void setSelectedId(int id, juce::NotificationType) { content.setChoice(field, id); }
        void clear(juce::NotificationType) { content.clearChoices(field); }
        void setEnabled(bool enabled) { content.setEnabled(field, enabled); }
    };
    struct Check {
        StylePlayerContent& content;
        Field field;
        std::function<void()> onClick;
        bool getToggleState() const { return content.checked(field); }
        void setToggleState(bool value, juce::NotificationType) { content.setChecked(field, value); }
    };

public:
    explicit StylePlayerDialog(bool recompose);
    ~StylePlayerDialog() override;
    bool show(void* ownerView, std::function<void(int)> complete);
    bool isShowing() const { return window_.visible(); }
    sequence::Rect screenBounds() const { return window_.screenBounds(); }

    TextField segmentName{content_, Field::name}, seed{content_, Field::seed}, motifStartMeasure{content_, Field::motifStart};
    LengthField measures{{content_, Field::length}, {}};
    Choice style{content_, Field::style, {}}, chordMap{content_, Field::chordMap, {}}, band{content_, Field::band, {}},
        harmony{content_, Field::harmony, {}}, shape{content_, Field::shape, {}}, activity{content_, Field::activity, {}},
        variation{content_, Field::variation, {}}, motif{content_, Field::motif, {}};
    Check intro{content_, Field::intro, {}}, ending{content_, Field::end, {}};
    std::function<std::optional<double>()> previewStatus;
    std::function<void()> onRecomposePreview, onPlayPreview, onStopPreview, onStopMotif;
    std::function<void(std::size_t)> onPlayMotif;
    std::function<bool()> canCompose;
    void setMotifPreviews(std::span<const std::pair<std::size_t, juce::String>>);
    void stopMotifPreview();
    void showLengthError();
    void showLengthPreview();
    void stopLengthPreview();
    bool snapshot(const juce::File&) const;
    bool snapshotClassicChoices(const juce::File&) const;

private:
    void activate(Field);
    void showAbout();
    void timerCallback() override;
    void resetPreviewDisplay();

    std::array<std::optional<std::size_t>, 4> motifPreviews_;
    AppKitModalWindow window_;
};

}
