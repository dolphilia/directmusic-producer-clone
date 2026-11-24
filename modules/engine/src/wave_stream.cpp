#include <producer/engine/wave_stream.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

namespace producer::engine {
namespace {
constexpr std::size_t pageFrames=4096;
constexpr std::size_t maxAheadPages=16;
constexpr std::size_t requestSlots=32;
static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
}

struct WaveStream::Storage {
    struct Page {
        // Each sample carries its own frame stamp so an eviction can race
        // with a callback read without exposing a different frame's PCM.
        std::array<std::atomic<std::uint64_t>,pageFrames> pcm{};
        std::size_t number=SIZE_MAX;
    };
    struct Set {std::array<Page,2> ways;unsigned replace=0;};

    const unsigned channels,bits,align;
    const std::size_t frames,aheadPages,setCount;
    const bool noPreroll;
    std::unique_ptr<std::FILE,decltype(&std::fclose)> file{nullptr,std::fclose};
    std::unique_ptr<Set[]> sets;
    std::array<std::atomic<std::uint64_t>,requestSlots> requests{};
    std::mutex io;
    bool failed=false;

    Storage(std::span<const std::uint8_t> pcm,unsigned ch,unsigned depth,std::size_t ahead,bool noPre)
        :channels(ch),bits(depth),align(ch*(depth/8)),frames(pcm.size()/align),
         aheadPages(std::clamp(ahead/pageFrames+(ahead%pageFrames!=0),std::size_t{1},maxAheadPages)),
         setCount(aheadPages+4),noPreroll(noPre),file(std::tmpfile(),std::fclose),
         sets(std::make_unique<Set[]>(setCount)) {
        if(!file||std::fwrite(pcm.data(),1,pcm.size(),file.get())!=pcm.size()||std::fflush(file.get())!=0)
            throw std::runtime_error("Cannot create the Wave streaming PCM snapshot");
    }

    void request(std::size_t page) noexcept {
        if(page*pageFrames<frames)requests[page%requestSlots].store(page+1,std::memory_order_relaxed);
    }

    std::uint64_t cached(std::size_t frame) const noexcept {
        const auto& set=sets[(frame/pageFrames)%setCount];
        for(const auto& page:set.ways){
            const auto sample=page.pcm[frame%pageFrames].load(std::memory_order_relaxed);
            if(sample>>32==frame+1)return sample;
        }
        return 0;
    }

    // Only the worker, preroll and offline rendering may hold io.
    bool load(std::size_t number) noexcept {
        if(failed||number*pageFrames>=frames)return false;
        auto& set=sets[number%setCount];
        for(unsigned i=0;i<set.ways.size();++i)if(set.ways[i].number==number){
            set.replace=1-i;
            return true;
        }
        const auto first=number*pageFrames;
        const auto count=std::min(pageFrames,frames-first);
        std::array<std::uint8_t,pageFrames*4> bytes;
        if(std::fseek(file.get(),static_cast<long>(first*align),SEEK_SET)!=0||
            std::fread(bytes.data(),align,count,file.get())!=count){
            failed=true;
            return false;
        }
        auto& page=set.ways[set.replace];
        const auto sample=[&](std::size_t at)->std::uint16_t{
            if(bits==8)return static_cast<std::uint16_t>((int(bytes[at])-128)*256);
            return static_cast<std::uint16_t>(bytes[at]|(unsigned(bytes[at+1])<<8));
        };
        for(std::size_t i=0;i<count;++i){
            const auto at=i*align;
            const auto left=sample(at);
            const auto right=channels==1?left:sample(at+bits/8);
            page.pcm[i].store((std::uint64_t(first+i+1)<<32)|(std::uint64_t(right)<<16)|left,
                              std::memory_order_relaxed);
        }
        // A partial final page must also invalidate the evicted page's tail.
        for(std::size_t i=count;i<pageFrames;++i)page.pcm[i].store(0,std::memory_order_relaxed);
        page.number=number;
        set.replace=1-set.replace;
        return true;
    }

