#pragma once

#include "DocumentEditor.h"
#include "../appearance/ProducerLook.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/project/script_session.h>

class ScriptEditor final : public juce::Component,public DocumentEditor,private juce::Timer {
public:
    ScriptEditor(std::shared_ptr<producer::project::Document>,std::function<void(const std::string&,bool)> message,
        std::function<void(const juce::StringArray&)> diagnostic);
    ~ScriptEditor() override;
    void refreshDocument() override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool flushSource();
    void recheckSavedSource();
    std::function<void()> openContainer,openMessages,openProperties,refreshReferences;
    std::function<std::vector<std::string>(const std::vector<producer::project::ScriptAction>&)> performActions;
    producer::project::ScriptSession::IsPlaying isPlaying;
private:
    class Rows;
    class Variables;
    enum class SessionUpdate { opening, replacing, refreshing };
    juce::Label sourceLabel_,routinesLabel_,variablesLabel_,state_;
    juce::TextEditor source_;
    juce::TextButton refresh_{"Refresh"},initialize_{"Initialize"},variable_{"Set Variable..."};
    ProducerDialogButton call_{"Call Routine(s)"};
    juce::TextButton properties_{"Script Properties..."},container_{"Container"},adopt_{"Use Inline Source..."};
    juce::TextButton messages_{"Message Window"};
    std::unique_ptr<Rows> routines_;
    std::unique_ptr<Variables> variables_;
    std::unique_ptr<juce::AlertWindow> dialog_;
    std::optional<producer::project::ScriptSession> session_;
    std::optional<std::string> sourceText_;
    std::function<void(const std::string&,bool)> report_;
    std::function<void(const juce::StringArray&)> reportDiagnostic_;
    std::string language_;
    bool draft_=false;
    void timerCallback() override;
    void syncControls();
    void refreshVariables();
    void refreshDocument(SessionUpdate);
    void rebuildSession(SessionUpdate);
    void refreshSource();
    bool initialize(bool reportSuccess);
    void resetOrInitialize();
    void callRoutines();
    void report(const std::string& message,bool selectMessage=false);
    void reportSyntaxError(const std::string& issue,
        const std::optional<producer::project::ScriptSourcePosition>& position,SessionUpdate);
    void changeVariable();
    void adoptSource();
};
