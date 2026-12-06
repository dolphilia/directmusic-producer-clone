#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <producer/formats/dls_conditions.h>
#include "NativeDlsAuditionControls.h"
#include "TextChoiceContent.h"

namespace desktop {

class DlsConditionsToolbar final
{
public:
    explicit DlsConditionsToolbar(juce::PropertiesFile&);
    producer::formats::directmusic::DlsQueries queries(std::uint32_t outputRate) const;
    bool hasNativeTargetDisplay() const;
    bool snapshotProfile(const juce::File&) const;
    bool snapshotProfileChoices(const juce::File&) const;
    void attachNative(void* host, sequence::Rect, sequence::Rect clip, bool insideHost);
    std::function<void()> changed;

private:
    struct Profile { juce::String name; int rate=48000, level=0; };
    juce::PropertiesFile& settings_;
    std::vector<Profile> profiles_;
    NativeDlsAuditionControls view_;
    int selected_ = 1;
    AppKitTextChoiceSheet profileSheet_;

    int selectedId() const;
    void removeTarget();
    void updateTargets(int selected);
    void saveSelection();
    void editProfile(bool create);
    void confirmProfile(int index, juce::String name, const juce::String& rate, int level);
    bool nameAvailable(const juce::String&, int excluding) const;
    JUCE_DECLARE_WEAK_REFERENCEABLE(DlsConditionsToolbar)
};

}
