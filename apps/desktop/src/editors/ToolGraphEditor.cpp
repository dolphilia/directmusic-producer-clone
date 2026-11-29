#include "ToolGraphEditor.h"
#include "PChannelListDialog.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"

#include <producer/formats/audio_path.h>
#include <producer/formats/directmusic.h>
#include <producer/formats/param_control.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <locale>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace dm=producer::formats::directmusic;
namespace {
constexpr auto selectionColour=0xff000080u;
constexpr auto cellColour=0xff1746d8u;
constexpr auto graphRowHeight=22;
constexpr auto graphInset=6;
constexpr auto dividerWidth=5;
constexpr auto minGroups=92;
constexpr auto maxGroups=310;
constexpr auto minMatrix=112;
constexpr auto minPalette=96;
constexpr auto maxPalette=320;

juce::KeyPress insertGroupKey() {
    if(juce::KeyPress::insertKey>0)return juce::KeyPress(juce::KeyPress::insertKey);
    return juce::KeyPress('i',juce::ModifierKeys::commandModifier|juce::ModifierKeys::shiftModifier,0);
}

juce::String channelsText(const std::vector<std::uint32_t>& channels,bool ranges=false) {
    juce::StringArray parts;
    for(std::size_t i=0;i<channels.size();++i){
        auto number=juce::String(static_cast<juce::int64>(channels[i])+1);
        if(ranges){
            const auto first=i;
            while(i+1<channels.size()&&std::uint64_t(channels[i])+1==channels[i+1])++i;
            if(i!=first)number+="-"+juce::String(static_cast<juce::int64>(channels[i])+1);
        }
        parts.add(number);
    }
    return parts.joinIntoString(", ");
}
std::vector<std::uint32_t> parseChannels(const juce::String& text) {
    std::vector<std::uint32_t> result;
    for(const auto& item:juce::StringArray::fromTokens(text,",","")){
        const auto value=item.trim().toStdString();
        const auto* end=value.data()+value.size();
        std::uint32_t channel=0;
        const auto parsed=std::from_chars(value.data(),end,channel);
        if(parsed.ec!=std::errc{}||parsed.ptr!=end||!channel||channel>dm::paramAllChannels)
            throw std::runtime_error("Enter 1-based PChannels separated by commas, All, or None");
        if(std::ranges::find(result,channel-1)!=result.end())
            throw std::runtime_error("Enter each PChannel once");
        result.push_back(channel-1);
    }
    return result;
}
juce::String guidText(const producer::formats::Guid& guid) {
    const auto part=[&](std::size_t from,std::size_t count,bool reverse) {
        juce::String text;
        for(std::size_t i=0;i<count;++i)
            text+=juce::String::toHexString(guid[from+(reverse?count-i-1:i)]).paddedLeft('0',2);
        return text;
    };
    return (part(0,4,true)+"-"+part(4,2,true)+"-"+part(6,2,true)+"-"+part(8,2,false)+"-"+part(10,6,false)).toUpperCase();
}
bool editable(const dm::ToolInstance& tool) {
    try{(void)dm::velocityToolGain(tool);return true;}
    catch(const std::runtime_error&){return false;}
}
void paintListText(juce::Graphics& output,const juce::String& text,int w,int h,bool selected) {
    desktop::paintEditorRegion(output, {0, 0, w, h}, "ToolGraph group and palette rows", [&](juce::Graphics& g) {
        g.fillAll(selected?juce::Colour(selectionColour):juce::Colours::white);
        g.setColour(selected?juce::Colours::white:juce::Colours::black);
        g.setFont(juce::FontOptions(12));
        g.drawText(text,5,0,w-10,h,juce::Justification::centredLeft,true);
    });
}
}

