#pragma once

#include "SecondaryAuditionWindow.h"

#include <juce_core/juce_core.h>

#include <array>
#include <functional>
#include <memory>

namespace desktop {

class NativeSecondaryToolbar;

class SecondaryToolbar final
{
public:
    static constexpr std::size_t maximumRows=producer::formats::directmusic::PlaybackBookmark::maximumRows;
    static constexpr int shortcutRows=9;
    enum class Activity { stopped, waiting, playing, stopping };
    SecondaryToolbar();
    ~SecondaryToolbar();
    void attachNative(void*, sequence::Rect bounds, sequence::Rect clip, bool floating);
    bool isShowing() const;
    void setRowCount(int);
    int rowCount() const;
    int dockedWidth() const;
    int dockedHeight(int width) const;
    void setChoices(const juce::StringArray&,const std::array<int,maximumRows>& selectedIds,
                    const std::array<juce::String,maximumRows>& missing);
    void setActivity(std::size_t,Activity,bool canStart);
    juce::String hoverStatus() const;
    SecondaryAuditionOptions options(std::size_t row) const {return options_.at(row);}
    void setOptions(std::size_t row,SecondaryAuditionOptions options){options_.at(row)=options;}
    void resetOptions(){options_={};}
    bool snapshotOptions(const juce::File&) const;
    std::function<void(std::size_t,int)> selected;
    std::function<void(std::size_t,bool immediate)> pressed;
    std::function<void(int)> rowCountChanged;
private:
    void showOptions(std::size_t);
    std::array<SecondaryAuditionOptions,maximumRows> options_;
    std::unique_ptr<NativeSecondaryToolbar> view_;
    std::unique_ptr<SecondaryAuditionWindow> dialog_;
};

}
