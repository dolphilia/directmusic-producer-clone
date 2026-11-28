#pragma once
#include <producer/music/channel_routing.h>
#include <producer/music/time.h>
#include <array>
#include <memory>
#include <optional>
#include <string>
namespace producer::music {
using KeyMask=std::array<std::uint32_t,4>;
inline constexpr KeyMask allKeys{UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
inline bool contains(const KeyMask& mask,unsigned key) noexcept{return key<128&&(mask[key/32]&(std::uint32_t(1)<<(key%32)));}
inline bool intersects(const KeyMask& mask,unsigned low,unsigned high) noexcept{for(auto key=low;key<=high&&key<128;++key)if(contains(mask,key))return true;return false;}
KeyMask parseKeyRanges(const std::string&);
std::string keyRanges(const KeyMask&);
struct ChannelChange {Tick time=0;std::uint32_t channel=0;std::optional<std::int16_t> transpose;std::uint32_t groups=1;bool milliseconds=false;};
inline constexpr std::uint32_t mutedChannel=UINT32_MAX;
using ChannelRoute=ProducerChannelRoute;
class ChannelRouting {
public:
    ChannelRouting()=default;
    explicit ChannelRouting(const std::vector<ChannelRoute>&);
    std::optional<std::uint32_t> lookup(std::uint32_t channel,std::uint32_t groups,Tick time) const noexcept;
    std::uint32_t at(std::uint32_t channel,std::uint32_t groups,Tick time) const noexcept {return lookup(channel,groups,time).value_or(channel);}
    bool empty() const noexcept {return !routing_;}
private:
    std::shared_ptr<const ProducerChannelRouting> routing_;
};
}
