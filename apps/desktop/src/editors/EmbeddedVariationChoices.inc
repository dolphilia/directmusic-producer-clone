class EmbeddedVariationChoices final {
    using Point = seq::Point;
    using Rect = seq::Rect;
    using Pointer = desktop::AppKitEditorPointer;
    using Bar = desktop::AppKitHorizontalScrollbar;

public:
    explicit EmbeddedVariationChoices(PatternEditor&) {}

    bool snapshotContextMenu(const juce::File& file) const { return contextMenu_.snapshot(file); }
    bool hasNativeContent() const { return surface_.attached(); }
    bool focusIndependentInput() { return gridInput_.focus(); }
    void dismissContextMenu() { contextMenu_.close(); }
    bool isVisible() const { return visible_; }
    void setVisible(bool visible) {
        if (visible_ == visible) return;
        visible_ = visible;
        if (!visible_) dismissContextMenu();
        place();
    }

    void resize(Rect bounds) {
        bounds_ = bounds;
        scrollTo(offset_);
    }

    void present(void* host) {
        host_ = desktop::NativeAppKitWindow::viewIsShowing(host) ? host : nullptr;
        if (!host_) dismissContextMenu();
        place();
    }

    bool scrollAt(Point position,float x,float y,bool shift) {
        return bounds_.contains(position)&&scrollWheel(x,y,shift);
    }

    std::function<void(const char*,std::uint32_t,const std::array<std::uint32_t,32>&)> change;
    std::function<EditorClipboard*()> clipboard;
    std::function<void()> selectionChanged;

    void showChoices(const dm::StylePart& part) {
        if (words_ != part.variationChoices || disabled_ != part.disabledVariations) {
            ++revision_;
            painting_.reset();
            if (!std::equal(words_.begin(),words_.end(),part.variationChoices.begin(),
                [](auto old,auto updated){return rowMode(old)==rowMode(updated);})) {
                cellAnchor_.reset();
                selectedCells_.fill(0);
            }
        }
        words_=part.variationChoices;
        disabled_=part.disabledVariations;
        repaint();
    }

    void clearSelection() {
        rowAnchor_.reset();
        cellAnchor_.reset();
        rowDrag_.reset();
        painting_.reset();
        setRows(0);
    }

    bool canCommand(int command) const {
        if (!selectedRows_ || !clipboard) return false;
        const auto* data=clipboard();
        return data&&(command==editCopy||(command==editPaste&&std::holds_alternative<CopiedVariationChoices>(*data)));
    }

    void perform(int command) {
        if (!canCommand(command)) return;
        auto& data=*clipboard();
        if (command==editCopy) {
            CopiedVariationChoices copied;
            for (std::size_t row=0;row<words_.size();++row)
                if (selectedRows_&bit(row)) copied.rows.push_back(words_[row]);
            data=std::move(copied);
            if (selectionChanged) selectionChanged();
            return;
        }
        const auto& copied=std::get<CopiedVariationChoices>(data);
        if (copied.rows.size()!=static_cast<std::size_t>(std::popcount(selectedRows_))) {
            desktop::showProducerNotice(desktop::MessageBoxIcon::warning,"Style Designer",
                "The number of copied variations must equal the number of selected variations.",host_);
            return;
        }
        auto words=words_;
        std::size_t index=0;
        for (std::size_t row=0;row<words.size();++row)
            if (selectedRows_&bit(row)) words[row]=copied.rows[index++];
        if (change) change("Paste Variation Choices",selectedRows_,words);
        clearSelection();
    }

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(EmbeddedVariationChoices)
    static constexpr int minimumWidth=790,minimumHeight=600;
    static constexpr int rowTop=18,rowHeight=18,selectorLeft=30,cellLeft=42;
    static constexpr int scrollStep=16,scrollbarThickness=18;
    static constexpr std::uint32_t imaMode=0,allImaChoices=0x5fffffffu;
    struct Cell {const char* label;int bit,width;};
    static constexpr std::array<Cell,30> directMusicCells{{
        {"I",0,20},{"i",7,20},{"i",14,20},{"II",1,20},{"ii",8,20},{"ii",15,20},
        {"III",2,20},{"iii",9,20},{"iii",16,20},{"IV",3,20},{"iv",10,20},{"iv",17,20},
        {"V",4,20},{"v",11,20},{"v",18,20},{"VI",5,20},{"vi",12,20},{"vi",19,20},
        {"VII",6,20},{"vii",13,20},{"vii",20,20},
        {"S",21,40},{"b",22,40},{"#",23,40},
        {"tri",24,20},{"6,7",25,20},{"Com",26,40},
        {"-> I",27,40},{"-> V",28,40},{"-> Oth",30,40}
    }};
    static constexpr std::array<Cell,15> imaCells{{
        {"I",0,60},{"II",1,60},{"III",2,60},{"IV",3,60},{"V",4,60},{"VI",5,60},{"VII",6,60},
        {"b/#",7,40},{"M",8,20},{"m",9,20},{"oth",10,40},
        {"Sim",11,40},{"Com",12,40},{"-> I",13,60},{"-> V",14,60}
    }};
    static constexpr std::array<int,4> groupWidths{420,120,80,120};

    struct Modifiers {
        bool additive=false,shift=false;
    };
    struct CellPosition {std::size_t row,column;bool operator==(const CellPosition&) const=default;};
    struct RowDrag {std::uint32_t retained;};
    struct CellPaint {CellPosition start;std::optional<CellPosition> end;bool on;};

    static Modifiers selectionModifiers(Pointer::Event event) { return {event.additive,event.shift}; }
    static Point rounded(Point p) { return {std::round(p.x),std::round(p.y)}; }
    static Rect menuAnchor(Point p) {const auto at=rounded(p);return {at.x,at.y,1,1};}
    static Rect selectorBounds(std::size_t row) {
        return {selectorLeft,static_cast<float>(rowTop+static_cast<int>(row)*rowHeight),10,rowHeight};
    }
    static Point rowPoint(Point point,std::size_t row) {
        const auto frame=selectorBounds(row);
        return rounded({point.x+frame.x,point.y+frame.y});
    }

    void scrollTo(Point offset) {
        viewport_=bounds_;
        const auto canScroll=viewport_.width>scrollbarThickness&&viewport_.height>scrollbarThickness;
        showVertical_=canScroll&&minimumHeight>viewport_.height;
        showHorizontal_=canScroll&&minimumWidth>viewport_.width;
        showVertical_|=showHorizontal_&&minimumHeight>viewport_.height-scrollbarThickness;
        showHorizontal_|=showVertical_&&minimumWidth>viewport_.width-scrollbarThickness;
        if(showVertical_)viewport_.removeFromRight(scrollbarThickness);
        if(showHorizontal_)viewport_.removeFromBottom(scrollbarThickness);
        const auto width=std::max<float>(minimumWidth,viewport_.width);
        const auto height=std::max<float>(minimumHeight,viewport_.height);
        offset_={std::clamp(offset.x,0.0f,width-viewport_.width),std::clamp(offset.y,0.0f,height-viewport_.height)};
        content_={bounds_.x-offset_.x,bounds_.y-offset_.y,width,height};
        place();
    }

    bool scrollWheel(float x,float y,bool shift) {
        const auto delta=desktop::viewportWheelOffset(x,y,shift,false,showHorizontal_,showVertical_,scrollStep,scrollStep);
        if(delta[0]==0&&delta[1]==0)return false;
        scrollTo({offset_.x+delta[0],offset_.y+delta[1]});
        return true;
    }

    bool scrollKey(unsigned code,bool command) {
        if(command)return false;
        const bool horizontal=code==123||code==124||!showVertical_;
        if(horizontal&&!showHorizontal_)return false;
        auto proposed=offset_;
        auto& value=horizontal?proposed.x:proposed.y;
        const auto extent=horizontal?viewport_.width:viewport_.height;
        switch(code){
            case 123:case 126:value-=scrollStep;break;
            case 124:case 125:value+=scrollStep;break;
            case 115:value=0;break;
            case 119:value=(horizontal?content_.width:content_.height)-extent;break;
            case 116:value-=extent;break;
            case 121:value+=extent;break;
            default:return false;
        }
        const auto old=offset_;
        scrollTo(proposed);
        return old.x!=offset_.x||old.y!=offset_.y;
    }

    void place() {
        if(!host_||!visible_||viewport_.empty()){
            gridInput_.detach();
            for(auto& row:rowInputs_)if(row)row->detach();
            vertical_.detach();
            horizontal_.detach();
            surface_.detach();
            return;
        }
        const auto clipped=viewport_.translated({-content_.x,-content_.y});
        surface_.attach(host_,content_);
        surface_.setContentClip(clipped);
        gridInput_.attach(host_,content_,clipped);
        bool restoreGridFocus=false;
        std::vector<void*> keyViews;
        if(auto* view=gridInput_.nativeView())keyViews.push_back(view);
        for(std::size_t row=0;row<rowInputs_.size();++row){
            const auto local=selectorBounds(row);
            const auto visible=local.intersect(clipped);
            if(visible.empty()){
                if(auto& input=rowInputs_[row]){
                    if(input->focused())restoreGridFocus=true;
                    input->detach();
                }
                continue;
            }
            auto& input=rowInput(row);
            auto description=isDisabled(row)?std::string("Disabled"):std::string("Enabled");
            const auto mode=rowMode(words_[row]);
            description+=mode==directMusicMode?", DirectMusic":mode==imaMode?", IMA":", Other mode";
            input.setButtonState("Variation "+std::to_string(row+1),(selectedRows_&bit(row))!=0,true);
            input.configureButton(true,true,description);
            input.attach(host_,local.translated({content_.x,content_.y}),visible.translated({-local.x,-local.y}));
            if(auto* view=input.nativeView())keyViews.push_back(view);
        }
        if(showVertical_){
            const Rect bar{viewport_.right(),bounds_.y,scrollbarThickness,viewport_.height};
            vertical_.attachRange(host_,bar,{content_.height,viewport_.height,offset_.y,scrollStep},bar.intersect(bounds_));
        }else vertical_.detach();
        if(showHorizontal_){
            const Rect bar{bounds_.x,viewport_.bottom(),viewport_.width,scrollbarThickness};
            horizontal_.attachRange(host_,bar,{content_.width,viewport_.width,offset_.x,scrollStep},bar.intersect(bounds_));
        }else horizontal_.detach();
        desktop::NativeAppKitWindow::connectKeyViews(keyViews);
        if(restoreGridFocus)gridInput_.focus();
        invalidate();
    }

    void invalidate(){surface_.invalidate({0,0,content_.width,content_.height});}
    void repaint(){place();}

    Pointer& rowInput(std::size_t row) {
        auto& input=rowInputs_[row];
        if(input)return *input;
        const auto title="Variation "+std::to_string(row+1);
        input=std::make_unique<Pointer>(title.c_str(),"",Pointer::Actions{
            .press=[this,row](auto event){
                if(!event.rightButton)selectRow(row,selectionModifiers(event));
                return true;
            },
            .drag=[this,row](auto event){
                if(!event.rightButton)dragRow(rowPoint(event.local,row));
            },
            .release=[this,row](auto event){
                if(event.rightButton){
                    if(!event.dragged)showRowMenu(row,menuAnchor(event.screen));
                }else finishRow(row,rowPoint(event.local,row),event.dragged);
            },
            .cancel=[this]{rowDrag_.reset();},
            .scroll=[this](float x,float y,bool shift){return scrollWheel(x,y,shift);},
            .key=[this](unsigned code,bool command){return scrollKey(code,command);},
            .activate=[this,row]{selectRow(row,{});rowDrag_.reset();return true;},
            .focusChanged=[this,row]{surface_.invalidate(selectorBounds(row));},
            .shiftKey=[this,row](unsigned code){
                if(code!=109)return false;
                const auto size=selectorBounds(row);
                const auto screen=desktop::NativeAppKitWindow::viewBoundsOnScreen(rowInputs_[row]->nativeView(),
                    {0,0,size.width,size.height});
                showRowMenu(row,screen);
                return true;
            }
        },true);
        return *input;
    }

    static void nativeBevel(seq::Painter& painter, seq::Rect area, std::uint32_t colour, bool sunken) {
        painter.fill(area, colour);
        painter.outline(area, 0xff000000);
        const auto first = sunken ? 0xff707070 : 0xffffffff;
        const auto last = sunken ? 0xffffffff : 0xff707070;
        painter.fill({area.x + 1, area.y + 1, area.width - 2, 1}, first);
        painter.fill({area.x + 1, area.y + 1, 1, area.height - 2}, first);
        painter.fill({area.x + 1, area.bottom() - 2, area.width - 2, 1}, last);
        painter.fill({area.right() - 2, area.y + 1, 1, area.height - 2}, last);
    }

    void paint(seq::Painter& painter) const {
        const auto dirty = painter.dirty();
        painter.fill({0,0,content_.width,content_.height},0xffeeeeee);
        constexpr std::array names{"Functions","Root","Type","Dest"};
        int start = cellLeft;
        for (std::size_t i = 0; i < names.size(); ++i) {
            const int width=i==0?62:38;
            const Rect bounds{static_cast<float>(start+(groupWidths[i]-width)/2),0,static_cast<float>(width),16};
            const auto left=static_cast<float>(start);
            painter.fill({left+2,8,bounds.x-left-2,1},0xff909090);
            painter.fill({bounds.right(),8,left+groupWidths[i]-bounds.right()-2,1},0xff909090);
            painter.text(bounds,names[i],seq::Font::caption,11,0xff000000,seq::TextAlignment::centre);
            start+=groupWidths[i];
        }
        struct CellLabel { seq::Rect box; const char* text; seq::Font font; std::uint32_t ink; };
        std::vector<seq::Rect> stippled;
        std::vector<CellLabel> labels;
        const auto first = static_cast<std::size_t>(std::max(0, static_cast<int>(dirty.y - rowTop) / rowHeight));
        for (auto row = first; row < words_.size(); ++row) {
            const auto y = static_cast<float>(rowTop + static_cast<int>(row) * rowHeight);
            if (y >= dirty.bottom()) break;
            const auto selectorBox = selectorBounds(row);
            const auto& input = rowInputs_[row];
            const auto isSelected = (selectedRows_ & bit(row)) != 0;
            nativeBevel(painter, selectorBox, isSelected ? 0xffff1919 : 0xffd4d0c8, isSelected || (input && input->tracking()));
            if (input && input->focused()) {
                for (auto x = selectorBox.x + 2; x < selectorBox.right() - 2; x += 2) {
                    painter.fill({x, selectorBox.y + 3, 1, 1}, 0xff000000);
                    painter.fill({x, selectorBox.bottom() - 4, 1, 1}, 0xff000000);
                }
                for (auto ry = selectorBox.y + 5; ry < selectorBox.bottom() - 4; ry += 2) {
                    painter.fill({selectorBox.x + 2, ry, 1, 1}, 0xff000000);
                    painter.fill({selectorBox.right() - 3, ry, 1, 1}, 0xff000000);
                }
            }
            painter.text({0, y, 26, rowHeight}, std::to_string(row + 1), seq::Font::caption, 11, 0xff000000, seq::TextAlignment::right);
            auto x = static_cast<float>(cellLeft);
            const auto cells = cellsFor(row);
            for (std::size_t column = 0; column < cells.size(); ++column) {
                const auto& cell = cells[column];
                const seq::Rect area{x, y, static_cast<float>(cell.width), rowHeight};
                x += cell.width;
                if (area.intersect(dirty).empty()) continue;
                const CellPosition place{row, column};
                const auto word = words_[row];
                const auto preview = painting_ && (painting_->start == place || painting_->end == place) && editable(word);
                const auto checked = preview ? painting_->on : (word & bit(cell.bit)) != 0;
                const auto selected = isSelected || (selectedCells_[row] & bit(cell.bit)) != 0;
                nativeBevel(painter, area, selected ? 0xffff1919 : checked ? 0xfff8f8f8 : 0xffd0d0d0, checked);
                if (isDisabled(row) && !selected && !preview)
                    stippled.push_back({area.x + 3, area.y + 3, area.width - 6, area.height - 6});
                const auto font = rowMode(word) != imaMode && cell.bit >= 14 && cell.bit <= 20
                    ? seq::Font::captionBoldItalic : seq::Font::captionBold;
                labels.push_back({area, cell.label, font, checked ? 0xff000000u : 0xff676767u});
            }
        }
        painter.fillDiagonalHatch(stippled, {}, 0xff909090, 0xffcccccc, false, 2);
        for (const auto& label : labels)
            painter.text(label.box, label.text, label.font, 11, label.ink, seq::TextAlignment::centre);
    }

    static constexpr std::uint32_t bit(std::size_t index){return std::uint32_t{1}<<index;}
    static std::uint32_t rowMode(std::uint32_t word){
        return word==UINT32_MAX?directMusicMode:word&variationModeMask;
    }
    static bool editable(std::uint32_t word){
        const auto mode=rowMode(word);
        return mode==imaMode||mode==directMusicMode;
    }
    static std::uint32_t defaultChoices(std::uint32_t mode){
        return mode==imaMode?allImaChoices:mode|(allDirectMusicChoices&~variationModeMask);
    }
    bool isDisabled(std::size_t row) const{return (disabled_&bit(row))!=0;}
    std::span<const Cell> cellsFor(std::size_t row) const {
        if(rowMode(words_[row])==imaMode)return imaCells;
        return directMusicCells;
    }
    const Cell& cellFor(CellPosition cell) const{return cellsFor(cell.row)[cell.column];}
    int cellX(CellPosition cell) const {
        int x=cellLeft;
        const auto cells=cellsFor(cell.row);
        for(std::size_t i=0;i<cell.column;++i)x+=cells[i].width;
        return x;
    }
    std::optional<std::size_t> rowAt(int y) const {
        if(y>=rowTop&&y<rowTop+static_cast<int>(words_.size())*rowHeight)
            return static_cast<std::size_t>((y-rowTop)/rowHeight);
        return {};
    }
    std::optional<CellPosition> cellAt(Point point) const {
        const auto row=rowAt(juce::roundToInt(point.y));
        if(!row||point.x<cellLeft)return {};
        int right=cellLeft;
        const auto cells=cellsFor(*row);
        for(std::size_t column=0;column<cells.size();++column){
            right+=cells[column].width;
            if(point.x<right)return CellPosition{*row,column};
        }
        return {};
    }
    bool hasSelectedCells() const {return std::ranges::any_of(selectedCells_,[](auto mask){return mask!=0;});}
    void selectionUpdated(){
        ++revision_;
        repaint();
        if(selectionChanged)selectionChanged();
    }
    void setRows(std::uint32_t rows){
        if(selectedRows_==rows&&!hasSelectedCells())return;
        selectedRows_=rows;
        selectedCells_.fill(0);
        cellAnchor_.reset();
        selectionUpdated();
    }
    void selectRow(std::size_t row,Modifiers mods){
        rowDrag_.reset();
        if(mods.additive){
            setRows(selectedRows_^bit(row));
        }else if(mods.shift){
            const auto anchor=rowAnchor_.value_or(row);
            const auto [first,last]=std::minmax(anchor,row);
            setRows((UINT32_MAX<<first)&(UINT32_MAX>>(31-last)));
        }else{
            rowDrag_=RowDrag{selectedRows_&bit(row)?0u:bit(row)};
            rowAnchor_=row;
            setRows(bit(row));
        }
    }
    void showRowMenu(std::size_t row,Rect anchor) {
        if(!(selectedRows_&bit(row)))selectRow(row,{});
        rowDrag_.reset();
        showContextMenu(row,anchor);
    }
    void dragRow(Point point) {
        if(!rowDrag_)return;
        const auto row=rowAt(juce::roundToInt(point.y));
        if(row&&point.x>=selectorLeft&&point.x<cellLeft)setRows(rowDrag_->retained|bit(*row));
    }
    void finishRow(std::size_t original,Point point,bool moved) {
        if(const auto drag=std::exchange(rowDrag_,std::nullopt);drag&&moved){
            const auto row=rowAt(juce::roundToInt(point.y));
            setRows(row&&point.x>=selectorLeft&&point.x<cellLeft?drag->retained|bit(*row):bit(original));
        }
    }
    void selectCell(CellPosition cell,Modifiers mods){
        selectedRows_=0;
        rowAnchor_.reset();
        if(mods.additive){
            selectedCells_[cell.row]^=bit(cellFor(cell).bit);
            cellAnchor_=cell;
        }else{
            const auto from=cellAnchor_.value_or(cell);
            const auto fromX=cellX(from),toX=cellX(cell);
            const auto left=std::min(fromX,toX);
            const auto right=std::max(fromX+cellFor(from).width,toX+cellFor(cell).width);
            const auto [top,bottom]=std::minmax(from.row,cell.row);
            selectedCells_.fill(0);
            for(auto row=top;row<=bottom;++row){
                int x=cellLeft;
                for(const auto& column:cellsFor(row)){
                    if(x<right&&x+column.width>left)selectedCells_[row]|=bit(column.bit);
                    x+=column.width;
                }
            }
        }
        selectionUpdated();
    }
    void applyCells(const std::array<std::uint32_t,32>& cells,bool on){
        auto words=words_;
        std::uint32_t rows=0;
        for(std::size_t row=0;row<words.size();++row){
            if(!cells[row]||!editable(words[row]))continue;
            auto word=words[row]==UINT32_MAX?allDirectMusicChoices:words[row];
            words[row]=on?word|cells[row]:word&~cells[row];
            rows|=bit(row);
        }
        if(rows&&change)change("Change Part Variation Compatibility",rows,words);
    }
    void beginCell(CellPosition cell,Modifiers mods) {
        if(mods.additive||mods.shift){
            selectCell(cell,mods);
            return;
        }
        clearSelection();
        if(!editable(words_[cell.row]))return;
        painting_=CellPaint{cell,cell,(words_[cell.row]&bit(cellFor(cell).bit))==0};
        repaint();
    }
    void dragCell(Point point) {
        if(!painting_)return;
        const auto end=cellAt(point);
        if(painting_->end==end)return;
        painting_->end=end;
        repaint();
    }
    void finishCell(Point point) {
        const auto paint=std::exchange(painting_,std::nullopt);
        if(!paint)return;
        repaint();
        const auto end=cellAt(point);
        if(!end)return;
        std::array<std::uint32_t,32> cells{};
        for(const auto cell:{paint->start,*end})cells[cell.row]|=bit(cellFor(cell).bit);
        applyCells(cells,paint->on);
    }
    bool cancelCell() {
        if(!painting_)return false;
        painting_.reset();
        repaint();
        return true;
    }
    void enableRows(bool enabled){
        auto words=words_;
        for(std::size_t row=0;row<words.size();++row){
            if(!(selectedRows_&bit(row)))continue;
            auto& word=words[row];
            if(!enabled)word=rowMode(word);
            else if(isDisabled(row))word=defaultChoices(rowMode(word));
        }
        if(change)change(enabled?"Enable Pattern Variations":"Disable Pattern Variations",
            selectedRows_,words);
    }
    void changeMode(std::uint32_t mode){
        auto words=words_;
        std::uint32_t rows=0;
        for(std::size_t row=0;row<words.size();++row){
            if(!(selectedRows_&bit(row))||rowMode(words[row])==mode)continue;
            words[row]=isDisabled(row)?mode:defaultChoices(mode);
            rows|=bit(row);
        }
        if(rows&&change)change("Change Variation Choices Mode",rows,words);
        clearSelection();
    }
    bool selectedModeIs(std::uint32_t mode) const {
        return std::has_single_bit(selectedRows_)&&rowMode(words_[std::countr_zero(selectedRows_)])==mode;
    }
    void showContextMenu([[maybe_unused]] std::size_t row,Rect anchor){
        enum {enableRow=1,disableRow,copyRows,pasteRows,ima,directMusic,properties};
        const bool hasSelection=selectedRows_||hasSelectedCells();
        desktop::MenuModel menu;
        menu.addItem(enableRow,TRANS("Enable"),hasSelection);
        menu.addItem(disableRow,TRANS("Disable"),hasSelection);
        menu.addSeparator();
        menu.addItem(copyRows,TRANS("Copy Row(s)"),canCommand(editCopy));
        menu.addItem(pasteRows,TRANS("Paste Row(s)"),canCommand(editPaste));
        menu.addSeparator();
        menu.addItem(ima,"IMA",selectedRows_!=0,selectedModeIs(imaMode));
        menu.addItem(directMusic,"DirectMusic",selectedRows_!=0,selectedModeIs(directMusicMode));
        menu.addSeparator();
        menu.addItem(properties,TRANS("Properties"),false);
        const juce::WeakReference<EmbeddedVariationChoices> safe(this);
        const auto perform = [safe, revision=revision_](int command) {
            if (!safe || safe->revision_ != revision) return;
            if(!desktop::NativeAppKitWindow::viewIsShowing(safe->host_))return;
            if (command == enableRow || command == disableRow) {
                if (safe->selectedRows_) safe->enableRows(command == enableRow);
                else safe->applyCells(safe->selectedCells_, command == enableRow);
                safe->clearSelection();
            } else if (command == copyRows || command == pasteRows) {
                safe->perform(command == copyRows ? editCopy : editPaste);
            } else if (command == ima || command == directMusic) {
                safe->changeMode(command == directMusic ? directMusicMode : imaMode);
            }
        };
        contextMenu_.openOnScreen(host_,anchor,menu,"Variation Choices menu","PRODUCER_VARIATION_POPUP_SURFACE_FAILURE",
            {.standard=true,.minimumWidth=163,.fontHeight=11},[safe]{return safe!=nullptr;},perform);
    }

    std::array<std::uint32_t,32> words_{},selectedCells_{};
    std::uint32_t disabled_=0,selectedRows_=0;
    std::optional<std::size_t> rowAnchor_;
    std::optional<CellPosition> cellAnchor_;
    std::optional<RowDrag> rowDrag_;
    std::optional<CellPaint> painting_;
    std::uint64_t revision_=0;
    void* host_=nullptr;
    Rect bounds_,viewport_,content_;
    Point offset_{};
    bool visible_=true,showHorizontal_=false,showVertical_=false;
    desktop::ClassicContextMenu contextMenu_;
    seq::View surface_{[this](auto& painter){paint(painter);},{"Variation Choices unavailable",{},false,
        "PRODUCER_EMBEDDED_VARIATION_SURFACE_FAILURE","Embedded Pattern Variation Choices"}};
    Pointer gridInput_{"Variation Choices grid","",{
        .press=[this](auto event){
            const auto where=cellAt(rounded(event.local));
            if(!where)return false;
            if(!event.rightButton)beginCell(*where,selectionModifiers(event));
            return true;
        },
        .drag=[this](auto event){if(!event.rightButton)dragCell(rounded(event.local));},
        .release=[this](auto event){
            const auto at=rounded(event.local);
            if(event.rightButton){
                if(!event.dragged)if(const auto cell=cellAt(at))showContextMenu(cell->row,menuAnchor(event.screen));
            }else finishCell(at);
        },
        .cancel=[this]{cancelCell();},
        .scroll=[this](float x,float y,bool shift){return scrollWheel(x,y,shift);},
        .hitTest=[this](auto local){return cellAt(rounded(local)).has_value();},
        .key=[this](unsigned code,bool command){return scrollKey(code,command);},
        .focusChanged=[this]{if(!gridInput_.focused())cancelCell();}
    },true};
    std::array<std::unique_ptr<Pointer>,32> rowInputs_;
    desktop::AppKitVerticalScrollbar vertical_{"Variation Choices vertical scroll",
        [this](double offset){scrollTo({offset_.x,static_cast<float>(juce::roundToInt(offset))});},
        "Variation Choices vertical scrollbar"};
    Bar horizontal_{"Variation Choices horizontal scroll",
        [this](double offset){scrollTo({static_cast<float>(juce::roundToInt(offset)),offset_.y});},
        Bar::WheelAxis::horizontal,"Variation Choices horizontal scrollbar"};
};
