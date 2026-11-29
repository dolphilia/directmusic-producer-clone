#include "StylePlayerDialog.h"
#include <producer/formats/style_player.h>

namespace desktop {
namespace {
const juce::KeyPress windowMenuShortcut(juce::KeyPress::F10Key, juce::ModifierKeys::shiftModifier, 0);
}

StylePlayerDialog::StyleSourceBox::~StyleSourceBox() {
    if (popup_)
        popup_->removeKeyListener(this);
}

void StylePlayerDialog::StyleSourceBox::showPopup() {
    auto* previousModal = getCurrentlyModalComponent();
    juce::ComboBox::showPopup();
    if (auto* menu = getCurrentlyModalComponent(); menu != nullptr && menu != previousModal) {
        if (popup_)
            popup_->removeKeyListener(this);
        popup_ = menu;
        popup_->addKeyListener(this);
    }
}

bool StylePlayerDialog::StyleSourceBox::keyPressed(const juce::KeyPress& key, juce::Component*) {
    if (!key.isKeyCode(juce::KeyPress::homeKey) || !isPopupActive()
        || popup_ == nullptr || getCurrentlyModalComponent() != popup_.getComponent())
        return false;

    auto* first = popup_->getChildComponent(0);
    auto* row = first != nullptr ? first->getAccessibilityHandler() : nullptr;
    // JUCE's menu row focus action also scrolls the row into view.
    if (row == nullptr || !row->getActions().invoke(juce::AccessibilityActionType::focus))
        return false;

    setSelectedItemIndex(0, juce::sendNotificationSync);
    return true;
}

bool StylePlayerDialog::LengthEditor::keyPressed(const juce::KeyPress& key) {
    if (key.isKeyCode(juce::KeyPress::tabKey) && onTab)
        onTab();
    return juce::TextEditor::keyPressed(key);
}

StylePlayerDialog::StylePlayerDialog(juce::Component& owner, bool recompose)
    : ProducerAlertWindow("StylePlayer",
          recompose ? "Recompose replaces the generated arrangement in this Segment. Undo restores it."
                    : "Compose a Segment from a Style, with optional ChordMap, template harmony and Motif.",
          juce::MessageBoxIconType::NoIcon, &owner) {
    setLookAndFeel(&owner.getLookAndFeel());

    constexpr int width = 456;
    constexpr int columnGap = 12;
    constexpr int columnWidth = (width - columnGap) / 2;
    constexpr int rowHeight = 43;
    constexpr int labelHeight = 15;
    constexpr int inputHeight = 22;
    constexpr int previewTop = 7 * rowHeight + labelHeight;
    constexpr int previewBarHeight = 12;
    constexpr int previewButtonsY = previewTop + previewBarHeight + 6;
    constexpr int motifButtonsY = previewButtonsY + inputHeight + 6;
    constexpr int lengthErrorY = motifButtonsY + inputHeight + 6;
    form_.setSize(width, lengthErrorY + inputHeight);
    form_.setExplicitFocusOrder(1);

    struct Field {
        juce::Component& input;
        const char* label;
    };
    const std::array<Field, 13> fields{{
        {segmentName, "Segment Name"},
        {style, "Style"}, {chordMap, "ChordMap"},
        {band, "Band"}, {harmony, "Harmony / Command Template"},
        {shape, "Shape"}, {activity, "Harmonic Activity"},
        {measures, "Length (1 to 1024 measures)"}, {intro, "Embellishments"},
        {variation, "Variation"}, {seed, "Seed"},
        {motif, "Motif"}, {motifStartMeasure, "Motif Start Measure"},
    }};
    for (std::size_t i = 0; i < fields.size(); ++i) {
        auto& input = fields[i].input;
        auto& label = labels_[i];
        const auto fieldIndex = static_cast<int>(i);
        const int x = fieldIndex > 0 && fieldIndex % 2 == 0 ? columnWidth + columnGap : 0;
        const int y = ((fieldIndex + 1) / 2) * rowHeight;
        const int fieldWidth = fieldIndex == 0 ? width : columnWidth;

        label.setText(fields[i].label, juce::dontSendNotification);
        label.setBorderSize({});
        label.setAccessible(false);
        label.setBounds(x, y, fieldWidth, labelHeight);
        form_.addAndMakeVisible(label);

        input.setTitle(fields[i].label);
        input.setExplicitFocusOrder(2 * fieldIndex + 1);
        input.setBounds(x, y + labelHeight, fieldWidth, inputHeight);
        form_.addAndMakeVisible(input);
    }
    const std::array<juce::TextEditor*, 4> editors{&segmentName, &measures, &seed, &motifStartMeasure};
    for (auto* input : editors) {
        input->addKeyListener(this);
        input->setSelectAllWhenFocused(true);
        input->setEscapeAndReturnKeysConsumed(false);
        input->setFont(getLookAndFeel().getAlertWindowMessageFont());
        input->setColour(juce::TextEditor::outlineColourId, findColour(juce::ComboBox::outlineColourId));
        useReskiaTextEditor(*input);
    }

    using Shape = producer::formats::directmusic::StyleShape;
    const auto addShape = [this](Shape value, const char* label) {
        shape.addItem(label, static_cast<int>(value) + 1);
    };
    addShape(Shape::falling, "Falling");
    addShape(Shape::level, "Level");
    addShape(Shape::loopable, "Loopable");
    addShape(Shape::loud, "Loud");
    addShape(Shape::peaking, "Peaking");
    addShape(Shape::quiet, "Quiet");
    addShape(Shape::random, "Random");
    addShape(Shape::rising, "Rising");
    addShape(Shape::song, "Song");
    activity.addItemList({"0 - Most active", "1", "2", "3 - Least active"}, 1);
    auto choices = intro.getBounds();
    intro.setTitle("Intro");
    intro.setBounds(choices.removeFromLeft(columnWidth / 2));
    ending.setTitle("End");
    ending.setExplicitFocusOrder(intro.getExplicitFocusOrder() + 1);
    ending.setBounds(choices);
    form_.addAndMakeVisible(ending);
    variation.addItem(TRANS("Auto"), 1);
    for (int i = 1; i <= 32; ++i)
        variation.addItem("Variation " + juce::String(i), i + 1);

    juce::Rectangle<int> previewRow(0, previewButtonsY, width, inputHeight);
    constexpr int previewButtonWidth = (width - 2 * columnGap) / 3;
    const auto previewFocusOrder = 2 * static_cast<int>(fields.size()) + 1;
    recomposePreview_.setBounds(previewRow.removeFromLeft(previewButtonWidth));
    recomposePreview_.setExplicitFocusOrder(previewFocusOrder);
    recomposePreview_.onClick = [this] { if (onRecomposePreview) onRecomposePreview(); };
    form_.addAndMakeVisible(recomposePreview_);
    previewRow.removeFromLeft(columnGap);
    playPreview_.setBounds(previewRow.removeFromLeft(previewButtonWidth));
    playPreview_.setExplicitFocusOrder(previewFocusOrder + 1);
    playPreview_.onClick = [this] { if (onPlayPreview) onPlayPreview(); };
    form_.addAndMakeVisible(playPreview_);
    previewRow.removeFromLeft(columnGap);
    stopPreview_.setBounds(previewRow);
    stopPreview_.setExplicitFocusOrder(previewFocusOrder + 2);
    stopPreview_.setEnabled(false);
    stopPreview_.onClick = [this] { stopLengthPreview(); };
    form_.addAndMakeVisible(stopPreview_);
    previewBar_.setBounds(0, previewTop, width, previewBarHeight);
    previewBar_.setTitle("Preview Progress");
    previewBar_.setColour(juce::ProgressBar::backgroundColourId, findColour(juce::ComboBox::backgroundColourId));
    previewBar_.setPercentageDisplay(false);
    form_.addAndMakeVisible(previewBar_);
    constexpr int motifButtonWidth = (width - 3 * columnGap) / 4;
    for (std::size_t i = 0; i < motifPreviews_.size(); ++i) {
        auto& button = motifPreviews_[i];
        button.setBounds(static_cast<int>(i) * (motifButtonWidth + columnGap),
                         motifButtonsY, motifButtonWidth, inputHeight);
        button.setExplicitFocusOrder(previewFocusOrder + 3 + static_cast<int>(i));
        form_.addAndMakeVisible(button);
    }
    setMotifPreviews({});
    lengthError_.setBounds(0, lengthErrorY, width, inputHeight);
    lengthError_.setBorderSize({});
    lengthError_.setText("Enter a length from 1 to 1024 measures to compose.", juce::dontSendNotification);
    form_.addChildComponent(lengthError_);
    measures.onTextChange = [this] { lengthError_.setVisible(false); };

    addCustomComponent(&form_);
    addButton(recompose ? "Recompose" : "Compose", 1);
    addButton(recompose ? "Recompose & Play" : "Compose & Play", 2, juce::KeyPress(juce::KeyPress::returnKey));
    addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    addButton("StylePlayer Menu", 3);
    auto* menuButton = getButton(getNumButtons() - 1);
    menuButton->setTooltip("Open StylePlayer menu [Shift+F10]");
    menuButton->onClick = [this] { showWindowMenu(); };
    addKeyListener(this);
    for (int i = 0; i < getNumButtons(); ++i)
        getButton(i)->setExplicitFocusOrder(i + 2);
    for (int i = 0; i < 2; ++i) {
        getButton(i)->onClick = [this, result = i + 1] {
            if (!canCompose || canCompose())
                exitModalState(result);
        };
    }
}

StylePlayerDialog::~StylePlayerDialog() {
    removeKeyListener(this);
    aboutBox_.close();
    stopLengthPreview();
    stopMotifPreview();
    removeCustomComponent(0);
}

bool StylePlayerDialog::keyPressed(const juce::KeyPress& key, juce::Component*) {
    if (key != windowMenuShortcut)
        return false;
    showWindowMenu();
    return true;
}

void StylePlayerDialog::mouseDown(const juce::MouseEvent& event) {
    constexpr int titleHeight = 36;
    constexpr int edgeInset = 4;
    const auto titleArea = getLocalBounds().reduced(edgeInset, 0).withHeight(titleHeight);
    titleDragOffset_.reset();
    if (event.mods.isLeftButtonDown() && !event.mods.isPopupMenu() && titleArea.contains(event.getPosition())) {
        titleDragOffset_ = event.getPosition();
        movementBounds_.setMinimumOnscreenAmounts(getHeight(), getWidth(), getHeight(), getWidth());
    }
}

void StylePlayerDialog::mouseDrag(const juce::MouseEvent& event) {
    if (titleDragOffset_) {
        const auto position = event.getScreenPosition() - *titleDragOffset_;
        movementBounds_.setBoundsForComponent(this, getBounds().withPosition(position), false, false, false, false);
    }
}

void StylePlayerDialog::mouseUp(const juce::MouseEvent&) {
    titleDragOffset_.reset();
}

void StylePlayerDialog::showWindowMenu() {
    if (!isCurrentlyModal())
        return;

    auto* anchor = getButton(getNumButtons() - 1);
    const juce::Component::SafePointer safe(this);
    const juce::Component::SafePointer previousFocus(getCurrentlyFocusedComponent());
    const auto restoreFocus = [safe, previousFocus](int) {
        if (safe && safe->isCurrentlyModal() && previousFocus && safe->isParentOf(previousFocus.getComponent()))
            previousFocus->grabKeyboardFocus();
    };
    constexpr int close = 1;
    constexpr int about = 2;
    juce::PopupMenu menu;
    menu.setLookAndFeel(&getLookAndFeel());
    menu.addItem(close, TRANS("Close StylePlayer"));
    menu.addSeparator();
    menu.addItem(about, TRANS("About StylePlayer..."));
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(anchor).withParentComponent(this),
        [safe, restoreFocus](int result) {
            if (!safe || !safe->isCurrentlyModal())
                return;
            if (result == close)
                safe->exitModalState(0);
            else if (result == about)
                safe->aboutBox_ = juce::AlertWindow::showScopedAsync(juce::MessageBoxOptions()
                    .withIconType(juce::MessageBoxIconType::InfoIcon)
                    .withTitle("About StylePlayer")
                    .withMessage(juce::String("StylePlayer Version ") + JUCE_APPLICATION_VERSION_STRING)
                    .withButton("OK", 1)
                    .withAssociatedComponent(safe.getComponent()), restoreFocus);
            else
                restoreFocus(result);
        });
}

