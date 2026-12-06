#pragma once

#include "NativePropertyRows.h"

namespace desktop {

class NativeCurveProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t startValue = 12, endValue = 13, fieldCount = 14;
    struct Labels {
        NativePropertyRows::Labels page;
        std::array<std::string, 4> columns;
        std::array<std::string, 3> rows;
        std::array<std::string, 5> shapes;
        std::string start, end, type, vertical, horizontal;
        bool sequence = false;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, fieldCount> values;
        std::optional<std::size_t> shape;
        bool hasCurve = false, editable = false, flipVertical = false, flipHorizontal = false;
        std::vector<NativePropertyRows::Row> controllerRows;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&, int delta, bool live)> edit;
        std::function<void(const std::string& key, const std::string& value)> editController;
        std::function<void(std::size_t)> changeShape;
        std::function<void(bool vertical)> flip;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeCurveProperties(Labels, Actions);
    ~NativeCurveProperties() override;
    void update(State, bool reset);
    bool snapshotChoices(const char* path) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
