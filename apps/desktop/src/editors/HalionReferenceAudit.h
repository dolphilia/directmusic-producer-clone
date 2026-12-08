#pragma once

#include "../playback/HalionPresetCatalog.h"
#include <producer/project/session.h>

#include <atomic>
#include <bitset>
#include <filesystem>
#include <map>

namespace desktop {
struct HalionReferenceRow {
    std::shared_ptr<producer::project::Document> document;
    std::uint64_t revision=0;
    std::vector<std::size_t> bandPath;
    std::size_t instrument=0;
    std::uint32_t pchannel=0;
    std::string band, sound, source, status;
    std::optional<producer::formats::directmusic::HalionProgramReference> reference;
    std::filesystem::path resolved;

    bool relinkable() const noexcept;
    std::string filename() const;
};

class HalionReferenceAudit {
public:
    using GmNames=std::map<std::uint8_t,std::string>;
    using Candidates=std::map<std::string,std::vector<std::filesystem::path>>;
    using Relinks=std::map<std::size_t,std::filesystem::path>;

    HalionReferenceAudit(std::shared_ptr<producer::project::Session>,HalionProduct,std::bitset<16> routed,
        const GmNames&,const std::optional<std::vector<HalionFactoryPreset>>&);

    const std::vector<HalionReferenceRow>& rows() const noexcept {return rows_;}
    HalionProduct product() const noexcept {return product_;}
    const std::filesystem::path& projectFile() const noexcept {return projectFile_;}
    std::size_t apply(const Relinks&);

    static Candidates findCandidates(const std::filesystem::path& directory,std::span<const std::string> filenames,
        HalionProduct,const std::atomic_bool* cancelled=nullptr);

private:
    std::shared_ptr<producer::project::Session> session_;
    std::filesystem::path projectFile_;
    HalionProduct product_;
    std::vector<HalionReferenceRow> rows_;
};
}
