#pragma once

#include "NoteBatchWindow.h"
#include <juce_core/juce_core.h>

namespace desktop {

using NoteBatchDialog = NoteBatchWindow;
std::unique_ptr<NoteBatchDialog> showNoteBatchDialog(void* ownerView, NoteBatchAction, bool hasSelection,
    const NoteBatchOptions&, NoteBatchWindow::Finished);
bool snapshotNoteBatch(const NoteBatchDialog&, const juce::File&);
bool snapshotQuantizeDivisions(const NoteBatchDialog&, const juce::File&);

}
