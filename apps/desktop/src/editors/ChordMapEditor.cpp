#include "ChordMapEditor.h"
#include "../appearance/IconAssets.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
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
constexpr auto newSignpostText="<new>";
const juce::Colour signpostBackground{0xff808080};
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
}

juce::ScrollBar* ChordMapEditor::PathViewport::createScrollBarComponent(bool vertical) {
    return new ProducerScrollBar(vertical);
}
bool ChordMapEditor::PathViewport::keyPressed(const juce::KeyPress& key) {
    if(horizontal_.isVisible()&&(key==juce::KeyPress::leftKey||key==juce::KeyPress::rightKey
                                ||!getVerticalScrollBar().isVisible()))
        return horizontal_.keyPressed(key);
    return juce::Viewport::keyPressed(key);
}

class ChordMapEditor::Palette final : public juce::ListBox, private juce::ListBoxModel {
public:
    explicit Palette(ChordMapEditor& editor):editor_(editor) {
        setTitle("Chord Palette");
        setModel(this);
        setRowHeight(paletteRowHeight);
        getViewport()->setScrollBarsShown(false,false,true,false);
        setColour(backgroundColourId,juce::Colour(0xffdfdcf5));
    }
    ~Palette() override { setModel(nullptr); }

private:
    int getNumRows() override { return static_cast<int>(editor_.view_.palette.size()); }
    int paletteIndex(int row) const { return static_cast<int>(editor_.view_.palette.size())-1-row; }
    const dm::ChordMapChord& chordAt(int row) const {
        return editor_.view_.palette[static_cast<std::size_t>(paletteIndex(row))];
    }
    juce::String getNameForRow(int row) override {
        return row>=0&&row<getNumRows()?chordLabel(chordAt(row),true):juce::String{};
    }
    void paintListBoxItem(int row,juce::Graphics& output,int width,int height,bool selected) override {
        if(row<0||row>=getNumRows())return;
        const auto& chord=chordAt(row);
        const auto pitch=chord.subChords.empty()?0:chord.subChords.front().harmony.root;
        constexpr unsigned blackKeys=(1u<<1)|(1u<<3)|(1u<<6)|(1u<<8)|(1u<<10);
        const bool black=(blackKeys&(1u<<(pitch%12)))!=0;
        desktop::paintEditorRegion(output,{0,0,width,height},"ChordMap palette",[&](juce::Graphics& g){
            g.fillAll(selected?juce::Colour(0xff0066b8):black?juce::Colours::black:juce::Colour(0xfffbfbe7));
            g.setColour(juce::Colours::black);
            g.fillRect(0,height-1,width,1);
            g.setColour(black||selected?juce::Colours::white:juce::Colours::black);
            g.setFont(juce::FontOptions(14.0f));
            g.drawText(getNameForRow(row),4,0,width-6,height,juce::Justification::centredLeft);
        });
    }
    void selectedRowsChanged(int row) override {
        if(row>=0&&row<getNumRows())editor_.paletteIndex_=static_cast<std::size_t>(paletteIndex(row));
    }
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rows) override {
        if(rows.size()!=1)return {};
        const int row=rows[0];
        if(row<0||row>=getNumRows())return {};
        return paletteIndex(row);
    }
    void listWasScrolled() override {
        if(editor_.detailsVisible_||editor_.syncingPathScroll_)return;
        const juce::ScopedValueSetter sync(editor_.syncingPathScroll_,true);
        auto& path=editor_.graphViewport_;
        path.setViewPosition(path.getViewPositionX(),getViewport()->getViewPositionY());
    }
    ChordMapEditor& editor_;
};

class ChordMapEditor::SignpostTable final : public juce::TableListBox, private juce::TableListBoxModel {
    class HeaderLook final : public juce::LookAndFeel_V2 {
        void drawTableHeaderBackground(juce::Graphics& output,juce::TableHeaderComponent& header) override {
            desktop::paintEditorRegion(output,header.getLocalBounds(),"ChordMap signpost header background",
                [](juce::Graphics& g){g.fillAll(signpostBackground);});
        }
        void drawTableHeaderColumn(juce::Graphics& output,juce::TableHeaderComponent&,const juce::String& name,
                                   int,int width,int height,bool,bool,int) override {
            const juce::Rectangle<int> cell(0,0,width,height);
            desktop::paintEditorRegion(output,cell,"ChordMap signpost headers",[&](juce::Graphics& g){
                g.setColour(juce::Colour(0xffededed));
                g.fillRect(cell);
                g.setColour(juce::Colours::white);
                g.fillRect(cell.withHeight(1));
                g.fillRect(cell.withWidth(1));
                g.setColour(juce::Colours::black);
                g.fillRect(cell.withLeft(width-1));
                g.fillRect(cell.withTop(height-1));
                g.setFont(juce::FontOptions(11.0f));
                g.drawText(name,cell.reduced(1,0),juce::Justification::centred);
            });
        }
    };
    class NewSignpostCell final : public juce::Button {
    public:
        NewSignpostCell():juce::Button(newSignpostText){setTitle("New Signpost");}
    private:
        void paintButton(juce::Graphics& output,bool over,bool down) override {
            const auto bounds=getLocalBounds();
            desktop::paintEditorRegion(output,bounds,"ChordMap new signpost",[&](juce::Graphics& g){
                g.fillAll(down?juce::Colour(0xffd4d0c8):over?juce::Colour(0xffeeeeee):juce::Colours::white);
                g.setColour(juce::Colours::black);
                g.fillRect(bounds.withLeft(bounds.getRight()-1));
                g.fillRect(bounds.withTop(bounds.getBottom()-1));
                g.setFont(juce::FontOptions(10.0f,juce::Font::italic));
                g.drawText(getButtonText(),bounds,juce::Justification::centred);
                if(hasKeyboardFocus(false))drawProducerFocusDots(g,bounds.reduced(2));
            });
        }
    };
    class GroupCell final : public juce::Button {
    public:
        explicit GroupCell(SignpostTable& table):juce::Button(juce::String{}),table_(table) {setToggleable(true);}
        void bind(int row,int column) {
            row_=row;
            column_=column;
            const auto& signpost=table_.editor_.view_.signposts[static_cast<std::size_t>(row)];
            const auto label=signpostGroupLabels[static_cast<std::size_t>(column-firstGroupColumn)];
            setTitle("Group "+juce::String::charToString(label)+" for "+signpostChordLabel(signpost.chord));
            setToggleState((signpost.groups&signpostGroupForColumn(column))!=0,juce::dontSendNotification);
        }
    private:
        void clicked() override {table_.toggleGroup(row_,column_);}
        void paintButton(juce::Graphics& g,bool,bool) override {
            table_.paintCell(g,row_,column_,getWidth(),getHeight(),false);
        }
        SignpostTable& table_;
        int row_=0,column_=firstGroupColumn;
    };
public:
    explicit SignpostTable(ChordMapEditor& editor):editor_(editor) {
        setTitle("Signpost Table");
        setModel(this);
        setLookAndFeel(&headerLook_);
        setHeaderHeight(17);
        setRowHeight(16);
        setColour(juce::ListBox::backgroundColourId,signpostBackground);
        setColour(juce::ListBox::outlineColourId,juce::Colour(0xffdddddd));
        setOutlineThickness(2);
        auto& header=getHeader();
        constexpr int visible=juce::TableHeaderComponent::visible;
        const auto addColumn=[&](const juce::String& name,int id,int width) {
            header.addColumn(name,id,width,width,width,visible);
        };
        addColumn(juce::String::fromUTF8("→"),1,signpostGroupColumnWidth);
        for(const auto& item:std::array<std::pair<const char*,int>,3>{{{"C1",2},{"C2",3},{"SP",4}}})
            addColumn(item.first,item.second,signpostChordColumnWidth);
        for(int i=0;i<static_cast<int>(signpostGroupLabels.size());++i)
            addColumn(juce::String::charToString(signpostGroupLabels[static_cast<std::size_t>(i)]),
                firstGroupColumn+i,signpostGroupColumnWidth);
    }
    ~SignpostTable() override { setModel(nullptr);setLookAndFeel(nullptr); }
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
        scrollToEnsureRowIsOnscreen(focusRow_);
        repaint();
    }

