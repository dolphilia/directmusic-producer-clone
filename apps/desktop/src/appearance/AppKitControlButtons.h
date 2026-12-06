#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace desktop {

class AppKitControlButtons final {
public:
    enum class Role { push, checkBox, choice };
    struct Placement {
        sequence::Rect bounds, clip;
        bool enabled;
    };
    struct Label {
        sequence::Rect bounds;
        std::string_view text;
        bool columnHeading = false;
    };

    using ButtonAction = std::function<void(std::size_t)>;

    AppKitControlButtons(std::span<const std::string> titles, ButtonAction activate, ButtonAction redraw,
                         bool showsTooltips = true, std::optional<std::size_t> checkBox = {},
                         bool supportsDocumentFocus = false, std::span<const Role> roles = {},
                         ButtonAction openChoiceOnPress = {});
    ~AppKitControlButtons();

    void attach(void* peer, std::span<const Placement>);
    void attachInView(void* view, std::span<const Placement>);
    void detach();
    void setTitle(std::size_t, const std::string&);
    void setTooltip(std::size_t, const std::string&);
    void setChecked(std::size_t, bool);
    void setChoice(std::size_t, std::string caption, bool expanded);
    void setChoiceKeyAction(std::size_t, std::function<bool(unsigned, bool option)>);
    void setChoiceContextMenu(std::size_t, std::function<void(sequence::Rect)>);
    void setPreservesMouseFocus(std::size_t, bool);
    void setLabels(void* view, std::span<const Label>);
    void setStatusText(void* view, sequence::Rect bounds, std::string_view caption);
    void* nativeButton(std::size_t) const;
    bool focus(std::size_t);
    bool focused(std::size_t) const;
    bool hovered(std::size_t) const;
    bool pressed(std::size_t) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
