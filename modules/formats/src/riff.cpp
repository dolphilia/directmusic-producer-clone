#include <producer/formats/riff.h>
#include <producer/formats/riff_chunk.h>

#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace producer::formats {
namespace {
void bounds(ByteView bytes, std::size_t at, std::size_t count) {
    if (at > bytes.size() || count > bytes.size() - at) throw std::runtime_error("Truncated binary field");
}
Chunk parseAt(ByteView bytes, std::size_t& at, std::size_t end, unsigned depth, std::size_t& count) {
    if (depth > 64 || ++count > 100000)
        throw std::runtime_error("Invalid RIFF header or nesting");
    ProducerRiffChunkBounds span;
    const auto status = producer_riff_chunk_bounds(bytes.data(), at, end, &span);
    if (status == PRODUCER_RIFF_CHUNK_SHORT_HEADER)
        throw std::runtime_error("Invalid RIFF header or nesting");
    if (status == PRODUCER_RIFF_CHUNK_OUTSIDE_CONTAINER)
        throw std::runtime_error("RIFF chunk exceeds container");
    Chunk result;
    result.id.assign(reinterpret_cast<const char*>(bytes.data() + at), 4);
    const auto begin = span.payload_begin, stop = span.payload_end;
    if (result.container()) {
        if (stop - begin < 4) throw std::runtime_error("Missing RIFF form");
        result.type.assign(reinterpret_cast<const char*>(bytes.data() + begin), 4);
        auto child = begin + 4;
        while (child < stop) result.children.push_back(parseAt(bytes, child, stop, depth + 1, count));
    } else result.data.assign(bytes.begin() + static_cast<std::ptrdiff_t>(begin), bytes.begin() + static_cast<std::ptrdiff_t>(stop));
    if (span.missing_padding) throw std::runtime_error("Missing RIFF padding");
    result.padding = span.padding;
    at = span.next;
    return result;
}
Bytes encodeAt(const Chunk& chunk, unsigned depth, std::size_t& count) {
    if (depth > 64 || ++count > 100000 || chunk.id.size() != 4 || (chunk.container() && chunk.type.size() != 4))
        throw std::runtime_error("Invalid RIFF identifier or nesting");
    Bytes payload;
    if (chunk.container()) {
        if (!chunk.data.empty()) throw std::runtime_error("RIFF container has opaque leaf data");
        payload.assign(chunk.type.begin(), chunk.type.end());
        for (const auto& child : chunk.children) {
            auto encoded = encodeAt(child, depth + 1, count);
            if (encoded.size() > maxRiffBytes - payload.size()) throw std::runtime_error("RIFF size limit");
            payload.insert(payload.end(), encoded.begin(), encoded.end());
        }
    } else {
        if (!chunk.children.empty()) throw std::runtime_error("RIFF leaf has children");
        payload = chunk.data;
    }
    if (payload.size() > maxRiffBytes - 9) throw std::runtime_error("RIFF size limit");
    Bytes result(8);
    const auto padded = producer_riff_write_chunk_header(result.data(), chunk.id.data(),
        static_cast<std::uint32_t>(payload.size()));
    result.insert(result.end(), payload.begin(), payload.end());
    if (padded) result.push_back(chunk.padding);
    return result;
}
void appendUtf8(std::string& result, std::uint32_t code) {
    if (code < 0x80) result.push_back(static_cast<char>(code));
    else if (code < 0x800) {
        result.push_back(static_cast<char>(0xc0 | (code >> 6)));
        result.push_back(static_cast<char>(0x80 | (code & 63)));
    } else if (code < 0x10000) {
        result.push_back(static_cast<char>(0xe0 | (code >> 12)));
        result.push_back(static_cast<char>(0x80 | ((code >> 6) & 63)));
        result.push_back(static_cast<char>(0x80 | (code & 63)));
    } else {
        result.push_back(static_cast<char>(0xf0 | (code >> 18)));
        result.push_back(static_cast<char>(0x80 | ((code >> 12) & 63)));
        result.push_back(static_cast<char>(0x80 | ((code >> 6) & 63)));
        result.push_back(static_cast<char>(0x80 | (code & 63)));
    }
}
}

std::uint16_t read16(ByteView b, std::size_t at) { bounds(b, at, 2); return static_cast<std::uint16_t>(b[at] | (std::uint16_t(b[at + 1]) << 8)); }
std::uint32_t read32(ByteView b, std::size_t at) { bounds(b, at, 4); std::uint32_t v = 0; for (unsigned i = 0; i < 4; ++i) v |= std::uint32_t(b[at + i]) << (8 * i); return v; }
std::uint64_t read64(ByteView b, std::size_t at) { bounds(b, at, 8); std::uint64_t v = 0; for (unsigned i = 0; i < 8; ++i) v |= std::uint64_t(b[at + i]) << (8 * i); return v; }
std::int16_t readSigned16(ByteView b, std::size_t at) { return std::bit_cast<std::int16_t>(read16(b, at)); }
std::int32_t readSigned32(ByteView b, std::size_t at) { return std::bit_cast<std::int32_t>(read32(b, at)); }
double readDouble(ByteView b, std::size_t at) { return std::bit_cast<double>(read64(b, at)); }
void put16(Bytes& b, std::size_t at, std::uint16_t v) { bounds(b, at, 2); for (unsigned i = 0; i < 2; ++i) b[at + i] = static_cast<std::uint8_t>(v >> (8 * i)); }
void put32(Bytes& b, std::size_t at, std::uint32_t v) { bounds(b, at, 4); for (unsigned i = 0; i < 4; ++i) b[at + i] = static_cast<std::uint8_t>(v >> (8 * i)); }
void put64(Bytes& b, std::size_t at, std::uint64_t v) { bounds(b, at, 8); for (unsigned i = 0; i < 8; ++i) b[at + i] = static_cast<std::uint8_t>(v >> (8 * i)); }
void putDouble(Bytes& b, std::size_t at, double value) { put64(b, at, std::bit_cast<std::uint64_t>(value)); }
Guid readGuid(ByteView b, std::size_t at) { bounds(b, at, 16); Guid value{}; std::copy_n(b.begin() + static_cast<std::ptrdiff_t>(at), 16, value.begin()); return value; }
void putGuid(Bytes& b, std::size_t at, const Guid& value) { bounds(b, at, 16); std::copy(value.begin(), value.end(), b.begin() + static_cast<std::ptrdiff_t>(at)); }

