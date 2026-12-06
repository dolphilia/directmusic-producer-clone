class ChordMapEditor::PathViewport final {
public:
    std::function<void()> scrolled;

    void setBounds(seq::Rect bounds) {
        bounds_ = bounds;
        update();
    }

    void setContentSize(int width, int height) {
        width_ = width;
        height_ = height;
        update();
    }

    void setPathMode(bool pathMode) {
        pathMode_ = pathMode;
        update();
    }

    void setPathBarBounds(seq::Rect bounds) {
        pathBarBounds_ = bounds;
        placeBars();
    }

    seq::Rect bounds() const { return bounds_; }
    seq::Rect viewArea() const { return visible_; }
    seq::Rect viewFrame() const { return {bounds_.x, bounds_.y, visible_.width, visible_.height}; }
    int getViewPositionX() const { return x_; }
    int getViewPositionY() const { return y_; }
    int getMaximumVisibleWidth() const { return static_cast<int>(area_.width); }
    int getMaximumVisibleHeight() const { return static_cast<int>(area_.height); }

    void setViewPosition(int x, int y) {
        x_ = x;
        y_ = y;
        update();
    }

    bool scrollWheel(float x, float y, bool shift) {
        const auto delta = desktop::viewportWheelOffset(x, y, shift, false, showHorizontal_ || pathMode_,
            showVertical_, beatWidth, paletteRowHeight);
        if (delta[0] == 0 && delta[1] == 0) return false;
        setViewPosition(x_ + delta[0], y_ + delta[1]);
        return true;
    }

    bool scrollKey(unsigned code) {
        const bool leftRight = code == 123 || code == 124;
        const bool horizontal = leftRight || !showVertical_;
        if (horizontal && !pathMode_ && !showHorizontal_) return false;
        auto x = x_, y = y_;
        auto& position = horizontal ? x : y;
        const auto step = horizontal ? beatWidth : paletteRowHeight;
        const auto extent = horizontal ? getMaximumVisibleWidth() : getMaximumVisibleHeight();
        const auto length = horizontal ? width_ : height_;
        switch (code) {
            case 123: case 126: position -= step; break;
            case 124: case 125: position += step; break;
            case 115: position = 0; break;
            case 119: position = length - extent; break;
            case 116: position -= extent; break;
            case 121: position += extent; break;
            default: return false;
        }
        const auto before = visible_;
        setViewPosition(x, y);
        return before != visible_;
    }

    void present(void* host, seq::Point origin, seq::Rect clip) {
        host_ = host;
        origin_ = origin;
        clip_ = clip;
        placeBars();
    }

private:
    static constexpr int barSize = 17;
    using Horizontal = desktop::AppKitHorizontalScrollbar;
    using Vertical = desktop::AppKitVerticalScrollbar;
    using Arrows = Horizontal::ArrowExtent;

    void update() {
        area_ = bounds_;
        const auto canScroll = bounds_.width > barSize && bounds_.height > barSize;
        showVertical_ = canScroll && height_ > bounds_.height;
        showHorizontal_ = canScroll && !pathMode_ && width_ > bounds_.width;
        showVertical_ |= showHorizontal_ && height_ > bounds_.height - barSize;
        showHorizontal_ |= canScroll && !pathMode_ && showVertical_ && width_ > bounds_.width - barSize;
        if (showVertical_) area_.removeFromRight(barSize);
        if (showHorizontal_) area_.removeFromBottom(barSize);
        const auto width = std::min(getMaximumVisibleWidth(), width_);
        const auto height = std::min(getMaximumVisibleHeight(), height_);
        x_ = std::clamp(x_, 0, width_ - width);
        y_ = std::clamp(y_, 0, height_ - height);
        const seq::Rect visible{static_cast<float>(x_), static_cast<float>(y_), static_cast<float>(width), static_cast<float>(height)};
        const bool moved = visible != visible_;
        visible_ = visible;
        placeBars();
        if (moved && scrolled) scrolled();
    }

    template<typename Bar>
    void placeBar(Bar& input, bool show, seq::Rect bounds, Horizontal::Range range) {
        const auto frame = bounds.translated(origin_);
        const auto clip = frame.intersect(clip_);
        if (host_ && show && !clip.empty()) input.attachRange(host_, frame, range, clip);
        else if (input.attached()) input.detach();
    }

    void placeBars() {
        const auto width = static_cast<double>(width_), height = static_cast<double>(height_);
        const auto x = static_cast<double>(x_), y = static_cast<double>(y_);
        placeBar(lower_, pathMode_, pathBarBounds_, {width, visible_.width, x, beatWidth});
        placeBar(horizontal_, showHorizontal_, {area_.x, area_.bottom(), area_.width, barSize},
            {width, area_.width, x, beatWidth});
        placeBar(vertical_, showVertical_, {area_.right(), area_.y, barSize, area_.height},
            {height, area_.height, y, paletteRowHeight});
    }

    seq::Rect bounds_, area_, visible_, pathBarBounds_, clip_;
    seq::Point origin_{};
    int width_ = 0, height_ = 0, x_ = 0, y_ = 0;
    bool pathMode_ = true, showHorizontal_ = false, showVertical_ = false;
    void* host_ = nullptr;
    Horizontal lower_{"Chord Path horizontal position",
        [this](double x) { setViewPosition(juce::roundToInt(x), y_); },
        Horizontal::WheelAxis::horizontal, "Chord Path lower scrollbar", Arrows::thickness, beatWidth};
    Horizontal horizontal_{"Chord Path horizontal position",
        [this](double x) { setViewPosition(juce::roundToInt(x), y_); },
        Horizontal::WheelAxis::horizontal, "ChordMap graph horizontal scrollbar", Arrows::thickness, beatWidth};
    Vertical vertical_{"Chord Path vertical position",
        [this](double y) { setViewPosition(x_, juce::roundToInt(y)); },
        "ChordMap graph vertical scrollbar", Arrows::thickness, paletteRowHeight};
};
