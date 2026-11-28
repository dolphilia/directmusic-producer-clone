#include <producer/formats/atomic_output.h>

#include <stdexcept>
#include <system_error>

namespace producer::formats {
namespace {
void check(ProducerAtomicFileResult result) {
    switch (result.status) {
    case PRODUCER_ATOMIC_FILE_OK:
        return;
    case PRODUCER_ATOMIC_FILE_INVALID_STATE:
        throw std::logic_error(result.message);
    case PRODUCER_ATOMIC_FILE_INCOMPLETE_WRITE:
        throw std::runtime_error(result.message);
    case PRODUCER_ATOMIC_FILE_SYSTEM_ERROR:
        throw std::system_error(result.system_error, std::generic_category(), result.message);
    }
}
}

AtomicOutput::AtomicOutput(const std::filesystem::path& destination)
    : destination_(std::filesystem::absolute(destination)),
      temporary_((destination_.parent_path() / ".producer-save-XXXXXX").string()) {
    check(producer_atomic_file_open(&file_, temporary_.data(), destination_.c_str()));
}

AtomicOutput::~AtomicOutput() {
    producer_atomic_file_dispose(&file_);
}

void AtomicOutput::append(ByteView bytes) {
    check(producer_atomic_file_append(&file_, bytes.data(), bytes.size()));
}

void AtomicOutput::rewritePrefix(ByteView bytes) {
    check(producer_atomic_file_rewrite_prefix(&file_, bytes.data(), bytes.size()));
}

void AtomicOutput::seal() {
    check(producer_atomic_file_seal(&file_));
}

void AtomicOutput::publish() {
    check(producer_atomic_file_publish(&file_, true));
    temporary_.clear();
}

void AtomicOutput::publishNew() {
    const auto result = producer_atomic_file_publish(&file_, false);
    if (result.status == PRODUCER_ATOMIC_FILE_SYSTEM_ERROR)
        throw std::system_error(result.system_error, std::generic_category(), "Publish " + destination_.filename().string());
    check(result);
}

void AtomicOutput::rollbackNew() noexcept {
    producer_atomic_file_rollback_new(&file_);
}

void writeFileAtomic(const std::filesystem::path& path, ByteView bytes) {
    AtomicOutput output(path);
    output.append(bytes);
    output.seal();
    output.publish();
}

}
