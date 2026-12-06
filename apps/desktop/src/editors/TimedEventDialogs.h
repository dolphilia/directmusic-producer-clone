#pragma once
#include <juce_core/juce_core.h>
#include <producer/formats/script_track.h>
#include <producer/formats/segment_trigger.h>
#include "SegmentTriggerWindow.h"
#include "ScriptRoutineWindow.h"
#include "NativeScriptRoutineProperties.h"
#include "NativeSegmentTriggerProperties.h"

class ProducerPropertyPages;

namespace desktop {
namespace dm=producer::formats::directmusic;

struct TriggerSource {
    juce::String label;
    dm::SegmentTriggerReference reference;
    juce::StringArray motifs;
    std::optional<producer::formats::Guid> projectFileId{};
    std::optional<producer::formats::Guid> duplicateSegmentGuid{};
};

class SegmentTriggerDialog final
{
public:
    static std::unique_ptr<NativeSegmentTriggerProperties> modelessEditor(const dm::SegmentTrigger*,producer::music::MeterMap,
        std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,int selectedPage,
        std::function<bool(const dm::SegmentTrigger&)> change,std::function<void(const std::string&)> failure);
private:
    class Form;
};

std::unique_ptr<SegmentTriggerWindow> showSegmentTriggerWindow(void* ownerView,dm::SegmentTrigger,producer::music::MeterMap,
    std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,juce::String title,
    std::function<void(const dm::SegmentTrigger&)> apply,std::function<void(const std::string&)> failure);

struct ScriptSource {
    juce::String label;
    dm::ObjectDescriptor reference;
    juce::StringArray routines;
    bool available=true;
};

class ScriptRoutineDialog final
{
public:
    static std::unique_ptr<NativeScriptRoutineProperties> modelessEditor(
        const dm::ScriptTrackEvent*,bool multiple,producer::music::MeterMap,producer::music::Tick length,
        std::vector<ScriptSource>,
        std::function<bool(const dm::ScriptTrackEvent&)> change,std::function<void(const std::string&)> failure);
private:
    class Form;
};

std::unique_ptr<ScriptRoutineWindow> showScriptRoutineWindow(void* ownerView,dm::ScriptTrackEvent,producer::music::MeterMap,
    producer::music::Tick length,std::vector<ScriptSource>,
    std::function<void(const dm::ScriptTrackEvent&)> apply,std::function<void(const std::string&)> failure);
}
