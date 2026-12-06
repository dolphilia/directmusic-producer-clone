#include "StylePlayerDialog.h"
#include "../appearance/ProducerText.h"

#include <producer/formats/style_player.h>

namespace desktop {

void StylePlayerDialog::Choice::addItem(const juce::String& caption, int id) {
    content.addChoice(field, {id, caption.toStdString(), producerJapaneseTextHeight(caption, 12, 11), true,
        std::nullopt, false, producerJapaneseTextHeight(caption, 15, 15)});
}

void StylePlayerDialog::Choice::addItemList(const juce::StringArray& items, int firstId) {
    for (const auto& item : items) addItem(item, firstId++);
}

StylePlayerDialog::StylePlayerDialog(bool recompose)
    : content_(recompose, {[this](Field field) { activate(field); },
          [this] { if (measures.onTab) measures.onTab(); }, [this] { showAbout(); }},
          TRANS("Close StylePlayer").toStdString(), TRANS("About StylePlayer...").toStdString()) {
    using Shape = producer::formats::directmusic::StyleShape;
    const std::pair<Shape, const char*> shapes[] = {{Shape::falling, "Falling"}, {Shape::level, "Level"},
        {Shape::loopable, "Loopable"}, {Shape::loud, "Loud"}, {Shape::peaking, "Peaking"}, {Shape::quiet, "Quiet"},
        {Shape::random, "Random"}, {Shape::rising, "Rising"}, {Shape::song, "Song"}};
    for (const auto& [value, label] : shapes) shape.addItem(label, static_cast<int>(value) + 1);
    activity.addItemList({"0 - Most active", "1", "2", "3 - Least active"}, 1);
    variation.addItem(TRANS("Auto"), 1);
    for (int i = 1; i <= 32; ++i) variation.addItem("Variation " + juce::String(i), i + 1);
}

StylePlayerDialog::~StylePlayerDialog() {
    stopLengthPreview();
    stopMotifPreview();
}

bool StylePlayerDialog::show(void* ownerView, std::function<void(int)> complete) {
    return window_.show(ownerView, "StylePlayer", content_.width(), content_.height(),
        [this](void* anchor) {
            if (!content_.attach(anchor)) return false;
            content_.focusName();
            juce::Logger::writeToLog("StylePlayer: dedicated Reskia NSView with AppKit input");
            return true;
        }, [this] { content_.detach(); }, std::move(complete));
}

void StylePlayerDialog::activate(Field field) {
    const std::pair<Field, Choice*> choices[] = {{Field::style, &style}, {Field::chordMap, &chordMap},
        {Field::band, &band}, {Field::harmony, &harmony}, {Field::shape, &shape}, {Field::activity, &activity},
        {Field::variation, &variation}, {Field::motif, &motif}};
    for (const auto& [index, choice] : choices) {
        if (index != field) continue;
        if (choice->onChange) choice->onChange();
        return;
    }
    switch (field) {
        case Field::intro: if (intro.onClick) intro.onClick(); break;
        case Field::end: if (ending.onClick) ending.onClick(); break;
        case Field::recomposePreview: if (onRecomposePreview) onRecomposePreview(); break;
        case Field::playPreview: if (onPlayPreview) onPlayPreview(); break;
        case Field::stopPreview: stopLengthPreview(); break;
        case Field::motif1: case Field::motif2: case Field::motif3: case Field::motif4: {
            const auto pattern = motifPreviews_[static_cast<int>(field) - static_cast<int>(Field::motif1)];
            if (onPlayMotif && pattern) onPlayMotif(*pattern);
            break;
        }
        case Field::compose: case Field::composePlay:
            if (!canCompose || canCompose()) window_.finish(field == Field::compose ? 1 : 2);
            break;
        case Field::cancel: window_.finish(0); break;
        default: break;
    }
}

void StylePlayerDialog::showAbout() {
    window_.showInformation("About StylePlayer", "StylePlayer Version " JUCE_APPLICATION_VERSION_STRING,
        [this] { content_.restoreMenuFocus(); });
}

bool StylePlayerDialog::snapshot(const juce::File& file) const {
    return isShowing() && file.getParentDirectory().createDirectory() && content_.snapshot(file.getFullPathName().toRawUTF8());
}

bool StylePlayerDialog::snapshotClassicChoices(const juce::File& file) const {
    return isShowing() && file.getParentDirectory().createDirectory() && content_.snapshotChoices(file.getFullPathName().toRawUTF8());
}

void StylePlayerDialog::setMotifPreviews(std::span<const std::pair<std::size_t, juce::String>> entries) {
    for (std::size_t i = 0; i < motifPreviews_.size(); ++i) {
        const auto field = static_cast<Field>(static_cast<int>(Field::motif1) + i);
        if (i < entries.size()) {
            const auto& [pattern, name] = entries[i];
            motifPreviews_[i] = pattern;
            content_.setButton(field, name.toStdString(), name.toStdString());
        } else {
            motifPreviews_[i].reset();
            content_.setButton(field, "No Motif", {});
        }
        content_.setEnabled(field, motifPreviews_[i].has_value());
    }
}

void StylePlayerDialog::stopMotifPreview() {
    if (onStopMotif) onStopMotif();
}

void StylePlayerDialog::showLengthError() { content_.showLengthError(true); }

void StylePlayerDialog::showLengthPreview() {
    content_.setProgress(0);
    content_.setEnabled(Field::stopPreview, true);
    startTimerHz(20);
}

void StylePlayerDialog::stopLengthPreview() {
    if (onStopPreview) onStopPreview();
    resetPreviewDisplay();
}

void StylePlayerDialog::resetPreviewDisplay() {
    stopTimer();
    content_.setProgress(0);
    content_.setEnabled(Field::stopPreview, false);
}

void StylePlayerDialog::timerCallback() {
    if (const auto progress = previewStatus()) content_.setProgress(juce::jlimit(0.0, 1.0, *progress));
    else resetPreviewDisplay();
}

}
