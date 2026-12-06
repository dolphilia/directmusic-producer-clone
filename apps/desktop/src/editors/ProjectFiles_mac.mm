#import <AppKit/AppKit.h>

#include "ProjectFiles.h"

#include <stdexcept>

namespace desktop {
ProjectFileClipboard::ProjectFileClipboard() {
    fileclipboard_context* context = nullptr;
    if (fileclipboard_create(&context) == FILECLIPBOARD_OK)
        context_.reset(context);
}

ProjectFileClipboard::~ProjectFileClipboard() { cancel(); }

std::optional<ProjectFileClipboard::Token> ProjectFileClipboard::changeToken() const {
    Token token;
    if (fileclipboard_get_change_token(context_.get(), &token) == FILECLIPBOARD_OK) return token;
    return {};
}

const juce::Array<juce::File>* ProjectFileClipboard::files(Token token) {
    if (changeToken() != token) return nullptr;
    if (token_ != token) {
        cancel();
        if (fileclipboard_probe(context_.get()) == FILECLIPBOARD_PRESENCE_NO ||
            fileclipboard_read_start(context_.get()) != FILECLIPBOARD_OK) return nullptr;
        token_ = token;
        reading_ = true;
        poll();
    }
    return readyFiles(token);
}

const juce::Array<juce::File>* ProjectFileClipboard::readyFiles(Token token) const {
    return token_ == token && !reading_ ? &files_ : nullptr;
}

bool ProjectFileClipboard::poll() {
    if (!reading_) return false;
    fileclipboard_result* raw = nullptr;
    const auto status = fileclipboard_read_take(context_.get(), &raw);
    if (status == FILECLIPBOARD_PENDING) return false;

    reading_ = false;
    const std::unique_ptr<fileclipboard_result, decltype(&fileclipboard_result_free)> result(raw, fileclipboard_result_free);
    if (status != FILECLIPBOARD_OK || changeToken() != token_) {
        token_.reset();
        return true;
    }
    for (std::size_t i = 0; i < fileclipboard_result_count(result.get()); ++i)
        files_.add(juce::File(juce::String::fromUTF8(fileclipboard_result_path(result.get(), i))));
    return true;
}

void ProjectFileClipboard::cancel() {
    if (reading_) {
        fileclipboard_read_cancel(context_.get());
        fileclipboard_result* result = nullptr;
        fileclipboard_read_take(context_.get(), &result);
        fileclipboard_result_free(result);
    }
    reading_ = false;
    token_.reset();
    files_.clear();
}

void trashProjectFiles(const juce::Array<juce::File>& files) {
    @autoreleasepool {
        NSFileManager* manager = [NSFileManager defaultManager];
        NSMutableArray<NSURL*>* sources = [NSMutableArray array];
        NSMutableArray<NSURL*>* trashed = [NSMutableArray array];
        for (const auto& file : files) {
            NSURL* source = [NSURL fileURLWithPath:[NSString stringWithUTF8String:file.getFullPathName().toRawUTF8()]];
            NSURL* result = nil;
            NSError* error = nil;
            if ([manager trashItemAtURL:source resultingItemURL:&result error:&error]) {
                [sources addObject:source];
                [trashed addObject:result];
                continue;
            }
            auto message = juce::String("Could not move ") + file.getFileName() + " to Trash: "
                + juce::String::fromUTF8(error.localizedDescription.UTF8String);
            for (NSUInteger i = sources.count; i > 0; --i)
                if (![manager moveItemAtURL:trashed[i - 1] toURL:sources[i - 1] error:nullptr])
                    message += "\nRestore from Trash: " + juce::String::fromUTF8(trashed[i - 1].path.UTF8String);
            throw std::runtime_error(message.toStdString());
        }
    }
}
}
