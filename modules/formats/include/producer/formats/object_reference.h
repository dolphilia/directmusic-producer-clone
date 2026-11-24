#pragma once

#include <producer/formats/riff.h>
#include <optional>

namespace producer::formats::directmusic {
struct ObjectDescriptor {
    std::optional<Guid> identity;
    std::string filename,name;
    bool operator==(const ObjectDescriptor&) const=default;
};
}