class ToolGraphEditor::Groups final : private juce::ListBoxModel,private juce::KeyListener {
    ToolGraphEditor& owner_;
public:
    explicit Groups(ToolGraphEditor& owner):owner_(owner),list("PChannel Group",this){
        list.setTitle("PChannel Group");
        list.setMultipleSelectionEnabled(true);
        list.addKeyListener(this);
        list.setRowHeight(graphRowHeight);
        list.setOutlineThickness(1);
        list.setColour(juce::ListBox::outlineColourId,juce::Colours::grey);
    }
    ~Groups() override{list.removeKeyListener(this);list.setModel(nullptr);}
    juce::ListBox list;
    void selectAll() {
        juce::SparseSet<int> rows;
        const auto first=1-owner_.firstGroupRow();
        if(first<getNumRows())rows.addRange({first,getNumRows()});
        list.setSelectedRows(rows);
    }
    std::vector<std::size_t> selectedGroups() const {
        std::vector<std::size_t> groups;
        const auto rows=list.getSelectedRows();
        for(int i=0;i<rows.size();++i){
            const auto group=rows[i]+owner_.firstGroupRow();
            if(group>0)groups.push_back(static_cast<std::size_t>(group-1));
        }
        return groups;
    }
private:
    bool keyPressed(const juce::KeyPress& key,juce::Component*) override {
        if(!owner_.valid_)return false;
        if(key==juce::KeyPress('a',juce::ModifierKeys::commandModifier,0))selectAll();
        else if(key==insertGroupKey())owner_.editGroup({});
        else return false;
        return true;
    }
    void deleteKeyPressed(int) override {owner_.removeGroups(selectedGroups());}
    int getNumRows() override{return owner_.groupRowCount();}
    juce::String getNameForRow(int row) override{return owner_.groupName(row+owner_.firstGroupRow());}
    juce::String getTooltipForRow(int row) override{return getNameForRow(row);}
    void paintListBoxItem(int row,juce::Graphics& g,int w,int h,bool selected) override {
        if(row<getNumRows())paintListText(g,getNameForRow(row),w,h,selected);
    }
    void selectedRowsChanged(int row) override {
        owner_.group_=row>=0?row+owner_.firstGroupRow():0;
        owner_.syncControls();
    }
    void listBoxItemClicked(int row,const juce::MouseEvent& e) override {
        if(e.mods.isPopupMenu())owner_.groupMenu(row+owner_.firstGroupRow(),e.getScreenPosition());
    }
    void backgroundClicked(const juce::MouseEvent& e) override{
        if(e.mods.isPopupMenu())owner_.groupMenu(0,e.getScreenPosition());
    }
    void listBoxItemDoubleClicked(int row,const juce::MouseEvent&) override{returnKeyPressed(row);}
    void returnKeyPressed(int row) override {
        if(row<0||row>=getNumRows())return;
        const auto group=row+owner_.firstGroupRow();
        if(group>0)owner_.editGroup(static_cast<std::size_t>(group-1));
    }
    void listWasScrolled() override{owner_.syncScroll(list);}
};

class ToolGraphEditor::Palette final : private juce::ListBoxModel {
    ToolGraphEditor& owner_;
public:
    explicit Palette(ToolGraphEditor& owner):owner_(owner),list("Tool Palette",this){
        list.setTitle("Tool Palette");
        list.setRowHeight(graphRowHeight);
        list.setOutlineThickness(1);
        list.setColour(juce::ListBox::outlineColourId,juce::Colours::grey);
    }
    ~Palette() override{list.setModel(nullptr);}
    juce::ListBox list;
private:
    int getNumRows() override{return 1;}
    juce::String getNameForRow(int) override{return "Velocity Tool";}
    void paintListBoxItem(int row,juce::Graphics& g,int w,int h,bool selected) override{
        if(row==0)paintListText(g,getNameForRow(row),w,h,selected);
    }
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rows) override{
        return owner_.valid_&&rows.contains(0)?juce::var("ToolGraphVelocity"):juce::var{};
    }
    void listBoxItemDoubleClicked(int row,const juce::MouseEvent&) override{returnKeyPressed(row);}
    void returnKeyPressed(int row) override{
        if(row==0)owner_.insertTool(owner_.tools_.size(),owner_.group_);
    }
};

