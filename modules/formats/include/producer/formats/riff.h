#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace producer::formats {
using Bytes = std::vector<std::uint8_t>;
using ByteView = std::span<const std::uint8_t>;
using Guid = std::array<std::uint8_t, 16>;
inline constexpr std::size_t maxRiffBytes = 64 * 1024 * 1024;

std::uint16_t read16(ByteView, std::size_t);
std::uint32_t read32(ByteView, std::size_t);
std::uint64_t read64(ByteView, std::size_t);
std::int16_t readSigned16(ByteView, std::size_t);
std::int32_t readSigned32(ByteView, std::size_t);
double readDouble(ByteView, std::size_t);
void put16(Bytes&, std::size_t, std::uint16_t);
void put32(Bytes&, std::size_t, std::uint32_t);
void put64(Bytes&, std::size_t, std::uint64_t);
void putDouble(Bytes&, std::size_t, double);
Guid readGuid(ByteView, std::size_t);
void putGuid(Bytes&, std::size_t, const Guid&);

// Derived from the legacy RIFF memory codec: order, unknown data and padding
// remain owned by the tree. No Windows ABI or host struct layout is used.
struct Chunk {
    std::string id, type;
    Bytes data;
    std::vector<Chunk> children;
    std::uint8_t padding = 0;
    bool container() const noexcept { return id == "RIFF" || id == "LIST"; }
    Chunk* find(const std::string& id, const std::string& type = "");
    const Chunk* find(const std::string& id, const std::string& type = "") const;
    Bytes encode() const;
    static Chunk parse(ByteView, std::size_t limit=maxRiffBytes);
    static std::vector<Chunk> parseChunks(ByteView, std::size_t limit=maxRiffBytes);
};
Chunk leaf(std::string id, Bytes data);
Chunk container(std::string id, std::string type, std::vector<Chunk> children = {});
Bytes readFile(const std::filesystem::path&, std::size_t limit=maxRiffBytes);
void writeFileAtomic(const std::filesystem::path&, ByteView);
Bytes utf16le(const std::string& utf8);
std::string decodeUtf16le(ByteView);
}
