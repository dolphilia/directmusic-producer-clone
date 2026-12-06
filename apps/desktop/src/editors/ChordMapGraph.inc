// The graph stores positions in document coordinates. Only presentation applies
// the scroll offset and the AppKit host's origin.
class ChordMapEditor::Graph final {
    using Point = seq::Point;
    using Rect = seq::Rect;
    using Pointer = desktop::AppKitEditorPointer;
    using Painter = seq::Painter;
    struct Line { Point start, end; };

    static Point position(Rect bounds) { return {bounds.x, bounds.y}; }
    static Point centre(Rect bounds) { return {bounds.x + bounds.width/2, bounds.y + bounds.height/2}; }
    static Point rounded(Point point) { return {std::round(point.x), std::round(point.y)}; }
    static float distance(Point delta) { return std::hypot(delta.x, delta.y); }
    static Rect enclosing(Point a, Point b) {
        return {std::min(a.x,b.x), std::min(a.y,b.y), std::abs(b.x-a.x), std::abs(b.y-a.y)};
    }

    class Port final {
    public:
        Port(Graph& graph, ConnectionAddress address) : graph_(graph), address_(address) {}

        void bind(const juce::String& chord, bool occupied, bool selected) {
            occupied_ = occupied;
            selected_ = selected;
            const auto title = chord + (occupied ? " Connection " : " Add Connection")
                + (occupied ? juce::String(static_cast<int>(address_.second) + 1) : juce::String{});
            input_.setButtonState(title.toStdString(), selected, occupied);
        }

        void setBounds(Rect bounds) { bounds_ = bounds; }
        Rect bounds() const { return bounds_; }
        void present(Point nodePosition) { graph_.place(input_, bounds_.translated(nodePosition)); }
        void* keyView() const { return occupied_ ? input_.nativeView() : nullptr; }

        void paint(Painter& painter, Point origin) const {
            const auto box = bounds_.translated(origin);
            if (box.intersect(painter.dirty()).empty()) return;
            painter.fill(box, selected_ ? 0xffffea00 : 0xffc9c6d8);
            painter.fill({box.x, box.y, box.width, 1}, 0xffffffff);
            painter.fill({box.x, box.y, 1, box.height}, 0xffffffff);
            painter.fill({box.right()-1, box.y, 1, box.height}, 0xff000000);
            painter.fill({box.x, box.bottom()-1, box.width, 1}, 0xff000000);
        }

    private:
        bool press(Pointer::Event event) {
            dragging_ = false;
            origin_ = graph_.pointInPath(event.screen);
            return !event.contextMenu;
        }

        void drag(Pointer::Event event) {
            const auto at = graph_.pointInPath(event.screen);
            if (!dragging_ && distance(at-origin_) < 5) return;
            if (std::exchange(dragging_, true)) graph_.moveConnectionPreview(address_, at);
            else graph_.beginConnection(address_, at);
        }

        void release(Pointer::Event event) {
            const auto at = graph_.pointInPath(event.screen);
            if (std::exchange(dragging_, false)) graph_.finishConnection(address_, at);
            else if (occupied_ && graph_.portBounds(address_).contains(at)) graph_.pickConnection(address_);
        }

        Graph& graph_;
        const ConnectionAddress address_;
        Rect bounds_;
        Point origin_{};
        bool occupied_ = false, selected_ = false, dragging_ = false;
        Pointer input_{"Chord Map connection", "", {
            .press = [this](auto event) { return press(event); },
            .drag = [this](auto event) { drag(event); },
            .release = [this](auto event) { release(event); },
            .cancel = [this] { if (std::exchange(dragging_, false)) graph_.cancelBackgroundDrag(); },
            .scroll = [this](float x, float y, bool shift) { return graph_.scrollPath(x,y,shift); },
            .key = [this](unsigned code, bool command) { return graph_.handleBackgroundKey(code,command); },
            .activate = [this] {
                if (!occupied_) return false;
                graph_.pickConnection(address_);
                return true;
            }
        }};
    };

    class Node final {
    public:
        Node(Graph& graph, std::uint16_t id) : graph_(graph), id_(id) {}

