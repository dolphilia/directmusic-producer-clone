#pragma once

#include "ProducerLook.h"
#include <producer/formats/dls_conditions.h>

namespace desktop {

class DlsConditionsToolbar final : public juce::Component {
public:
    explicit DlsConditionsToolbar(juce::PropertiesFile&);
    producer::formats::directmusic::DlsQueries queries(std::uint32_t outputRate) const;
    void resized() override;
    std::function<void()> changed;

private:
    struct Profile { juce::String name; int rate=48000, level=0; };
    juce::PropertiesFile& settings_;
    std::vector<Profile> profiles_;
    ProducerToolbarComboBox target_;
    using Icon = ProducerToolbarButton::Icon;
    ProducerToolbarButton add_{"Add DLS audition target",Icon::addDlsConditions},
        remove_{"Delete DLS audition target",Icon::deleteDlsConditions},
        edit_{"Edit DLS audition target",Icon::editDlsConditions};
    std::unique_ptr<juce::AlertWindow> dialog_;

    void updateTargets(int selected);
    void saveSelection();
    void editProfile(bool create);
    bool nameAvailable(const juce::String&, int excluding) const;
};

}
