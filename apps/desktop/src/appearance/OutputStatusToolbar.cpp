#include "OutputStatusToolbar.h"
#include "NativeAppKitWindow.h"
#include "OutputChannelNameWindow.h"

#include <cmath>

namespace desktop {
namespace {
constexpr int rowHeight=30,buttonWidth=52,scrollbarHeight=11;

juce::String number(std::uint32_t channel){return juce::String(static_cast<juce::int64>(channel)+1);}
juce::String nameKey(std::uint32_t channel){return "output-pchannel-name."+number(channel);}

}


OutputStatusToolbar::OutputStatusToolbar(producer::engine::AudioPlayer& audio,juce::PropertiesFile& settings)
    : audio_(audio),settings_(settings),levels_(producer::engine::OutputStatus::capacity)
    , view_({.allNotesOff = [this] { sendAllNotesOff(); }, .clear = [this] { clear(); },
            .mute = [this](auto channel) { audio_.toggleOutputMute(channel); },
            .solo = [this](auto channel) { audio_.toggleOutputSolo(channel); },
            .rename = [this](auto channel) { rename(channel); }})
{
}

OutputStatusToolbar::~OutputStatusToolbar() {
    renameDialog_.reset();
}

int OutputStatusToolbar::dockedWidth() const noexcept { return buttonWidth*(1+static_cast<int>(channels_.size())); }
int OutputStatusToolbar::dockedHeight(int width) const noexcept { return rowHeight+(dockedWidth()>width?scrollbarHeight:0); }

bool OutputStatusToolbar::displayed() const {
    return view_.displayed();
}

juce::String OutputStatusToolbar::hoverStatus() {
    if(!displayed())return {};
    const auto over = view_.allNotesOffHovered();
    return over ? "Send an All Notes Off event. Right click to remove all status buttons." : juce::String{};
}

void OutputStatusToolbar::attachNative(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (host) view_.attach(host, frame, clip, insideHost);
    else {
        view_.detach();
        discardPeaks_ = true;
    }
}

void OutputStatusToolbar::update() {
    const auto count=audio_.readOutputStatus(levels_);
    const auto before=channels_.size();
    for(std::size_t i=0;i<count;++i){
        const auto& status=levels_[i];
        const auto channel=status.pchannel;
        auto [item, added]=channels_.try_emplace(channel);
        if(added){
            item->second.name=channelName(channel);
            view_.addChannel(channel,item->second.name.toStdString());
        }
        item->second.level=status;
        if(discardPeaks_)item->second.level.peak=0;
        view_.setStatus(channel,{status.peak,status.muted,status.blocked,status.solo},discardPeaks_);
    }
    discardPeaks_=false;
    if(channels_.size()!=before){
        view_.layoutChannels();
        if(layoutChanged)layoutChanged();
    }
}

void OutputStatusToolbar::sendAllNotesOff() {
    if(allNotesOff)allNotesOff();
    discardPeaks_=true;
    update();
}

void OutputStatusToolbar::clear() {
    audio_.clearOutputStatus();
    channels_.clear();
    view_.clear();
    if(layoutChanged)layoutChanged();
}

juce::String OutputStatusToolbar::channelName(std::uint32_t channel) const {
    return settings_.getValue(nameKey(channel));
}

producer::engine::OutputChannelStatus OutputStatusToolbar::channelStatus(std::uint32_t channel) const {
    const auto item = channels_.find(channel);
    return item != channels_.end() ? item->second.level : producer::engine::OutputChannelStatus{.pchannel = channel};
}

void OutputStatusToolbar::rename(std::uint32_t channel) {
    if(renameDialog_&&renameDialog_->active())return;
    const juce::WeakReference safe(this);
    const auto restore = [safe, previous = view_.focusedChannel()] {
        if (safe && previous) safe->view_.restoreChannelFocus(*previous);
    };
    const auto complete=[safe,channel,restore](std::optional<juce::String> value){
            const juce::ScopeGuard restoreFocus{restore};
            if(!value||!safe)return;
            const auto name=value->trim();
            if(name==safe->channelName(channel))return;
            if(name.isEmpty())safe->settings_.removeValue(nameKey(channel));
            else safe->settings_.setValue(nameKey(channel),name);
            if(const auto found=safe->channels_.find(channel);found!=safe->channels_.end()){
                found->second.name=name;
                safe->view_.setChannelName(channel,name.toStdString());
            }
            if(safe->channelNameChanged)safe->channelNameChanged();
        };
    auto* owner=view_.ownerView();
    const auto bounds=NativeAppKitWindow::centredContentBounds(owner,
        {OutputChannelNameWindow::width,OutputChannelNameWindow::height});
    renameDialog_=std::make_unique<OutputChannelNameWindow>(number(channel).toStdString(),channelName(channel).toStdString());
    if(!renameDialog_->show(owner,bounds,[complete](std::optional<std::string> name){
        complete(name?std::optional(juce::String::fromUTF8(name->c_str())):std::nullopt);
    }))renameDialog_.reset();
}

void OutputStatusToolbar::diagnostics(juce::DynamicObject& object) const {
    juce::Array<juce::var> channels;
    for(const auto& [channel,entry]:channels_){
        const auto& level=entry.level;
        const auto& name=entry.name;
        auto* data=new juce::DynamicObject;
        data->setProperty("pchannel",static_cast<juce::int64>(channel)+1);
        data->setProperty("name",name);
        data->setProperty("peak",level.peak);
        data->setProperty("muted",level.muted);
        data->setProperty("solo",level.solo);
        data->setProperty("blocked",level.blocked);
        channels.add(juce::var(data));
    }
    object.setProperty("outputStatusVisible",displayed());
    object.setProperty("outputChannels",std::move(channels));
}

}
