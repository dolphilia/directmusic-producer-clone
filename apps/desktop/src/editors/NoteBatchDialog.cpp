#include "NoteBatchDialog.h"

#include <utility>


#include "../appearance/NativeAppKitWindow.h"

namespace desktop {

std::unique_ptr<NoteBatchDialog> showNoteBatchDialog(void* ownerView, NoteBatchAction action,
        bool hasSelection, const NoteBatchOptions& initial, NoteBatchWindow::Finished finished) {
    if (!NativeAppKitWindow::viewIsShowing(ownerView)) return {};
    auto window = std::make_unique<NoteBatchWindow>(action, hasSelection, initial);
    const auto size = window->contentBounds();
    const auto placement = NativeAppKitWindow::centredContentBounds(ownerView, {size.width, size.height});
    if (!window->show(ownerView, placement, std::move(finished))) return {};
    return window;
}

bool snapshotNoteBatch(const NoteBatchDialog& window, const juce::File& file) {
    return file.getParentDirectory().createDirectory() && window.snapshot(file.getFullPathName().toRawUTF8());
}

bool snapshotQuantizeDivisions(const NoteBatchDialog& window, const juce::File& file) {
    return file.getParentDirectory().createDirectory() && window.snapshotDivisions(file.getFullPathName().toRawUTF8());
}

}
