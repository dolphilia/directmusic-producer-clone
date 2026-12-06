#pragma once

#include <juce_core/juce_core.h>
#include <array>

#include "NativeFileProperties.h"

namespace producer::desktop {

struct FilePropertyValues {
    juce::String path;
    std::array<juce::String,3> metadata;
};

inline FilePropertyValues filePropertyValues(const juce::String& filePath,const juce::File& file) {
    const bool exists=file.existsAsFile();
    const auto unknown=TRANS("<Unknown>");
    const auto date=[&](juce::Time time){return exists&&time.toMilliseconds()!=0?time.toString(true,true,true):unknown;};
    const auto bytes=file.getSize();
    auto size=exists?juce::File::descriptionOfSizeInBytes(bytes):unknown;
    if(exists&&bytes>=1024)size+=" ("+juce::String(bytes)+" bytes)";
    return {filePath.isEmpty()?unknown:filePath,{date(file.getCreationTime()),date(file.getLastModificationTime()),size}};
}

inline ::desktop::NativeFileProperties::FileDetails nativeFilePropertyDetails(const juce::String& path,const juce::File& file) {
    const auto values=filePropertyValues(path,file);
    return {TRANS("File").toStdString(),values.path.toStdString(),path.toStdString(),
        {TRANS("File:").toStdString(),TRANS("Created:").toStdString(),TRANS("Modified:").toStdString(),TRANS("Size:").toStdString()},
        {values.metadata[0].toStdString(),values.metadata[1].toStdString(),values.metadata[2].toStdString()}};
}

}
