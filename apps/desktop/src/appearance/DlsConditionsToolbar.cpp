#include "DlsConditionsToolbar.h"
#include "ClassicWarningPaint.h"
#include "../playback/DlsPlayback.h"

#include "ClassicMessageWindow.h"
#include "ProducerText.h"
#include "TextChoiceContent.h"

#include <charconv>

namespace desktop {
namespace {
namespace dm=producer::formats::directmusic;
constexpr auto setting="dls-audition-profiles";
constexpr auto softwareName="Mac Software Synthesizer";
constexpr int minRate=8000, maxRate=384000;
}

DlsConditionsToolbar::DlsConditionsToolbar(juce::PropertiesFile& settings) : settings_(settings)
    , view_(TRANS("DLS audition target").toStdString(), TRANS("Select DLS Conditions (Audition)").toStdString(),
        {TRANS("Add DLS audition target").toStdString(), TRANS("Delete DLS audition target").toStdString(),
         TRANS("Edit DLS audition target").toStdString()},
        {TRANS("Add Conditions").toStdString(), TRANS("Delete Conditions").toStdString(), TRANS("Edit Conditions").toStdString()},
        {.select = [this](int id) {
            if (id == selected_) return;
            selected_ = id;
            view_.setSelected(id);
            saveSelection();
        }, .edit = [this](NativeDlsAuditionControls::Action action) {
            using Action = NativeDlsAuditionControls::Action;
            if (action == Action::remove) removeTarget();
            else editProfile(action == Action::add);
        }})
{

    int selected=1;
    if(const auto xml=settings_.getXmlValue(setting);xml&&xml->hasTagName("DLSAudition")){
        const auto saved=xml->getStringAttribute("selected");
        for(const auto* child:xml->getChildIterator())if(child->hasTagName("Target")){
            Profile profile{child->getStringAttribute("name").trim(),child->getIntAttribute("rate"),child->getIntAttribute("level")};
            if(profile.rate<minRate||profile.rate>maxRate||profile.level<0||profile.level>2||!nameAvailable(profile.name,-1))continue;
            profiles_.push_back(std::move(profile));
            if(profiles_.back().name==saved)selected=static_cast<int>(profiles_.size())+1;
        }
    }
    updateTargets(selected);
}

bool DlsConditionsToolbar::hasNativeTargetDisplay() const {
    return view_.displayed();
}

void DlsConditionsToolbar::attachNative(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (host) view_.attach(host, frame, clip, insideHost);
    else view_.detach();
}

bool DlsConditionsToolbar::snapshotProfile(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && profileSheet_.snapshot(file.getFullPathName().toRawUTF8());
}

bool DlsConditionsToolbar::snapshotProfileChoices(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && profileSheet_.snapshotChoices(file.getFullPathName().toRawUTF8());
}

dm::DlsQueries DlsConditionsToolbar::queries(std::uint32_t outputRate) const {
    auto result=softwareDlsQueries(outputRate);
    const auto index=selectedId()-2;
    if(index>=0&&index<static_cast<int>(profiles_.size())){
        const auto& profile=profiles_[static_cast<std::size_t>(index)];
        result[dm::dlsSupportsLevel1]=profile.level>=1;
        result[dm::dlsSupportsLevel2]=profile.level>=2;
        result[dm::dlsSamplePlaybackRate]=static_cast<std::uint32_t>(profile.rate);
    }
    return result;
}

int DlsConditionsToolbar::selectedId() const {
    return selected_;
}

void DlsConditionsToolbar::removeTarget() {
    const auto index=selectedId()-2;
    if(index<0||index>=static_cast<int>(profiles_.size()))return;
    profiles_.erase(profiles_.begin()+index);
    updateTargets(1);
    saveSelection();
}

void DlsConditionsToolbar::updateTargets(int selected) {
    selected_ = selected;
    std::vector<std::string> captions;
    captions.reserve(profiles_.size() + 1);
    captions.push_back(TRANS(softwareName).toStdString());
    for (const auto& profile : profiles_) captions.push_back(profile.name.toStdString());
    view_.setChoices(std::move(captions), selected);
}

void DlsConditionsToolbar::saveSelection() {
    const auto selected=selectedId();
    juce::XmlElement xml("DLSAudition");
    const auto index=selected-2;
    xml.setAttribute("selected",index>=0&&index<static_cast<int>(profiles_.size())
        ? profiles_[static_cast<std::size_t>(index)].name : juce::String(softwareName));
    for(const auto& profile:profiles_){
        auto* child=xml.createNewChildElement("Target");
        child->setAttribute("name",profile.name);
        child->setAttribute("rate",profile.rate);
        child->setAttribute("level",profile.level);
    }
    settings_.setValue(setting,&xml);
    if(changed)changed();
}

bool DlsConditionsToolbar::nameAvailable(const juce::String& name,int excluding) const {
    if(name.isEmpty()||name.length()>64||name.equalsIgnoreCase(softwareName))return false;
    for(std::size_t i=0;i<profiles_.size();++i)
        if(static_cast<int>(i)!=excluding&&name.equalsIgnoreCase(profiles_[i].name))return false;
    return true;
}

void DlsConditionsToolbar::editProfile(bool create) {
    const int index=create?-1:selectedId()-2;
    if(!create&&(index<0||index>=static_cast<int>(profiles_.size())))return;
    const auto profile=create?Profile{}:profiles_[static_cast<std::size_t>(index)];
    const auto title = TRANS(create ? "Add DLS Audition Target" : "Edit DLS Audition Target");
    const auto description = TRANS("Set the capabilities to use when evaluating DLS conditions.");
    const auto supportLabel = TRANS("DLS support");
    const juce::StringArray levelLabels{TRANS("None"), TRANS("Level 1"), TRANS("Level 2")};
    const bool japanese = producerJapaneseTextHeight(supportLabel, 0.0f, 1.0f) == 1.0f;
    TextChoiceContent::Form form{
        japanese ? 391 : 402, japanese ? 285 : 284,
        japanese ? sequence::Rect{129, 243, 43, 28} : sequence::Rect{141, 242, 43, 28},
        japanese ? sequence::Rect{188, 243, 73, 28} : sequence::Rect{200, 242, 61, 28},
        title.toStdString(), description.toStdString(), "OK", TRANS("Cancel").toStdString(),
        "DLS Audition Target display unavailable", "PRODUCER_DLS_PROFILE_SURFACE_FAILURE", "DLS Audition Target", false, true};
    TextChoiceContent::Choices choices{{}, profile.level + 1, japanese ? 12.4f : 15.0f};
    for (int i = 0; i < levelLabels.size(); ++i) {
        const auto label = levelLabels[i];
        choices.items.push_back({i + 1, label.toStdString(), producerJapaneseTextHeight(label, 12, 12.4f), true});
    }
    const auto left = japanese ? 39.0f : 40.0f;
    const auto top = japanese ? 105.0f : 104.0f;
    const auto width = japanese ? 313.0f : 322.0f;
    std::vector<TextChoiceContent::Field> fields{
        {{left, top, width, 22}, TRANS("Name").toStdString(), profile.name.toStdString()},
        {{left, top + 50, width, 22}, TRANS("Playback rate (Hz)").toStdString(), std::to_string(profile.rate)},
        {{left, top + 100, width, 22}, supportLabel.toStdString(), std::move(choices)}};
    const auto button = create ? NativeDlsAuditionControls::Action::add : NativeDlsAuditionControls::Action::edit;
    profileSheet_.show(view_.profileOwnerView(), title.toRawUTF8(), true,
        [safe=juce::WeakReference(this), button, index, name=profile.name]
        (std::optional<TextChoiceContent::Value> value) {
            if (!safe) return;
            safe->view_.focus(button);
            if (!value) return;
            if (index >= 0 && (index >= static_cast<int>(safe->profiles_.size()) || safe->profiles_[static_cast<std::size_t>(index)].name != name)) return;
            safe->confirmProfile(index, juce::String(std::get<std::string>((*value)[0])),
                juce::String(std::get<std::string>((*value)[1])), std::get<int>((*value)[2]) - 1);
        }, std::move(form), std::move(fields));
}

void DlsConditionsToolbar::confirmProfile(int index, juce::String name, const juce::String& rateText, int level) {
    const auto rate = rateText.trim().toStdString();
    Profile next{name.trim(), 0, level};
    const auto [end, ec] = std::from_chars(rate.data(), rate.data() + rate.size(), next.rate);
    if (!nameAvailable(next.name, index) || ec != std::errc{} || end != rate.data() + rate.size() || next.rate < minRate || next.rate > maxRate) {
        ClassicMessageOptions warning{"DLS Audition Target",
            "Use a unique name up to 64 characters and a whole playback rate from 8000 to 384000 Hz.",
            MessageBoxIcon::warning, {{"OK", 1}}, 0, 1};
        showMessageWindow(view_.profileOwnerView(), std::move(warning));
        return;
    }
    if (index < 0) profiles_.push_back(std::move(next));
    else profiles_[static_cast<std::size_t>(index)] = std::move(next);
    updateTargets(index < 0 ? static_cast<int>(profiles_.size()) + 1 : index + 2);
    saveSelection();
}

}
