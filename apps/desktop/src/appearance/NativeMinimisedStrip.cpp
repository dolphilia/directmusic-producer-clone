#include "NativeMinimisedStrip.h"

#include "AppKitControlButtons.h"
#include "AppKitHorizontalScrollbar.h"
#include "ClassicButtonPaint.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace desktop {
namespace {

using sequence::Rect;
constexpr int closeWidth = 24;
constexpr int stripInset = 4;

}

struct NativeMinimisedStrip::Impl {
    Activate activate;
    std::vector<Item> items;
    std::vector<std::unique_ptr<AppKitControlButtons>> buttons;
    Rect frame;
    int offset = 0;
    void* peer = nullptr;
    AppKitHorizontalScrollbar scroller{"Minimised documents",[this](int position){scrollTo(position);}};
    sequence::View surface{[this](auto& painter){paint(painter);},{
        .failureVariable="PRODUCER_MINIMISED_STRIP_SURFACE_FAILURE", .surfaceName="Minimised document button",
        .stackBelowSubviews=true}};
    const std::string closeIcon = sequence::bundledControlSvg("minimised-close");

    explicit Impl(Activate callbacks) : activate(std::move(callbacks)) {}
    ~Impl() {
        detach();
        buttons.clear();
    }

    int contentWidth() const { return stripInset + itemWidth * static_cast<int>(items.size()); }

    Rect row() const { return {0,0,frame.width,rowHeight}; }

    std::array<Rect,2> cells(std::size_t i) const {
        const float x = stripInset+static_cast<float>(i)*itemWidth-offset;
        const float restoreWidth = itemWidth-stripInset-closeWidth;
        return {{ {x,3,restoreWidth,rowHeight-6}, {x+restoreWidth,3,closeWidth,rowHeight-6} }};
    }

    void detach() {
        for(auto& row:buttons)row->detach();
        scroller.detach();
        surface.detach();
        peer=nullptr;
    }

    void scrollTo(int position) {
        const auto width = static_cast<int>(frame.width);
        const auto next = std::clamp(position,0,std::max(0,contentWidth()-width));
        if(next==offset)return;
        offset=next;
        layout();
    }

    void layout() {
        if(!peer)return;
        offset=std::clamp(offset,0,std::max(0,contentWidth()-static_cast<int>(frame.width)));
        const auto visible=row();
        for(std::size_t i=0;i<buttons.size();++i) {
            const auto areas=cells(i);
            std::array<AppKitControlButtons::Placement,2> placements;
            for(std::size_t part=0;part<areas.size();++part){
                auto rect=areas[part];
                auto clip=rect.intersect(visible);
                rect.x+=frame.x;
                rect.y+=frame.y;
                clip.x+=frame.x;
                clip.y+=frame.y;
                placements[part]={rect,clip,true};
            }
            buttons[i]->attach(peer,placements);
        }
        surface.attach(peer,{frame.x,frame.y,frame.width,rowHeight});
        surface.invalidate(visible);
        if(frame.height>rowHeight)
            scroller.attach(peer,frame,{frame.x,frame.y+rowHeight,frame.width,frame.height-rowHeight},contentWidth(),offset);
        else scroller.detach();
    }

    void paint(sequence::Painter& painter) const {
        for(std::size_t i=0;i<items.size();++i){
            const auto [restore,close]=cells(i);
            if(restore.right()<0&&close.right()<0)continue;
            if(restore.x>=frame.width)break;
            const auto& controls=*buttons[i];
            paintClassicButtonFace(painter,restore,{.hovered=controls.hovered(0),.pressed=controls.pressed(0)});
            paintClassicButtonFace(painter,close,{.hovered=controls.hovered(1),.pressed=controls.pressed(1)});
            const auto size=items[i].textHeight;
            const auto inset=std::min(std::round(size*.6f),2+std::floor(std::min(restore.width,restore.height)/4));
            const auto margin=std::min(4.0f,std::round(restore.height*.3f));
            painter.text({restore.x+inset,restore.y+margin,restore.width-2*inset,restore.height-2*margin},
                items[i].title,sequence::Font::caption,size,0xff000000,sequence::TextAlignment::centre,.7f,true);
            const auto centreX=close.x+close.width/2, centreY=close.y+close.height/2;
            painter.clip(close,[&]{painter.svg({centreX-12,centreY-15,24,30},closeIcon);});
        }
    }
};

NativeMinimisedStrip::NativeMinimisedStrip(Activate activate) : impl_(std::make_unique<Impl>(std::move(activate))) {}
NativeMinimisedStrip::~NativeMinimisedStrip() = default;

void NativeMinimisedStrip::setItems(std::vector<Item> items) {
    auto& view=*impl_;
    if(view.items==items)return;
    if(view.buttons.size()>items.size())view.buttons.resize(items.size());
    while(view.buttons.size()<items.size()){
        const auto i=view.buttons.size();
        view.buttons.push_back(std::make_unique<AppKitControlButtons>(std::array<std::string,2>{},
            [&view,i](std::size_t part){view.activate(i,part!=0);},[&view,i](std::size_t part){
                view.surface.invalidate(view.cells(i)[part]);
            }));
    }
    view.items=std::move(items);
    for(std::size_t i=0;i<view.items.size();++i){
        view.buttons[i]->setTitle(0,"Restore "+view.items[i].title);
        view.buttons[i]->setTitle(1,"Close "+view.items[i].title);
    }
    view.layout();
}

void NativeMinimisedStrip::attach(void* peer, Rect bounds) {
    if(!peer||bounds.empty()||impl_->items.empty()){
        detach();
        return;
    }
    impl_->peer=peer;
    impl_->frame=bounds;
    impl_->layout();
}
void NativeMinimisedStrip::detach() { impl_->detach(); }

void NativeMinimisedStrip::revealLast() {
    impl_->scrollTo(std::max(impl_->offset,impl_->contentWidth()-stripInset-static_cast<int>(impl_->frame.width)));
}

}