class ToolGraphEditor::Matrix final : private juce::TableListBoxModel, private juce::TableHeaderComponent::Listener {
    class GraphHeader final : public juce::TableHeaderComponent {
    public:
        explicit GraphHeader(ToolGraphEditor& owner):owner_(owner){
            setPopupMenuActive(false);
            setLookAndFeel(&look_);
        }
        ~GraphHeader() override {setLookAndFeel(nullptr);}
        void mouseDown(const juce::MouseEvent& e) override {
            const auto id=getColumnIdAtX(e.x);
            const auto column=id>0?std::optional<std::size_t>(id-1):std::nullopt;
            owner_.selectTool(column);
            if(e.mods.isPopupMenu())owner_.toolMenu(column);
            else TableHeaderComponent::mouseDown(e);
        }
        void mouseDoubleClick(const juce::MouseEvent& e) override {
            const auto id=getColumnIdAtX(e.x);
            if(id>0&&!e.mods.isPopupMenu())owner_.showToolProperties();
        }
    private:
        ToolGraphEditor& owner_;
        ProducerTableHeaderLook look_;
    };
    class Table final : public juce::TableListBox,public juce::DragAndDropTarget {
    public:
        Table(ToolGraphEditor& owner,juce::TableListBoxModel& model):TableListBox("Tool assignments",&model),owner_(owner){
            setTitle("Tool assignments");
            setHeader(std::make_unique<GraphHeader>(owner));
            setHeaderHeight(graphRowHeight);
            setRowHeight(graphRowHeight);
            setOutlineThickness(1);
            setColour(juce::ListBox::outlineColourId,juce::Colours::grey);
            addAndMakeVisible(empty_);
            empty_.setInterceptsMouseClicks(false,false);
            empty_.setJustificationType(juce::Justification::centredLeft);
            empty_.setFont(juce::FontOptions(12));
        }
        void resized() override {
            TableListBox::resized();
            empty_.setBounds(getLocalBounds().reduced(4,0).removeFromTop(graphRowHeight));
        }
        void refreshHint(){
            empty_.setVisible(owner_.valid_&&owner_.tools_.empty());
            empty_.toFront(false);
        }
        bool isInterestedInDragSource(const SourceDetails& details) override{
            return owner_.valid_&&details.description.toString()=="ToolGraphVelocity"&&details.sourceComponent&&
                details.sourceComponent->findParentComponentOfClass<ToolGraphEditor>()==&owner_;
        }
        void itemDropped(const SourceDetails& details) override {
            if(!isInterestedInDragSource(details))return;
            const auto x=getHeader().getLocalPoint(this,details.localPosition).x;
            const auto id=getHeader().getColumnIdAtX(x);
            const auto at=id>0?static_cast<std::size_t>(id-1):owner_.tools_.size();
            const auto row=getRowContainingPosition(details.localPosition.x,details.localPosition.y);
            owner_.insertTool(at,row>=0?row+owner_.firstGroupRow():owner_.group_);
        }
    private:
        ToolGraphEditor& owner_;
        juce::Label empty_{{},"<Drop tools from Tool Palette here>"};
    };
    class Cell final : public juce::Button {
    public:
        explicit Cell(ToolGraphEditor& owner):Button("Assignment"),owner_(owner){
            onClick=[this]{owner_.toggleAssignment(row_,column_);};
        }
        void show(int row,std::size_t column) {
            row_=row;
            column_=column;
            const auto state=owner_.assignment(row,column);
            setTitle(owner_.names_[static_cast<int>(column)]+" / "+owner_.groupName(row)+
                (state==Assignment::on?" / On":state==Assignment::partial?" / Partial":" / Off"));
            setToggleState(state==Assignment::on,juce::dontSendNotification);
            repaint();
        }
        void mouseDown(const juce::MouseEvent& e) override{
            popup_=e.mods.isPopupMenu();
            if(popup_)owner_.toolMenu(column_);
            else Button::mouseDown(e);
        }
        void mouseUp(const juce::MouseEvent& e) override{
            if(!popup_)Button::mouseUp(e);
        }
        void paintButton(juce::Graphics& output,bool hover,bool down) override{
            const auto box=getLocalBounds();
            desktop::paintEditorRegion(output, box, "ToolGraph assignment cells", [&](juce::Graphics& g) {
                g.fillAll(juce::Colours::white);
                g.setColour(juce::Colour(0xff8d8d8d));
                g.drawRect(box);
                const auto state=owner_.assignment(row_,column_);
                if(state!=Assignment::off){
                    g.setColour(juce::Colour(state==Assignment::on?cellColour:0xff8eabe9));
                    g.fillRect(box.reduced(2));
                }
                if(hover||down||hasKeyboardFocus(false)||owner_.tool_==column_){
                    g.setColour(juce::Colour(selectionColour));
                    g.drawRect(box.reduced(1));
                }
            });
        }
    private:
        ToolGraphEditor& owner_;
        int row_=0;
        std::size_t column_=0;
        bool popup_=false;
    };
    ToolGraphEditor& owner_;
    int dragged_=0;
    std::uint64_t dragRevision_=0;
public:
    explicit Matrix(ToolGraphEditor& owner):owner_(owner),table(owner,*this){table.getHeader().addListener(this);}
    ~Matrix() override{
        table.getHeader().removeListener(this);
        table.setModel(nullptr);
    }
    Table table;
    void refresh(){
        auto& header=table.getHeader();
        const auto count=static_cast<int>(owner_.tools_.size());
        for(int id=header.getNumColumns(false);id>count;--id)header.removeColumn(id);
        for(int id=1;id<=count;++id){
            const auto& name=owner_.names_[id-1];
            if(header.getIndexOfColumnId(id,false)<0)
                header.addColumn(name,id,118,72,320,juce::TableHeaderComponent::visible|
                    juce::TableHeaderComponent::resizable|juce::TableHeaderComponent::draggable);
            else{
                header.setColumnName(id,name);
                header.moveColumn(id,id-1);
            }
        }
        table.updateContent();
        table.refreshHint();
        table.repaint();
    }
private:
    int getNumRows() override{return owner_.groupRowCount();}
    void paintRowBackground(juce::Graphics& output,int,int width,int height,bool) override{
        desktop::paintEditorRegion(output, {0, 0, width, height}, "ToolGraph matrix rows",
                                   [](juce::Graphics& g) { g.fillAll(juce::Colours::white); });
    }
    void paintCell(juce::Graphics&,int,int,int,int,bool) override{}
    juce::Component* refreshComponentForCell(int row,int id,bool,juce::Component* old) override{
        if(row>=getNumRows()||id<=0||static_cast<std::size_t>(id)>owner_.tools_.size()){delete old;return nullptr;}
        auto* cell=old?static_cast<Cell*>(old):new Cell(owner_);
        cell->show(row+owner_.firstGroupRow(),static_cast<std::size_t>(id-1));
        return cell;
    }
    void listWasScrolled() override{owner_.syncScroll(table);}
    void tableColumnsChanged(juce::TableHeaderComponent*) override{}
    void tableColumnsResized(juce::TableHeaderComponent*) override{}
    void tableSortOrderChanged(juce::TableHeaderComponent*) override{}
    void tableColumnDraggingChanged(juce::TableHeaderComponent* header,int id) override{
        if(id){
            dragged_=id;
            dragRevision_=owner_.document->revision();
        }else if(const auto from=std::exchange(dragged_,0);from){
            const auto to=header->getIndexOfColumnId(from,true);
            if(to<0||from-1==to)return;
            juce::MessageManager::callAsync([safe=juce::Component::SafePointer<ToolGraphEditor>(&owner_),revision=dragRevision_,from,to]{
                if(!safe)return;
                if(safe->document->revision()==revision)safe->moveTool(static_cast<std::size_t>(from-1),static_cast<std::size_t>(to));
                else safe->refreshDocument();
            });
        }
    }
};