        void bind(const dm::ChordMapNode& node, bool designer, bool selected) {
            designer_ = designer;
            selected_ = selected;
            roles_ = node.flags & (dm::chordMapStartSignpost | dm::chordMapEndSignpost);
            label_ = designer_ ? signpostChordLabel(node.chord) : nodeLabel(node);
            auto title = label_;
            if (designer_ && (roles_ & dm::chordMapStartSignpost)) title += " Start Signpost";
            if (designer_ && (roles_ & dm::chordMapEndSignpost)) title += " End Signpost";
            input_.setButtonState(title.toStdString(), selected, true);
            const auto count = designer_ ? node.connections.size() + 1 : 0;
            while (ports_.size() > count) ports_.pop_back();
            while (ports_.size() < count)
                ports_.push_back(std::make_unique<Port>(graph_, ConnectionAddress{id_, ports_.size()}));
            for (std::size_t i = 0; i < count; ++i) {
                const auto top = (count == 1 ? nodeHeight/2-4 : 8) + static_cast<int>(i)*portHeight;
                ports_[i]->setBounds({pathNodeWidth+1, static_cast<float>(top), portWidth, portHeight});
                ports_[i]->bind(label_, i < node.connections.size(), graph_.selectedConnection_ == ConnectionAddress{id_,i});
            }
        }

        void setPosition(Point point) {
            const auto width = designer_ ? pathNodeWidth + connectionBoxWidth : nodeWidth;
            const auto height = ports_.empty() ? static_cast<float>(nodeHeight)
                : std::max<float>(nodeHeight, ports_.back()->bounds().bottom());
            bounds_ = {point.x,point.y,static_cast<float>(width),height};
        }

        Rect bounds() const { return bounds_; }
        Rect pathBody() const { return {bounds_.x,bounds_.y,pathNodeWidth,nodeHeight}; }
        Rect portBounds(std::size_t index) const { return ports_.at(index)->bounds().translated(position(bounds_)); }
        Point portCentre(std::size_t index) const {
            const auto point = centre(portBounds(index));
            return {std::floor(point.x), std::floor(point.y)};
        }
        Point portEnd(std::size_t index) const { return portCentre(index) + Point{(portWidth+1)/2,0}; }

        bool hit(Point at) const {
            if (inputBounds().contains(at)) return true;
            return std::ranges::any_of(ports_, [local = at-position(bounds_)](const auto& port) {
                return port->bounds().contains(local);
            });
        }

        void present(std::vector<void*>& keyViews) {
            graph_.place(input_, inputBounds());
            if (auto* view = input_.nativeView()) keyViews.push_back(view);
            for (auto& port : ports_) {
                port->present(position(bounds_));
                if (auto* view = port->keyView()) keyViews.push_back(view);
            }
        }

        void* keyView() const { return input_.nativeView(); }

        void paint(Painter& painter, Point offset) const {
            const auto bounds = bounds_.translated(offset);
            if (bounds.intersect(painter.dirty()).empty()) return;
            if (!designer_) {
                const auto height = producerActionTextHeight(label_);
                desktop::paintClassicButtonFace(painter,bounds,{{},height,true,input_.hovered(),
                    input_.tracking() || selected_});
                const auto inset = std::min(std::round(height*0.6f),2.0f+std::min(bounds.width,bounds.height)/4);
                painter.text({bounds.x+inset,bounds.y+4,bounds.width-2*inset,bounds.height-8},label_.toRawUTF8(),
                    seq::Font::caption,height,0xff000000,seq::TextAlignment::centre,0.7f,true);
                return;
            }
            const auto path = pathBody();
            const auto body = path.translated(offset);
            const bool selected = selected_ || (graph_.marquee_ && graph_.marquee_->intersect(path) == path);
            painter.fill(body,selected?0xffff0000:0xff004079);
            painter.outline(body,0xff000000);
            static const auto startIcon = seq::bundledControlSvg("chordmap-start-signpost");
            static const auto endIcon = seq::bundledControlSvg("chordmap-end-signpost");
            float labelX = 2;
            if (roles_ & dm::chordMapStartSignpost) {
                painter.svg({body.x,body.y,13,16},startIcon);
                labelX = 13;
            }
            if (roles_ & dm::chordMapEndSignpost) {
                painter.svg({body.x+labelX-1,body.y,12,16},endIcon);
                labelX += 12;
            }
            labelX = std::max(labelX,13.0f);
            painter.text({body.x+labelX,body.y+2,body.width-labelX-2,15},label_.toRawUTF8(),
                         roles_?seq::Font::captionBold:seq::Font::caption,12,0xffffff00,seq::TextAlignment::left,0.65f,true);
            if (input_.focused())
                chordMapFocus(painter,{body.x+2,body.y+2,body.width-4,body.height-4},0xffffff00);
            for (const auto& port : ports_) port->paint(painter,position(bounds));
        }

    private:
        bool isEndSignpost() const { return designer_ && (roles_ & dm::chordMapEndSignpost); }
        Rect inputBounds() const { return designer_ ? pathBody() : bounds_; }

