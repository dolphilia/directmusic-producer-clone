#pragma once

#include <producer/project/container_resolver.h>

namespace desktop {

using ScopedLookup = std::function<const producer::project::DocumentSnapshot*(
    producer::formats::directmusic::Kind,const producer::formats::directmusic::ObjectDescriptor&,const std::filesystem::path&)>;

using PlaybackCatalog = std::span<const producer::project::DocumentSnapshot>;
using ReferencePlaybackCatalogs = std::vector<std::vector<producer::project::DocumentSnapshot>>;

inline std::vector<producer::project::DocumentSnapshot> snapshotCatalog(
    const std::vector<std::shared_ptr<producer::project::Document>>& documents) {
    std::vector<producer::project::DocumentSnapshot> snapshots;
    snapshots.reserve(documents.size());
    for (const auto& document : documents) snapshots.push_back(document->snapshot());
    return snapshots;
}

}
