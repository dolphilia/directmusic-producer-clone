#pragma once

#include "../appearance/ProducerLook.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <optional>
#include <span>

namespace desktop {

class StylePlayerDialog final : public ProducerAlertWindow, private juce::Timer, private juce::KeyListener {
    class StyleSourceBox final : public juce::ComboBox, private juce::KeyListener {
    public:
        using juce::ComboBox::keyPressed;
        ~StyleSourceBox() override;
        void showPopup() override;

    private:
        bool keyPressed(const juce::KeyPress&, juce::Component*) override;
        juce::Component::SafePointer<juce::Component> popup_;
    };

    class LengthEditor final : public juce::TextEditor {
    public:
        std::function<void()> onTab;
        bool keyPressed(const juce::KeyPress&) override;
    };

public:
    StylePlayerDialog(juce::Component& owner, bool recompose);
    ~StylePlayerDialog() override;

    juce::TextEditor segmentName, seed, motifStartMeasure;
    LengthEditor measures;
    StyleSourceBox style;
    juce::ComboBox chordMap, band, harmony, shape, activity, variation, motif;
    ProducerCheckBox intro{"Intro"}, ending{"End"};
    std::function<std::optional<double>()> previewStatus;
    std::function<void()> onRecomposePreview;
    std::function<void()> onPlayPreview;
    std::function<void()> onStopPreview;
    std::function<void(std::size_t)> onPlayMotif;
    std::function<void()> onStopMotif;
    std::function<bool()> canCompose;
    void setMotifPreviews(std::span<const std::pair<std::size_t, juce::String>>);
    void stopMotifPreview();
    void showLengthError();
    void showLengthPreview();
    void stopLengthPreview();

private:
    using juce::AlertWindow::keyPressed;
    bool keyPressed(const juce::KeyPress&, juce::Component*) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void showWindowMenu();
    void timerCallback() override;
    void resetPreviewDisplay();

    juce::Component form_;
    std::array<juce::Label, 13> labels_;
    double previewProgress_ = 0.0;
    juce::ProgressBar previewBar_{previewProgress_};
    juce::TextButton recomposePreview_{"Recompose Preview"};
    juce::TextButton playPreview_{"Play Preview"};
    juce::TextButton stopPreview_{"Stop Preview"};
    std::array<juce::TextButton, 4> motifPreviews_;
    juce::Label lengthError_;
    juce::ScopedMessageBox aboutBox_;
    juce::ComponentBoundsConstrainer movementBounds_;
    std::optional<juce::Point<int>> titleDragOffset_;
};

}