        bool press(Pointer::Event event) {
            if (event.contextMenu && !designer_) return false;
            context_ = event.contextMenu;
            anchor_ = position(bounds_);
            origin_ = graph_.pointInPath(event.screen);
            dragged_ = false;
            return true;
        }

        void drag(Pointer::Event event) {
            if (context_) return;
            const auto delta = graph_.pointInPath(event.screen)-origin_;
            if (!dragged_ && distance(delta) < 5) return;
            dragged_ = true;
            if (isEndSignpost()) return;
            const auto moved = anchor_+delta;
            const auto maxX = std::min<float>(20000, graph_.width_-bounds_.width);
            const auto maxY = std::min<float>(20000, graph_.height_-bounds_.height);
            setPosition({std::clamp(moved.x,0.0f,maxX),std::clamp(moved.y,0.0f,maxY)});
            graph_.repaint();
        }

        void release(Pointer::Event event) {
            const auto at = graph_.pointInPath(event.screen);
            if (std::exchange(context_,false)) graph_.openPathMenu(at,rounded(event.screen),id_);
            else if (std::exchange(dragged_,false)) {
                if (isEndSignpost()) graph_.selectEndFromBody(id_,origin_);
                else {
                    const auto current = position(bounds_);
                    if (current.x!=anchor_.x || current.y!=anchor_.y)
                        graph_.editor_.moveNode(id_,{juce::roundToInt(current.x),juce::roundToInt(current.y)});
                }
            } else if (inputBounds().contains(at)) graph_.editor_.selectNode(id_,true);
        }

        void cancel() {
            context_ = false;
            if (!std::exchange(dragged_,false) || isEndSignpost()) return;
            setPosition(anchor_);
            graph_.repaint();
        }

        Graph& graph_;
        const std::uint16_t id_;
        juce::String label_;
        Rect bounds_;
        Point anchor_{}, origin_{};
        std::vector<std::unique_ptr<Port>> ports_;
        std::uint32_t roles_ = 0;
        bool designer_ = false, selected_ = false, dragged_ = false, context_ = false;
        Pointer input_{"Chord Map node", "", {
            .press = [this](auto event) { return press(event); },
            .drag = [this](auto event) { drag(event); },
            .release = [this](auto event) { release(event); },
            .cancel = [this] { cancel(); },
            .scroll = [this](float x, float y, bool shift) { return graph_.scrollPath(x,y,shift); },
            .key = [this](unsigned code, bool command) { return graph_.handleBackgroundKey(code,command); },
            .activate = [this] { graph_.editor_.selectNode(id_,true); return true; },
            .focusChanged = [this] { graph_.invalidate(); },
            .appearanceChanged = [this] { if (!designer_) graph_.invalidate(); }
        }, true};
    };

public:
    explicit Graph(ChordMapEditor& editor) : editor_(editor) { backgroundInput_.setAccessible(false); }
    bool hasNativeSurface() const { return surface_.attached(); }
    bool focusNative() { return backgroundInput_.focus(); }
    void appendDetailsKeyViews(std::vector<void*>& views) const {
        for (const auto id : order_) if (auto* view = nodes_.at(id)->keyView()) views.push_back(view);
    }
    bool snapshotContextMenu(const juce::File& file) const { return contextMenu_.snapshot(file); }

    bool dropPaletteChord(std::size_t index, Point screen) {
        auto* view = backgroundInput_.nativeView();
        if (!view || !desktop::NativeAppKitWindow::screenPointHitsView(view,screen)) return false;
        const auto point = pointInPath(screen);
        if (editor_.detailsVisible_ || !visible_.contains(point) || index >= editor_.view_.palette.size()) return false;
        const auto revision = editor_.document->revision();
        insertAt(point,index);
        return editor_.document->revision() != revision;
    }

    void present(void* host, Point origin, Rect clip) {
        frame_ = editor_.graphViewport_->viewFrame().translated(origin);
        visible_ = editor_.graphViewport_->viewArea();
        clip_ = frame_.intersect(clip);
        host_ = !clip_.empty() ? host : nullptr;
        if (host_) {
            surface_.attach(host_, frame_);
            surface_.setContentClip(clip_.translated(-position(frame_)));
        } else {
            surface_.detach();
            contextMenu_.close();
        }
        repaint();
    }

