#include "ChordMapEditor.h"
#include "../appearance/MenuModel.h"
#include "../appearance/ClassicWarningPaint.h"
#include "../appearance/NativeFixedTable.h"
#include "../appearance/ClassicMessageWindow.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/AppKitProjectTreeDockControl.h"
#include "../appearance/DesignerControls.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/NativeDragPreview.h"
#include "../appearance/ViewportWheel.h"
#include "../appearance/ClassicContextMenu.h"
#include <numbers>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <string_view>

namespace dm=producer::formats::directmusic;
namespace music=producer::music;
namespace {
enum Page {mapPage=1,chordPage,connectionsPage,signpostsPage,palettePage};
constexpr int nodeWidth=102,nodeHeight=30;
constexpr int beatWidth=24, beatsPerBar=4, paletteRowHeight=33, paletteLead=16;
constexpr int pathMeasures=20, pathNodeWidth=60, connectionBoxWidth=12;
constexpr int portWidth=9, portHeight=8;
constexpr int signpostGroupColumnWidth=17, signpostChordColumnWidth=40;
constexpr std::string_view signpostGroupLabels="1234567ABCDEF";
constexpr int firstGroupColumn=5, numberedGroupCount=7;
constexpr int signpostColumnsWidth=(1+static_cast<int>(signpostGroupLabels.size()))*signpostGroupColumnWidth
    +3*signpostChordColumnWidth;
constexpr int pathMargin=4, minPathWidth=230, pathDividerWidth=7, minSignpostWidth=signpostColumnsWidth+4;
constexpr auto newSignpostText="<new>";
constexpr std::uint32_t signpostBackground=0xff808080;
std::uint32_t signpostGroupForColumn(int column) {
    const int index=column-firstGroupColumn;
    if(index<0||static_cast<std::size_t>(index)>=signpostGroupLabels.size())return 0;
    return 1u<<(index<numberedGroupCount?index+8:index-numberedGroupCount);
}
std::uint32_t number(juce::String input,std::uint32_t limit,int base=10) {
    input=input.trim();
    if(base==16&&input.startsWithIgnoreCase("0x"))input=input.substring(2);
    const auto value=input.toStdString();
    std::uint32_t result=0;
    const auto parsed=std::from_chars(value.data(),value.data()+value.size(),result,base);
    if(parsed.ec!=std::errc{}||parsed.ptr!=value.data()+value.size()||result>limit)
        throw std::runtime_error(base==16?"Enter a hexadecimal value in range":"Enter a whole number in range");
    return result;
}
juce::String hex(std::uint32_t value){return juce::String::toHexString(value);}
juce::String chordLabel(const dm::ChordMapChord& chord,bool space=false) {
    const char* keys[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    if(chord.subChords.empty())return juce::String(chord.name);
    const auto root=chord.subChords.front().harmony.root;
    return juce::String(keys[root%12])+(space?" ":"")+juce::String(chord.name);
}
juce::String nodeLabel(const dm::ChordMapNode& node) {
    return juce::String(node.id)+"  "+chordLabel(node.chord);
}
juce::String signpostChordLabel(const dm::ChordMapChord& chord) {
    return chord.subChords.empty()?chordLabel(chord):
        juce::String(chord.subChords.front().harmony.root/12+1)+chordLabel(chord);
}
namespace seq = desktop::sequence;

seq::Point operator-(seq::Point value) { return {-value.x,-value.y}; }
seq::Point operator*(seq::Point value,float scale) { return {value.x*scale,value.y*scale}; }

void chordMapFocus(seq::Painter& painter, seq::Rect bounds, std::uint32_t colour) {
    for(float x=bounds.x;x<bounds.right();x+=2) {
        painter.fill({x,bounds.y,1,1},colour);
        painter.fill({x,bounds.bottom()-1,1,1},colour);
    }
    for(float y=bounds.y+2;y<bounds.bottom()-1;y+=2) {
        painter.fill({bounds.x,y,1,1},colour);
        painter.fill({bounds.right()-1,y,1,1},colour);
    }
}
}

#include "ChordMapPathViewport.inc"

#include "ChordMapPalette.inc"

class ChordMapEditor::SignpostTable final
{
    using ScreenPoint=seq::Point;
    using Reference=juce::WeakReference<SignpostTable>;
    JUCE_DECLARE_WEAK_REFERENCEABLE(SignpostTable)

    static std::vector<desktop::NativeFixedTable::Column> columns() {
        std::vector<desktop::NativeFixedTable::Column> result;
        const auto add = [&](juce::String name, int width) {
            result.push_back({std::move(name), width, width, width});
        };
        add(juce::String::fromUTF8("→"), signpostGroupColumnWidth);
        for (const auto* name : {"C1", "C2", "SP"}) add(name, signpostChordColumnWidth);
        for (const auto label : signpostGroupLabels) add(juce::String::charToString(label), signpostGroupColumnWidth);
        return result;
    }

