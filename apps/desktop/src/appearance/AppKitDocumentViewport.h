#pragma once

#include "../sequence/SequenceRaster.h"

namespace desktop {

class AppKitDocumentViewport final {
public:
    AppKitDocumentViewport();
    ~AppKitDocumentViewport();
    AppKitDocumentViewport(const AppKitDocumentViewport&) = delete;
    AppKitDocumentViewport& operator=(const AppKitDocumentViewport&) = delete;

    void* place(void* parent, sequence::Rect viewport, sequence::Rect content);
    void detach();

private:
    void* clip_;
    void* content_;
};

}
