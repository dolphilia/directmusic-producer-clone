#pragma once

#include <producer/formats/atomic_file.h>
#include <producer/formats/riff.h>

namespace producer::formats {

// The destination is untouched until publication. Destroying an unfinished or
// unpublished output removes the temporary sibling file.
class AtomicOutput {
public:
    explicit AtomicOutput(const std::filesystem::path& destination);
    ~AtomicOutput();
    AtomicOutput(const AtomicOutput&) = delete;
    AtomicOutput& operator=(const AtomicOutput&) = delete;

    void append(ByteView);
    void rewritePrefix(ByteView);
    void seal();
    void publish();
    // Publish without replacing an existing file. Keep the staging link so a
    // group of new outputs can roll back if a later destination conflicts.
    void publishNew();
    void rollbackNew() noexcept;
    const std::string& stagedPath() const noexcept {return temporary_;}

private:
    std::filesystem::path destination_;
    std::string temporary_;
    ProducerAtomicFile file_{};
};

}