    static void paintHeading(seq::Painter& painter, seq::Rect cell, const juce::String& name, bool, bool) {
        if (cell.intersect(painter.dirty()).empty()) return;
        painter.fill(cell, 0xffededed);
        painter.fill({cell.x, cell.y, cell.width, 1}, 0xffffffff);
        painter.fill({cell.x, cell.y, 1, cell.height}, 0xffffffff);
        painter.fill({cell.right() - 1, cell.y, 1, cell.height}, 0xff000000);
        painter.fill({cell.x, cell.bottom() - 1, cell.width, 1}, 0xff000000);
        painter.text({cell.x + 1, cell.y, cell.width - 2, cell.height}, name.toRawUTF8(),
                     seq::Font::caption, 11, 0xff000000, seq::TextAlignment::centre);
    }
public:
    bool snapshotContextMenu(const juce::File& file) const { return contextMenu_.snapshot(file); }
    explicit SignpostTable(ChordMapEditor& editor) : editor_(editor)
        , table_(columns(), {.rowHeight = 16, .headerHeight = 17, .inset = 2,
              .background = signpostBackground, .rowBackground = signpostBackground,
              .selection = signpostBackground, .rowSurface = "ChordMap Signpost rows",
              .rowFailure = "PRODUCER_CHORD_MAP_SIGNPOST_SURFACE_FAILURE", .rowUnavailable = "Signpost rows unavailable",
              .headerSurface = "ChordMap signpost heading",
              .headerFailure = "PRODUCER_TABLE_HEADER_SURFACE_FAILURE",
              .paintHeaderBackground = [](seq::Painter& painter, seq::Rect bounds) {
                  painter.fill(bounds, signpostBackground);
              }, .paintHeaderCell = paintHeading,
              .paintCell = [this](seq::Painter& painter, seq::Rect bounds, int row, int column) {
                  paintCellFace(painter, bounds, row, column + 1);
              }}, [this](int row, int column) { return cellText(row, column + 1); })
    {
        table_.setTableTitle("Signpost Table");
        table_.rowTitle = [](int row) { return "Row " + juce::String(row + 1); };
        table_.setRowInput({
            .contextMenu = {},
            .cellClick = [this](int row,int column,seq::Point screen,bool context,bool doubleClick) {
                nativeCellClick(row,column+1,screen,context,doubleClick);
            },
            .cellAccessibility = [this](int row,int column,desktop::ClassicChoiceList::AccessibleCell& cell) {
                describeNativeCell(row,column+1,cell);
            },
            .cellShortcut = [this](auto key) { return nativeCellShortcut(key); }
        });
    }
    void refresh() {
        table_.setRowCount(getNumRows());
        repaintCells();
    }
    void focusGrid() {
        table_.focusRows();
    }
    void* nativeKeyView() const { return table_.rowsView(); }
    void present(void* host, seq::Rect bounds, seq::Rect clip) { table_.present(host,bounds,clip); }
    std::optional<dm::ChordMapChordAddress> selectedSignpostChord() const {
        const auto row=static_cast<std::size_t>(focusRow_);
        if(row>=editor_.view_.signposts.size())return {};
        if(focusColumn_==4)return dm::ChordMapChordAddress{dm::ChordMapChordOwner::signpost,row};
        if(focusColumn_==2||focusColumn_==3){
            const auto cadence=static_cast<std::size_t>(focusColumn_-2);
            if(cadence<editor_.view_.signposts[row].cadences.size())
                return dm::ChordMapChordAddress{dm::ChordMapChordOwner::signpost,row,cadence};
        }
        return {};
    }
    bool hasSelectedGroup() const {
        return static_cast<std::size_t>(focusRow_)<editor_.view_.signposts.size()&&signpostGroupForColumn(focusColumn_)!=0;
    }
    void focusSignpost(std::size_t row) {
        focusRow_=static_cast<int>(row);
        focusColumn_=4;
        table_.scrollToEnsureRowIsOnscreen(focusRow_);
        repaintCells();
    }

private:
    int getNumRows()
    { return static_cast<int>(editor_.view_.signposts.size()) + 1; }
    bool newRow(int row) const { return row==static_cast<int>(editor_.view_.signposts.size()); }
    void repaintCells() { table_.repaintCells(); }

    bool isNativeButton(int row,int column) const {
        return newRow(row) ? column==4 : signpostGroupForColumn(column)!=0;
    }

    void describeNativeCell(int row,int column,desktop::ClassicChoiceList::AccessibleCell& cell) {
        if (row<0 || row>=getNumRows() || !isNativeButton(row,column)) return;
        if (newRow(row)) cell.text="New Signpost";
        else {
            const auto& signpost=editor_.view_.signposts[static_cast<std::size_t>(row)];
            const auto label=signpostGroupLabels[static_cast<std::size_t>(column-firstGroupColumn)];
            cell.text=("Group "+juce::String::charToString(label)+" for "+signpostChordLabel(signpost.chord)).toStdString();
            cell.checked=(signpost.groups&signpostGroupForColumn(column))!=0;
        }
        cell.activate=[safe=Reference(this),row,column] {
            if (safe) safe->nativeCellClick(row,column,{},false,false);
        };
    }

    void nativeCellClick(int row,int column,ScreenPoint screen,bool context,bool doubleClick) {
        if (row<0 || row>=getNumRows()) return;
        if (context) {
            selectCell(row,column,true,screen);
            return;
        }
        if (doubleClick) {
            openCell(row,column);
            return;
        }
        if (!isNativeButton(row,column)) {
            selectCell(row,column,false,{});
            return;
        }
        if (newRow(row)) editor_.insertSignpost();
        else toggleGroup(row,column);
    }

    void focusNativeCell(int row,int column) {
        focusRow_=row;
        focusColumn_=column;
        table_.selectRow(row);
        table_.revealColumn(column-1);
        repaintCells();
    }

    bool nativeCellShortcut(desktop::ClassicChoiceList::Shortcut key) {
        if (key.command || key.control || key.option) return false;
        constexpr int width=firstGroupColumn-1+static_cast<int>(signpostGroupLabels.size());
        if (key.code==48) {
            const int direction=key.shift?-1:1;
            const auto current=focusRow_*width+focusColumn_-1;
            for (int position=current+direction;juce::isPositiveAndBelow(position,getNumRows()*width);position+=direction) {
                const int row=position/width, column=position%width+1;
                if (!isNativeButton(row,column)) continue;
                focusNativeCell(row,column);
                return true;
            }
            return false;
        }
        if (key.shift) return false;
        switch (key.code) {
            case 36: case 49: case 76: nativeCellClick(focusRow_,focusColumn_,{},false,false); return true;
            case 123: focusNativeCell(focusRow_,std::max(1,focusColumn_-1)); return true;
            case 124: focusNativeCell(focusRow_,std::min(width,focusColumn_+1)); return true;
            case 125: focusNativeCell(std::min(getNumRows()-1,focusRow_+1),focusColumn_); return true;
            case 126: focusNativeCell(std::max(0,focusRow_-1),focusColumn_); return true;
            default: return false;
        }
    }