    void clearPathSelectAll() { allSelected_ = false; }
    bool clearPropertySelection() {
        const auto changed = selectedConnection_.has_value() || chordPropertiesNode_.has_value();
        selectedConnection_.reset();
        chordPropertiesNode_.reset();
        return changed;
    }
    void refreshPropertySelection() {
        if (!pathConnection()) selectedConnection_.reset();
        if (chordPropertiesNode_ && !nodeFor(*chordPropertiesNode_)) chordPropertiesNode_.reset();
    }
    std::optional<dm::ChordMapChordAddress> pathChordProperties() const {
        if (editor_.detailsVisible_ || !chordPropertiesNode_ || !nodeFor(*chordPropertiesNode_)) return {};
        return dm::ChordMapChordAddress{dm::ChordMapChordOwner::node,*chordPropertiesNode_};
    }
    std::optional<ConnectionSelection> pathConnection() const {
        if (!selectedConnection_ || editor_.detailsVisible_) return {};
        const auto [source,index] = *selectedConnection_;
        const auto* node = nodeFor(source);
        if (!node || index >= node->connections.size()) return {};
        return ConnectionSelection{*selectedConnection_,node->connections[index]};
    }
    std::optional<Point> cursor() const { return cursor_; }

    int signpostPairY(int endX) const {
        std::set<int> occupiedRows;
        for (const auto& [id,button] : nodes_) {
            const auto area = button->bounds();
            if (area.x >= pathNodeWidth + connectionBoxWidth &&
                (area.x >= endX + pathNodeWidth + connectionBoxWidth || area.right() <= endX)) continue;
            for (int row = static_cast<int>(area.y)/paletteRowHeight; row <= static_cast<int>(area.bottom()-1)/paletteRowHeight; ++row)
                if (area.y < row*paletteRowHeight+nodeHeight) occupiedRows.insert(row);
        }
        int row = 0;
        while (occupiedRows.contains(row)) ++row;
        return row*paletteRowHeight;
    }

    void sync(int width, int height) {
        std::set<std::uint16_t> present;
        width_ = std::max(320,width);
        height_ = std::max(230,height);
        if (!editor_.detailsVisible_) {
            width_ = std::max(width_,pathMeasures*beatsPerBar*beatWidth);
            height_ = std::max(height_,paletteLead+static_cast<int>(editor_.view_.palette.size())*paletteRowHeight);
        }
        for (std::size_t i = 0; i < editor_.view_.nodes.size(); ++i) {
            const auto& node = editor_.view_.nodes[i];
            present.insert(node.id);
            auto& button = nodes_[node.id];
            if (!button) {
                button = std::make_unique<Node>(*this,node.id);
                order_.push_back(node.id);
            }
            button->bind(node,!editor_.detailsVisible_,editor_.selected_==node.id||(!editor_.detailsVisible_&&allSelected_));
            const auto ordinal = static_cast<int>(i);
            const dm::ChordMapPosition initial{18+128*(ordinal%3),35+76*(ordinal/3)};
            const auto at = node.position.value_or(initial);
            button->setPosition({static_cast<float>(at.x),static_cast<float>(at.y)});
            width_ = std::max(width_,juce::roundToInt(button->bounds().right())+68);
            height_ = std::max(height_,juce::roundToInt(button->bounds().bottom())+68);
        }
        std::erase_if(nodes_,[&](const auto& entry) { return !present.contains(entry.first); });
        std::erase_if(order_,[&](auto id) { return !present.contains(id); });
        editor_.graphViewport_->setContentSize(width_,height_);
        repaint();
    }

private:
    void invalidate() { surface_.invalidate({0,0,frame_.width,frame_.height}); }
    void repaint() {
        backgroundInput_.attach(host_,frame_,clip_.translated(-position(frame_)));
        std::vector<void*> keyViews;
        if (host_ && !editor_.detailsVisible_) {
            if (auto* view = editor_.pathPalette_->nativeKeyView()) keyViews.push_back(view);
            if (auto* view = backgroundInput_.nativeView()) keyViews.push_back(view);
        }
        for (const auto id : order_) nodes_.at(id)->present(keyViews);
        if (host_ && !editor_.detailsVisible_) {
            if (auto* view = editor_.signpostTable_->nativeKeyView()) keyViews.push_back(view);
            desktop::NativeAppKitWindow::connectKeyViews(keyViews);
        }
        invalidate();
    }

    void place(Pointer& input, Rect bounds) {
        const auto frame = bounds.translated(position(frame_)-position(visible_));
        const auto clip = frame.intersect(clip_);
        if (host_ && clip.empty() && input.tracking()) return;
        input.attach(host_,frame,clip.translated(-position(frame)));
    }

    Rect portBounds(ConnectionAddress address) const {
        const auto [source,index] = address;
        return nodes_.at(source)->portBounds(index);
    }

