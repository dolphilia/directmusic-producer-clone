#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/formats/script_track.h>
#include <producer/formats/segment_trigger.h>

namespace desktop {
namespace dm=producer::formats::directmusic;

struct TriggerSource {
    juce::String label;
    dm::SegmentTriggerReference reference;
    juce::StringArray motifs;
    std::optional<producer::formats::Guid> projectFileId{};
    std::optional<producer::formats::Guid> duplicateSegmentGuid{};
};

class SegmentTriggerDialog final : public juce::AlertWindow {
public:
    SegmentTriggerDialog(juce::Component&,dm::SegmentTrigger,producer::music::MeterMap,
        std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,
        juce::String title="Segment/Motif Trigger Properties");
    ~SegmentTriggerDialog() override;
    dm::SegmentTrigger value() const;
    static std::unique_ptr<juce::TabbedComponent> modelessEditor(dm::SegmentTrigger,producer::music::MeterMap,
        std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,
        std::function<void(const dm::SegmentTrigger&)> change,std::function<void(const juce::String&)> failure);
    static std::unique_ptr<juce::TabbedComponent> modelessEmpty(producer::music::MeterMap);
private:
    class Form;
    std::unique_ptr<Form> form_;
};

struct ScriptSource {
    juce::String label;
    dm::ObjectDescriptor reference;
    juce::StringArray routines;
    bool available=true;
};

class ScriptRoutineDialog final : public juce::AlertWindow {
public:
    ScriptRoutineDialog(juce::Component&,dm::ScriptTrackEvent,producer::music::MeterMap,producer::music::Tick length,
        std::vector<ScriptSource>);
    ~ScriptRoutineDialog() override;
    dm::ScriptTrackEvent value() const;
    static std::unique_ptr<juce::Component> modelessEditor(
        const dm::ScriptTrackEvent*,bool multiple,producer::music::MeterMap,producer::music::Tick length,
        std::vector<ScriptSource>,
        std::function<bool(const dm::ScriptTrackEvent&)> change,std::function<void(const std::string&)> failure);
private:
    class Form;
    std::unique_ptr<Form> form_;
};
}