ToolGraphEditor::ToolGraphEditor(std::shared_ptr<producer::project::Document> owner,Location place)
    :DocumentEditor(std::move(owner)),location(place) {
    groupList_=std::make_unique<Groups>(*this);
    matrix_=std::make_unique<Matrix>(*this);
    palette_=std::make_unique<Palette>(*this);
    for(auto* child:std::initializer_list<juce::Component*>{&groupList_->list,&matrix_->table,&palette_->list,
        &leftDivider_,&rightDivider_,&groupHeading_,&paletteHeading_,&name_,&notice_,&assign_,&assignPath_,
        &addGroup_,&editGroup_,&addTool_,&properties_,&removeTool_,&earlier_,&later_})addAndMakeVisible(child);
    groupHeading_.setText("PChannel Group",juce::dontSendNotification);
    paletteHeading_.setText("Tool Palette",juce::dontSendNotification);
    for(auto* label:{&groupHeading_,&paletteHeading_}){
        label->setFont(juce::FontOptions(12));
        label->setColour(juce::Label::backgroundColourId,juce::Colour(0xffd4d0c8));
    }
    name_.setTitle("ToolGraph Name");
    useReskiaTextEditor(name_, "ToolGraph name");
    name_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
    name_.onReturnKey=[this]{
        const auto name=name_.getText().trim().toStdString();
        if(!name.empty())commit("ToolGraph Name",[&](auto& root){dm::setDocumentName(root,name);});
    };
    name_.onEscapeKey=[this]{name_.setText(graphName_,false);};
    assign_.onClick=[this]{if(assignToPrimary)assignToPrimary();};
    assignPath_.onClick=[this]{if(assignToAudioPath)assignToAudioPath();};
    addGroup_.onClick=[this]{editGroup({});};
    editGroup_.onClick=[this]{if(group_>0)editGroup(static_cast<std::size_t>(group_-1));};
    addTool_.onClick=[this]{insertTool(tools_.size(),group_);};
    properties_.onClick=[this]{showToolProperties();};
    removeTool_.onClick=[this]{removeTool();};
    earlier_.setTitle("Move Tool Earlier");
    later_.setTitle("Move Tool Later");
    earlier_.onClick=[this]{if(tool_&&*tool_>0)moveTool(*tool_,*tool_-1);};
    later_.onClick=[this]{if(tool_&&*tool_+1<tools_.size())moveTool(*tool_,*tool_+1);};
    split_.setItemLayout(0,minGroups,maxGroups,142);
    split_.setItemLayout(1,dividerWidth,dividerWidth,dividerWidth);
    split_.setItemLayout(2,minMatrix,-1,-.6);
    split_.setItemLayout(3,dividerWidth,dividerWidth,dividerWidth);
    split_.setItemLayout(4,minPalette,maxPalette,144);
    leftDivider_.addMouseListener(this,false);
    rightDivider_.addMouseListener(this,false);
    setSize(770,380);
    refreshDocument();
}
ToolGraphEditor::~ToolGraphEditor()=default;

bool ToolGraphEditor::hasPChannelGroupFocus() const {
    return groupList_->list.hasKeyboardFocus(true);
}