    Point graphPoint(Point point) const { return rounded(point)+position(visible_); }
    Point pointInPath(Point screen) const {
        return graphPoint(desktop::NativeAppKitWindow::viewPointFromScreen(backgroundInput_.nativeView(),screen));
    }
    bool scrollPath(float x, float y, bool shift) { return editor_.graphViewport_->scrollWheel(x,y,shift); }

    bool canPressBackground(Point location) const {
        if (editor_.detailsVisible_) return false;
        const auto at = graphPoint(location);
        return std::ranges::none_of(nodes_,[at](const auto& entry) { return entry.second->hit(at); });
    }

    bool pressBackground(Pointer::Event event) {
        backgroundOrigin_ = graphPoint(event.local);
        backgroundContext_ = event.contextMenu;
        if (backgroundContext_) return true;
        marqueePressed_ = true;
        selectAt(backgroundOrigin_,std::nullopt);
        return true;
    }

    void dragBackground(Pointer::Event event) {
        const auto at = graphPoint(event.local);
        if (!marqueePressed_ || distance(at-backgroundOrigin_) < 5) return;
        marquee_ = enclosing(backgroundOrigin_,at);
        invalidate();
    }

    void releaseBackground(Pointer::Event event) {
        marqueePressed_ = false;
        if (std::exchange(marquee_,{})) invalidate();
        if (std::exchange(backgroundContext_,false) && !event.dragged)
            openPathMenu(graphPoint(event.local),rounded(event.screen),std::nullopt);
    }

    bool handleBackgroundKey(unsigned code, bool command) {
        if (!editor_.detailsVisible_) {
            if (command && code == 0 && !nodes_.empty()) { selectAll(); return true; }
            if (!command) {
                if (code == 53 && (preview_ || marqueePressed_)) { cancelBackgroundDrag(); return true; }
                if (code == 114 && cursor_) { insertAt(*cursor_); return true; }
                if (code == 117 && hasSelection()) { deleteSelection(); return true; }
            }
        }
        return !command && editor_.graphViewport_->scrollKey(code);
    }

    void cancelBackgroundDrag() {
        preview_.reset();
        marquee_.reset();
        marqueePressed_ = false;
        invalidate();
    }

    static void paintLine(Painter& painter, Line line, Point offset, float width, std::uint32_t ink) {
        const Point points[]{line.start+offset,line.end+offset};
        const auto box = enclosing(points[0],points[1]);
        const auto border = width/2;
        if (Rect{box.x-border,box.y-border,box.width+width,box.height+width}.intersect(painter.dirty()).empty()) return;
        painter.stroke(points,width,ink);
    }

    static void paintArrow(Painter& painter, Point from, Point to, float width, float headWidth, float headLength,
                           std::uint32_t ink) {
        const auto delta = to-from;
        const auto length = distance(delta);
        if (length <= 0) return;
        const auto unit = delta*(1/length);
        const auto base = to-unit*std::min(length,headLength);
        const auto wing = Point{-unit.y,unit.x}*(headWidth/2);
        const Point tip[]{to,base+wing,base-wing};
        paintLine(painter,{from,base},{},width,ink);
        painter.fillPolygon(tip,ink);
    }

    static Line pathLine(const Node& start, std::size_t index, const Node& target) {
        const auto end = target.pathBody();
        return {start.portEnd(index),{end.x,centre(end).y}};
    }

    void paintConnections(Painter& painter, Point offset) const {
        for (const auto& source : editor_.view_.nodes) {
            const auto& start = *nodes_.at(source.id);
            const auto origin = start.bounds();
            for (std::size_t i = 0; i < source.connections.size(); ++i) {
                const auto& edge = source.connections[i];
                const auto target = nodes_.find(edge.destination);
                if (!edge.destination || target == nodes_.end()) continue;
                if (!editor_.detailsVisible_) {
                    if (selectedConnection_ != ConnectionAddress{source.id,i})
                        paintLine(painter,pathLine(start,i,*target->second),offset,1,0xff000000);
                    continue;
                }
                const bool chosen = editor_.selected_==source.id && editor_.page_.getSelectedId()==connectionsPage
                    && editor_.connection_==i;
                const std::uint32_t ink = chosen ? 0xff000080 : 0xff466178;
                if (edge.destination == source.id) {
                    const auto originPoint = Point{centre(origin).x,origin.y-6}+offset;
                    std::array<Point,33> points;
                    for (std::size_t j = 0; j < points.size(); ++j) {
                        const auto angle = static_cast<float>(j)*std::numbers::pi_v<float>/16;
                        points[j] = {originPoint.x+14*std::cos(angle),originPoint.y+12*std::sin(angle)};
                    }
                    painter.stroke(points,chosen?2.0f:1.0f,ink);
                    paintArrow(painter,originPoint+Point{14,0},originPoint+Point{11,6},1,6,6,ink);
                    continue;
                }
                const auto end = target->second->bounds();
                const auto a = centre(origin), b = centre(end);
                const auto delta = b-a;
                const auto originUnit = std::max(std::abs(delta.x)/(origin.width/2+3),std::abs(delta.y)/(nodeHeight/2.0f+3));
                const auto endUnit = std::max(std::abs(delta.x)/(end.width/2+3),std::abs(delta.y)/(nodeHeight/2.0f+3));
                if (originUnit<=1 || endUnit<=1 || 1/originUnit+1/endUnit>=1) continue;
                const auto sideways = Point{-delta.y,delta.x}*(3.0f/distance(delta));
                paintArrow(painter,a+delta*(1/originUnit)+sideways+offset,b-delta*(1/endUnit)+sideways+offset,
                           chosen?2.0f:1.2f,8,7,ink);
            }
        }
    }

