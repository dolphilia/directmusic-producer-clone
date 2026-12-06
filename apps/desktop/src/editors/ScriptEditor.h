#pragma once

#include "DocumentEditor.h"
#include <producer/project/script_session.h>
#include <cstddef>
#include <optional>
#include "../appearance/DirectEditorPresentation.h"
#include "../appearance/TextChoiceContent.h"
#include <juce_events/juce_events.h>

namespace desktop { class ClassicContextMenu; class ScriptSourceInput; }

class ScriptEditor final : public DocumentEditor, public desktop::DirectEditorPresentation, private juce::Timer {
public:
    ScriptEditor(std::shared_ptr<producer::project::Document>,std::function<void(const std::string&,bool)> message,
        std::function<void(const juce::StringArray&)> diagnostic);
    ~ScriptEditor() override;
    void refreshDocument() override;
    bool flushSource();
    bool hasSourceFocus() const;
    bool beginNativeSourceHelpTransfer();
    void endNativeSourceHelpTransfer(bool restoreFocus);
    desktop::sequence::Point preferredEditorSize() const override { return {865, 580}; }
    void resizeEditor(int, int) override;
    std::string editorWindowTitle() const override { return title(); }
    enum class NativeListFocus { none, routines, variables };
    struct NativeFocus {
        NativeListFocus list = NativeListFocus::none;
        std::optional<std::size_t> button;
    };
    void* directEditorView() const override { return directEditorView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    bool hasNativeDesigner() const;
    std::optional<NativeFocus> nativeEditorFocus() const;
    bool restoreNativeEditorFocus(const NativeFocus&);
    bool snapshotVariableForm(const juce::File&) const;
    bool snapshotVariableChoices(const juce::File&) const;
    bool snapshotContextMenu(const juce::File&) const;
    void recheckSavedSource();
    std::function<void()> openContainer,openMessages,openProperties,refreshReferences;
    std::function<void(bool redo)> changeSourceHistory;
    std::function<std::vector<std::string>(const std::vector<producer::project::ScriptAction>&)> performActions;
    producer::project::ScriptSession::IsPlaying isPlaying;
private:
    class Rows;
    class Variables;
    using Reference = juce::WeakReference<ScriptEditor>;
    JUCE_DECLARE_WEAK_REFERENCEABLE(ScriptEditor)
    enum class SessionUpdate { opening, replacing, refreshing };
    class DesignerChrome;
    void* nativeDialogOwner() const;
    void* directEditorView_ = nullptr;
    std::unique_ptr<desktop::ScriptSourceInput> nativeSource_;
    bool nativeHelpTransfer_ = false;
    std::string state_;
    std::unique_ptr<DesignerChrome> chrome_;
    std::unique_ptr<Rows> routines_;
    std::unique_ptr<Variables> variables_;
    std::unique_ptr<desktop::ClassicContextMenu> contextMenu_;
    void showContextMenu(desktop::sequence::Point, bool routine);
    desktop::AppKitTextChoiceSheet variableSheet_;
    std::function<void()> dismissInlineSource_;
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
    void setVariable(const std::string& name, const juce::String& value, int type);
    void adoptSource();
};
