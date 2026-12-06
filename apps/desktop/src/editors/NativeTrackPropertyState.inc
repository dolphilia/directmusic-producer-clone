class ProducerProperties::TrackPropertiesPanel final {
public:
    void bind(const producer::project::Document& document,const dm::TrackInfo& track,
              std::optional<music::ChordKey> key,bool keyPage) {
        const auto address=std::pair{&document,track.index};
        if (address!=address_) {
            address_=address;
            flats_=false;
        }
        if (key) key_=*key;
        if (keyPage) normalizeSpelling();
    }

    desktop::NativeChordTrackKeyProperties::State nativeKeyState() const {
        const bool valid=key_.root<=23;
        const auto root=valid?pitchName(key_.root,flats_):juce::String("—");
        const auto signature=keySignature(flats_);
        return {{root.toStdString(),signature?std::to_string(*signature):"—",std::to_string(key_.root),
            juce::String::toHexString(key_.scale).toStdString()},music::scalePitchClasses(key_),key_.root,true,valid,flats_};
    }

    void editNativeKeyNumber(std::size_t index,const juce::String& input,int delta) {
        if (key_.root>23) return;
        if (index==0) {
            submitRoot(input,delta);
            return;
        }
        const auto signature=keySignature(flats_);
        const auto displayed=signature?juce::String(*signature):juce::String("—");
        if (delta) setSignature(std::clamp(signature.value_or(0)+delta,0,7));
        else if (input.isNotEmpty() && input!=displayed) setSignature(std::clamp(input.getIntValue(),0,7));
        else if (input.isEmpty()) normalizeSpelling();
    }

    void changeNativeKeySpelling(bool flats) {
        const auto signature=keySignature(flats_);
        flats_=flats;
        if(signature)setSignature(*signature);
        else normalizeSpelling();
    }

    std::function<void(std::uint32_t)> changeGroups;
    std::function<void(std::uint32_t,bool)> changeFlag;
    std::function<void(bool)> changeDesignOnly;
    std::function<void(music::ChordKey)> changeKey;
    std::function<void(dm::SignpostActivity)> changeActivity;

    desktop::NativeTimedTrackProperties::Labels timedTrackLabels(bool signpost,bool marker) const {
        using Pane = desktop::NativeTimedTrackProperties;
        Pane::Labels result{
            .tabs={TRANS("Track Group Assignment").toStdString(),TRANS("Flags").toStdString()},
            .group=groupTitle_.toStdString(),.playback=playbackTitle_.toStdString(),
            .control=controlTitle_.toStdString(),.compose=composeTitle_.toStdString(),
            .flags={},.transitionSources={},
            .clockTimeHint="Clock-time Script Track delivery is currently unavailable.",
            .designOnlyHint=signpost||marker?"":"Play in Producer; omit this track from runtime files.",
            .signpost={},.insetTabs=signpost||marker,.externalTabs={}};
        if(signpost)result.signpost=Pane::SignpostLabels{
            TRANS("Audition Settings").toStdString(),TRANS("Track Group").toStdString(),
            TRANS("Track Group:").toStdString(),signpostTrackGroupHint,
            TRANS("Activity Level").toStdString(),activityTitle_.toStdString(),
            {"High","Medium High","Medium Low","Low","Bypass Activity"}};
        for(std::size_t i=0;i<flagNames.size();++i)result.flags[i]=flagNames[i];
        result.flags[Pane::transition]=TRANS("Transition: Use settings from").toStdString();
        result.transitionSources={"Start of Source Segment","Current in Source Segment","Start of Destination Segment"};
        return result;
    }

    static desktop::NativeTimedTrackProperties::State timedTrackState(const producer::project::Document& document,
        const dm::TrackInfo& track, bool script) {
        using Pane = desktop::NativeTimedTrackProperties;
        Pane::State state{.groups=track.groups,.groupsEditable=!script,.flags={},.transitionSources={},
            .groupCaption={},.activity={}};
        const auto flags=dm::trackFlags(document.root(),track.index);
        state.flags[Pane::play]={bool(flags&dm::trackPlayEnabled),true};
        state.flags[Pane::clockTime]={bool(flags&dm::trackClockTime),!script};
        try{
            const auto producerFlags=dm::trackProducerFlags(document.root(),track.index);
            state.flags[Pane::designOnly]={bool(producerFlags&dm::trackAuditionOnly),true};
        }catch(const std::exception&){}
        state.flags[Pane::transition].checked=(flags&0x1c00u)!=0;
        for(std::size_t i=0;i<state.transitionSources.size();++i)
            state.transitionSources[i]=(flags&(0x400u<<i))!=0;
        return state;
    }

    static std::uint32_t nativeEventTrackFlagBit(std::size_t index,bool signpost) {
        const auto& bits=signpost?signpostFlagBits_:flagBits_;
        return index<bits.size()?bits[index]:0;
    }

    static desktop::NativeTimedTrackProperties::State standaloneFlagsState(
        const producer::project::Document& document,const dm::TrackInfo& track) {
        using Pane=desktop::NativeTimedTrackProperties;
        Pane::State state{};
        const auto flags=dm::trackFlags(document.root(),track.index);
        for(std::size_t i=0;i<static_cast<std::size_t>(Pane::transition);++i){
            const auto bit=standaloneFlagBit(i,track.classId);
            const auto displayBit=i==0&&hasTimingTrackFlags(track.classId)?dm::trackPlayEnabled:bit;
            state.flags[i]={bool(flags&displayBit),bit!=0};
        }
        if(track.classId!=dm::paramTrackClass){
            state.flags[Pane::transition].checked=(flags&0x1c00u)!=0;
            for(std::size_t i=0;i<state.transitionSources.size();++i)
                state.transitionSources[i]=(flags&(0x400u<<i))!=0;
        }
        return state;
    }

    static desktop::NativeTimedTrackProperties::State eventTrackState(const producer::project::Document& document,
        const dm::TrackInfo& track,bool signpost) {
        using Pane=desktop::NativeTimedTrackProperties;
        Pane::State state{.groups=track.groups,.groupsEditable=true,.flags={},.transitionSources={},
            .groupCaption={},.activity={}};
        if(signpost){
            if(std::has_single_bit(track.groups))state.groupCaption=std::to_string(1+std::countr_zero(track.groups));
            else state.groupCaption=track.groups?("Groups "+groups(track.groups)).toStdString():"None";
            if(const auto activity=dm::signpostActivity(document.root(),track.index))
                state.activity=static_cast<std::size_t>(*activity);
        }
        std::uint32_t flags=0;
        try{flags=dm::trackFlags(document.root(),track.index);}
        catch(const std::exception&){}
        for(std::size_t i=0;i<static_cast<std::size_t>(Pane::transition);++i){
            const auto bit=nativeEventTrackFlagBit(i,signpost);
            state.flags[i]={bool(flags&bit),bit!=0};
        }
        state.flags[Pane::transition].checked=(flags&0x1c00u)!=0;
        for(std::size_t i=0;i<state.transitionSources.size();++i)
            state.transitionSources[i]=(flags&(0x400u<<i))!=0;
        return state;
    }

    static std::uint32_t standaloneFlagBit(std::size_t index,std::uint32_t type) noexcept {
        if(index>=flagBits_.size())return 0;
        if(type==dm::paramTrackClass)return parameterFlagBits_[index];
        if(hasTimingTrackFlags(type)){
            if(index==0&&type==dm::sequenceTrackClass)return dm::trackPlayEnabled;
            return index==3&&type!=dm::meterTrackClass?dm::trackClockTime:0;
        }
        return type==dm::chordMapTrackClass&&flagBits_[index]!=dm::trackControlEnabled?0:flagBits_[index];
    }

private:
    static std::uint32_t rotate(std::uint32_t pattern,int shift) {
        const auto distance=static_cast<unsigned>((shift%12+12)%12);
        const auto notes=pattern&0xfff;
        return ((notes<<distance)|(notes>>(12-distance)))&0xfff;
    }
    static std::uint32_t signatureMask(int count,bool flats) {
        constexpr std::array sharpOrder{5,0,7,2,9,4,11};
        constexpr std::array flatOrder{11,4,9,2,7,0,5};
        const auto& order=flats?flatOrder:sharpOrder;
        auto notes=music::majorScale;
        for(int i=0;i<count;++i) {
            const auto pitch=order[static_cast<std::size_t>(i)];
            notes=(notes&~(1u<<pitch))|(1u<<((pitch+(flats?11:1))%12));
        }
        return notes;
    }
    std::optional<int> keySignature(bool flats) const {
        const auto pitches=music::scalePitchClasses(key_);
        for(int count=0;count<=7;++count)
            if(pitches==signatureMask(count,flats))return count;
        return {};
    }
    static juce::String pitchName(unsigned pitch,bool flats) {
        return juce::MidiMessage::getMidiNoteName(static_cast<int>(pitch),!flats,false,0);
    }
    void normalizeSpelling() {
        if (!keySignature(flats_) && keySignature(!flats_)) flats_=!flats_;
    }
    void submitRoot(const juce::String& input,int delta) {
        std::optional<unsigned> pitch;
        if(delta)pitch=static_cast<unsigned>((key_.root%12+12+delta)%12);
        else for(unsigned candidate=0;candidate<12;++candidate)
            if(input.equalsIgnoreCase(pitchName(candidate,false))||input.equalsIgnoreCase(pitchName(candidate,true))) {
                pitch=candidate;break;
            }
        if(pitch&&key_.root<=23) {
            const auto root=key_.root/12*12+*pitch;
            const int shift=static_cast<int>(key_.root)-static_cast<int>(root);
            const auto scale=rotate(key_.scale,shift)|(rotate(key_.scale>>12,shift)<<12);
            if(changeKey)changeKey({static_cast<std::uint8_t>(root),scale});
        }else normalizeSpelling();
    }
    void setSignature(int value) {
        const auto relative=rotate(signatureMask(value,flats_),-static_cast<int>(key_.root));
        const auto low=(key_.scale&0xfff)||!(key_.scale>>12)?relative:0;
        const auto high=key_.scale>>12?relative<<12:0;
        if(changeKey)changeKey({key_.root,low|high});
    }
    static constexpr std::array flagBits_{0u,dm::trackControlEnabled,dm::trackNotificationEnabled,0u,0u,
                                          0u,0u,0u,0u,0x20000u,0u,0u};
    static constexpr std::array signpostFlagBits_{dm::trackPlayEnabled,0u,dm::trackNotificationEnabled,0u,0u,
        0u,0u,0u,0x10000u,0x20000u,dm::signpostRecomposeOnPlay,dm::signpostRecomposeOnLoop};
    static constexpr std::array<std::uint32_t,12> parameterFlagBits_{dm::trackPlayEnabled,0u,0u,dm::trackClockTime};

    static constexpr std::array flagNames{"Enable Play","Enable Control","Send Notifications","Use Clocktime",
        "Audition (Design) Only","Override Primary","Override All","Fallback","Controlling Segment: Override Primary",
        "Controlling Segment: Override Notification","Recompose on Play","Recompose on Loop"};
    const juce::String playbackTitle_{TRANS("Playback")},controlTitle_{TRANS("Control")},composeTitle_{TRANS("Compose")};
    const juce::String groupTitle_{TRANS("Track Group Assignment")},activityTitle_{TRANS("Activity Level")};
    std::pair<const producer::project::Document*,std::size_t> address_{};
    music::ChordKey key_;
    bool flats_=false;
};