    void paintSelection(Painter& painter, Point offset) const {
        if (const auto selected = pathConnection()) {
            const auto target = nodes_.find(selected->connection.destination);
            if (selected->connection.destination && target != nodes_.end()) {
                const auto [source,index] = selected->address;
                paintLine(painter,pathLine(*nodes_.at(source),index,*target->second),offset,1.5f,0xffff0000);
            }
        }
        if (preview_) paintLine(painter,preview_->line,offset,1,0xff31313a);
        if (marquee_) {
            const auto box = marquee_->translated(offset);
            constexpr float dashes[]{2,2};
            const Point points[]{{box.x,box.y},{box.right(),box.y},{box.right(),box.bottom()},
                {box.x,box.bottom()},{box.x,box.y}};
            painter.stroke(points,1,0xff31313a,dashes);
        }
        if (cursor_) painter.fill({cursor_->x+offset.x,0,1,visible_.height},0xffb10000);
    }

    void paint(Painter& painter) const {
        const Rect bounds{0,0,visible_.width,visible_.height};
        const auto offset = -position(visible_);
        const auto dirty = painter.dirty();
        if (editor_.detailsVisible_) {
            painter.fill(bounds,0xfff0f0f0);
            for (int x=static_cast<int>(visible_.x+dirty.x)/16*16; x<visible_.x+dirty.right(); x+=16)
                painter.fill({x+offset.x,dirty.y,1,dirty.height},0xffd9d9d9);
            for (int y=static_cast<int>(visible_.y+dirty.y)/16*16; y<visible_.y+dirty.bottom(); y+=16)
                painter.fill({dirty.x,y+offset.y,dirty.width,1},0xffd9d9d9);
        } else {
            const std::uint32_t bottom = cursor_ ? 0xfffffff2 : 0xffeeeeee;
            painter.fill(bounds,bottom);
            painter.verticalGradient({0,offset.y,bounds.width,editor_.graphViewport_->bounds().height},
                cursor_?0xffffffc0:0xffbdbdbd,bottom);
            for (int beat=static_cast<int>(visible_.x+dirty.x)/beatWidth; beat*beatWidth<visible_.x+dirty.right(); ++beat)
                painter.fill({beat*beatWidth+offset.x,dirty.y,1,dirty.height},beat%beatsPerBar==0?0xff000000:0xff6b7198);
        }
        paintConnections(painter,offset);
        for (const auto id : order_) nodes_.at(id)->paint(painter,offset);
        if (!editor_.detailsVisible_) paintSelection(painter,offset);
        else if (nodes_.empty())
            painter.text({16.0f+offset.x,14.0f+offset.y,312,24},
                "Choose a palette chord, then click Add Chord.",seq::Font::caption,14,0xff000000);
    }

    const dm::ChordMapNode* nodeFor(std::uint16_t id) const {
        const auto found = std::ranges::find(editor_.view_.nodes,id,&dm::ChordMapNode::id);
        return found != editor_.view_.nodes.end() ? &*found : nullptr;
    }

    void pickConnection(ConnectionAddress address) {
        const auto [source,index] = address;
        const auto* node = nodeFor(source);
        if (!node || index >= node->connections.size()) return;
        cursor_ = nodes_.at(source)->portCentre(index);
        chordPropertiesNode_.reset();
        selectedConnection_ = address;
        editor_.selected_.reset();
        allSelected_ = false;
        editor_.configure();
        focusNative();
        if (editor_.propertySelectionChanged) editor_.propertySelectionChanged(false);
    }

