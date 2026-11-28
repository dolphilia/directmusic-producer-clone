#include <producer/music/channel.h>
#include <cctype>
#include <charconv>
#include <new>
#include <stdexcept>
namespace producer::music {
KeyMask parseKeyRanges(const std::string& input){
    if(input.size()>1024)throw std::runtime_error("Key ranges are too long");std::string text;for(const unsigned char c:input)if(!std::isspace(c))text+=static_cast<char>(std::tolower(c));
    if(text=="all")return allKeys;if(text=="none")return {};if(text.empty())throw std::runtime_error("Enter keys such as 36-60,64,72-84, or none");
    const auto number=[](const std::string& s){unsigned n=0;const auto parsed=std::from_chars(s.data(),s.data()+s.size(),n);if(s.empty()||parsed.ec!=std::errc{}||parsed.ptr!=s.data()+s.size()||n>127)throw std::runtime_error("Keys must be whole MIDI note numbers 0-127");return n;};
    KeyMask result{};std::size_t at=0;while(at<text.size()){const auto comma=text.find(',',at);const auto token=text.substr(at,comma==std::string::npos?std::string::npos:comma-at);const auto dash=token.find('-');const auto low=number(token.substr(0,dash)),high=dash==std::string::npos?low:number(token.substr(dash+1));if(high<low)throw std::runtime_error("Key range end must not precede its start");for(unsigned key=low;key<=high;++key)result[key/32]|=std::uint32_t(1)<<(key%32);if(comma==std::string::npos)break;at=comma+1;if(at==text.size())throw std::runtime_error("Incomplete key range list");}return result;
}
std::string keyRanges(const KeyMask& mask){std::string out;for(unsigned key=0;key<128;++key)if(contains(mask,key)){const auto low=key;while(key<127&&contains(mask,key+1))++key;if(!out.empty())out+=",";out+=std::to_string(low);if(key!=low)out+="-"+std::to_string(key);}return out.empty()?"none":out;}
ChannelRouting::ChannelRouting(const std::vector<ChannelRoute>& routes) {
    ProducerChannelRouting* routing=nullptr;
    switch(producer_channel_routing_create(routes.data(),routes.size(),&routing)){
        case PRODUCER_CHANNEL_ROUTING_INVALID_CHANNEL: throw std::runtime_error("Invalid Mute PChannel");
        case PRODUCER_CHANNEL_ROUTING_CAPACITY_EXCEEDED: throw std::runtime_error("Mute event capacity exceeded");
        case PRODUCER_CHANNEL_ROUTING_OUT_OF_MEMORY: throw std::bad_alloc();
        case PRODUCER_CHANNEL_ROUTING_OK: break;
    }
    if(routing)routing_=std::shared_ptr<const ProducerChannelRouting>(routing,producer_channel_routing_destroy);
}
std::optional<std::uint32_t> ChannelRouting::lookup(std::uint32_t channel,std::uint32_t groups,Tick time) const noexcept {
    std::uint32_t target;
    if(!producer_channel_routing_lookup(routing_.get(),channel,groups,time,&target))return {};
    return target;
}
}