const ToolGraphEditor::Chunk* ToolGraphEditor::graph(const Chunk& root) const {
    if(isRootEditor())return &root;
    const auto* owner=location==Location::segmentAudioPath?dm::embeddedAudioPath(root):&root;
    return owner?dm::embeddedToolGraph(*owner):nullptr;
}
std::string ToolGraphEditor::title() const {
    if(isRootEditor())return DocumentEditor::title();
    const auto kind=TRANS("ToolGraph");
    return (kind+": "+(graphName_.empty()?kind:juce::String(graphName_))).toStdString();
}
void ToolGraphEditor::refreshDocument() {
    valid_=false;
    tools_.clear();groups_.clear();names_.clear();graphName_.clear();
    notice_.setText({},juce::dontSendNotification);
    try{
        const auto* root=graph(document->root());
        if(!root)throw std::runtime_error("The embedded ToolGraph has been removed");
        graphName_=dm::documentName(*root);
        tools_=dm::inspectToolGraph(*root);
        groups_=dm::toolPChannelGroups(*root,tools_);
        std::set<std::string> used;
        for(const auto& tool:tools_)if(!tool.name.empty())used.insert(tool.name);
        std::size_t unknown=0,nextVelocity=1;
        for(const auto& tool:tools_){
            if(!tool.name.empty())names_.add(tool.name);
            else if(tool.classId==dm::velocityToolClass){
                std::string name;
                do{name="Velocity Tool "+std::to_string(nextVelocity++);}while(!used.insert(name).second);
                names_.add(name);
            }else names_.add("Unsupported Tool "+juce::String(++unknown));
        }
        valid_=true;
    }catch(const std::exception& e){
        tools_.clear();groups_.clear();names_.clear();
        notice_.setText(e.what(),juce::dontSendNotification);
    }
    if(!name_.hasKeyboardFocus(true))name_.setText(graphName_,false);
    if(tool_&&*tool_>=tools_.size())tool_.reset();
    group_=std::clamp(group_,0,static_cast<int>(groups_.size()));
    groupList_->list.updateContent();
    if(valid_)groupList_->list.selectRow(group_-firstGroupRow(),true);
    matrix_->refresh();
    syncControls();
}
void ToolGraphEditor::syncControls() {
    name_.setEnabled(valid_);
    assign_.setEnabled(valid_&&bool(assignToPrimary));
    assignPath_.setEnabled(valid_&&bool(assignToAudioPath));
    addGroup_.setEnabled(valid_);
    editGroup_.setEnabled(valid_&&group_>0);
    addTool_.setEnabled(valid_);
    properties_.setEnabled(valid_&&tool_.has_value());
    removeTool_.setEnabled(valid_&&tool_.has_value());
    earlier_.setEnabled(tool_&&*tool_>0);
    later_.setEnabled(tool_&&*tool_+1<tools_.size());
    if(valid_){
        const bool unsupported=tool_&&!editable(tools_[*tool_]);
        notice_.setText(unsupported?"Unsupported Tool. Its stored data is retained.":juce::String{},juce::dontSendNotification);
    }
}
void ToolGraphEditor::selectTool(std::optional<std::size_t> tool){
    tool_=tool&&*tool<tools_.size()?tool:std::nullopt;
    matrix_->table.repaint();
    syncControls();
}
void ToolGraphEditor::syncScroll(juce::ListBox& source){
    if(syncingScroll_||!groupList_||!matrix_)return;
    syncingScroll_=true;
    auto* target=(&source==&matrix_->table?groupList_->list.getViewport():matrix_->table.getViewport());
    target->setViewPosition(target->getViewPositionX(),source.getViewport()->getViewPositionY());
    syncingScroll_=false;
}
int ToolGraphEditor::firstGroupRow() const noexcept {
    // The all-channels assignment is useful once there is a tool to assign.
    return tools_.empty()?1:0;
}
int ToolGraphEditor::groupRowCount() const noexcept {
    return valid_?1+static_cast<int>(groups_.size())-firstGroupRow():0;
}
juce::String ToolGraphEditor::groupName(int row) const{
    if(row==0)return "All PChannels";
    if(row<0||static_cast<std::size_t>(row)>groups_.size())return {};
    return channelsText(groups_[static_cast<std::size_t>(row-1)],true);
}
ToolGraphEditor::Assignment ToolGraphEditor::assignment(int row,std::size_t column) const {
    if(column>=tools_.size()||!tools_[column].enabled)return Assignment::off;
    const auto& channels=tools_[column].channels;
    if(row==0)return channels.empty()?Assignment::on:Assignment::off;
    if(row<0||static_cast<std::size_t>(row)>groups_.size()||channels.empty())return Assignment::off;
    const auto& group=groups_[static_cast<std::size_t>(row-1)];
    const auto assigned=std::ranges::count_if(group,[&](auto channel){return std::ranges::find(channels,channel)!=channels.end();});
    return assigned==0?Assignment::off:static_cast<std::size_t>(assigned)==group.size()?Assignment::on:Assignment::partial;
}
void ToolGraphEditor::commit(const std::string& label,const Mutation& mutation,const OrderEdit& reorder){
    const auto previousTool=tool_;
    const auto previousGroup=group_;
    try{
        const auto applied=document->apply(label,[&](auto& root){
            auto* target=const_cast<Chunk*>(graph(root));
            if(!target)throw std::runtime_error("The embedded ToolGraph has been removed");
            const bool remap=location==Location::segment||location==Location::segmentAudioPath;
            std::vector<dm::ToolInstance> previous;
            if(remap)previous=dm::inspectToolGraph(*target);
            mutation(*target);
            const auto current=dm::inspectToolGraph(*target);
            if(remap){
                std::vector<std::size_t> order(previous.size());
                std::iota(order.begin(),order.end(),0);
                if(reorder)reorder(order);
                dm::remapToolTargets(root,location==Location::segment?dm::paramSegmentTool:dm::paramAudioPathTool,
                    previous,current,order);
            }
        });
        if(applied&&changed)changed();
        else refreshDocument();
    }catch(const std::exception& e){
        tool_=previousTool;
        group_=previousGroup;
        refreshDocument();
        if(failure)failure(e.what());
    }
}
void ToolGraphEditor::toggleAssignment(int row,std::size_t column){
    if(!valid_||column>=tools_.size()||row<0||static_cast<std::size_t>(row)>groups_.size())return;
    selectTool(column);
    groupList_->list.selectRow(row,true);
    const auto state=assignment(row,column);
    auto channels=tools_[column].enabled?tools_[column].channels:std::vector<std::uint32_t>{};
    if(row==0)channels.clear();
    else{
        const auto& group=groups_[static_cast<std::size_t>(row-1)];
        if(state==Assignment::on)
            std::erase_if(channels,[&](auto channel){return std::ranges::binary_search(group,channel);});
        else for(auto channel:group)
            if(std::ranges::find(channels,channel)==channels.end())channels.push_back(channel);
    }
    const auto enabled=row==0?state!=Assignment::on:!channels.empty();
    commit("Tool PChannel Assignment",[&](auto& root){
        dm::setToolPChannelGroups(root,groups_);
        dm::setToolChannels(root,column,channels,enabled);
    });
}
void ToolGraphEditor::groupMenu(int row,juce::Point<int> position){
    if(!valid_)return;
    const auto index=row>0?std::optional<std::size_t>(row-1):std::nullopt;
    const auto selected=groupList_->selectedGroups();
    juce::PopupMenu menu;
    static ProducerMenuLook look(267,ProducerMenuLook::Scope::popupAndSubmenus);
    menu.setLookAndFeel(&look);
    const auto add=[&](int id,juce::String text,bool enabled,juce::String shortcut={}){
        juce::PopupMenu::Item item(std::move(text));
        item.itemID=id;
        item.isEnabled=enabled;
        item.shortcutKeyDescription=std::move(shortcut);
        menu.addItem(std::move(item));
    };
    add(1,"Add/Remove PChannels",index.has_value()&&selected.size()==1);
    menu.addSeparator();
    add(2,"Select All",true,juce::KeyPress('a',juce::ModifierKeys::commandModifier,0).getTextDescriptionWithIcons());
    menu.addSeparator();
    add(3,"Insert PChannel Group",true,insertGroupKey().getTextDescriptionWithIcons());
    add(4,"Delete PChannel Group(s)",!selected.empty(),"Del");
    const auto options=juce::PopupMenu::Options{}.withParentComponent(getTopLevelComponent())
        .withTargetScreenArea({position.x,position.y,1,1});
    menu.showMenuAsync(options,[safe=juce::Component::SafePointer<ToolGraphEditor>(this),index,selected,
                                revision=document->revision()](int choice){
        if(!safe||safe->document->revision()!=revision)return;
        if(choice==1&&index)safe->editGroup(index);
        else if(choice==2){safe->groupList_->list.grabKeyboardFocus();safe->groupList_->selectAll();}
        else if(choice==3)safe->editGroup({});
        else if(choice==4)safe->removeGroups(selected);
    });
}
void ToolGraphEditor::removeGroups(const std::vector<std::size_t>& selected){
    if(selected.empty()||selected.back()>=groups_.size())return;
    if(selected.size()==1){replaceGroup(selected.front(),{});return;}
    commit("Remove PChannel Groups",[&](auto& root){
        auto next=groups_;
        std::set<std::uint32_t> removed;
        for(auto i=selected.rbegin();i!=selected.rend();++i){
            removed.insert(next[*i].begin(),next[*i].end());
            next.erase(next.begin()+*i);
        }
        dm::setToolPChannelGroups(root,next);
        for(std::size_t i=0;i<tools_.size();++i){
            const auto& tool=tools_[i];
            if(!tool.enabled||tool.channels.empty())continue;
            auto routes=tool.channels;
            if(std::erase_if(routes,[&](auto channel){return removed.contains(channel);})!=0)
                dm::setToolChannels(root,i,routes,!routes.empty());
        }
        group_=0;
    });
}
void ToolGraphEditor::promptInitialGroup(std::function<void()> finished){
    if(groups_.empty())editGroup({},std::move(finished));
    else if(finished)finished();
}
void ToolGraphEditor::editGroup(std::optional<std::size_t> index,std::function<void()> finished){
    if(!valid_||(groupDialog_&&groupDialog_->isCurrentlyModal())){
        if(finished)finished();
        return;
    }
    std::vector<std::uint32_t> occupied;
    for(std::size_t i=0;i<groups_.size();++i)
        if(i!=index)occupied.insert(occupied.end(),groups_[i].begin(),groups_[i].end());
    groupDialog_=std::make_unique<PChannelListDialog>(*this,index?groups_.at(*index):std::vector<std::uint32_t>{},
        dm::paramAllChannels,PChannelListDialog::Layout::toolGraph,pchannelName,std::move(occupied));
    const auto action=index?" Add/Remove PChannels":" Insert PChannel Group";
    groupDialog_->setName(juce::String(graphName_)+action);
    auto* dialog=groupDialog_.get();
    dialog->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ToolGraphEditor>(this),window=juce::Component::SafePointer<PChannelListDialog>(dialog),
         index,revision=document->revision(),finished=std::move(finished)](int result){
            if(!window)return;
            window->setVisible(false);
            if(!safe)return;
            if(result==1&&safe->document->revision()==revision&&window->initial()!=window->channels()){
                if(index)safe->replaceGroup(*index,window->channels());
                else safe->commit("Insert PChannel Group",[&](auto& root){
                    auto next=safe->groups_;
                    next.push_back(window->channels());
                    dm::setToolPChannelGroups(root,next);
                    safe->group_=static_cast<int>(next.size());
                });
            }
            if(finished)finished();
        }),false);
    dialog->focusCandidate();
}
void ToolGraphEditor::replaceGroup(std::size_t index,const std::vector<std::uint32_t>& channels){
    if(index>=groups_.size())return;
    commit(channels.empty()?"Remove PChannel Group":"Add/Remove PChannels",[&](auto& root){
        const auto old=groups_[index];
        auto next=groups_;
        if(channels.empty())next.erase(next.begin()+index);
        else next[index]=channels;
        dm::setToolPChannelGroups(root,next);
        for(std::size_t i=0;i<tools_.size();++i){
            const auto& tool=tools_[i];
            if(!tool.enabled||tool.channels.empty())continue;
            auto routes=tool.channels;
            const bool full=assignment(static_cast<int>(index+1),i)==Assignment::on;
            std::erase_if(routes,[&](auto channel){
                return std::ranges::binary_search(old,channel)&&(full||!std::ranges::binary_search(channels,channel));
            });
            if(full)for(auto channel:channels)if(std::ranges::find(routes,channel)==routes.end())routes.push_back(channel);
            if(routes!=tool.channels)dm::setToolChannels(root,i,routes,!routes.empty());
        }
        group_=channels.empty()?0:static_cast<int>(index+1);
    });
}
void ToolGraphEditor::toolMenu(std::optional<std::size_t> column){
    if(!valid_)return;
    selectTool(column);
    juce::PopupMenu menu;
    menu.addItem(1,TRANS("Insert Velocity Tool"));
    menu.addItem(2,TRANS("Edit Tool Properties"),tool_.has_value());
    menu.addItem(3,TRANS("Move Earlier"),earlier_.isEnabled());
    menu.addItem(4,TRANS("Move Later"),later_.isEnabled());
    menu.addItem(5,TRANS("Remove Tool"),tool_.has_value());
    menu.showMenuAsync({},[safe=juce::Component::SafePointer<ToolGraphEditor>(this),column,revision=document->revision()](int choice){
        if(!safe||safe->document->revision()!=revision)return;
        safe->selectTool(column);
        if(choice==1)safe->insertTool(column.value_or(safe->tools_.size()),safe->group_);
        else if(choice==2)safe->showToolProperties();
        else if(choice==3&&column&&*column>0)safe->moveTool(*column,*column-1);
        else if(choice==4&&column&&*column+1<safe->tools_.size())safe->moveTool(*column,*column+1);
        else if(choice==5)safe->removeTool();
    });
}
void ToolGraphEditor::saveDefaultToolNames(Chunk& root) const {
    for(std::size_t i=0;i<tools_.size();++i)
        if(tools_[i].name.empty()&&editable(tools_[i]))dm::setToolName(root,i,names_[static_cast<int>(i)].toStdString());
}
void ToolGraphEditor::insertTool(std::size_t position,int row){
    if(!valid_||position>tools_.size())return;
    std::string name;
    for(std::size_t i=1;;++i){
        name="Velocity Tool "+std::to_string(i);
        if(!names_.contains(name,true))break;
    }
    const auto channels=row>0&&static_cast<std::size_t>(row)<=groups_.size()?
        groups_[static_cast<std::size_t>(row-1)]:std::vector<std::uint32_t>{};
    commit("Insert Velocity Tool",[&](auto& root){
        saveDefaultToolNames(root);
        const auto added=dm::appendVelocityTool(root,channels);
        dm::setToolName(root,added,name);
        if(position!=added)dm::moveTool(root,added,position);
        tool_=position;
    },[position](auto& order){order.insert(order.begin()+position,SIZE_MAX);});
}
void ToolGraphEditor::moveTool(std::size_t from,std::size_t to){
    if(from>=tools_.size()||to>=tools_.size()||from==to)return;
    commit("Move Tool",[&](auto& root){
        saveDefaultToolNames(root);
        dm::moveTool(root,from,to);
        tool_=to;
    },[from,to](auto& order){
        const auto moved=order[from];
        order.erase(order.begin()+from);
        order.insert(order.begin()+to,moved);
    });
}
void ToolGraphEditor::removeTool(){
    if(!tool_)return;
    const auto index=*tool_;
    commit("Remove Tool",[&](auto& root){
        dm::setToolPChannelGroups(root,groups_);
        dm::removeTool(root,index);
        tool_.reset();
    },[index](auto& order){order.erase(order.begin()+index);});
}
void ToolGraphEditor::showToolProperties(){
    if(!tool_||!valid_||(toolDialog_&&toolDialog_->isCurrentlyModal()))return;
    const auto index=*tool_;
    const auto& item=tools_[index];
    const auto supported=editable(item);
    toolDialog_=std::make_unique<AppOwnedAlertWindow>(TRANS("Tool Properties"),supported?names_[static_cast<int>(index)]:
        juce::String("Unsupported Tool. The stored class and data are retained."),juce::MessageBoxIconType::NoIcon,this);
    auto* dialog=toolDialog_.get();
    dialog->setLookAndFeel(&getLookAndFeel());
    dialog->addTextEditor("class",guidText(item.classId),"Tool class");
    dialog->getTextEditor("class")->setReadOnly(true);
    dialog->addTextEditor("channels",!item.enabled?juce::String("None"):item.channels.empty()?
        juce::String("All"):channelsText(item.channels),"PChannels (All, None or list)");
    dialog->getTextEditor("channels")->setTitle("Tool PChannels");
    if(supported){
        dialog->addTextEditor("name",names_[static_cast<int>(index)],"Name");
        dialog->getTextEditor("name")->setTitle("Tool Name");
        dialog->addTextEditor("gain",juce::String(dm::velocityToolGain(item),8),"Velocity Gain (0 to 1)");
        dialog->getTextEditor("gain")->setTitle("Velocity Gain");
    }
    dialog->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
    dialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    const auto initialRouting=dialog->getTextEditorContents("channels");
    const auto initialGain=dialog->getTextEditorContents("gain");
    dialog->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ToolGraphEditor>(this),window=juce::Component::SafePointer<juce::AlertWindow>(dialog),
         index,supported,initialRouting,initialGain,revision=document->revision()](int result){
            if(!window)return;
            window->setVisible(false);
            if(!safe||result!=1||safe->document->revision()!=revision)return;
            safe->commit("Tool Properties",[&](auto& root){
                const auto text=window->getTextEditorContents("channels").trim();
                if(text!=initialRouting){
                    const bool enabled=!text.equalsIgnoreCase("None");
                    const auto channels=enabled&&!text.equalsIgnoreCase("All")?parseChannels(text):std::vector<std::uint32_t>{};
                    dm::setToolPChannelGroups(root,safe->groups_);
                    dm::setToolChannels(root,index,channels,enabled);
                }
                if(!supported)return;
                const auto name=window->getTextEditorContents("name").trim();
                if(name!=safe->names_[static_cast<int>(index)]){
                    if(safe->names_.contains(name,true))throw std::runtime_error("A Tool already uses that name");
                    dm::setToolName(root,index,name.toStdString());
                }
                const auto value=window->getTextEditorContents("gain").trim();
                if(value==initialGain)return;
                std::istringstream input(value.toStdString());
                input.imbue(std::locale::classic());
                float gain=0;
                if(!(input>>gain)||input.peek()!=std::char_traits<char>::eof()||!std::isfinite(gain)||gain<0||gain>1)
                    throw std::runtime_error("Velocity Gain must be between 0 and 1");
                dm::setVelocityToolGain(root,index,gain);
            });
        }),false);
}
void ToolGraphEditor::setPaneWidths(PaneWidths widths){
    widths.groups=std::clamp(widths.groups,minGroups,maxGroups);
    widths.palette=std::clamp(widths.palette,minPalette,maxPalette);
    paneWidths_=widths;
    const auto matrixWidth=getWidth()-2*(graphInset+dividerWidth)-widths.groups-widths.palette;
    split_.setItemLayout(0,minGroups,maxGroups,widths.groups);
    split_.setItemLayout(2,minMatrix,-1,std::max(minMatrix,matrixWidth));
    split_.setItemLayout(4,minPalette,maxPalette,widths.palette);
    resized();
}
void ToolGraphEditor::mouseUp(const juce::MouseEvent& event){
    if(event.mouseWasDraggedSinceMouseDown()&&
        (event.eventComponent==&leftDivider_||event.eventComponent==&rightDivider_))
        paneWidths_=PaneWidths{groupList_->list.getWidth(),palette_->list.getWidth()};
}
void ToolGraphEditor::resized(){
    auto area=getLocalBounds().reduced(graphInset);
    auto top=area.removeFromTop(29);
    assign_.setVisible(isRootEditor());assignPath_.setVisible(isRootEditor());
    if(isRootEditor()){
        assignPath_.setBounds(top.removeFromRight(145).reduced(2));
        assign_.setBounds(top.removeFromRight(132).reduced(2));
    }
    name_.setBounds(top.reduced(2));
    notice_.setBounds(area.removeFromBottom(22));
    auto footer=area.removeFromBottom(29);
    later_.setBounds(footer.removeFromRight(30).reduced(2));
    earlier_.setBounds(footer.removeFromRight(30).reduced(2));
    const auto buttonWidth=footer.getWidth()/5;
    for(auto* button:{&addGroup_,&editGroup_,&addTool_,&properties_,&removeTool_})
        button->setBounds(footer.removeFromLeft(buttonWidth).reduced(2));
    juce::Component* columns[]{&groupList_->list,&leftDivider_,&matrix_->table,&rightDivider_,&palette_->list};
    split_.layOutComponents(columns,5,area.getX(),area.getY(),area.getWidth(),area.getHeight(),false,true);
    auto left=groupList_->list.getBounds();
    auto right=palette_->list.getBounds();
    groupHeading_.setBounds(left.removeFromTop(graphRowHeight));
    paletteHeading_.setBounds(right.removeFromTop(graphRowHeight));
    groupList_->list.setBounds(left);
    palette_->list.setBounds(right);
}
