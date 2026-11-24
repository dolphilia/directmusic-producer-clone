#include <producer/engine/output_status.h>
#include <producer/music/channel.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace producer::engine {

std::size_t OutputStatus::slot(std::uint32_t pchannel) const noexcept {
    if(pchannel<midiChannels)return pchannel;
    constexpr auto tableSize=extraChannels*2;
    const auto hash=std::uint32_t(pchannel*2654435761u);
    auto at=static_cast<std::size_t>(hash>>(32-std::countr_zero(tableSize)));
    while(channels_[midiChannels+at].id!=UINT32_MAX&&channels_[midiChannels+at].id!=pchannel)
        at=(at+1)%tableSize;
    return midiChannels+at;
}

OutputStatus::Channel* OutputStatus::findOrAdd(std::uint32_t pchannel) noexcept {
    if(pchannel==music::mutedChannel)return nullptr;
    auto& channel=channels_[slot(pchannel)];
    if(channel.id!=UINT32_MAX)return &channel;
    if(pchannel>=midiChannels){
        if(extraCount_==extraChannels)return nullptr;
        ++extraCount_;
    }
    channel.id=pchannel;
    channel.blocked=blocked(channel);
    observed_[observedCount_++]=&channel;
    return &channel;
}

bool OutputStatus::blocked(const Channel& channel) const noexcept {
    return solo_?channel.id!=*solo_:channel.muted;
}

bool OutputStatus::blocked(std::uint32_t pchannel) const noexcept {
    if(solo_)return pchannel!=*solo_;
    return mutedCount_&&channels_[slot(pchannel)].muted;
}

void OutputStatus::toggleMute(std::uint32_t pchannel) noexcept {
    auto& channel=channels_[slot(pchannel)];
    if(channel.id==UINT32_MAX)return;
    channel.muted=!channel.muted;
    if(channel.muted)++mutedCount_;
    else --mutedCount_;
    changed_=true;
}

void OutputStatus::toggleSolo(std::uint32_t pchannel) noexcept {
    if(channels_[slot(pchannel)].id==UINT32_MAX)return;
    if(solo_==pchannel)solo_.reset();
    else solo_=pchannel;
    changed_=true;
}

std::span<const std::uint32_t> OutputStatus::beginBlock() noexcept {
    if(!std::exchange(changed_,false))return {};
    std::size_t count=0;
    for(std::size_t i=0;i<observedCount_;++i){
        auto& channel=*observed_[i];
        const bool muted=blocked(channel);
        if(muted&&!channel.blocked){
            newlyBlocked_[count++]=channel.id;
            channel.peak=0;
        }
        channel.blocked=muted;
    }
    return {newlyBlocked_.data(),count};
}

void OutputStatus::observe(std::uint32_t pchannel) noexcept {
    findOrAdd(pchannel);
}

void OutputStatus::add(std::uint32_t pchannel,float left,float right) noexcept {
    auto* channel=findOrAdd(pchannel);
    if(!channel)return;
    if(!channel->inFrame){
        channel->inFrame=true;
        inFrame_[frameCount_++]=channel;
    }
    channel->left+=left;
    channel->right+=right;
}

void OutputStatus::endFrame() noexcept {
    for(std::size_t i=0;i<frameCount_;++i){
        auto& channel=*inFrame_[i];
        channel.peak=std::max({channel.peak,std::abs(channel.left),std::abs(channel.right)});
        channel.left=channel.right=0;
        channel.inFrame=false;
    }
    frameCount_=0;
}

void OutputStatus::clear() noexcept {
    for(std::size_t i=0;i<observedCount_;++i)*observed_[i]={};
    observedCount_=extraCount_=frameCount_=mutedCount_=0;
    solo_.reset();
    changed_=false;
}

std::size_t OutputStatus::read(std::span<OutputChannelStatus> output) noexcept {
    const auto count=std::min(output.size(),observedCount_);
    for(std::size_t i=0;i<count;++i){
        auto& channel=*observed_[i];
        const auto peak=std::exchange(channel.peak,0.f);
        const bool silent=blocked(channel);
        output[i]={channel.id,silent?0.f:peak,channel.muted,solo_==channel.id,silent};
    }
    return count;
}

}