    void paintCellFace(seq::Painter& painter,seq::Rect box,int row,int column) const {
        const bool focused=row==focusRow_&&column==focusColumn_;
        auto paper=focused?0xff0066b8u:0xffffffffu;
        auto ink=focused?0xffffffffu:0xff000000u;
        auto font=column>=2&&column<=4?seq::Font::timingItalic:seq::Font::caption;
        const bool newSignpost=newRow(row)&&column==4;
        if(newSignpost){
            paper=0xffffffffu;
            ink=0xff000000u;
        }else if(column==4&&!newRow(row)&&isPathSignpost(row))font=seq::Font::captionBold;
        painter.fill(box,paper);
        painter.fill({box.right()-1,box.y,1,box.height},0xff000000);
        painter.fill({box.x,box.bottom()-1,box.width,1},0xff000000);
        const auto text=cellText(row,column);
        if(text.isNotEmpty())painter.text({box.x+1,box.y,box.width-2,box.height-1},text.toRawUTF8(),font,10,ink,
                                           seq::TextAlignment::centre,0.65f,true);
        const bool buttonFocused=newSignpost&&focused&&desktop::NativeAppKitWindow::viewHasKeyboardFocus(table_.rowsView());
        if(buttonFocused)chordMapFocus(painter,{box.x+2,box.y+2,box.width-4,box.height-4},ink);
    }
    bool isPathSignpost(int row) const {
        const auto& chord=editor_.view_.signposts[static_cast<std::size_t>(row)].chord;
        return std::ranges::any_of(editor_.view_.nodes,[&](const auto& node){
            return (node.flags&(dm::chordMapStartSignpost|dm::chordMapEndSignpost))&&dm::sameChordMapHarmony(node.chord,chord);
        });
    }
    juce::String cellText(int row,int column) const {
        if(row<0||row>static_cast<int>(editor_.view_.signposts.size()))return {};
        if(newRow(row))return column==4?newSignpostText:"";
        const auto& signpost=editor_.view_.signposts[static_cast<std::size_t>(row)];
        if(column==4)return signpostChordLabel(signpost.chord);
        if(column==2||column==3){
            const auto cadence=static_cast<std::size_t>(column-2);
            return cadence<signpost.cadences.size()?signpostChordLabel(signpost.cadences[cadence]):juce::String{};
        }
        if(signpost.groups&signpostGroupForColumn(column))return "X";
        return {};
    }
    void selectCell(int row,int column,bool context,ScreenPoint screen) {
        focusRow_=row;focusColumn_=column;repaintCells();
        editor_.clearPathPropertySelection();
        const auto signpost=static_cast<std::size_t>(row);
        if(context){
            if(column==4&&signpost<editor_.view_.signposts.size())
                showSignpostMenu(signpost,screen);
            return;
        }
        if((column==2||column==3)&&signpost<editor_.view_.signposts.size()&&
            static_cast<std::size_t>(column-2)==editor_.view_.signposts[signpost].cadences.size())
            editor_.commit("Add Cadence Chord",[&](auto& root){dm::addDefaultChordMapCadence(root,signpost);});
        if(editor_.propertySelectionChanged)editor_.propertySelectionChanged(false);
    }
    void showSignpostMenu(std::size_t row,ScreenPoint screenPosition) {
        enum {copy=1,paste,insert,remove,properties};
        desktop::MenuModel menu;
        menu.addItem(copy,TRANS("Copy"));
        menu.addItem(paste,TRANS("Paste"),clipboard_.has_value());
        menu.addItem(insert,TRANS("Insert into Chordmap"));
        menu.addItem(remove,TRANS("Delete Chord"));
        menu.addSeparator();
        menu.addItem(properties,TRANS("Properties"));
        const auto perform = [safe=Reference(this),row](int action){
            if(!safe||row>=safe->editor_.view_.signposts.size())return;
            auto& editor=safe->editor_;
            if(action==copy){
                try{safe->clipboard_=dm::copyChordMapSignpostChord(editor.document->root(),row);}
                catch(const std::exception& e){if(editor.failure)editor.failure(e.what());}
            }else if(action==paste&&safe->clipboard_){
                editor.commit("Paste Signpost Chord",[&](auto& root){dm::pasteChordMapSignpostChord(root,row,*safe->clipboard_);});
                if(editor.propertySelectionChanged)editor.propertySelectionChanged(false);
            }else if(action==insert){
                editor.insertSignpostPair(row);
            }else if(action==remove){
                editor.commit("Delete Signpost Chord",[&](auto& root){dm::deleteChordMapSignpost(root,row);});
                if(editor.propertySelectionChanged)editor.propertySelectionChanged(false);
            }else if(action==properties&&editor.propertySelectionChanged){
                editor.propertySelectionChanged(true);
            }
        };
        contextMenu_.openOnScreen(editor_.directEditorView(),
            {static_cast<float>(screenPosition.x), static_cast<float>(screenPosition.y), 1, 1},
            menu, "ChordMap menu", "PRODUCER_CHORD_MAP_POPUP_SURFACE_FAILURE",
            {.standard = true, .minimumWidth = 210, .fontHeight = 13, .padding = 3},
            [safe = ChordMapEditor::Reference(&editor_)] { return safe != nullptr; }, perform);
    }
    void openCell(int row,int column) {
        if(row<0||row>=static_cast<int>(editor_.view_.signposts.size())||signpostGroupForColumn(column))return;
        if(column>=2&&column<=4&&editor_.propertySelectionChanged){
            focusRow_=row;focusColumn_=column;repaintCells();
            if(selectedSignpostChord())editor_.propertySelectionChanged(true);
            return;
        }
        editor_.signpost_=static_cast<std::size_t>(row);
        editor_.layerIndex_=editor_.cadenceIndex_=0;
        editor_.showDetails(signpostsPage);
    }
    void toggleGroup(int row,int column) {
        const auto group=signpostGroupForColumn(column);
        if(row<0||row>=static_cast<int>(editor_.view_.signposts.size())||!group)return;
        editor_.clearPathPropertySelection();
        focusRow_=row;
        focusColumn_=column;
        if(editor_.propertySelectionChanged)editor_.propertySelectionChanged(false);
        editor_.commit("Toggle Signpost Group",[&](auto& root){
            dm::toggleChordMapSignpostGroup(root,static_cast<std::size_t>(row),group);
        });
    }
    ChordMapEditor& editor_;
    std::optional<dm::CopiedChordMapSignpostChord> clipboard_;
    int focusRow_=0,focusColumn_=2;
    desktop::NativeFixedTable table_;
    desktop::ClassicContextMenu contextMenu_;
};

#include "ChordMapGraph.inc"

#include "ChordMapChrome.inc"

ChordMapEditor::ChordMapEditor(std::shared_ptr<producer::project::Document> source)
    :DocumentEditor(std::move(source)),graph_(std::make_unique<Graph>(*this)){
    pathPalette_=std::make_unique<Palette>(*this);
    signpostTable_=std::make_unique<SignpostTable>(*this);
    graphViewport_=std::make_unique<PathViewport>();
    graphViewport_->scrolled=[this]{
        if(!detailsVisible_){
            if(!syncingPathScroll_){
                const juce::ScopedValueSetter sync(syncingPathScroll_,true);
                pathPalette_->setOffset(graphViewport_->getViewPositionY());
            }
            repaintPathRuler();
        }
        if(chromeFace_)chromeFace_->present(directView_);
    };
    form_.useNativeFields({"Form fields unavailable",{},false,"PRODUCER_NATIVE_STYLE_FORM_SURFACE_FAILURE",
        "ChordMap details fields"},[this]{if(nativeInputFocusChanged)nativeInputFocusChanged();});
    form_.useVerticalScrollbar("ChordMap details vertical position","ChordMap details scrollbar",
        [this]{if(chromeFace_)chromeFace_->connectDetailsKeyViews();});
    palette_.setTitle("Chord Palette");node_.setTitle("Graph Node");page_.setTitle("ChordMap Properties");
    layer_.setTitle("SubChord Layer");destination_.setTitle("Connection Destination");cadence_.setTitle("Cadence");
    page_.addItemList({"Map","Chord","Connections","SignPosts","Palette"},1);page_.setSelectedId(mapPage,juce::dontSendNotification);
    for (auto* choice : {&palette_, &node_, &page_, &record_, &layer_, &destination_, &cadence_})
        choice->clipAlignedPopupAtScreenBottom = true;
    destination_.alignedFaceJapaneseTextHeight = 12.9f;
    destination_.alignedPopupJapaneseTextHeight = 12.9f;
    chordKeysLabel_.setText("Chord Structure",juce::dontSendNotification);
    chordKeys_.toggle=[this](unsigned note){toggleChordTone(note,false);};
    scaleKeys_.toggle=[this](unsigned note){toggleChordTone(note,true);};
    page_.onChange=[this]{if(!configuring_)configure();};
    palette_.onChange=[this]{if(!configuring_){paletteIndex_=std::max(0,palette_.getSelectedItemIndex());layerIndex_=0;configure();}};
    node_.onChange=[this]{if(!configuring_&&node_.getSelectedId())selectNode(static_cast<std::uint16_t>(node_.getSelectedId()-1),false);};
    layer_.onChange=[this]{if(!configuring_){layerIndex_=std::max(0,layer_.getSelectedItemIndex());configure();}};
    record_.onChange=[this]{if(!configuring_){
        if(page_.getSelectedId()==connectionsPage)connection_=std::max(0,record_.getSelectedItemIndex());
        else {signpost_=std::max(0,record_.getSelectedItemIndex());layerIndex_=cadenceIndex_=0;}
        configure();
    }};
    cadence_.onChange=[this]{if(!configuring_)cadenceIndex_=std::max(0,cadence_.getSelectedItemIndex());};
    addNode_.onClick=[this]{addPathChord();};
    form_.apply=[this]{apply();};form_.cancel=[this]{configure();};apply_.onClick=form_.apply;
    add_.onClick=[this]{addItem();};remove_.onClick=[this]{removeItem();};
    addCadence_.onClick=[this]{if(selected_)commit("Add Cadence",[&](auto& root){dm::addChordMapCadence(root,signpost_,*selected_);});};
    removeCadence_.onClick=[this]{commit("Delete Cadence",[&](auto& root){dm::deleteChordMapCadence(root,signpost_,cadenceIndex_);});};
    rulerFace_=std::make_unique<RulerFace>(*this);
    chromeFace_=std::make_unique<ChromeFace>(*this);
    const auto size=preferredEditorSize();
    bounds_={0,0,size.x,size.y};
    refreshDocument();
}
ChordMapEditor::~ChordMapEditor() {
    graphViewport_->scrolled=nullptr;
    setDirectEditorView(nullptr);
}
void ChordMapEditor::setDirectEditorView(void* view) {
    directView_=view;
    chromeFace_->present(view);
}

void ChordMapEditor::resizeEditor(int width,int height) {
    bounds_={0,0,static_cast<float>(width),static_cast<float>(height)};
    layout();
}

void ChordMapEditor::placeHarmonyKeyboards() {
    auto* host = detailsVisible_ && desktop::NativeAppKitWindow::viewIsShowing(directView_) ? directView_ : nullptr;
    chordKeys_.place(host, chordKeyFrame_);
    scaleKeys_.place(host, scaleKeyFrame_);
}
bool ChordMapEditor::focusDirectEditor() {
    return detailsVisible_?page_.focus():graph_->focusNative();
}
bool ChordMapEditor::scrollDirectEditor(seq::Point position,float x,float y,bool shift) {
    if(detailsVisible_&&form_.scroll(position,x,y,shift))return true;
    return graphViewport_->bounds().contains(position)&&graphViewport_->scrollWheel(x,y,shift);
}

bool ChordMapEditor::hasNativeGraph() const { return graph_->hasNativeSurface(); }
bool ChordMapEditor::hasNativeInputFocus() const { return form_.hasNativeInputFocus(); }
bool ChordMapEditor::dropPaletteChord(std::size_t index,seq::Point screen) {
    return graph_->dropPaletteChord(index,screen);
}

bool ChordMapEditor::snapshotDetailChoices(const juce::File& file) const {
    return detailsVisible_ && desktop::NativeAppKitWindow::viewIsShowing(directView_)
        && std::ranges::any_of(std::array{&palette_, &node_, &page_, &record_, &layer_, &destination_, &cadence_},
            [&file](const auto* choice) { return choice->snapshot(file); });
}
bool ChordMapEditor::snapshotContextMenu(const juce::File& file) const {
    return graph_->snapshotContextMenu(file) || signpostTable_->snapshotContextMenu(file);
}
const dm::ChordMapNode* ChordMapEditor::selectedNode() const {
    const auto found=std::find_if(view_.nodes.begin(),view_.nodes.end(),[&](const auto& n){return n.id==selected_;});
    return found==view_.nodes.end()?nullptr:&*found;
}
void ChordMapEditor::selectNode(std::uint16_t id,bool showChord) {
    const bool cleared=graph_->clearPropertySelection();
    graph_->clearPathSelectAll();
    if(selected_!=id){selected_=id;connection_=layerIndex_=0;}
    if(showChord)showDetails(chordPage);
    else configure();
    if(cleared&&propertySelectionChanged)propertySelectionChanged(false);
}
void ChordMapEditor::moveNode(std::uint16_t id,dm::ChordMapPosition at) {
    graph_->clearPropertySelection();
    graph_->clearPathSelectAll();
    selected_=id;
    commit("Move ChordMap Node",[&](auto& root){dm::setChordMapNodePosition(root,id,at);});
}
void ChordMapEditor::refreshDocument() {
    view_=dm::inspectChordMap(document->root());
    graph_->refreshPropertySelection();
    if(!graph_->pathConnection()&&!selectedNode())
        selected_=view_.nodes.empty()?std::nullopt:std::optional(view_.nodes.front().id);
    pathPalette_->refresh();
    signpostTable_->refresh();
    configure();
}
void ChordMapEditor::showDetails(int page) {
    const auto path=graph_->pathConnection();
    if(path){
        selected_=path->address.first;
        connection_=path->address.second;
    }
    const bool cleared=graph_->clearPropertySelection();
    detailsVisible_=true;
    page_.setSelectedId(page,juce::dontSendNotification);
    configure();
    if(cleared&&propertySelectionChanged)propertySelectionChanged(false);
}
void ChordMapEditor::addPathChord() {
    std::uint16_t id=0;
    if(commit("Add ChordMap Node",[&](auto& root){
        id=dm::addChordMapNode(root,view_.palette.empty()?std::nullopt:std::optional(paletteIndex_));
    }))selectNode(id,true);
}
std::optional<dm::ChordMapChordAddress> ChordMapEditor::selectedChordForProperties() const {
    if(detailsVisible_)return {};
    if(const auto node=graph_->pathChordProperties())return node;
    return signpostTable_->selectedSignpostChord();
}
bool ChordMapEditor::hasSelectedSignpostGroup() const {
    return !detailsVisible_&&!graph_->pathChordProperties()&&signpostTable_->hasSelectedGroup();
}
std::optional<ChordMapEditor::ConnectionSelection> ChordMapEditor::selectedPathConnection() const {
    return graph_->pathConnection();
}
void ChordMapEditor::editPathConnection(ConnectionAddress address,dm::ChordMapConnection value) {
    const auto selected=selectedPathConnection();
    if(!selected||selected->address!=address)return;
    commit("Connection Properties",[&](auto& root){
        dm::setChordMapConnection(root,address.first,address.second,value);
    });
}
void ChordMapEditor::clearPathPropertySelection() {
    if(graph_->clearPropertySelection()){
        configure();
        if(propertySelectionChanged)propertySelectionChanged(false);
    }
}
void ChordMapEditor::insertSignpost() {
    clearPathPropertySelection();
    std::size_t index=0;
    if(commit("Add SignPost",[&](auto& root){index=dm::addDefaultChordMapSignpost(root);})){
        signpostTable_->focusSignpost(index);
        signpostTable_->focusGrid();
        if(propertySelectionChanged)propertySelectionChanged(true);
    }
}
void ChordMapEditor::insertSignpostPair(std::size_t signpost) {
    constexpr int endX=(pathMeasures-1)*beatsPerBar*beatWidth;
    const int rowY=graph_->signpostPairY(endX);
    std::uint16_t start=0;
    if(commit("Insert Signpost Pair",[&](auto& root){
        const auto ids=dm::insertChordMapSignpostPair(root,signpost);
        start=ids.first;
        dm::setChordMapNodePosition(root,ids.first,{0,rowY});
        dm::setChordMapNodePosition(root,ids.second,{endX,rowY});
    })){
        selectNode(start,false);
        if(!graphViewport_->viewArea().contains({0,static_cast<float>(rowY)}))graphViewport_->setViewPosition(0,rowY);
    }
}
desktop::MenuModel ChordMapEditor::chordMapMenu() {
    desktop::MenuModel menu;
    const auto safe=Reference(this);
    menu.addItem(TRANS("Chord Path and Signposts"),true,!detailsVisible_,[safe]{
        if(safe){safe->detailsVisible_=false;safe->configure();}
    });
    menu.addSeparator();
    const auto addPage=[&](int page,const char* label){
        const auto selected=detailsVisible_&&page_.getSelectedId()==page;
        menu.addItem(label,true,selected,[safe,page]{if(safe)safe->showDetails(page);});
    };
    menu.addItem(TRANS("Chordmap Properties"),[safe]{if(safe&&safe->showMapProperties)safe->showMapProperties();});
    addPage(mapPage,"Map Details");
    addPage(chordPage,"Chord Properties");
    addPage(connectionsPage,"Connections");
    addPage(signpostsPage,"Signposts");
    addPage(palettePage,"Palette");
    menu.addSeparator();
    menu.addItem(TRANS("Add Chord"),[safe]{if(safe)safe->addPathChord();});
    return menu;
}
void ChordMapEditor::configure() {
    configuring_=true;
    const auto hadFormFocus=form_.hasNativeInputFocus();
    for (auto* choice : {&palette_, &node_, &page_, &record_, &layer_, &destination_, &cadence_})
        choice->dismissPopup();
    const auto page=page_.getSelectedId();
    const auto* node=selectedNode();
    const bool connecting=page==connectionsPage,signing=page==signpostsPage,palette=page==palettePage;
    const dm::ChordMapSignpost* sign=nullptr;
    palette_.clear(juce::dontSendNotification);node_.clear(juce::dontSendNotification);
    if(!view_.palette.empty()){
        paletteIndex_=std::min(paletteIndex_,view_.palette.size()-1);
        for(std::size_t i=0;i<view_.palette.size();++i)
            palette_.addItem(juce::String(i/12+1)+" / "+chordLabel(view_.palette[i]),static_cast<int>(i+1));
        palette_.setSelectedItemIndex(static_cast<int>(paletteIndex_),juce::dontSendNotification);
    }
    for(const auto& entry:view_.nodes)node_.addItem(nodeLabel(entry),entry.id+1);
    if(node)node_.setSelectedId(node->id+1,juce::dontSendNotification);
    record_.clear(juce::dontSendNotification);destination_.clear(juce::dontSendNotification);cadence_.clear(juce::dontSendNotification);
    record_.setTitle(connecting?"Connection":"SignPost");
    if(connecting&&node) {
        destination_.addItem(TRANS("End"),1);
        for(const auto& entry:view_.nodes)if(entry.id)destination_.addItem(nodeLabel(entry),entry.id+2);
        int targetId=1;
        for(const auto& entry:view_.nodes)if(entry.id&&entry.id!=node->id){targetId=entry.id+2;break;}
        for(std::size_t i=0;i<node->connections.size();++i) {
            const auto& edge=node->connections[i];
            const auto target=std::find_if(view_.nodes.begin(),view_.nodes.end(),[&](const auto& entry){return entry.id==edge.destination;});
            const auto label=edge.destination==0?juce::String("End"):target==view_.nodes.end()?juce::String(edge.destination)+" (missing)":nodeLabel(*target);
            record_.addItem(juce::String(i+1)+" → "+label,static_cast<int>(i+1));
        }
        if(!node->connections.empty()) {
            connection_=std::min(connection_,node->connections.size()-1);
            record_.setSelectedItemIndex(static_cast<int>(connection_),juce::dontSendNotification);
            const auto target=node->connections[connection_].destination;
            targetId=target?target+2:1;
            if(destination_.indexOfItemId(targetId)<0)destination_.addItem(juce::String(target)+" (missing)",targetId);
        }
        destination_.setSelectedId(targetId,juce::dontSendNotification);
    }
    if(signing&&!view_.signposts.empty()) {
        signpost_=std::min(signpost_,view_.signposts.size()-1);
        for(std::size_t i=0;i<view_.signposts.size();++i) {
            const auto& entry=view_.signposts[i];
            record_.addItem(juce::String(i+1)+"  "+chordLabel(entry.chord)+"   "+juce::String(dm::signpostGroups(entry.groups)),static_cast<int>(i+1));
        }
        record_.setSelectedItemIndex(static_cast<int>(signpost_),juce::dontSendNotification);
        sign=&view_.signposts[signpost_];
        for(std::size_t i=0;i<sign->cadences.size();++i)
            cadence_.addItem(juce::String(i+1)+"  "+chordLabel(sign->cadences[i]),static_cast<int>(i+1));
        if(!sign->cadences.empty()){
            cadenceIndex_=std::min(cadenceIndex_,sign->cadences.size()-1);
            cadence_.setSelectedItemIndex(static_cast<int>(cadenceIndex_),juce::dontSendNotification);
        }
    }
    const auto selection=selectedChord();
    const auto* chord=selection?selection->chord:nullptr;
    form_.clear();layer_.clear(juce::dontSendNotification);
    const bool hasSub=chord&&!chord->subChords.empty();
    const bool showScale=page==mapPage||hasSub;
    chordKeys_.setVisible(hasSub);chordKeysLabel_.setVisible(hasSub);
    scaleKeys_.setVisible(showScale);scaleKeysLabel_.setVisible(showScale);
    scaleKeysLabel_.setText(page==mapPage?"Key Scale":"Scale",juce::dontSendNotification);
    juce::String notice;
    if(page==mapPage) {
        form_.add("ChordMap Name",view_.name);form_.add("Key Root (0-23)",juce::String(view_.key.root));form_.add("Key Scale (hex)",hex(view_.key.scale));
        scaleKeys_.showScale(view_.key,0,true,false);
    } else if(connecting&&node) {
        const bool exists=!node->connections.empty();
        const auto edge=exists?node->connections[connection_]:dm::ChordMapConnection{};
        form_.add("Weight (0-100)",juce::String(edge.weight));form_.add("Minimum Beats",juce::String(edge.minBeats));
        form_.add("Maximum Beats",juce::String(edge.maxBeats));form_.add("Flags (hex)",hex(edge.flags));
        notice="Choose a destination. Add Connection creates a path.";
    } else if(chord) {
        form_.add("Chord Name",chord->name);
        if(page==chordPage)form_.add("Node Flags (hex)",hex(node->flags));
        if(sign){form_.add("SignPost Groups (hex)",hex(sign->groups));form_.add("SignPost Flags (hex)",hex(sign->flags));}
        if(hasSub){
            layerIndex_=std::min(layerIndex_,chord->subChords.size()-1);
            for(std::size_t i=0;i<chord->subChords.size();++i)layer_.addItem("Layer "+juce::String(i+1),static_cast<int>(i+1));
            layer_.setSelectedItemIndex(static_cast<int>(layerIndex_),juce::dontSendNotification);
            const auto& sub=chord->subChords[layerIndex_].harmony;
            chordKeys_.showChord(sub,true,false);
            scaleKeys_.showScale({sub.scaleRoot,sub.scale},music::chordTones(sub).value_or(0),true,false);
            if(!palette)form_.add("Chord Root (0-23)",juce::String(sub.root));
            form_.add("Scale Root (0-23)",juce::String(sub.scaleRoot));
            form_.add("Chord Tones (hex)",hex(sub.chord));form_.add("Scale Tones (hex)",hex(sub.scale));
            form_.add("Inversion Points (hex)",hex(sub.inversions));form_.add("Levels (hex)",hex(sub.levels));
        }
        if(sign)notice="Groups "+juce::String(dm::signpostGroups(sign->groups))+". Add Cadence copies the selected node.";
    } else if(signing)notice="Select a node to make a SignPost.";
    else notice="Select a chord in the graph.";
    status_.setText(notice,juce::dontSendNotification);status_.setVisible(notice.isNotEmpty());
    record_.setVisible(connecting||signing);destination_.setVisible(connecting&&node);layer_.setVisible(layer_.getNumItems()>0);
    cadence_.setVisible(sign!=nullptr);addCadence_.setVisible(sign!=nullptr);removeCadence_.setVisible(sign!=nullptr);
    addCadence_.setEnabled(node&&sign&&sign->cadences.size()<2);removeCadence_.setEnabled(sign&&!sign->cadences.empty());
    add_.setVisible(connecting||signing);add_.setEnabled(node);add_.setButtonText(connecting?"Add Connection":"Add SignPost");
    remove_.setVisible(page==chordPage||connecting||signing);
    remove_.setButtonText(signing?"Delete SignPost":connecting?"Delete Connection":"Delete Chord");
    remove_.setEnabled(signing?sign!=nullptr:node&&(page==chordPage||!node->connections.empty()));
    apply_.setEnabled(page==mapPage||chord||(connecting&&node));
    graphViewport_->setPathMode(!detailsVisible_);
    form_.setVisible(detailsVisible_);
    for(auto* choice:{&palette_,&node_,&page_})choice->setVisible(detailsVisible_);
    addNode_.setVisible(detailsVisible_);
    apply_.setVisible(detailsVisible_);
    if(!detailsVisible_){
        for(auto* choice:{&record_,&destination_,&layer_,&cadence_})choice->setVisible(false);
        for(auto* button:{&add_,&remove_,&addCadence_,&removeCadence_})button->setVisible(false);
        for(auto* label:{&status_,&chordKeysLabel_,&scaleKeysLabel_})label->setVisible(false);
    }
    if(!detailsVisible_){chordKeys_.setVisible(false);scaleKeys_.setVisible(false);}
    configuring_=false;
    layout();
    if(hadFormFocus&&nativeInputFocusChanged)nativeInputFocusChanged();
}
void ChordMapEditor::layout() {
    if(!detailsVisible_){
        layoutDesigner();
        return;
    }
    auto area=bounds_.reduced(8);
    auto top=area.removeFromTop(26);
    palette_.setBounds(top.removeFromLeft(118));top.removeFromLeft(6);
    addNode_.setBounds(top.removeFromLeft(100));top.removeFromLeft(8);
    node_.setBounds(top.removeFromLeft(std::min(164.0f,top.width)));
    area.removeFromTop(6);
    auto side=area.removeFromRight(std::clamp(std::floor(area.width/2),270.0f,340.0f));
    area.removeFromRight(8);
    graphViewport_->setBounds(area);
    graph_->sync(graphViewport_->getMaximumVisibleWidth()-14,graphViewport_->getMaximumVisibleHeight()-14);
    page_.setBounds(side.removeFromTop(25));side.removeFromTop(4);
    for(auto* box:{&record_,&destination_,&layer_})if(box->isVisible()){
        box->setBounds(side.removeFromTop(24));side.removeFromTop(4);
    }
    auto actions=side.removeFromBottom(26);
    apply_.setBounds(actions.removeFromLeft(62));actions.removeFromLeft(4);
    if(add_.isVisible()){
        add_.setBounds(actions.removeFromLeft(std::min(119.0f,std::floor(actions.width/2))));
        actions.removeFromLeft(4);
    }
    if(remove_.isVisible())remove_.setBounds(actions);
    if(cadence_.isVisible()){
        side.removeFromBottom(4);
        auto row=side.removeFromBottom(25);
        cadence_.setBounds(row.removeFromLeft(std::floor(row.width/3)));row.removeFromLeft(4);
        addCadence_.setBounds(row.removeFromLeft(std::floor(row.width/2)));removeCadence_.setBounds(row);
    }
    if(status_.isVisible())status_.setBounds(side.removeFromBottom(24));
    if(scaleKeys_.isVisible()){
        auto labels=side.removeFromTop(18),keys=side.removeFromTop(38);
        if(chordKeys_.isVisible()){
            const auto width=std::floor(keys.width*3/4)-7;
            chordKeysLabel_.setBounds(labels.removeFromLeft(width));labels.removeFromLeft(7);
            chordKeyFrame_=keys.removeFromLeft(width);
            keys.removeFromLeft(7);
        }
        scaleKeysLabel_.setBounds(labels);
        scaleKeyFrame_=keys;
        side.removeFromTop(5);
    }
    const int formWidth=std::max(100,juce::roundToInt(side.width)-15);
    const int formHeight=std::max(245,juce::roundToInt(side.height));
    form_.setBounds(side,formWidth,formHeight);
    chromeFace_->present(directView_);
}

void ChordMapEditor::layoutDesigner() {
    const auto bounds=bounds_.reduced(pathMargin);
    const auto space=std::max(minPathWidth+minSignpostWidth,juce::roundToInt(bounds.width)-pathDividerWidth);
    const auto rightWidth=std::clamp(juce::roundToInt(space*signpostRatio_.value_or(0.5)),
        minSignpostWidth,space-minPathWidth);
    const auto leftWidth=static_cast<float>(space-rightWidth);
    const seq::Rect pathPane{bounds.x,bounds.y,leftWidth,bounds.height};
    dividerFrame_={pathPane.right(),bounds.y,pathDividerWidth,bounds.height};
    signpostFrame_={dividerFrame_.right(),bounds.y,static_cast<float>(rightWidth),bounds.height};
    auto path=pathPane.reduced(3);
    graphViewport_->setPathBarBounds(path.removeFromBottom(17));
    auto ruler=path.removeFromTop(33);
    constexpr int paletteWidth=80;
    paletteHeading_=ruler.removeFromLeft(paletteWidth);
    ruler.removeFromRight(17);
    pathRuler_=ruler;
    auto palette=path.removeFromLeft(paletteWidth);
    graphViewport_->setBounds(path);
    graph_->sync(juce::roundToInt(path.width)-17,juce::roundToInt(path.height));
    palette.removeFromTop(paletteLead);
    pathPalette_->setBounds(palette);
    chromeFace_->present(directView_);
}

std::optional<ChordMapEditor::ChordSelection> ChordMapEditor::selectedChord() const {
    const auto page=page_.getSelectedId();
    if(page==chordPage)if(const auto* node=selectedNode())
        return ChordSelection{{dm::ChordMapChordOwner::node,node->id},&node->chord};
    if(page==palettePage&&paletteIndex_<view_.palette.size())
        return ChordSelection{{dm::ChordMapChordOwner::palette,paletteIndex_},&view_.palette[paletteIndex_]};
    if(page==signpostsPage&&signpost_<view_.signposts.size())
        return ChordSelection{{dm::ChordMapChordOwner::signpost,signpost_},&view_.signposts[signpost_].chord};
    return {};
}
void ChordMapEditor::toggleChordTone(unsigned note,bool scale){
    if(page_.getSelectedId()==mapPage){
        if(const auto key=music::toggleScaleTone(view_.key,note))
            commit("Toggle ChordMap Key Scale Tone",[&](auto& root){dm::setChordMapKey(root,*key);});
        return;
    }
    const auto selection=selectedChord();
    if(!selection||layerIndex_>=selection->chord->subChords.size())return;
    auto sub=selection->chord->subChords[layerIndex_];
    if(scale){
        const auto value=music::toggleScaleTone({sub.harmony.scaleRoot,sub.harmony.scale},note);
        if(!value)return;
        sub.harmony.scale=value->scale;
    }else{
        const bool fixedRoot=selection->address.owner==dm::ChordMapChordOwner::palette;
        const auto value=music::toggleChordTone(sub.harmony,note,fixedRoot);
        if(!value){
            configure();
            if(failure)failure(fixedRoot?"Choose a tone within 24 semitones of the palette root.":
                "A Chord needs a tone and must fit 24 semitones from its root.");
            return;
        }
        sub.harmony=*value;
    }
    commit(scale?"Toggle ChordMap Scale Tone":"Toggle ChordMap Chord Tone",[&](auto& root){
        dm::setChordMapSubChord(root,selection->address,layerIndex_,sub);
    });
}

void ChordMapEditor::repaintPathRuler(){
    if(rulerFace_&&desktop::NativeAppKitWindow::viewIsShowing(directView_))rulerFace_->present(directView_);
}

bool ChordMapEditor::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit){
    try{const bool edited=document->apply(label,edit);refreshDocument();if(edited&&changed)changed();return edited;}
    catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
void ChordMapEditor::apply() {
    if(page_.getSelectedId()==connectionsPage&&selectedNode()&&selectedNode()->connections.empty()){
        addItem();return;
    }
    commit("ChordMap Properties",[&](auto& root){
        const auto page=page_.getSelectedId();
        const auto val=[&](std::size_t i,std::uint32_t max=UINT32_MAX,int base=16){return number(form_.value(i),max,base);};
        if(page==mapPage) {
            dm::setChordMapName(root,form_.value(0).trim().toStdString());
            dm::setChordMapKey(root,{static_cast<std::uint8_t>(val(1,255,10)),val(2,music::harmonyPatternMask)});
            return;
        }
        if(page==connectionsPage&&selected_) {
            dm::setChordMapConnection(root,*selected_,connection_,connectionFromForm());
            return;
        }
        const auto selection=selectedChord();
        if(!selection)return;
        const auto& [address,chord]=*selection;
        std::size_t field=1;
        if(page==chordPage) {
            dm::setChordMapNode(root,*selected_,val(field++));
        }else if(page==signpostsPage) {
            dm::setChordMapSignpost(root,signpost_,val(1),val(2));field=3;
        }
        dm::setChordMapChordName(root,address,form_.value(0).trim().toStdString());
        if(chord->subChords.empty())return;
        auto sub=chord->subChords.at(layerIndex_);
        if(page!=palettePage)sub.harmony.root=static_cast<std::uint8_t>(val(field++,255,10));
        sub.harmony.scaleRoot=static_cast<std::uint8_t>(val(field++,255,10));
        sub.harmony.chord=val(field++);sub.harmony.scale=val(field++);
        sub.harmony.inversions=val(field++);sub.harmony.levels=val(field);
        dm::setChordMapSubChord(root,address,layerIndex_,sub);
    });
}
dm::ChordMapConnection ChordMapEditor::connectionFromForm() const {
    return {number(form_.value(3),UINT32_MAX,16),static_cast<std::uint16_t>(number(form_.value(0),100)),
        static_cast<std::uint16_t>(number(form_.value(1),UINT16_MAX)),static_cast<std::uint16_t>(number(form_.value(2),UINT16_MAX)),
        static_cast<std::uint16_t>(std::max(0,destination_.getSelectedId()-2))};
}
void ChordMapEditor::addItem() {
    if(!selected_)return;
    const auto page=page_.getSelectedId();
    if(page==connectionsPage) {
        commit("Add Connection",[&](auto& root){
            connection_=dm::setChordMapConnection(root,*selected_,{},connectionFromForm());
        });
    }else if(page==signpostsPage) {
        commit("Add SignPost",[&](auto& root){signpost_=dm::addChordMapSignpost(root,*selected_,0x100);layerIndex_=cadenceIndex_=0;});
    }
}
void ChordMapEditor::removeItem() {
    const auto page=page_.getSelectedId();
    if(page==signpostsPage)commit("Delete SignPost",[&](auto& root){dm::deleteChordMapSignpost(root,signpost_);});
    else if(selected_&&page==connectionsPage)commit("Delete Connection",[&](auto& root){dm::deleteChordMapConnection(root,*selected_,connection_);});
    else if(selected_&&page==chordPage)commit("Delete ChordMap Node",[&](auto& root){dm::deleteChordMapNode(root,*selected_);});
}