    void selectEndFromBody(std::uint16_t id, Point origin) {
        selectAt(origin,id);
        chordPropertiesNode_ = id;
        if (editor_.propertySelectionChanged) editor_.propertySelectionChanged(false);
    }

    void beginConnection(ConnectionAddress address, Point position) {
        const auto [source,index] = address;
        const auto* node = nodeFor(source);
        if (editor_.detailsVisible_ || !node || index > node->connections.size()) return;
        const auto& button = *nodes_.at(source);
        if (index < node->connections.size()) pickConnection(address);
        else selectAt(button.portCentre(index),std::nullopt);
        preview_ = ConnectionPreview{address,{button.portEnd(index),position}};
        invalidate();
    }

    void moveConnectionPreview(ConnectionAddress address, Point position) {
        if (!preview_ || preview_->address != address) return;
        preview_->line.end = position;
        invalidate();
    }

    void finishConnection(ConnectionAddress address, Point position) {
        if (!preview_ || preview_->address != address) return;
        preview_.reset();
        invalidate();
        if (editor_.detailsVisible_ || !visible_.contains(position)) return;
        const auto [source,index] = address;
        const auto* node = nodeFor(source);
        if (!node || index > node->connections.size()) return;
        const auto target = std::find_if(nodes_.rbegin(),nodes_.rend(),[&](const auto& entry) {
            return entry.first && entry.first!=source && entry.second->pathBody().contains(position);
        });
        if (target == nodes_.rend()) return;
        const auto sourceBeat = static_cast<int>(nodes_.at(source)->bounds().x)/beatWidth;
        const auto targetBeat = static_cast<int>(target->second->bounds().x)/beatWidth;
        if (targetBeat <= sourceBeat) return;
        const auto destination = target->first;
        if (std::ranges::any_of(node->connections,[destination](const auto& edge) { return edge.destination == destination; })) {
            const auto owner = editor_.directEditorView();
            desktop::ClassicMessageOptions options{"Chordmap Designer","Multiple connections between chords are not allowed.",
                desktop::MessageBoxIcon::warning,{{TRANS("OK").toStdString(),1}},0,1,owner==nullptr};
            if (!desktop::showMessageWindow(owner,std::move(options)))
                juce::Logger::writeToLog("Chordmap Designer — Multiple connections between chords are not allowed.");
            return;
        }
        const bool redirect = index < node->connections.size();
        auto connection = redirect ? node->connections[index] : dm::ChordMapConnection{};
        const bool variable = dm::chordMapEditMode(editor_.document->root()) == dm::ChordMapEditMode::variable;
        if (!redirect || !variable) {
            const auto beats = static_cast<std::uint16_t>(targetBeat-sourceBeat);
            connection.minBeats = variable ? 1 : beats;
            connection.maxBeats = beats;
        }
        connection.destination = destination;
        if (editor_.commit(redirect?"Redirect Connection":"Add Connection",[&](auto& root) {
            dm::setChordMapConnection(root,source,redirect?std::optional(index):std::nullopt,connection);
        })) pickConnection(address);
    }

    bool hasSelection() const { return allSelected_ ? !nodes_.empty() : editor_.selectedNode() != nullptr; }
    bool selects(std::uint16_t id) const { return allSelected_ || editor_.selected_ == id; }

    void selectAt(Point position, std::optional<std::uint16_t> node) {
        cursor_ = position;
        if (node) editor_.selectNode(*node,false);
        else {
            const bool cleared = clearPropertySelection();
            allSelected_ = false;
            editor_.selected_.reset();
            editor_.configure();
            if (cleared && editor_.propertySelectionChanged) editor_.propertySelectionChanged(false);
        }
        editor_.repaintPathRuler();
        focusNative();
    }

    void selectAll() {
        allSelected_ = true;
        editor_.configure();
    }

    void insertAt(Point position, std::optional<std::size_t> palette = {}) {
        const auto x = std::clamp(static_cast<int>(position.x),0,20000)/beatWidth*beatWidth;
        const auto y = std::clamp(static_cast<int>(position.y),0,20000);
        std::uint16_t id = 0;
        if (!editor_.commit("Insert Chord",[&](auto& root) {
            id = palette ? dm::addChordMapNode(root,palette) : dm::addDefaultChordMapNode(root);
            dm::setChordMapNodePosition(root,id,{x,y});
        })) return;
        if (palette) {
            editor_.pathPalette_->deselectAllRows();
            if (!cursor_) cursor_ = position;
            editor_.repaintPathRuler();
            focusNative();
        }
        editor_.selectNode(id,false);
    }

