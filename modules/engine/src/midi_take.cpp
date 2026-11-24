#include <producer/engine/midi_take.h>
#include <algorithm>
#include <stdexcept>
namespace producer::engine {
void MidiTake::closePass(music::Tick end){
    end=std::max(end,last_);for(const auto& [key,notes]:keys_)for(auto velocity:notes){(void)velocity;current_.push_back({end,{key.channel,0x80,key.pitch,0}});}
    for(const auto& [key,value]:controls_)if(value.status==0xb0&&value.data1==64&&value.data2>=64)current_.push_back({end,{value.channel,0xb0,64,0}});
    std::stable_sort(current_.begin(),current_.end(),[](const auto& a,const auto& b){return a.time<b.time;});if(!current_.empty())passes_.push_back(std::move(current_));current_.clear();
}
void MidiTake::add(const MidiCapture& item){
    if(stopped_||item.session!=session_)return;
    if(item.kind==MidiCapture::Kind::stop){finish(item.time);return;}
    if(item.kind==MidiCapture::Kind::loop){closePass(item.time);last_=item.restart;
        for(const auto& [key,value]:controls_){(void)key;current_.push_back({item.restart,value});}
        for(const auto& [key,notes]:keys_)for(auto velocity:notes)current_.push_back({item.restart,{key.channel,0x90,key.pitch,velocity}});return;
    }
    const auto m=item.message;if(!music::validMidi(m)||item.time<0)throw std::runtime_error("Invalid recorded MIDI event");
    const Key key{m.channel,m.data1};
    const bool releasing=m.status==0x80||(m.status==0x90&&!m.data2);
    const auto held=keys_.find(key);
    // A key pressed before recording (including during a count-in) has no
    // recorded onset to release.
    if(releasing&&(held==keys_.end()||held->second.empty()))return;
    if(++total_>1000000)throw std::runtime_error("MIDI take capacity exceeded");
    last_=std::max(last_,item.time);current_.push_back({item.time,m});
    if(m.status==0x90&&m.data2)keys_[key].push_back(m.data2);
    else if(releasing)held->second.pop_front();
    else {
        const auto subtype=m.status==0xc0||m.status==0xd0||m.status==0xe0?std::uint8_t(0):m.data1;if(m.status==0xb0&&m.data1==121){controls_.erase({m.channel,0xe0,0});controls_.erase({m.channel,0xb0,11});controls_.erase({m.channel,0xb0,64});}
        else if(!(m.status==0xb0&&(m.data1==120||m.data1==123)))controls_[{m.channel,m.status,subtype}]=m;
        if(m.status==0xb0&&(m.data1==120||m.data1==123))for(auto& [k,notes]:keys_)if(k.channel==m.channel)notes.clear();
    }
}
void MidiTake::finish(music::Tick end){if(stopped_)return;closePass(end);keys_.clear();stopped_=true;}
}
