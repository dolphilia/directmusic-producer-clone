#pragma once

#include <fileclipboard/fileclipboard.h>
#include <juce_core/juce_core.h>

#include <memory>
#include <optional>

namespace desktop {

// Created and used on the UI thread. The offer belongs to the current clipboard token.
class ProjectFileClipboard {
public:
    using Token = fileclipboard_change_token;

    ProjectFileClipboard();
    ~ProjectFileClipboard();

    std::optional<Token> changeToken() const;
    const juce::Array<juce::File>* files(Token token);
    const juce::Array<juce::File>* readyFiles(Token token) const;
    bool pending() const { return reading_; }
    bool poll();
    void cancel();

private:
    std::unique_ptr<fileclipboard_context, decltype(&fileclipboard_destroy)> context_{nullptr, fileclipboard_destroy};
    std::optional<Token> token_;
    juce::Array<juce::File> files_;
    bool reading_ = false;
};

void trashProjectFiles(const juce::Array<juce::File>& files);

}
