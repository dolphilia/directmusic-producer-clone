#pragma once

#include "../appearance/AppKitPropertiesContent.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../sequence/SequenceRaster.h"

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeWaveItemProperties final : public AppKitPropertiesContent {
public:
    enum class Kind { label, group, input, button, check, lock, spin, slider, choice };
    using Id = const void*;

    struct Control {
        Id id;
        Kind kind;
        sequence::Rect bounds;
        std::string caption, title, tooltip;
        float textHeight = 12;
        std::uint32_t ink = 0xff000000, background = 0;
        bool enabled = true, selected = false, framed = false;
        double value = 0, minimum = 0, maximum = 1;
        int selectedItem = 0;
        int choiceRowHeight = 13;
        std::vector<ClassicPopupItem> choices;
    };

    struct Content {
        int page = 0;
        sequence::Rect pageBounds;
        std::array<sequence::Rect, 4> tabBounds;
        std::vector<Control> controls;
        sequence::Rect tabSeparator;
        std::uint32_t pageColour = 0xffededed, pageOutline = 0xff808080;
        std::uint32_t tabOutline = 0xff808080, selectedTabOutline = 0xff808080;
        bool showTabs = true;
    };

    struct Actions {
        std::function<Content(int width, int height)> layout;
        std::function<void(int)> selectPage;
        std::function<void(Id)> activate;
        std::function<void(Id, int)> choose;
        std::function<void(Id, double, bool final)> slide;
        std::function<bool(Id)> resetSlider;
        std::function<void*(Id, void*, sequence::Rect, bool enabled)> attachField;
        std::function<void(Id)> detachField;
        std::function<bool(Id)> focusField;
    };

    NativeWaveItemProperties(std::array<std::string, 4> tabs, Actions, bool document = false);
    ~NativeWaveItemProperties() override;

    void refresh();
    void moveFocus(Id, bool backwards);
    bool focus();
    bool hasInputFocus() const;
    bool attached() const;
    bool snapshotChoices(const char*) const;
    void* attach(void* windowContent) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
