#include <producer/music/variation.h>
#include <bit>
#include <array>
#include <numeric>

namespace producer::music {
std::uint32_t SequentialVariations::at(std::uint64_t loop) const noexcept {
    if(!mask)return 0;
    if(!loop)return first;
    const auto count=static_cast<unsigned>(std::popcount(mask));
    const auto start=static_cast<unsigned>(std::popcount(mask&(first-1)));
    auto remaining=mask;
    for(auto skip=(start+loop%count)%count;skip>0;--skip)remaining&=remaining-1;
    return remaining&(0u-remaining);
}

std::uint32_t LoopVariations::at(std::uint64_t loop) const noexcept {
    if(!loop||std::has_single_bit(mask))return first;
    if(!mask)return 0;
    const auto count=static_cast<unsigned>(std::popcount(mask));
    const auto select=[](std::uint32_t candidates,unsigned rank){
        for(;rank>0;--rank)candidates&=candidates-1;
        return candidates&(0u-candidates);
    };
    const auto draw=[seed=seed](std::uint64_t step){
        step+=seed+UINT64_C(0x9e3779b97f4a7c15);
        step=(step^(step>>30))*UINT64_C(0xbf58476d1ce4e5b9);
        step=(step^(step>>27))*UINT64_C(0x94d049bb133111eb);
        return step^(step>>31);
    };
    if(mode==VariationMode::randomStart){
        // The four-row Designer audition advances two places at a Segment fold.
        const auto stride=count>2?2u:1u;
        return SequentialVariations{mask,first}.at((loop%count)*stride);
    }
    if(mode==VariationMode::noRepeat){
        if(count==2)return loop%2?mask&~first:first;
        // Determine each odd pass from its neighbours, including after a seek.
        const auto even=[&](std::uint64_t index){return index?select(mask,draw(index)%count):first;};
        const auto before=even(loop/2);
        if(!(loop%2))return before;
        const auto candidates=mask&~(before|even(loop/2+1));
        return select(candidates,draw(loop^UINT64_C(0x100000000))%std::popcount(candidates));
    }
    if(mode==VariationMode::randomRow){
        // Each bag is a permutation, indexed without mutable callback state.
        const auto bag=loop/count;
        const auto rank=static_cast<unsigned>(loop%count);
        auto step=static_cast<unsigned>(draw(bag)%(count-1))+1;
        while(std::gcd(step,count)!=1)step=step==count-1?1:step+1;
        const auto start=bag?static_cast<unsigned>(draw(bag^UINT64_C(0x200000000))%count):
            static_cast<unsigned>(std::popcount(mask&(first-1)));
        return select(mask,(start+step*rank)%count);
    }
    return first;
}

std::uint32_t chooseVariation(std::uint32_t mask,VariationMode mode,VariationHistory& history,std::mt19937& random){
    if(!mask)return 0;
    const auto lowest=[](std::uint32_t value){return value&(0u-value);};
    if(mode==VariationMode::sequential||(mode==VariationMode::randomStart&&history.last)){
        const auto following=history.last?mask&~(history.last|(history.last-1)):mask;
        return history.last=lowest(following?following:mask);
    }
    auto candidates=mask;
    if(mode==VariationMode::noRepeat&&(mask&~history.last))candidates&=~history.last;
    if(mode==VariationMode::randomRow){
        if(!(mask&~history.used))history.used=0;
        candidates&=~history.used;
    }
    std::uniform_int_distribution<int> index(0,std::popcount(candidates)-1);
    for(int n=index(random);n>0;--n)candidates&=candidates-1;
    history.last=lowest(candidates);
    history.used|=history.last;
    return history.last;
}
}
