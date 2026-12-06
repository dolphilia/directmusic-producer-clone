#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>

namespace desktop {

bool isAppKitDirectEditorView(void* view);

class AppKitDocumentHost final {
public:
    AppKitDocumentHost(std::string title, std::uint32_t colour);
    ~AppKitDocumentHost();
    AppKitDocumentHost(const AppKitDocumentHost&) = delete;
    AppKitDocumentHost& operator=(const AppKitDocumentHost&) = delete;

    void attach(void* workspace);
    void detach();
    void place(sequence::Rect, bool visible);
    void raise();
    void setTitle(const std::string&);
    bool containsResponder(void*) const;
    using Scroll = std::function<bool(sequence::Point, float, float, bool)>;
    void* placeDirectEditor(sequence::Rect, Scroll scroll = {});
    void focusDirectEditor();
    void* nativeView() const { return view_; }

private:
    void* view_;
    void* directEditor_ = nullptr;
};

}
