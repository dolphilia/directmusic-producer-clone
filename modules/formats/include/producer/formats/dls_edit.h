#pragma once
#include <producer/formats/directmusic.h>
// WAVELINK flags from the Windows SDK dls1.h and dls2.h.
namespace producer::formats::directmusic {
Chunk newDls(const std::string& name);
Chunk newPcmWave(const std::string& name,std::uint32_t rate,std::span<const float> mono);
std::string sampleName(const Chunk&);
const Chunk& dlsWaveAt(const Chunk&,std::size_t);
const Chunk& dlsInstrumentAt(const Chunk&,std::size_t);
const Chunk& dlsRegionAt(const Chunk&,std::size_t instrument,std::size_t region);
inline constexpr std::uint16_t dlsPhaseMaster=0x0001,dlsMultichannel=0x0002;
struct DlsWaveLink {
    std::uint16_t options=0,phaseGroup=0;
    std::uint32_t channel=0;
};
DlsWaveLink dlsWaveLink(const Chunk& region);
void setDlsWaveLink(Chunk&,std::size_t instrument,std::size_t region,DlsWaveLink);
std::vector<std::pair<std::uint16_t,std::uint16_t>> dlsRegionKeyRanges(const Chunk& instrument);
std::vector<std::size_t> dlsCues(const Chunk&);
std::size_t appendDlsWave(Chunk&,const Chunk& wave,const std::string& fallbackName={});
Chunk extractDlsWave(const Chunk&,std::size_t wave);
std::size_t appendDlsInstrument(Chunk&,std::uint32_t bank,std::uint32_t program,const std::string& name,std::size_t wave);
enum class DlsInstrumentDefaults { editor, projectTree };
std::size_t appendDefaultDlsInstrument(Chunk&,std::size_t wave,DlsInstrumentDefaults=DlsInstrumentDefaults::editor);
std::size_t appendDlsRegion(Chunk&,std::size_t instrument,std::size_t wave);
std::size_t duplicateDlsRegion(Chunk&,std::size_t instrument,std::size_t region);
void removeDlsRegion(Chunk&,std::size_t instrument,std::size_t region);
void scaleDlsWave(Chunk&,std::size_t wave,unsigned percent);
void trimDlsWave(Chunk&,std::size_t wave,std::size_t begin,std::size_t end);
void eraseDlsWaveFrames(Chunk&,std::size_t wave,std::size_t begin,std::size_t end);
void insertDlsWaveFrames(Chunk&,std::size_t wave,std::size_t at,const Chunk& clipboard);
void changeDlsInstrument(Chunk&,std::size_t,std::uint32_t bank,std::uint32_t program,const std::string& name);
void removeDlsInstrument(Chunk&,std::size_t);
void setDlsWaveName(Chunk&,std::size_t,const std::string&);
void changeDlsRegion(Chunk&,std::size_t instrument,std::size_t region,const Region&);
inline constexpr std::uint32_t dlsNoTruncation=1,dlsNoCompression=2;
struct DlsSamplePlayback {
    std::uint32_t start=0,length=0,type=0,options=0;
    bool operator==(const DlsSamplePlayback&) const = default;
};
DlsSamplePlayback dlsSamplePlayback(const Chunk& sampleOwner,std::size_t frames);
enum class DlsPlaybackOverride : std::uint8_t { inherited, region, armed };
std::optional<DlsPlaybackOverride> dlsPlaybackOverride(const Chunk& region);
void setDlsRegionPlaybackOverride(Chunk&,std::size_t instrument,std::size_t region,bool enabled);
void setDlsRegionPlayback(Chunk&,std::size_t instrument,std::size_t region,bool overrideWave,DlsSamplePlayback);
void setDlsWaveSample(Chunk&,std::size_t wave,const Region& sample);
enum class DlsWaveInfoField { subject, author, copyright, information };
std::string dlsWaveInfo(const Chunk& wave,DlsWaveInfoField);
void setDlsWaveInfo(Chunk&,std::size_t wave,DlsWaveInfoField,const std::string& text);
void setDlsWaveGuid(Chunk&,std::size_t wave,const Guid&);
void inheritDlsRegionSample(Chunk&,std::size_t instrument,std::size_t region);
void setDlsEnvelope(Chunk&,std::size_t instrument,std::optional<std::size_t> region,const music::Envelope&);
void setDlsInstrumentRelease(Chunk&,std::size_t instrument,double seconds);
music::Envelope dlsEnvelope(const Chunk& instrument,const Chunk* region,unsigned& unsupported,
                           const DlsQueries* audition=nullptr,bool* unresolvedCondition=nullptr);
}
