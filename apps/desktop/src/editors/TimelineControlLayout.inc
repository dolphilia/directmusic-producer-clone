// Owns the document viewport and the range presented by its AppKit vertical rail.
class Timeline::ControlLayout final {
public:
    explicit ControlLayout(Timeline& editor) : editor_(editor), segment_(editor.document->kind()==dm::Kind::segment) {
        vertical_.setSingleStepSize(16);
        vertical_.setAutoHide(!segment_);
    }

    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    int thickness() const { return segment_ ? scrollHeight : 18; }
    int maximumVisibleHeight() const { return height_; }
    desktop::sequence::IntRect visibleArea() const { return visible_; }
    TimelineScrollBar& verticalBar() { return vertical_; }
    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_=enabled; }

    void setSize(int width,int height) {
        width_=width;
        height_=height;
    }

    void setContentSize(int width,int height) {
        content_={0,0,width,height};
        layout(visible_.y);
    }

    bool scrollWheel(float x,float y,bool shift) {
        const auto offset=desktop::viewportWheelOffset(x,y,shift,false,false,vertical_.isVisible(),16,16);
        if(offset[1]==0)return false;
        layout(visible_.y+offset[1]);
        return true;
    }

    void layout(int top) {
        auto area=desktop::sequence::IntRect{width_,height_};
        const auto rail=thickness();
        const bool showRail=area.width>rail&&area.height>rail&&(segment_||content_.height>area.height);
        if(showRail)area.removeFromRight(rail);
        const auto width=std::min(area.width,content_.width);
        const auto height=std::min(area.height,content_.height);
        top=std::clamp(top,0,content_.height-height);

        vertical_.setBounds(area.getRight(),0,rail,area.height);
        vertical_.setRangeLimits(0,content_.height,juce::dontSendNotification);
        vertical_.setCurrentRange(top,area.height,juce::dontSendNotification);
        vertical_.setVisible(showRail);
        const auto previous=std::exchange(visible_,desktop::sequence::IntRect{0,top,width,height});
        editor_.layoutVerticalScrollBar();
        if(visible_!=previous)editor_.visibleAreaChanged();
    }

private:
    Timeline& editor_;
    const bool segment_;
    int width_=0,height_=0;
    bool enabled_=true;
    desktop::sequence::IntRect content_,visible_;
    TimelineScrollBar vertical_;
};