    void deleteSelection() {
        editor_.commit("Delete Chord",[&](auto& root) {
            for (const auto& node : editor_.view_.nodes) if (selects(node.id)) dm::deleteChordMapNode(root,node.id);
        });
        allSelected_ = false;
    }

    void toggleSignpost(std::uint32_t role) {
        editor_.commit(role==dm::chordMapStartSignpost?"Toggle Beginning Signpost":"Toggle End Signpost",[&](auto& root) {
            for (const auto& node : editor_.view_.nodes)
                if (selects(node.id)) dm::setChordMapNode(root,node.id,node.flags^role);
        });
    }

    void openPathMenu(Point at, Point screen, std::optional<std::uint16_t> node) {
        selectAt(at,node);
        enum {cut=1,copy,paste,all,insert,remove,toggleBeginning,toggleEnd,properties};
        desktop::MenuModel menu;
        const auto item = [&](int id, const char* label, bool enabled, const juce::String& shortcut = {}) {
            desktop::MenuModel::Item entry(TRANS(label));
            entry.itemID = id;
            entry.isEnabled = enabled;
            entry.shortcutKeyDescription = shortcut;
            menu.addItem(std::move(entry));
        };
        item(cut,"Cut",false,juce::CharPointer_UTF8("⌘X"));
        item(copy,"Copy",false,juce::CharPointer_UTF8("⌘C"));
        item(paste,"Paste",false,juce::CharPointer_UTF8("⌘V"));
        item(all,"Select All",!nodes_.empty(),juce::CharPointer_UTF8("⌘A"));
        menu.addSeparator();
        item(insert,"Insert",true,"Ins");
        item(remove,"Delete",hasSelection(),"Del");
        menu.addSeparator();
        item(toggleBeginning,"Toggle Beginning Signpost",hasSelection());
        item(toggleEnd,"Toggle End Signpost",hasSelection());
        item(properties,"Properties",node.has_value(),"F11");
        const juce::WeakReference<Graph> safe(this);
        contextMenu_.openOnScreen(editor_.directEditorView(),{screen.x,screen.y,1,1},menu,"ChordMap menu",
            "PRODUCER_CHORD_MAP_POPUP_SURFACE_FAILURE",{.standard=true,.minimumWidth=274,.fontHeight=13,.padding=3},
            [safe] { return safe != nullptr; },[safe,at](int action) {
                if (!safe) return;
                if (action==all) safe->selectAll();
                else if (action==insert) safe->insertAt(at);
                else if (action==remove) safe->deleteSelection();
                else if (action==toggleBeginning) safe->toggleSignpost(dm::chordMapStartSignpost);
                else if (action==toggleEnd) safe->toggleSignpost(dm::chordMapEndSignpost);
                else if (action==properties) safe->editor_.showDetails(chordPage);
            });
    }

    JUCE_DECLARE_WEAK_REFERENCEABLE(Graph)
    struct ConnectionPreview { ConnectionAddress address; Line line; };
    ChordMapEditor& editor_;
    std::map<std::uint16_t,std::unique_ptr<Node>> nodes_;
    std::vector<std::uint16_t> order_;
    std::optional<Point> cursor_;
    std::optional<ConnectionAddress> selectedConnection_;
    std::optional<ConnectionPreview> preview_;
    std::optional<Rect> marquee_;
    std::optional<std::uint16_t> chordPropertiesNode_;
    int width_ = 0, height_ = 0;
    Rect frame_, visible_, clip_;
    Point backgroundOrigin_{};
    bool marqueePressed_ = false, allSelected_ = false, backgroundContext_ = false;
    void* host_ = nullptr;
    seq::View surface_{[this](auto& painter) { paint(painter); },{"ChordMap Graph unavailable",{},false,
        "PRODUCER_CHORD_MAP_GRAPH_SURFACE_FAILURE","ChordMap graph"}};
    Pointer backgroundInput_{"Chord Map Graph","",{
        .press = [this](auto event) { return pressBackground(event); },
        .drag = [this](auto event) { dragBackground(event); },
        .release = [this](auto event) { releaseBackground(event); },
        .cancel = [this] { backgroundContext_ = false; cancelBackgroundDrag(); },
        .scroll = [this](float x,float y,bool shift) { return scrollPath(x,y,shift); },
        .hitTest = [this](auto point) { return canPressBackground(point); },
        .key = [this](unsigned code,bool command) { return handleBackgroundKey(code,command); }
    },true};
    desktop::ClassicContextMenu contextMenu_;
};
