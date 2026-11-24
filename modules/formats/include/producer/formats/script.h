#pragma once

#include <producer/formats/directmusic.h>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t scriptLoadAll=1,scriptDownloadAll=2;

struct ScriptView {
    std::string language;
    std::uint32_t flags;
    std::optional<std::string> source;
    std::string sourceFile;
};
ScriptView inspectScript(const Chunk&);
Chunk newScript(const std::string& name);
void setScriptProperties(Chunk&,const std::string& name,const std::string& language,bool loadAll,bool downloadAll);
void setScriptSource(Chunk&,const std::string& source);
}
