#pragma once

#include "ClassicChoicePopup.h"

namespace desktop {

class StylePlayerContent {
public:
    // The order is also the form's keyboard traversal order.
    enum class Field {
        name, style, chordMap, band, harmony, shape, activity, length, intro, end,
        variation, seed, motif, motifStart, recomposePreview, playPreview, stopPreview,
        motif1, motif2, motif3, motif4, compose, composePlay, cancel, menu, count
    };
    struct Actions {
        std::function<void(Field)> activate;
        std::function<void()> lengthTab;
        std::function<void()> about;
    };

    StylePlayerContent(bool recompose, Actions, std::string closeLabel, std::string aboutLabel);
    ~StylePlayerContent();
    static constexpr int width() { return 570; }
    static constexpr int height() { return 571; }
    bool attach(void* parent);
    void detach();
    void focusName();
    void restoreMenuFocus();
    bool snapshot(const char* path) const;
    bool snapshotChoices(const char* path) const;

    const char* label(Field) const;
    std::string text(Field) const;
    void setText(Field, const std::string&);
    void addChoice(Field, ClassicPopupItem);
    void clearChoices(Field);
    int selectedChoice(Field) const;
    int choiceIndex(Field, int id) const;
    void setChoice(Field, int id);
    void setButton(Field, const std::string& caption, const std::string& tooltip);
    void setEnabled(Field, bool);
    bool checked(Field) const;
    void setChecked(Field, bool);
    void showLengthError(bool);
    void setProgress(double);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

}
