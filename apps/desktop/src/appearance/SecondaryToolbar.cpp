#include "SecondaryToolbar.h"
#include "NativeAppKitWindow.h"
#include "NativeSecondaryToolbar.h"
#include <algorithm>
#include <cmath>

namespace desktop {
std::optional<producer::engine::LaunchInvalidation> SecondaryAuditionOptions::invalidation() const noexcept{
    using Invalidation=producer::engine::LaunchInvalidation;
    if(!controlling)return {};
    switch(cutOff){
        case CutOff::keep:return Invalidation::preserve;
        case CutOff::primary:return Invalidation::cutPrimary;
        case CutOff::regenerate:return Invalidation::cutAll;
    }
    return {};
}


SecondaryToolbar::SecondaryToolbar()
    : view_(std::make_unique<NativeSecondaryToolbar>(static_cast<int>(maximumRows),shortcutRows,NativeSecondaryToolbar::Actions{
        .select=[this](std::size_t row,int id){if(selected)selected(row,id);},
        .press=[this](std::size_t row,bool immediate){if(pressed)pressed(row,immediate);},
        .options=[this](std::size_t row){showOptions(row);},
        .changeCount=[this](int count){setRowCount(count);if(rowCountChanged)rowCountChanged(rowCount());}
    })) {
    view_->configure(TRANS("Number of Secondary slots").toStdString(),TRANS("Secondary slot %s options").toStdString(),
        TRANS("Secondary Segment").toStdString(),TRANS("Clear assignment").toStdString());
    setRowCount(1);
}

SecondaryToolbar::~SecondaryToolbar() = default;

void SecondaryToolbar::attachNative(void* host,sequence::Rect frame,sequence::Rect clip,bool floating){
    view_->attach(host,frame,clip,floating);
}
bool SecondaryToolbar::isShowing() const {return view_->displayed();}
int SecondaryToolbar::rowCount() const {return view_->rowCount();}
void SecondaryToolbar::setRowCount(int count){view_->setRowCount(count);}
int SecondaryToolbar::dockedWidth() const {return view_->dockedWidth();}
int SecondaryToolbar::dockedHeight(int width) const {return view_->dockedHeight(width);}
void SecondaryToolbar::setActivity(std::size_t row,Activity state,bool canStart){
    using NativeActivity=NativeSecondaryToolbar::Activity;
    constexpr std::array modes{NativeActivity::stopped,NativeActivity::waiting,NativeActivity::playing,NativeActivity::stopping};
    view_->setActivity(row,modes[static_cast<std::size_t>(state)],canStart);
}
void SecondaryToolbar::setChoices(const juce::StringArray& names,const std::array<int,maximumRows>& selectedIds,
        const std::array<juce::String,maximumRows>& missing){
    std::vector<NativeToolbarChoice::Item> choices;
    for(int i=0;i<names.size();++i)choices.push_back({i+1,names[i].toStdString()});
    std::array<NativeSecondaryToolbar::Assignment,maximumRows> assignments;
    for(std::size_t i=0;i<assignments.size();++i)assignments[i]={selectedIds[i],missing[i].toStdString()};
    view_->setChoices(std::move(choices),assignments);
}
juce::String SecondaryToolbar::hoverStatus() const {return juce::String(view_->hoverStatus());}
void SecondaryToolbar::showOptions(std::size_t row){
    if(dialog_&&dialog_->active())return;
    auto* anchor=view_->nativeView();
    const auto placement=NativeAppKitWindow::centredContentBounds(anchor,{SecondaryAuditionWindow::width,SecondaryAuditionWindow::height});
    auto dialog=std::make_unique<SecondaryAuditionWindow>(options_.at(row),
        [](const char* label){return TRANS(label).toStdString();});
    if(!placement.empty()&&dialog->show(anchor,placement,[this,row](const auto& next){options_[row]=next;}))
        dialog_=std::move(dialog);
}
bool SecondaryToolbar::snapshotOptions(const juce::File& file) const {
    return dialog_ && file.getParentDirectory().createDirectory() && dialog_->snapshot(file.getFullPathName().toRawUTF8());
}

}
