#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/engine/renderer.h>
#include <producer/formats/project.h>
#include <array>
#include <functional>
#include <memory>

namespace desktop {

struct SecondaryAuditionOptions {
    using Boundary=producer::formats::directmusic::BookmarkSecondary::Boundary;
    using CutOff=producer::formats::directmusic::BookmarkSecondary::CutOff;
    Boundary boundary=Boundary::saved;
    producer::engine::ValidStart validStart=producer::engine::ValidStart::boundary;
    bool marker=false;
    bool prepare=false;
    bool controlling=false;
    CutOff cutOff=CutOff::regenerate;
    std::optional<producer::engine::LaunchInvalidation> invalidation() const noexcept;
};

class SecondaryToolbar final : public juce::Component {
public:
    static constexpr std::size_t maximumRows=producer::formats::directmusic::PlaybackBookmark::maximumRows;
    static constexpr int shortcutRows=9;
    enum class Activity { stopped, waiting, playing, stopping };
    SecondaryToolbar();
    ~SecondaryToolbar() override;
    void setRowCount(int);
    int rowCount() const;
    void setFloating(bool);
    int dockedWidth() const;
    int dockedHeight(int width) const;
    void setChoices(const juce::StringArray&,const std::array<int,maximumRows>& selectedIds,
                    const std::array<juce::String,maximumRows>& missing);
    void setActivity(std::size_t,Activity,bool canStart);
    juce::String hoverStatus() const;
    SecondaryAuditionOptions options(std::size_t row) const {return options_.at(row);}
    void setOptions(std::size_t row,SecondaryAuditionOptions options){options_.at(row)=options;}
    void resetOptions(){options_={};}
    std::function<void(std::size_t,int)> selected;
    std::function<void(std::size_t,bool immediate)> pressed;
    std::function<void(int)> rowCountChanged;
    void resized() override;
private:
    class Row;
    void paint(juce::Graphics&) override;
    void showOptions(std::size_t);
    std::unique_ptr<juce::LookAndFeel_V2> countLook_;
    juce::Slider count_;
    juce::Viewport viewport_;
    juce::Component strip_;
    std::vector<std::unique_ptr<Row>> rows_;
    juce::StringArray choices_;
    std::array<int,maximumRows> selectedIds_{};
    std::array<juce::String,maximumRows> missing_;
    std::array<SecondaryAuditionOptions,maximumRows> options_;
    std::unique_ptr<juce::DialogWindow> dialog_;
    bool floating_=false;
};

}
