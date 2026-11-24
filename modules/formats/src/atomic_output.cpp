#include <producer/formats/atomic_output.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <system_error>
#include <sys/stat.h>
#include <unistd.h>

namespace producer::formats {
namespace {
[[noreturn]] void fileError(const char* operation) {
    throw std::system_error(errno, std::generic_category(), operation);
}
}

AtomicOutput::AtomicOutput(const std::filesystem::path& destination)
    : destination_(std::filesystem::absolute(destination)),
      temporary_((destination_.parent_path() / ".producer-save-XXXXXX").string()) {
    fd_ = ::mkstemp(temporary_.data());
    if (fd_ < 0) fileError("Create temporary output");
}

AtomicOutput::~AtomicOutput() {
    if (fd_ >= 0) ::close(fd_);
    if (!temporary_.empty()) ::unlink(temporary_.c_str());
}

void AtomicOutput::append(ByteView bytes) {
    if (fd_ < 0) throw std::logic_error("Output is closed");
    while (!bytes.empty()) {
        const auto count = ::write(fd_, bytes.data(), bytes.size());
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) fileError("Write output");
        if (count == 0) throw std::runtime_error("Incomplete output write");
        bytes = bytes.subspan(static_cast<std::size_t>(count));
    }
}

void AtomicOutput::rewritePrefix(ByteView bytes) {
    if (fd_ < 0) throw std::logic_error("Output is closed");
    const auto end = ::lseek(fd_, 0, SEEK_CUR);
    if (end < 0) fileError("Read output position");
    if (bytes.size() > static_cast<std::uint64_t>(end)) throw std::logic_error("Output prefix exceeds the written data");
    off_t offset = 0;
    while (!bytes.empty()) {
        const auto count = ::pwrite(fd_, bytes.data(), bytes.size(), offset);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) fileError("Rewrite output prefix");
        if (count == 0) throw std::runtime_error("Incomplete output prefix write");
        offset += count;
        bytes = bytes.subspan(static_cast<std::size_t>(count));
    }
}

void AtomicOutput::seal() {
    if (fd_ < 0) throw std::logic_error("Output is closed");
    while (::fsync(fd_) != 0) if (errno != EINTR) fileError("Flush output");
    const auto result = ::close(fd_);
    fd_ = -1;
    if (result != 0) fileError("Close output");
    sealed_ = true;
}

void AtomicOutput::publish() {
    if (!sealed_ || temporary_.empty()) throw std::logic_error("No sealed output to publish");
    if (::rename(temporary_.c_str(), destination_.c_str()) != 0) fileError("Replace output");
    temporary_.clear();
}

void AtomicOutput::publishNew() {
    if (!sealed_ || temporary_.empty()) throw std::logic_error("No sealed output to publish");
    if (::link(temporary_.c_str(), destination_.c_str()) != 0)
        throw std::system_error(errno, std::generic_category(), "Publish " + destination_.filename().string());
}

void AtomicOutput::rollbackNew() noexcept {
    struct stat staged{}, published{};
    if (::lstat(temporary_.c_str(), &staged) == 0 && ::lstat(destination_.c_str(), &published) == 0 &&
        staged.st_dev == published.st_dev && staged.st_ino == published.st_ino)
        ::unlink(destination_.c_str());
}

void writeFileAtomic(const std::filesystem::path& path, ByteView bytes) {
    AtomicOutput output(path);
    output.append(bytes);
    output.seal();
    output.publish();
}

}