Chunk* Chunk::find(const std::string& childId, const std::string& childType) {
    for (auto& child : children) if (child.id == childId && (childType.empty() || child.type == childType)) return &child;
    return nullptr;
}
const Chunk* Chunk::find(const std::string& childId, const std::string& childType) const {
    for (const auto& child : children) if (child.id == childId && (childType.empty() || child.type == childType)) return &child;
    return nullptr;
}
Bytes Chunk::encode() const { std::size_t count = 0; return encodeAt(*this, 0, count); }
std::vector<Chunk> Chunk::parseChunks(ByteView b,std::size_t limit) {
    if (b.size() > limit) throw std::runtime_error("RIFF input exceeds size limit");
    std::size_t at = 0, count = 0;
    std::vector<Chunk> result;
    while (at < b.size()) result.push_back(parseAt(b, at, b.size(), 0, count));
    return result;
}
Chunk Chunk::parse(ByteView b,std::size_t limit) {
    auto chunks = parseChunks(b,limit);
    if (chunks.size() != 1 || chunks.front().id != "RIFF") throw std::runtime_error("Expected one RIFF root");
    return std::move(chunks.front());
}
Chunk leaf(std::string id, Bytes data) { Chunk c; c.id = std::move(id); c.data = std::move(data); return c; }
Chunk container(std::string id, std::string type, std::vector<Chunk> children) { Chunk c; c.id = std::move(id); c.type = std::move(type); c.children = std::move(children); return c; }

Bytes readFile(const std::filesystem::path& path,std::size_t limit) {
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if (!stream) throw std::runtime_error("Unable to open: " + path.string());
    const auto size = stream.tellg();
    if (size < 0 || static_cast<std::uintmax_t>(size) > limit) throw std::runtime_error("Input size limit");
    Bytes bytes(static_cast<std::size_t>(size));
    stream.seekg(0);
    if (!bytes.empty() && !stream.read(reinterpret_cast<char*>(bytes.data()), size)) throw std::runtime_error("Input read failed");
    return bytes;
}
Bytes utf16le(const std::string& input) {
    Bytes result;
    const auto append = [&](std::uint16_t unit) { result.push_back(static_cast<std::uint8_t>(unit)); result.push_back(static_cast<std::uint8_t>(unit >> 8)); };
    for (std::size_t at = 0; at < input.size();) {
        auto first = static_cast<std::uint8_t>(input[at++]);
        std::uint32_t code = first; unsigned following = 0; std::uint32_t minimum = 0;
        if (first >= 0xc2 && first <= 0xdf) { code = first & 31; following = 1; minimum = 0x80; }
        else if (first >= 0xe0 && first <= 0xef) { code = first & 15; following = 2; minimum = 0x800; }
        else if (first >= 0xf0 && first <= 0xf4) { code = first & 7; following = 3; minimum = 0x10000; }
        else if (first >= 0x80) throw std::runtime_error("Invalid UTF-8 lead byte");
        if (following > input.size() - at) throw std::runtime_error("Truncated UTF-8");
        for (unsigned i = 0; i < following; ++i) {
            const auto byte = static_cast<std::uint8_t>(input[at++]);
            if ((byte & 0xc0) != 0x80) throw std::runtime_error("Invalid UTF-8 continuation");
            code = (code << 6) | (byte & 63);
        }
        if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff) || code == 0)
            throw std::runtime_error("Invalid Unicode scalar");
        if (code < 0x10000) append(static_cast<std::uint16_t>(code));
        else { code -= 0x10000; append(static_cast<std::uint16_t>(0xd800 | (code >> 10))); append(static_cast<std::uint16_t>(0xdc00 | (code & 1023))); }
    }
    append(0);
    return result;
}
std::string decodeUtf16le(ByteView input) {
    if (input.size() < 2 || (input.size() & 1) || read16(input, input.size() - 2) != 0) throw std::runtime_error("Invalid UTF-16 termination");
    std::string result;
    for (std::size_t at = 0; at + 2 < input.size(); at += 2) {
        std::uint32_t code = read16(input, at);
        if (code == 0 || (code >= 0xdc00 && code <= 0xdfff)) throw std::runtime_error("Invalid UTF-16 code unit");
        if (code >= 0xd800 && code <= 0xdbff) {
            if (input.size() - at < 6) throw std::runtime_error("Missing UTF-16 low surrogate");
            const auto low = read16(input, at + 2);
            if (low < 0xdc00 || low > 0xdfff) throw std::runtime_error("Invalid UTF-16 low surrogate");
            code = 0x10000 + ((code - 0xd800) << 10) + low - 0xdc00; at += 2;
        }
        appendUtf8(result, code);
    }
    return result;
}
}
