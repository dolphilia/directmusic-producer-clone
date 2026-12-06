#pragma once

#include "NativeAppKitWindow.h"

#include <functional>

namespace desktop {

class AppKitPropertiesContent {
public:
    using Key = NativeAppKitWindow::KeyStroke;

    virtual ~AppKitPropertiesContent() = default;
    virtual void* attach(void* windowContent) = 0;
    virtual void detach() = 0;
    virtual void didActivate() {}
    std::function<bool(Key)> commandKey;
};

}