private:
    int getNumRows() override { return static_cast<int>(editor_.view_.signposts.size())+1; }
    bool newRow(int row) const { return row==static_cast<int>(editor_.view_.signposts.size()); }
    void paintRowBackground(juce::Graphics& output,int,int width,int height,bool) override {
        desktop::paintEditorRegion(output,{0,0,width,height},"ChordMap signpost row background",
            [](juce::Graphics& g){g.fillAll(signpostBackground);});
    }
    void paintCell(juce::Graphics& output,int row,int column,int width,int height,bool) override {
        desktop::paintEditorRegion(output,{0,0,width,height},"ChordMap signpost cells",
            [&](juce::Graphics& g){paintSignpostCell(g,row,column,width,height);});
    }
    void paintSignpostCell(juce::Graphics& g,int row,int column,int width,int height) {
        const bool focused=row==focusRow_&&column==focusColumn_;
        g.fillAll(focused?juce::Colour(0xff0066b8):juce::Colours::white);
        g.setColour(juce::Colours::black);
        g.fillRect(width-1,0,1,height);g.fillRect(0,height-1,width,1);
        auto text=cellText(row,column);
        if(text.isEmpty())return;
        g.setColour(focused?juce::Colours::white:juce::Colours::black);
        auto style=column>=2&&column<=4?juce::Font::italic:juce::Font::plain;
        if(column==4&&row>=0&&static_cast<std::size_t>(row)<editor_.view_.signposts.size()){
            const auto& chord=editor_.view_.signposts[static_cast<std::size_t>(row)].chord;
            if(std::ranges::any_of(editor_.view_.nodes,[&](const auto& node){
                return (node.flags&(dm::chordMapStartSignpost|dm::chordMapEndSignpost))&&
                    dm::sameChordMapHarmony(node.chord,chord);
            }))style=juce::Font::bold;
        }
        g.setFont(juce::FontOptions(10.0f,style));
        g.drawFittedText(text,1,0,width-2,height-1,juce::Justification::centred,1);
    }
    juce::String getCellTooltip(int row,int column) override { return cellText(row,column); }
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
    juce::Component* refreshComponentForCell(int row,int column,bool,juce::Component* current) override {
        if(row>=0&&static_cast<std::size_t>(row)<editor_.view_.signposts.size()&&signpostGroupForColumn(column)){
            auto* cell=current?static_cast<GroupCell*>(current):new GroupCell(*this);
            cell->bind(row,column);
            return cell;
        }
        if(!newRow(row)||column!=4){delete current;return nullptr;}
        if(current)return current;
        auto* button=new NewSignpostCell;
        button->onClick=[this]{editor_.insertSignpost();};
        return button;
    }
    void cellClicked(int row,int column,const juce::MouseEvent& event) override {
        focusRow_=row;focusColumn_=column;repaint();
        editor_.clearPathPropertySelection();
        const auto signpost=static_cast<std::size_t>(row);
        if(event.mods.isPopupMenu()){
            if(column==4&&signpost<editor_.view_.signposts.size())
                showSignpostMenu(signpost,event.getScreenPosition());
            return;
        }
        if((column==2||column==3)&&signpost<editor_.view_.signposts.size()&&
            static_cast<std::size_t>(column-2)==editor_.view_.signposts[signpost].cadences.size())
            editor_.commit("Add Cadence Chord",[&](auto& root){dm::addDefaultChordMapCadence(root,signpost);});
        if(editor_.propertySelectionChanged)editor_.propertySelectionChanged(false);
    }
    void showSignpostMenu(std::size_t row,juce::Point<int> screenPosition) {
        enum {copy=1,paste,insert,remove,properties};
        static ProducerMenuLook look{210,ProducerMenuLook::Scope::popupAndSubmenus};
        juce::PopupMenu menu;
        menu.setLookAndFeel(&look);
        menu.addItem(copy,TRANS("Copy"));
        menu.addItem(paste,TRANS("Paste"),clipboard_.has_value());
        menu.addItem(insert,TRANS("Insert into Chordmap"));
        menu.addItem(remove,TRANS("Delete Chord"));
        menu.addSeparator();
        menu.addItem(properties,TRANS("Properties"));
        const auto options=juce::PopupMenu::Options{}.withTargetComponent(this)
            .withTargetScreenArea({screenPosition.x,screenPosition.y,1,1})
            .withParentComponent(getTopLevelComponent()).withMaximumNumColumns(1);
        menu.showMenuAsync(options,[safe=juce::Component::SafePointer<SignpostTable>(this),row](int action){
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
        });
    }
    void cellDoubleClicked(int row,int column,const juce::MouseEvent&) override {
        if(row<0||row>=static_cast<int>(editor_.view_.signposts.size())||signpostGroupForColumn(column))return;
        if(column>=2&&column<=4&&editor_.propertySelectionChanged){
            focusRow_=row;focusColumn_=column;repaint();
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
    HeaderLook headerLook_;
    std::optional<dm::CopiedChordMapSignpostChord> clipboard_;
    int focusRow_=0,focusColumn_=2;
};

class ChordMapEditor::Graph final:public juce::Component,public juce::DragAndDropTarget {
    class Port final:public juce::Button {
    public:
        Port(Graph& graph,ConnectionAddress address)
            :juce::Button(juce::String{}),graph_(graph),address_(address) {
            onClick=[this]{if(occupied_)graph_.pickConnection(address_);};
        }
        void bind(const juce::String& chord,bool occupied,bool selected) {
            occupied_=occupied;
            setTitle(chord+(occupied?" Connection ":" Add Connection")+
                (occupied?juce::String(static_cast<int>(address_.second)+1):juce::String{}));
            setWantsKeyboardFocus(occupied);
            setToggleState(selected,juce::dontSendNotification);
            repaint();
        }
    private:
        void mouseDown(const juce::MouseEvent& event) override {
            juce::Button::mouseDown(event);
            dragging_=false;
        }
        void mouseDrag(const juce::MouseEvent& event) override {
            if(event.mods.isLeftButtonDown()&&!event.mods.isPopupMenu()&&event.getDistanceFromDragStart()>=5){
                const auto position=event.getEventRelativeTo(&graph_).getPosition();
                if(std::exchange(dragging_,true))graph_.moveConnectionPreview(address_,position);
                else graph_.beginConnection(address_,position);
                return;
            }
            juce::Button::mouseDrag(event);
        }
        void mouseUp(const juce::MouseEvent& event) override {
            if(!std::exchange(dragging_,false)){juce::Button::mouseUp(event);return;}
            setState(buttonNormal);
            graph_.finishConnection(address_,event.getEventRelativeTo(&graph_).getPosition());
        }
        void paintButton(juce::Graphics& output,bool,bool) override {
            const auto bounds=getLocalBounds();
            desktop::paintEditorRegion(output,bounds,"ChordMap connection ports",[&](juce::Graphics& g){
                g.fillAll(juce::Colour(getToggleState()?0xffffea00:0xffc9c6d8));
                g.setColour(juce::Colours::white);
                g.fillRect(bounds.withHeight(1));
                g.fillRect(bounds.withWidth(1));
                g.setColour(juce::Colours::black);
                g.fillRect(bounds.withLeft(bounds.getRight()-1));
                g.fillRect(bounds.withTop(bounds.getBottom()-1));
            });
        }
        Graph& graph_;
        const ConnectionAddress address_;
        bool occupied_=false,dragging_=false;
    };
    class Node final:public juce::TextButton {
    public:
        Node(Graph& graph,std::uint16_t id):graph_(graph),id_(id){
            setClickingTogglesState(false);
            onClick=[this]{graph_.editor_.selectNode(id_,true);};
        }
        void bind(const dm::ChordMapNode& node,bool designer,bool selected) {
            designer_=designer;
            roles_=node.flags&(dm::chordMapStartSignpost|dm::chordMapEndSignpost);
            const auto label=designer_?signpostChordLabel(node.chord):nodeLabel(node);
            setButtonText(label);
            juce::String title=label;
            if(designer_&&(roles_&dm::chordMapStartSignpost))title+=" Start Signpost";
            if(designer_&&(roles_&dm::chordMapEndSignpost))title+=" End Signpost";
            setTitle(title);
            setToggleState(selected,juce::dontSendNotification);
            const auto count=designer_?node.connections.size()+1:0;
            while(ports_.size()>count)ports_.pop_back();
            while(ports_.size()<count){
                ports_.push_back(std::make_unique<Port>(graph_,ConnectionAddress{id_,ports_.size()}));
                addAndMakeVisible(*ports_.back());
            }
            for(std::size_t i=0;i<count;++i){
                const int top=(count==1?nodeHeight/2-4:8)+static_cast<int>(i)*portHeight;
                ports_[i]->setBounds(pathNodeWidth+1,top,portWidth,portHeight);
                ports_[i]->bind(label,i<node.connections.size(),graph_.selectedConnection_==ConnectionAddress{id_,i});
            }
            repaint();
        }
        int layoutWidth() const { return designer_?pathNodeWidth+connectionBoxWidth:nodeWidth; }
        int layoutHeight() const {return ports_.empty()?nodeHeight:std::max(nodeHeight,ports_.back()->getBottom());}
        juce::Rectangle<int> pathBody() const {return {getX(),getY(),pathNodeWidth,nodeHeight};}
        juce::Point<int> portCentre(std::size_t index) const {
            return getPosition()+ports_.at(index)->getBounds().getCentre();
        }
        juce::Point<float> portEnd(std::size_t index) const {
            return (portCentre(index)+juce::Point<int>{(portWidth+1)/2,0}).toFloat();
        }
        bool hitTest(int x,int y) override {
            if(!designer_||pathBody().withZeroOrigin().contains(x,y))
                return juce::TextButton::hitTest(x,y);
            return std::ranges::any_of(ports_,[x,y](const auto& port){
                return port->getBounds().contains(x,y);
            });
        }
        void mouseDown(const juce::MouseEvent& event) override {
            popupPressed_=designer_&&event.mods.isPopupMenu();
            if(popupPressed_)return;
            anchor_=getPosition();dragged_=false;juce::TextButton::mouseDown(event);
        }
        void mouseDrag(const juce::MouseEvent& event) override {
            if(popupPressed_)return;
            if(!dragged_&&event.getDistanceFromDragStart()<5)return;
            dragged_=true;
            if(isEndSignpost())return;
            const auto offset=event.getEventRelativeTo(&graph_).getOffsetFromDragStart();
            auto moved=anchor_+offset;
            moved.x=std::clamp(moved.x,0,std::min(20000,graph_.getWidth()-getWidth()));
            moved.y=std::clamp(moved.y,0,std::min(20000,graph_.getHeight()-getHeight()));
            setTopLeftPosition(moved);graph_.repaint();
        }
        void mouseUp(const juce::MouseEvent& event) override {
            if(popupPressed_){
                popupPressed_=false;
                graph_.openPathMenu(event,id_);
                return;
            }
            if(!dragged_){juce::TextButton::mouseUp(event);return;}
            setState(buttonNormal);
            dragged_=false;
            if(isEndSignpost()){
                graph_.selectEndFromBody(id_,event.getEventRelativeTo(&graph_).getMouseDownPosition());
                return;
            }
            const auto at=getPosition();
            if(at!=anchor_)graph_.editor_.moveNode(id_,{at.x,at.y});
        }
    private:
        bool isEndSignpost() const {return designer_&&(roles_&dm::chordMapEndSignpost);}
        void paintButton(juce::Graphics& output,bool over,bool down) override {
            if(!designer_){juce::TextButton::paintButton(output,over,down);return;}
            const auto body=juce::Rectangle<int>{0,0,pathNodeWidth,nodeHeight};
            desktop::paintEditorRegion(output,body,"ChordMap chord nodes",
                [&](juce::Graphics& g){paintNode(g,body);});
        }
        void paintNode(juce::Graphics& g,juce::Rectangle<int> body) const {
            const auto selected=getToggleState()||(graph_.marquee_&&graph_.marquee_->contains(pathBody()));
            g.setColour(juce::Colour(selected?0xffff0000:0xff004079));
            g.fillRect(body);
            g.setColour(juce::Colours::black);
            g.drawRect(body);
            int labelX=2;
            if(roles_&dm::chordMapStartSignpost){
                desktop::drawControlIcon(g, "chordmap-start-signpost", 0, 0);
                labelX=13;
            }
            if(roles_&dm::chordMapEndSignpost){
                desktop::drawControlIcon(g, "chordmap-end-signpost", labelX - 1, 0);
                labelX+=12;
            }
            g.setColour(juce::Colours::yellow);
            g.setFont(juce::FontOptions(12.0f,roles_?juce::Font::bold:juce::Font::plain));
            labelX=std::max(labelX,13);
            g.drawFittedText(getButtonText(),labelX,2,body.getWidth()-labelX-2,15,juce::Justification::centredLeft,1);
            if(hasKeyboardFocus(false))drawProducerFocusDots(g,body.reduced(2));
        }
        Graph& graph_;
        std::uint16_t id_;
        juce::Point<int> anchor_;
        std::vector<std::unique_ptr<Port>> ports_;
        std::uint32_t roles_=0;
        bool designer_=false,dragged_=false,popupPressed_=false;
    };
public:
    explicit Graph(ChordMapEditor& editor):editor_(editor) {
        setTitle("Chord Map Graph");
        setWantsKeyboardFocus(true);
    }
    void clearPathSelectAll() { allSelected_=false; }
    bool clearPropertySelection() {
        const bool changed=selectedConnection_.has_value()||chordPropertiesNode_.has_value();
        selectedConnection_.reset();
        chordPropertiesNode_.reset();
        return changed;
    }
    void refreshPropertySelection() {
        if(!pathConnection())selectedConnection_.reset();
        if(chordPropertiesNode_&&!nodeFor(*chordPropertiesNode_))chordPropertiesNode_.reset();
    }
    std::optional<dm::ChordMapChordAddress> pathChordProperties() const {
        if(editor_.detailsVisible_||!chordPropertiesNode_||!nodeFor(*chordPropertiesNode_))return {};
        return dm::ChordMapChordAddress{dm::ChordMapChordOwner::node,*chordPropertiesNode_};
    }
    std::optional<ConnectionSelection> pathConnection() const {
        if(!selectedConnection_||editor_.detailsVisible_)return {};
        const auto [source,index]=*selectedConnection_;
        const auto* node=nodeFor(source);
        if(!node||index>=node->connections.size())return {};
        return ConnectionSelection{*selectedConnection_,node->connections[index]};
    }
    std::optional<juce::Point<int>> cursor() const {return cursor_;}
    int signpostPairY(int endX) const {
        std::set<int> occupiedRows;
        for(const auto& [id,button]:nodes_){
            const auto area=button->getBounds();
            if(area.getX()>=pathNodeWidth+connectionBoxWidth&&
                (area.getX()>=endX+pathNodeWidth+connectionBoxWidth||area.getRight()<=endX))continue;
            for(int row=area.getY()/paletteRowHeight;row<=(area.getBottom()-1)/paletteRowHeight;++row){
                if(area.getY()<row*paletteRowHeight+nodeHeight)occupiedRows.insert(row);
            }
        }
        int row=0;
        while(occupiedRows.contains(row))++row;
        return row*paletteRowHeight;
    }
    void sync(int width,int height) {
        std::set<std::uint16_t> present;
        int canvasWidth=std::max(320,width),canvasHeight=std::max(230,height);
        if(!editor_.detailsVisible_){
            canvasWidth=std::max(canvasWidth,pathMeasures*beatsPerBar*beatWidth);
            canvasHeight=std::max(canvasHeight,paletteLead+static_cast<int>(editor_.view_.palette.size())*paletteRowHeight);
        }
        for(std::size_t i=0;i<editor_.view_.nodes.size();++i) {
            const auto& node=editor_.view_.nodes[i];
            present.insert(node.id);
            auto& button=nodes_[node.id];
            if(!button){button=std::make_unique<Node>(*this,node.id);addAndMakeVisible(*button);}
            button->bind(node,!editor_.detailsVisible_,
                editor_.selected_==node.id||(!editor_.detailsVisible_&&allSelected_));
            const auto ordinal=static_cast<int>(i);
            const auto initial=dm::ChordMapPosition{18+128*(ordinal%3),35+76*(ordinal/3)};
            const auto at=node.position.value_or(initial);
            button->setBounds(at.x,at.y,button->layoutWidth(),button->layoutHeight());
            canvasWidth=std::max(canvasWidth,at.x+button->getWidth()+68);
            canvasHeight=std::max(canvasHeight,at.y+button->getHeight()+68);
        }
        std::erase_if(nodes_,[&](const auto& entry){return !present.contains(entry.first);});
        setSize(canvasWidth,canvasHeight);
        repaint();
    }
    void paint(juce::Graphics& output) override {
        desktop::paintEditorRegion(output,getLocalBounds(),"ChordMap graph",
            [this](juce::Graphics& g){paintGraph(g);});
    }
    void paintGraph(juce::Graphics& g) const {
        const auto clip=g.getClipBounds();
        if(editor_.detailsVisible_){
            g.fillAll(juce::Colour(0xfff0f0f0));
            g.setColour(juce::Colour(0xffd9d9d9));
            for(int x=clip.getX()/16*16;x<clip.getRight();x+=16)g.drawVerticalLine(x,clip.getY(),clip.getBottom());
            for(int y=clip.getY()/16*16;y<clip.getBottom();y+=16)g.drawHorizontalLine(y,clip.getX(),clip.getRight());
        }else{
            const auto top=juce::Colour(cursor_?0xffffffc0:0xffbdbdbd);
            const auto bottom=juce::Colour(cursor_?0xfffffff2:0xffeeeeee);
            g.setGradientFill(juce::ColourGradient(top,0,0,bottom,0,
                static_cast<float>(editor_.graphViewport_.getHeight()),false));
            g.fillRect(clip);
            for(int beat=clip.getX()/beatWidth;beat*beatWidth<clip.getRight();++beat){
                g.setColour(beat%beatsPerBar==0?juce::Colours::black:juce::Colour(0xff6b7198));
                g.drawVerticalLine(beat*beatWidth,clip.getY(),clip.getBottom());
            }
        }
        for(const auto& source:editor_.view_.nodes) {
            const auto origin=nodes_.at(source.id)->getBounds().toFloat();
            for(std::size_t i=0;i<source.connections.size();++i) {
                const auto& edge=source.connections[i];
                const auto target=nodes_.find(edge.destination);
                if(!edge.destination||target==nodes_.end())continue;
                if(!editor_.detailsVisible_){
                    const ConnectionAddress address{source.id,i};
                    if(selectedConnection_!=address){
                        g.setColour(juce::Colours::black);
                        g.drawLine(pathLine(*nodes_.at(source.id),i,*target->second),1.0f);
                    }
                    continue;
                }
                const auto chosen=editor_.selected_==source.id&&editor_.page_.getSelectedId()==connectionsPage&&editor_.connection_==i;
                g.setColour(juce::Colour(chosen?0xff000080:0xff466178));
                if(edge.destination==source.id) {
                    const auto loop=juce::Rectangle<float>(origin.getCentreX()-14,origin.getY()-18,28,24);
                    g.drawEllipse(loop,chosen?2.0f:1.0f);
                    g.drawArrow({loop.getRight(),loop.getCentreY(),loop.getRight()-3,origin.getY()},1,6,6);
                    continue;
                }
                const auto end=target->second->getBounds().toFloat();
                const auto a=origin.getCentre(),b=end.getCentre();
                const auto delta=b-a;
                const auto originUnit=std::max(std::abs(delta.x)/(origin.getWidth()/2+3),std::abs(delta.y)/(nodeHeight/2.0f+3));
                const auto endUnit=std::max(std::abs(delta.x)/(end.getWidth()/2+3),std::abs(delta.y)/(nodeHeight/2.0f+3));
                if(originUnit<=1||endUnit<=1||1/originUnit+1/endUnit>=1)continue;
                const auto sideways=juce::Point<float>(-delta.y,delta.x)*(3.0f/delta.getDistanceFromOrigin());
                g.drawArrow({a+delta/originUnit+sideways,b-delta/endUnit+sideways},chosen?2.0f:1.2f,8,7);
            }
        }
        if(nodes_.empty()&&editor_.detailsVisible_){
            g.setColour(juce::Colours::black);
            g.drawText("Choose a palette chord, then click Add Chord.",16,14,312,24,juce::Justification::centredLeft);
        }
    }
private:
    struct ConnectionPreview {
        ConnectionAddress address;
        juce::Line<float> line;
    };
    static juce::Line<float> pathLine(const Node& start,std::size_t index,const Node& target) {
        const auto end=target.pathBody();
        return {start.portEnd(index),{static_cast<float>(end.getX()),static_cast<float>(end.getCentreY())}};
    }
    const dm::ChordMapNode* nodeFor(std::uint16_t id) const {
        const auto found=std::ranges::find(editor_.view_.nodes,id,&dm::ChordMapNode::id);
        return found==editor_.view_.nodes.end()?nullptr:&*found;
    }
    void pickConnection(ConnectionAddress address) {
        const auto [source,index]=address;
        const auto* node=nodeFor(source);
        if(!node||index>=node->connections.size())return;
        cursor_=nodes_.at(source)->portCentre(index);
        chordPropertiesNode_.reset();
        selectedConnection_=address;
        editor_.selected_.reset();
        allSelected_=false;
        editor_.configure();
        grabKeyboardFocus();
        if(editor_.propertySelectionChanged)editor_.propertySelectionChanged(false);
    }
    void selectEndFromBody(std::uint16_t id,juce::Point<int> origin) {
        selectAt(origin,id);
        chordPropertiesNode_=id;
        if(editor_.propertySelectionChanged)editor_.propertySelectionChanged(false);
    }
    void beginConnection(ConnectionAddress address,juce::Point<int> position) {
        const auto [source,index]=address;
        const auto* node=nodeFor(source);
        if(editor_.detailsVisible_||!node||index>node->connections.size())return;
        const auto& button=*nodes_.at(source);
        if(index<node->connections.size())pickConnection(address);
        else selectAt(button.portCentre(index),std::nullopt);
        preview_=ConnectionPreview{address,{button.portEnd(index),position.toFloat()}};
        repaint();
    }
    void moveConnectionPreview(ConnectionAddress address,juce::Point<int> position) {
        if(!preview_||preview_->address!=address)return;
        preview_->line.setEnd(position.toFloat());
        repaint();
    }
    void finishConnection(ConnectionAddress address,juce::Point<int> position) {
        if(!preview_||preview_->address!=address)return;
        preview_.reset();
        repaint();
        if(editor_.detailsVisible_||!editor_.graphViewport_.getViewArea().contains(position))return;
        const auto [source,index]=address;
        const auto* node=nodeFor(source);
        if(!node||index>node->connections.size())return;
        const auto target=std::find_if(nodes_.rbegin(),nodes_.rend(),[&](const auto& entry){
            return entry.first&&entry.first!=source&&entry.second->pathBody().contains(position);
        });
        if(target==nodes_.rend())return;
        const auto sourceBeat=nodes_.at(source)->getX()/beatWidth;
        const auto targetBeat=target->second->getX()/beatWidth;
        if(targetBeat<=sourceBeat)return;
        const auto destination=target->first;
        if(std::ranges::any_of(node->connections,[destination](const auto& edge){return edge.destination==destination;})){
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Chordmap Designer",
                "Multiple connections between chords are not allowed.","OK",this);
            return;
        }
        const bool redirect=index<node->connections.size();
        auto connection=redirect?node->connections[index]:dm::ChordMapConnection{};
        const bool variable=dm::chordMapEditMode(editor_.document->root())==dm::ChordMapEditMode::variable;
        if(!redirect||!variable){
            const auto beats=static_cast<std::uint16_t>(targetBeat-sourceBeat);
            connection.minBeats=variable?1:beats;
            connection.maxBeats=beats;
        }
        connection.destination=destination;
        if(editor_.commit(redirect?"Redirect Connection":"Add Connection",[&](auto& root){
            dm::setChordMapConnection(root,source,redirect?std::optional(index):std::nullopt,connection);
        }))pickConnection(address);
    }
    std::optional<std::size_t> paletteDropIndex(const SourceDetails& details) const {
        if(editor_.detailsVisible_||details.sourceComponent.get()!=editor_.pathPalette_.get()||
            !details.description.isInt())return {};
        const int index=static_cast<int>(details.description);
        if(index<0||static_cast<std::size_t>(index)>=editor_.view_.palette.size())return {};
        return static_cast<std::size_t>(index);
    }
    bool isInterestedInDragSource(const SourceDetails& details) override {
        return paletteDropIndex(details).has_value();
    }
    void itemDropped(const SourceDetails& details) override {
        if(const auto index=paletteDropIndex(details);index&&getLocalBounds().contains(details.localPosition))
            insertAt(details.localPosition,index);
    }
    void mouseDown(const juce::MouseEvent& event) override {
        if(!editor_.detailsVisible_&&!event.mods.isPopupMenu()){
            marqueePressed_=event.mods.isLeftButtonDown();
            selectAt(event.getPosition(),std::nullopt);
        }
    }
    void mouseDrag(const juce::MouseEvent& event) override {
        if(!marqueePressed_||event.getDistanceFromDragStart()<5)return;
        marquee_=juce::Rectangle<int>(event.getMouseDownPosition(),event.getPosition());
        repaint();
    }
    void mouseUp(const juce::MouseEvent& event) override {
        marqueePressed_=false;
        if(marquee_){marquee_.reset();repaint();}
        if(!editor_.detailsVisible_&&event.mods.isPopupMenu()&&!event.mouseWasDraggedSinceMouseDown())
            openPathMenu(event,std::nullopt);
    }
    void paintOverChildren(juce::Graphics& output) override {
        if(editor_.detailsVisible_)return;
        if(!selectedConnection_&&!preview_&&!marquee_&&!cursor_)return;
        desktop::paintEditorRegion(output,getLocalBounds(),"ChordMap graph selection",
            [this](juce::Graphics& g){paintGraphSelection(g);});
    }
    void paintGraphSelection(juce::Graphics& g) const {
        if(const auto selected=pathConnection()){
            const auto destination=nodes_.find(selected->connection.destination);
            if(selected->connection.destination&&destination!=nodes_.end()){
                const auto [source,index]=selected->address;
                g.setColour(juce::Colours::red);
                g.drawLine(pathLine(*nodes_.at(source),index,*destination->second),1.5f);
            }
        }
        g.setColour(juce::Colour(0xff31313a));
        if(preview_)g.drawLine(preview_->line,1.0f);
        if(marquee_){
            constexpr float dashes[]{2.0f,2.0f};
            const auto bounds=marquee_->toFloat();
            const std::array corners{bounds.getTopLeft(),bounds.getTopRight(),bounds.getBottomRight(),bounds.getBottomLeft()};
            for(std::size_t i=0;i<corners.size();++i)
                g.drawDashedLine({corners[i],corners[(i+1)%corners.size()]},dashes,2);
        }
        if(!cursor_)return;
        g.setColour(juce::Colour(0xffb10000));
        const auto clip=g.getClipBounds();
        g.drawVerticalLine(cursor_->x,static_cast<float>(clip.getY()),static_cast<float>(clip.getBottom()));
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(editor_.detailsVisible_)return false;
        if(key==juce::KeyPress::escapeKey&&(preview_||marqueePressed_)){
            preview_.reset();
            marquee_.reset();
            marqueePressed_=false;
            repaint();
            return true;
        }
        if(key==juce::KeyPress::insertKey&&cursor_){insertAt(*cursor_);return true;}
        if(key==juce::KeyPress::deleteKey&&hasSelection()){deleteSelection();return true;}
        if(key==juce::KeyPress('a',juce::ModifierKeys::commandModifier,0)&&!nodes_.empty()){selectAll();return true;}
        return false;
    }
    bool hasSelection() const { return allSelected_?!nodes_.empty():editor_.selectedNode()!=nullptr; }
    bool selects(std::uint16_t id) const { return allSelected_||editor_.selected_==id; }
    void selectAt(juce::Point<int> position,std::optional<std::uint16_t> node) {
        cursor_=position;
        if(node)editor_.selectNode(*node,false);
        else{
            const bool cleared=clearPropertySelection();
            allSelected_=false;
            editor_.selected_.reset();
            editor_.configure();
            if(cleared&&editor_.propertySelectionChanged)editor_.propertySelectionChanged(false);
        }
        editor_.repaint(editor_.pathRuler_);
        grabKeyboardFocus();
    }
    void selectAll() {
        allSelected_=true;
        editor_.configure();
    }
    void insertAt(juce::Point<int> position,std::optional<std::size_t> palette={}) {
        const int x=std::clamp(position.x,0,20000)/beatWidth*beatWidth;
        const int y=std::clamp(position.y,0,20000);
        std::uint16_t id=0;
        if(editor_.commit("Insert Chord",[&](auto& root){
            id=palette?dm::addChordMapNode(root,palette):dm::addDefaultChordMapNode(root);
            dm::setChordMapNodePosition(root,id,{x,y});
        })){
            if(palette){
                editor_.pathPalette_->deselectAllRows();
                if(!cursor_)cursor_=position;
                editor_.repaint(editor_.pathRuler_);
                grabKeyboardFocus();
            }
            editor_.selectNode(id,false);
        }
    }
    void deleteSelection() {
        editor_.commit("Delete Chord",[&](auto& root){
            for(const auto& node:editor_.view_.nodes)
                if(selects(node.id))dm::deleteChordMapNode(root,node.id);
        });
        allSelected_=false;
        editor_.configure();
    }
    void toggleSignpost(std::uint32_t role) {
        const bool start=role==dm::chordMapStartSignpost;
        editor_.commit(start?"Toggle Beginning Signpost":"Toggle End Signpost",[&](auto& root){
            for(const auto& node:editor_.view_.nodes)
                if(selects(node.id))dm::setChordMapNode(root,node.id,node.flags^role);
        });
    }
    void openPathMenu(const juce::MouseEvent& event,std::optional<std::uint16_t> node) {
        const auto at=event.getEventRelativeTo(this).getPosition();
        selectAt(at,node);
        enum {cut=1,copy,paste,all,insert,remove,toggleBeginning,toggleEnd,properties};
        static ProducerMenuLook look{274,ProducerMenuLook::Scope::popupAndSubmenus};
        juce::PopupMenu menu;
        menu.setLookAndFeel(&look);
        const auto item=[&](int id,const char* label,bool enabled,const juce::String& shortcut={}){
            juce::PopupMenu::Item entry(TRANS(label));
            entry.itemID=id;
            entry.isEnabled=enabled;
            entry.shortcutKeyDescription=shortcut;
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
        const auto screen=event.getScreenPosition();
        const auto options=juce::PopupMenu::Options{}.withTargetComponent(this)
            .withTargetScreenArea({screen.x,screen.y,1,1})
            .withParentComponent(getTopLevelComponent()).withMaximumNumColumns(1);
        menu.showMenuAsync(options,[safe=juce::Component::SafePointer<Graph>(this),at](int action){
            if(!safe)return;
            if(action==all)safe->selectAll();
            else if(action==insert)safe->insertAt(at);
            else if(action==remove)safe->deleteSelection();
            else if(action==toggleBeginning)safe->toggleSignpost(dm::chordMapStartSignpost);
            else if(action==toggleEnd)safe->toggleSignpost(dm::chordMapEndSignpost);
            else if(action==properties)safe->editor_.showDetails(chordPage);
        });
    }
    ChordMapEditor& editor_;
    std::map<std::uint16_t,std::unique_ptr<Node>> nodes_;
    std::optional<juce::Point<int>> cursor_;
    std::optional<ConnectionAddress> selectedConnection_;
    std::optional<ConnectionPreview> preview_;
    std::optional<juce::Rectangle<int>> marquee_;
    std::optional<std::uint16_t> chordPropertiesNode_;
    bool marqueePressed_=false;
    bool allSelected_=false;
};

ChordMapEditor::ChordMapEditor(std::shared_ptr<producer::project::Document> source)
    :DocumentEditor(std::move(source)),graph_(std::make_unique<Graph>(*this)){
    pathPalette_=std::make_unique<Palette>(*this);
    signpostTable_=std::make_unique<SignpostTable>(*this);
    pathPane_.setInterceptsMouseClicks(false,false);
    paneLayout_.setItemLayout(0,230,-1,-0.5);
    paneLayout_.setItemLayout(1,7,7,7);
    paneLayout_.setItemLayout(2,signpostColumnsWidth+4,-1,-0.5);
    for(auto* pane:std::initializer_list<juce::Component*>{&pathPane_,&paneDivider_,pathPalette_.get(),signpostTable_.get()})
        addAndMakeVisible(*pane);
    graphViewport_.setTitle("Chord Path");
    graphViewport_.recreateScrollbars();
    graphViewport_.getHorizontalScrollBar().setTitle("Chord Path horizontal position");
    graphViewport_.getVerticalScrollBar().setTitle("Chord Path vertical position");
    graphViewport_.setScrollBarThickness(17);
    graphViewport_.setSingleStepSizes(beatWidth,paletteRowHeight);
    pathHorizontal_.setTitle("Chord Path horizontal position");
    pathHorizontal_.setSingleStepSize(beatWidth);
    pathHorizontal_.addListener(this);
    addAndMakeVisible(pathHorizontal_);
    graphViewport_.setViewedComponent(graph_.get(),false);
    graphViewport_.scrolled=[this]{
        if(detailsVisible_)return;
        pathHorizontal_.setCurrentRangeStart(graphViewport_.getViewPositionX(),juce::dontSendNotification);
        if(!syncingPathScroll_){
            const juce::ScopedValueSetter sync(syncingPathScroll_,true);
            pathPalette_->getViewport()->setViewPosition(0,graphViewport_.getViewPositionY());
        }
        repaint(pathRuler_);
    };
    formViewport_.setViewedComponent(&form_,false);formViewport_.setScrollBarsShown(true,false);
    for(auto* item:std::initializer_list<juce::Component*>{&graphViewport_,&formViewport_,&palette_,&node_,&page_,&record_,
        &layer_,&destination_,&cadence_,&status_,&addNode_,&apply_,&add_,&remove_,&addCadence_,&removeCadence_,
        &chordKeys_,&scaleKeys_,&chordKeysLabel_,&scaleKeysLabel_})
        addAndMakeVisible(item);
    palette_.setTitle("Chord Palette");node_.setTitle("Graph Node");page_.setTitle("ChordMap Properties");
    layer_.setTitle("SubChord Layer");destination_.setTitle("Connection Destination");cadence_.setTitle("Cadence");
    page_.addItemList({"Map","Chord","Connections","SignPosts","Palette"},1);page_.setSelectedId(mapPage,juce::dontSendNotification);
    status_.setFont(juce::FontOptions(12));status_.setJustificationType(juce::Justification::centredLeft);
    chordKeysLabel_.setText("Chord Structure",juce::dontSendNotification);
    for(auto* label:{&chordKeysLabel_,&scaleKeysLabel_})label->setFont(juce::FontOptions(12));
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
    setSize(780,570);refreshDocument();
}
ChordMapEditor::~ChordMapEditor(){
    pathHorizontal_.removeListener(this);
    graphViewport_.scrolled=nullptr;
    graphViewport_.setViewedComponent(nullptr,false);formViewport_.setViewedComponent(nullptr,false);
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
    pathPalette_->updateContent();
    signpostTable_->updateContent();
    setName(title());configure();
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
        signpostTable_->grabKeyboardFocus();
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
        const auto visible=graphViewport_.getViewArea();
        if(!visible.contains(0,rowY))graphViewport_.setViewPosition(0,rowY);
    }
}
juce::PopupMenu ChordMapEditor::chordMapMenu() {
    juce::PopupMenu menu;
    const auto safe=juce::Component::SafePointer(this);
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
    for(auto* pane:std::initializer_list<juce::Component*>{&pathPane_,&paneDivider_,pathPalette_.get(),signpostTable_.get()})
        pane->setVisible(!detailsVisible_);
    pathHorizontal_.setVisible(!detailsVisible_);
    graphViewport_.setScrollBarsShown(true,detailsVisible_,false,!detailsVisible_);
    for(auto* detail:std::initializer_list<juce::Component*>{&formViewport_,&palette_,&node_,&page_,&addNode_,&apply_})
        detail->setVisible(detailsVisible_);
    if(!detailsVisible_)
        for(auto* detail:std::initializer_list<juce::Component*>{&record_,&destination_,&layer_,&cadence_,&status_,
                &add_,&remove_,&addCadence_,&removeCadence_,&chordKeys_,&scaleKeys_,&chordKeysLabel_,&scaleKeysLabel_})
            detail->setVisible(false);
    configuring_=false;
    resized();
    repaint();
}
void ChordMapEditor::resized() {
    if(!detailsVisible_){layoutDesigner();return;}
    auto area=getLocalBounds().reduced(8);
    auto top=area.removeFromTop(26);
    palette_.setBounds(top.removeFromLeft(118));top.removeFromLeft(6);addNode_.setBounds(top.removeFromLeft(100));
    top.removeFromLeft(8);node_.setBounds(top.removeFromLeft(std::min(164,top.getWidth())));
    area.removeFromTop(6);
    auto side=area.removeFromRight(std::clamp(area.getWidth()/2,270,340));
    area.removeFromRight(8);graphViewport_.setBounds(area);
    graph_->sync(graphViewport_.getMaximumVisibleWidth()-14,graphViewport_.getMaximumVisibleHeight()-14);
    page_.setBounds(side.removeFromTop(25));side.removeFromTop(4);
    for(auto* box:{&record_,&destination_,&layer_})if(box->isVisible()){box->setBounds(side.removeFromTop(24));side.removeFromTop(4);}
    auto actions=side.removeFromBottom(26);
    apply_.setBounds(actions.removeFromLeft(62));actions.removeFromLeft(4);
    if(add_.isVisible()){add_.setBounds(actions.removeFromLeft(std::min(119,actions.getWidth()/2)));actions.removeFromLeft(4);}
    if(remove_.isVisible())remove_.setBounds(actions);
    if(cadence_.isVisible()){
        side.removeFromBottom(4);auto row=side.removeFromBottom(25);
        cadence_.setBounds(row.removeFromLeft(row.getWidth()/3));row.removeFromLeft(4);
        addCadence_.setBounds(row.removeFromLeft(row.getWidth()/2));removeCadence_.setBounds(row);
    }
    if(status_.isVisible())status_.setBounds(side.removeFromBottom(24));
    if(scaleKeys_.isVisible()){
        auto labels=side.removeFromTop(18),keys=side.removeFromTop(38);
        if(chordKeys_.isVisible()){
            const auto width=keys.getWidth()*3/4-7;
            chordKeysLabel_.setBounds(labels.removeFromLeft(width));labels.removeFromLeft(7);
            chordKeys_.setBounds(keys.removeFromLeft(width));keys.removeFromLeft(7);
        }
        scaleKeysLabel_.setBounds(labels);scaleKeys_.setBounds(keys);
        side.removeFromTop(5);
    }
    formViewport_.setBounds(side);
    form_.setSize(std::max(100,side.getWidth()-15),std::max(245,side.getHeight()));
    form_.resized();
}
void ChordMapEditor::layoutDesigner() {
    const auto bounds=getLocalBounds().reduced(4);
    juce::Component* panes[]{&pathPane_,&paneDivider_,signpostTable_.get()};
    paneLayout_.layOutComponents(panes,3,bounds.getX(),bounds.getY(),bounds.getWidth(),bounds.getHeight(),false,true);
    auto path=pathPane_.getBounds().reduced(3);
    pathHorizontal_.setBounds(path.removeFromBottom(17));
    auto ruler=path.removeFromTop(33);
    constexpr int paletteWidth=80;
    paletteHeading_=ruler.removeFromLeft(paletteWidth);
    pathRuler_=ruler.withTrimmedRight(17);
    auto palette=path.removeFromLeft(paletteWidth);
    graphViewport_.setBounds(path);
    graph_->sync(path.getWidth()-17,path.getHeight());
    pathHorizontal_.setRangeLimits(0,graph_->getWidth(),juce::dontSendNotification);
    const auto visible=graphViewport_.getViewArea();
    pathHorizontal_.setCurrentRange(visible.getX(),visible.getWidth(),juce::dontSendNotification);
    pathPalette_->setBounds(palette.withTrimmedTop(paletteLead));
}
void ChordMapEditor::scrollBarMoved(juce::ScrollBar*,double start) {
    graphViewport_.setViewPosition(static_cast<int>(std::lround(start)),graphViewport_.getViewPositionY());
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
void ChordMapEditor::paint(juce::Graphics& output){
    desktop::paintEditorRegion(output,getLocalBounds(),"ChordMap editor background",[](juce::Graphics& g){
        g.fillAll(juce::Colour(0xffc0c0c0));
    });
    if(detailsVisible_)return;
    const auto bounds=pathRuler_.getUnion(paletteHeading_.withHeight(paletteHeading_.getHeight()+paletteLead));
    desktop::paintEditorRegion(output,bounds,"ChordMap ruler",[this](juce::Graphics& g){paintPathRuler(g);});
}
void ChordMapEditor::paintPathRuler(juce::Graphics& g) {
    g.setColour(juce::Colour(0xffdfdcf5));
    g.fillRect(paletteHeading_.withHeight(paletteHeading_.getHeight()+paletteLead));
    g.setColour(juce::Colours::black);
    g.drawRect(paletteHeading_);
    g.setFont(juce::FontOptions(12.0f,juce::Font::bold));
    g.drawText("4/4",paletteHeading_.reduced(2,0).withHeight(16),juce::Justification::centredLeft);
    juce::Graphics::ScopedSaveState clip(g);
    g.reduceClipRegion(pathRuler_);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffbdbdbd),0,static_cast<float>(pathRuler_.getY()),
        juce::Colours::white,0,static_cast<float>(pathRuler_.getBottom()),false));
    g.fillRect(pathRuler_);
    const auto left=graphViewport_.getViewPositionX();
    const auto barY=pathRuler_.getBottom()-16;
    for(int beat=left/beatWidth; ;++beat){
        const auto x=pathRuler_.getX()+beat*beatWidth-left;
        if(x>=pathRuler_.getRight())break;
        const bool bar=beat%beatsPerBar==0;
        g.setColour(bar?juce::Colours::black:juce::Colour(0xff6b7198));
        g.drawVerticalLine(x,pathRuler_.getY(),pathRuler_.getBottom());
        if(bar)g.drawText(juce::String(beat/beatsPerBar+1),x+2,barY,beatWidth,15,juce::Justification::centredLeft);
    }
    if(const auto cursor=graph_->cursor()){
        g.setColour(juce::Colour(0xffb10000));
        g.drawVerticalLine(pathRuler_.getX()+cursor->x-left,
            static_cast<float>(pathRuler_.getY()),static_cast<float>(pathRuler_.getBottom()));
    }
    g.setColour(juce::Colours::black);
    g.drawRect(pathRuler_);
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
