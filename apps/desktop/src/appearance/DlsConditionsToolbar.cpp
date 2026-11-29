#include "DlsConditionsToolbar.h"
#include "../playback/DlsPlayback.h"

#include <charconv>

namespace desktop {
namespace {
namespace dm=producer::formats::directmusic;
constexpr auto notify=juce::dontSendNotification;
constexpr auto setting="dls-audition-profiles";
constexpr auto softwareName="Mac Software Synthesizer";
constexpr int minRate=8000, maxRate=384000;
}

DlsConditionsToolbar::DlsConditionsToolbar(juce::PropertiesFile& settings) : settings_(settings) {
    target_.setTitle(TRANS("DLS audition target"));
    target_.setTooltip(TRANS("Select DLS Conditions (Audition)"));
    const auto setup=[this](ProducerToolbarButton& button,const char* tooltip){
        button.setTitle(TRANS(button.getButtonText()));
        button.setTooltip(TRANS(tooltip));
        addAndMakeVisible(button);
    };
    addAndMakeVisible(target_);
    setup(add_,"Add Conditions");
    setup(remove_,"Delete Conditions");
    setup(edit_,"Edit Conditions");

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
    target_.onChange=[this]{saveSelection();};
    add_.onClick=[this]{editProfile(true);};
    edit_.onClick=[this]{editProfile(false);};
    remove_.onClick=[this]{
        const auto index=target_.getSelectedId()-2;
        if(index<0||index>=static_cast<int>(profiles_.size()))return;
        profiles_.erase(profiles_.begin()+index);
        updateTargets(1);
        saveSelection();
    };
}

void DlsConditionsToolbar::resized() {
    auto row=getLocalBounds();
    const auto target = row.removeFromLeft(198);
    target_.setBounds(target.withSizeKeepingCentre(target.getWidth(), ProducerToolbarComboBox::height));
    row = row.withSizeKeepingCentre(row.getWidth(), 20);
    for(auto* button:{&add_,&remove_,&edit_}){
        row.removeFromLeft(3);
        button->setBounds(row.removeFromLeft(23));
    }
}

dm::DlsQueries DlsConditionsToolbar::queries(std::uint32_t outputRate) const {
    auto result=softwareDlsQueries(outputRate);
    const auto index=target_.getSelectedId()-2;
    if(index>=0&&index<static_cast<int>(profiles_.size())){
        const auto& profile=profiles_[static_cast<std::size_t>(index)];
        result[dm::dlsSupportsLevel1]=profile.level>=1;
        result[dm::dlsSupportsLevel2]=profile.level>=2;
        result[dm::dlsSamplePlaybackRate]=static_cast<std::uint32_t>(profile.rate);
    }
    return result;
}

void DlsConditionsToolbar::updateTargets(int selected) {
    target_.dismissList();
    target_.clear(notify);
    target_.addItem(TRANS(softwareName),1);
    for(std::size_t i=0;i<profiles_.size();++i)target_.addItem(profiles_[i].name,static_cast<int>(i)+2);
    target_.setSelectedId(selected,notify);
    remove_.setEnabled(selected>1);
    edit_.setEnabled(selected>1);
}

void DlsConditionsToolbar::saveSelection() {
    const auto selected=target_.getSelectedId();
    remove_.setEnabled(selected>1);
    edit_.setEnabled(selected>1);
    juce::XmlElement xml("DLSAudition");
    xml.setAttribute("selected",selected==1?juce::String(softwareName):target_.getText());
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
    if(dialog_&&dialog_->isCurrentlyModal())return;
    const int index=create?-1:target_.getSelectedId()-2;
    if(!create&&(index<0||index>=static_cast<int>(profiles_.size())))return;
    const auto profile=create?Profile{}:profiles_[static_cast<std::size_t>(index)];
    dialog_=std::make_unique<ProducerAlertWindow>(TRANS(create?"Add DLS Audition Target":"Edit DLS Audition Target"),
        TRANS("Set the capabilities to use when evaluating DLS conditions."),juce::MessageBoxIconType::NoIcon,this);
    dialog_->setLookAndFeel(&getLookAndFeel());
    dialog_->addTextEditor("name",profile.name,TRANS("Name"));
    dialog_->addTextEditor("rate",juce::String(profile.rate),TRANS("Playback rate (Hz)"));
    dialog_->addComboBox("level",{TRANS("None"),TRANS("Level 1"),TRANS("Level 2")},TRANS("DLS support"));
    dialog_->getTextEditor("name")->setTitle(TRANS("Name"));
    dialog_->getTextEditor("rate")->setTitle(TRANS("Playback rate (Hz)"));
    auto* level=dialog_->getComboBoxComponent("level");
    level->setTitle(TRANS("DLS support"));
    level->setSelectedId(profile.level+1,notify);
    dialog_->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
    dialog_->addButton(TRANS("Cancel"),0,juce::KeyPress(juce::KeyPress::escapeKey));
    dialog_->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<DlsConditionsToolbar>(this),index,create,
         dialog=juce::Component::SafePointer<juce::AlertWindow>(dialog_.get())](int result){
            if(!safe||!dialog)return;
            dialog->setVisible(false);
            if(result!=1)return;
            const auto name=dialog->getTextEditorContents("name").trim();
            const auto rate=dialog->getTextEditorContents("rate").trim().toStdString();
            Profile next{name,0,dialog->getComboBoxComponent("level")->getSelectedId()-1};
            const auto [end,ec]=std::from_chars(rate.data(),rate.data()+rate.size(),next.rate);
            if(!safe->nameAvailable(next.name,index)||ec!=std::errc{}||end!=rate.data()+rate.size()||next.rate<minRate||next.rate>maxRate){
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"DLS Audition Target",
                    "Use a unique name up to 64 characters and a whole playback rate from 8000 to 384000 Hz.","OK",safe.getComponent());
                return;
            }
            if(create)safe->profiles_.push_back(std::move(next));
            else safe->profiles_[static_cast<std::size_t>(index)]=std::move(next);
            safe->updateTargets(create?static_cast<int>(safe->profiles_.size())+1:index+2);
            safe->saveSelection();
        }),false);
}

}