    void fill(std::size_t first) noexcept {
        for(std::size_t i=0;i<=aheadPages&&load(first+i);++i){}
    }

    void service() noexcept {
        for(auto& request:requests)if(const auto page=request.exchange(0,std::memory_order_relaxed)){
            std::lock_guard lock(io);
            fill(static_cast<std::size_t>(page-1));
        }
    }
};

struct WaveStream::Worker {
    std::mutex registry;
    std::condition_variable changed;
    std::vector<Storage*> streams;
    bool stopping=false;
    std::thread thread{[this]{
        std::unique_lock lock(registry);
        while(!stopping){
            if(streams.empty())changed.wait(lock,[this]{return stopping||!streams.empty();});
            if(stopping)break;
            for(auto* stream:streams)stream->service();
            changed.wait_for(lock,std::chrono::milliseconds(2));
        }
    }};

    ~Worker(){
        {std::lock_guard lock(registry);stopping=true;}
        changed.notify_one();
        thread.join();
    }
};

WaveStream::Worker& WaveStream::worker(){
    static Worker service;
    return service;
}

WaveStream::WaveStream(std::span<const std::uint8_t> pcm,unsigned channels,unsigned bits,
                       std::size_t readAheadFrames,bool noPreroll) {
    if((channels!=1&&channels!=2)||(bits!=8&&bits!=16))
        throw std::runtime_error("Wave streaming requires 8/16-bit mono or stereo PCM");
    const auto align=channels*(bits/8);
    if(pcm.empty()||pcm.size()%align||pcm.size()/align>UINT32_MAX||pcm.size()>LONG_MAX)
        throw std::runtime_error("Invalid Wave streaming PCM size");
    storage_=std::make_unique<Storage>(pcm,channels,bits,readAheadFrames,noPreroll);
    auto& service=worker();
    {std::lock_guard lock(service.registry);service.streams.push_back(storage_.get());}
    service.changed.notify_one();
}

WaveStream::~WaveStream(){
    auto& service=worker();
    std::lock_guard lock(service.registry);
    std::erase(service.streams,storage_.get());
}

std::size_t WaveStream::frames() const noexcept {return storage_->frames;}
std::size_t WaveStream::cacheFrames() const noexcept {return storage_->setCount*2*pageFrames;}
std::size_t WaveStream::cachePcmBytes() const noexcept {return cacheFrames()*sizeof(std::atomic<std::uint64_t>);}

void WaveStream::prime(std::size_t frame) const noexcept {
    if(storage_->noPreroll||frame>=frames())return;
    std::lock_guard lock(storage_->io);
    storage_->fill(frame/pageFrames);
}

void WaveStream::prefetch(std::size_t frame,std::size_t loopBegin,std::size_t loopEnd,
                          std::size_t& previousPage) const noexcept {
    const auto page=frame/pageFrames;
    if(page==previousPage)return;
    previousPage=page;
    storage_->request(page);
    if(loopEnd&&((loopEnd-1)/pageFrames-page)<=storage_->aheadPages)
        storage_->request(loopBegin/pageFrames);
}

bool WaveStream::read(std::size_t frame,WaveFrame& output,bool offline) const noexcept {
    if(frame>=frames())return false;
    auto sample=storage_->cached(frame);
    if(!sample){
        const auto page=frame/pageFrames;
        if(!offline){storage_->request(page);return false;}
        std::lock_guard lock(storage_->io);
        if(!storage_->load(page))return false;
        sample=storage_->cached(frame);
    }
    const auto decode=[](std::uint16_t value){return std::bit_cast<std::int16_t>(value)/32768.0f;};
    output={decode(static_cast<std::uint16_t>(sample)),decode(static_cast<std::uint16_t>(sample>>16))};
    return true;
}

}