void StylePlayerDialog::setMotifPreviews(std::span<const std::pair<std::size_t, juce::String>> entries) {
    for (std::size_t i = 0; i < motifPreviews_.size(); ++i) {
        auto& button = motifPreviews_[i];
        if (i < entries.size()) {
            const auto& [pattern, name] = entries[i];
            button.setButtonText(name);
            button.setTooltip(name);
            button.setEnabled(true);
            button.onClick = [this, pattern] { if (onPlayMotif) onPlayMotif(pattern); };
        } else {
            button.setButtonText("No Motif");
            button.setTooltip({});
            button.setEnabled(false);
            button.onClick = {};
        }
    }
}

void StylePlayerDialog::stopMotifPreview() {
    if (onStopMotif)
        onStopMotif();
}

void StylePlayerDialog::showLengthError() {
    lengthError_.setVisible(true);
}

void StylePlayerDialog::showLengthPreview() {
    previewProgress_ = 0.0;
    stopPreview_.setEnabled(true);
    startTimerHz(20);
}

void StylePlayerDialog::stopLengthPreview() {
    if (onStopPreview)
        onStopPreview();
    resetPreviewDisplay();
}

void StylePlayerDialog::resetPreviewDisplay() {
    stopTimer();
    previewProgress_ = 0.0;
    stopPreview_.setEnabled(false);
}

void StylePlayerDialog::timerCallback() {
    if (const auto progress = previewStatus()) {
        previewProgress_ = juce::jlimit(0.0, 1.0, *progress);
    } else {
        resetPreviewDisplay();
    }
}

}
