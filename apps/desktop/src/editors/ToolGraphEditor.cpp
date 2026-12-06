#include "ToolGraphEditor.h"
#include "PChannelListWindow.h"
#include "../appearance/AppKitAssignmentCells.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/AppKitTableHeaderInput.h"
#include "../appearance/ChoiceListPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/NativeAppKitWindow.h"
#include "../appearance/NativeDragPreview.h"
#include "../appearance/ViewportWheel.h"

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
constexpr auto emptyGraphHint = "<Drop tools from Tool Palette here>";
constexpr auto velocityToolLabel = "Velocity Tool";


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
using ToolPropertiesForm = desktop::TextChoiceContent;
namespace seq = desktop::sequence;

constexpr desktop::ChoiceListStyle graphListStyle{.selection = selectionColour, .inset = 5, .ellipsize = true};

}

#include "ToolGraphPanes.inc"

#include "ToolGraphMatrix.inc"

bool ToolGraphEditor::hasNativeColumnHeader() const { return matrix_->hasNativeColumnHeader(); }

bool ToolGraphEditor::snapshotPaletteDrag(const juce::File& file) const {
    return palette_->snapshotDrag(file);
}

bool ToolGraphEditor::snapshotToolProperties(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && toolPropertiesSheet_.snapshot(file.getFullPathName().toRawUTF8());
}

void ToolGraphEditor::Palette::releaseDrag(seq::Point screen) {
    using Window = desktop::NativeAppKitWindow;
    auto* host = owner_.directView_;
    const auto target = Window::viewPointFromScreen(host, screen);
    const auto frame = owner_.matrix_->bounds();
    const bool inside = target.x >= frame.x && target.x < frame.right() && target.y >= frame.y && target.y < frame.bottom();
    const bool accepted = host && drag_ && owner_.valid_ && owner_.documentActive_ && inside
        && drag_->revision == owner_.document->revision() && !Window::viewBlockedByModal(host)
        && Window::screenPointHitsView(host, screen);
    finishDrag(accepted);
    if (accepted) owner_.matrix_->dropVelocityTool(target);
}

ToolGraphEditor::ToolGraphEditor(std::shared_ptr<producer::project::Document> owner,Location place)
    :DocumentEditor(std::move(owner)),location(place) {
    groupList_=std::make_unique<Groups>(*this);
    matrix_=std::make_unique<Matrix>(*this);
    palette_=std::make_unique<Palette>(*this);
    chrome_ = std::make_unique<desktop::DesignerControls>(
        desktop::sequence::ViewOptions{"ToolGraph Designer controls unavailable", {}, false,
            "PRODUCER_TOOLGRAPH_DESIGNER_SURFACE_FAILURE", "ToolGraph Designer controls"},
        "ToolGraph Name", graphName_, valid_, notice_,
        [this](const std::string& name) { rename(juce::String(name)); },
        std::initializer_list{&assign_, &assignPath_, &addGroup_, &editGroup_, &addTool_,
            &properties_, &removeTool_, &earlier_, &later_},
        [this](auto& painter) {
            for (std::size_t index = 0; index < dividerFrames_.size(); ++index)
                desktop::DesignerControls::paintDivider(painter, dividerFrames_[index], dividerHighlights_[index]);
        }, desktop::DesignerControls::Appearance{12, 9, true, 0xffbbbbff});
    using Divider = desktop::AppKitPaneControl;
    constexpr std::array labels{"PChannel Group width", "Tool Palette width"};
    for (std::size_t index = 0; index < dividerInputs_.size(); ++index) {
        const auto resized = [this, index](const DividerDrag& drag, seq::Point point) {
            const auto delta = juce::roundToInt(point.x - drag.start);
            resizePane(index, index == 0 ? drag.widths.groups + delta : drag.widths.palette - delta);
        };
        dividerInputs_[index] = std::make_unique<Divider>(Divider::Kind::editorDivider, Divider::Actions{
            .begin = [this](seq::Point point) {
                dividerDrag_ = DividerDrag{point.x, currentPaneWidths_, paneWidths_};
            },
            .move = [this, resized](seq::Point point) { if (dividerDrag_) resized(*dividerDrag_, point); },
            .end = [this, resized](seq::Point point) {
                if (const auto drag = std::exchange(dividerDrag_, {})) resized(*drag, point);
            },
            .cancel = [this, index] {
                const auto drag = std::exchange(dividerDrag_, {});
                if (!drag) return false;
                dividerInputs_[index]->finishTracking();
                paneWidths_ = drag->previous;
                resizeEditor(static_cast<int>(bounds_.width), static_cast<int>(bounds_.height));
                return true;
            },
            .resize = [this, index](int width) { resizePane(index, width); },
            .highlight = [this, index](bool value) {
                dividerHighlights_[index] = value;
                chrome_->invalidate(dividerFrames_[index]);
            }}, labels[index]);
    }
    assign_.onClick=[this]{if(assignToPrimary)assignToPrimary();};
    assignPath_.onClick=[this]{if(assignToAudioPath)assignToAudioPath();};
    addGroup_.onClick=[this]{editGroup({});};
    editGroup_.onClick=[this]{if(group_>0)editGroup(static_cast<std::size_t>(group_-1));};
    addTool_.onClick=[this]{insertTool(tools_.size(),group_);};
    properties_.onClick=[this]{showToolProperties();};
    removeTool_.onClick = [this] {
        removeTool();
        if (!removeTool_.isEnabled() && !matrix_->focusNativeHeader()
            && !chrome_->focusButton(addTool_)) groupList_->restoreNativeFocus();
    };
    earlier_.setTitle("Move Tool Earlier");
    later_.setTitle("Move Tool Later");
    earlier_.onClick = [this] {
        if (!tool_ || *tool_ == 0) return;
        moveTool(*tool_, *tool_ - 1);
        if (directView_ && !earlier_.isEnabled()) matrix_->focusNativeHeader();
    };
    later_.onClick = [this] {
        if (!tool_ || *tool_ + 1 >= tools_.size()) return;
        moveTool(*tool_, *tool_ + 1);
        if (directView_ && !later_.isEnabled()) matrix_->focusNativeHeader();
    };
    resizeEditor(770, 380);
    refreshDocument();
}
ToolGraphEditor::~ToolGraphEditor()=default;

void ToolGraphEditor::setDirectEditorView(void* view) {
    directView_ = view;
    placeNativeControls();
}

bool ToolGraphEditor::focusDirectEditor() {
    return groupList_->restoreNativeFocus() || chrome_->focusName();
}

void* ToolGraphEditor::nativePresentationAnchor() const {
    return directView_;
}

void ToolGraphEditor::setDocumentActive(bool active) {
    documentActive_ = active;
    chrome_->setActive(active);
}

bool ToolGraphEditor::hasNativeDesigner() const {
    return chrome_->attached();
}

void ToolGraphEditor::placeNativeControls() {
    auto* host = desktop::NativeAppKitWindow::viewIsShowing(directView_) ? directView_ : nullptr;
    groupList_->place(host, groupsFrame_);
    palette_->place(host, paletteFrame_);
    matrix_->place(host, matrixFrame_);
    for (std::size_t index = 0; index < dividerInputs_.size(); ++index) {
        if (!host || dividerFrames_[index].empty()) {
            dividerInputs_[index]->detach();
            dividerHighlights_[index] = false;
            continue;
        }
        auto& control = *dividerInputs_[index];
        const bool right = index != 0;
        const auto width = right ? currentPaneWidths_.palette : currentPaneWidths_.groups;
        const auto available = std::max(0, static_cast<int>(matrixFrame_.width) - minMatrix);
        control.attach(host, dividerFrames_[index]);
        control.setPaneWidth(width, right ? minPalette : minGroups,
            std::min(right ? maxPalette : maxGroups, width + available), right);
    }
    if (!host) dividerDrag_.reset();
    syncDirectKeyViews();
}

void ToolGraphEditor::syncDirectKeyViews() {
    if (!chrome_) return;
    const auto groups = groupList_->bounds();
    const auto matrix = matrix_->rowsBounds();
    const auto palette = palette_->bounds();
    chrome_->present(directView_, {
        {{groups.x, groups.y}, groupList_->nativeView()},
        {{matrix.x, matrix.y}, matrix_->nativeAssignmentView()},
        {{palette.x, palette.y}, palette_->nativeView()}
    });
}

void ToolGraphEditor::scrollAssignmentsTo(int offset) { matrix_->revealGroupScroll(offset); }
void ToolGraphEditor::syncGroupScroll(int offset) { groupList_->setScrollOffset(offset); }

bool ToolGraphEditor::hasPChannelGroupFocus() const {
    return groupList_->hasFocus();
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
void ToolGraphEditor::setNotice(std::string text) {
    notice_ = std::move(text);
}
void ToolGraphEditor::refreshDocument() {
    valid_=false;
    tools_.clear();groups_.clear();names_.clear();graphName_.clear();
    setNotice({});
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
        setNotice(e.what());
    }
    chrome_->updateName(true);
    if(tool_&&*tool_>=tools_.size())tool_.reset();
    group_=std::clamp(group_,0,static_cast<int>(groups_.size()));
    groupList_->refresh();
    matrix_->refresh();
    syncControls();
}
void ToolGraphEditor::syncControls() {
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
        setNotice(unsupported ? "Unsupported Tool. Its stored data is retained." : "");
    }
    chrome_->refresh();
}
void ToolGraphEditor::selectTool(std::optional<std::size_t> tool){
    tool_=tool&&*tool<tools_.size()?tool:std::nullopt;
    matrix_->syncAssignmentRows();
    syncControls();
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
void ToolGraphEditor::rename(const juce::String& input) {
    const auto name = input.trim().toStdString();
    if (!name.empty())
        commit("ToolGraph Name", [&](auto& root) { dm::setDocumentName(root, name); });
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
    groupList_->selectRow(row);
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
void ToolGraphEditor::groupMenu(int row,MenuPoint position){
    if(!valid_)return;
    const auto index=row>0?std::optional<std::size_t>(row-1):std::nullopt;
    const auto selected=groupList_->selectedGroups();
    const bool canEdit=index.has_value()&&selected.size()==1;
    auto perform=[safe=Reference(this),index,selected,
                  revision=document->revision()](int choice){
        if(!safe||safe->document->revision()!=revision)return;
        safe->groupList_->restoreNativeFocus();
        if(choice==1&&index)safe->editGroup(index);
        else if(choice==2){safe->groupList_->focus();safe->groupList_->selectAll();}
        else if(choice==3)safe->editGroup({});
        else if(choice==4)safe->removeGroups(selected);
    };
    if(!contextMenu_)contextMenu_=std::make_unique<desktop::ClassicContextMenu>();
    using Item=desktop::ClassicContextMenu::Item;
    contextMenu_->openOnScreen(directView_, position, {
        {1,"Add/Remove PChannels",canEdit}, Item::separator(),
        {2,"Select All",true,juce::String::fromUTF8("⌘A")}, Item::separator(),
        {3,"Insert PChannel Group",true,juce::String::fromUTF8("⇧⌘I")}, {4,"Delete PChannel Group(s)",!selected.empty(),"Del"}
    },"ToolGraph PChannel group menu","PRODUCER_TOOLGRAPH_MENU_SURFACE_FAILURE",{.embed=true,.standard=true},std::move(perform));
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
    if(!valid_||(groupDialog_&&groupDialog_->active())){
        if(finished)finished();
        return;
    }
    std::vector<std::uint32_t> occupied;
    for(std::size_t i=0;i<groups_.size();++i)
        if(i!=index)occupied.insert(occupied.end(),groups_[i].begin(),groups_[i].end());
    const auto action=index?" Add/Remove PChannels":" Insert PChannel Group";
    const auto apply = [safe=Reference(this),index,revision=document->revision(),finished]
        (const auto& initial,const auto& channels){
            if(!safe)return;
            if(safe->document->revision()==revision&&initial!=channels){
                if(index)safe->replaceGroup(*index,channels);
                else safe->commit("Insert PChannel Group",[&](auto& root){
                    auto next=safe->groups_;
                    next.push_back(channels);
                    dm::setToolPChannelGroups(root,next);
                    safe->group_=static_cast<int>(next.size());
                });
            }
            if(finished)finished();
        };
    auto channels = index ? groups_.at(*index) : std::vector<std::uint32_t>{};
    using Dialog = desktop::PChannelListWindow;
    using Window = desktop::NativeAppKitWindow;
    groupDialog_ = std::make_unique<Dialog>(std::move(channels), dm::paramAllChannels, Dialog::Layout::toolGraph,
        [name = pchannelName](auto channel) { return name ? name(channel).toStdString() : std::string{}; }, std::move(occupied));
    const auto area = Window::viewBoundsOnScreen(directView_, bounds_);
    const seq::Point centre{area.x + area.width / 2, area.y + area.height / 2};
    const auto opened = directView_ && groupDialog_->show(directView_, centre, Window::visibleScreenBoundsAt(centre),
        (graphName_ + action).c_str(), apply);
    if (!opened) {
        groupDialog_.reset();
        if(finished)finished();
    }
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
void ToolGraphEditor::toolMenu(std::optional<std::size_t> column, std::optional<MenuPoint> anchor){
    if(!valid_)return;
    selectTool(column);
    auto perform=[safe=Reference(this),column,revision=document->revision()](int choice){
        if(!choice||!safe||safe->document->revision()!=revision)return;
        safe->selectTool(column);
        if(choice==1)safe->insertTool(column.value_or(safe->tools_.size()),safe->group_);
        else if(choice==2)safe->showToolProperties();
        else if(choice==3&&column&&*column>0)safe->moveTool(*column,*column-1);
        else if(choice==4&&column&&*column+1<safe->tools_.size())safe->moveTool(*column,*column+1);
        else if(choice==5)safe->removeTool();
    };
    if(!contextMenu_)contextMenu_=std::make_unique<desktop::ClassicContextMenu>();
    const auto screen = anchor ? desktop::sequence::Point{static_cast<float>(anchor->x), static_cast<float>(anchor->y)}
                               : desktop::NativeAppKitWindow::pointerScreenPosition();
    contextMenu_->openOnScreen(directView_, screen, {
        {1,TRANS("Insert Velocity Tool")},
        {2,TRANS("Edit Tool Properties"),tool_.has_value()},
        {3,TRANS("Move Earlier"),earlier_.isEnabled()},
        {4,TRANS("Move Later"),later_.isEnabled()},
        {5,TRANS("Remove Tool"),tool_.has_value()}
    },"ToolGraph tool menu","PRODUCER_TOOLGRAPH_MENU_SURFACE_FAILURE",{},std::move(perform));
}
bool ToolGraphEditor::snapshotContextMenu(const juce::File& file) const {
    return contextMenu_&&contextMenu_->snapshot(file);
}
bool ToolGraphEditor::snapshotPChannelChoices(const juce::File& file) const {
    return groupDialog_ && groupDialog_->active() && file.getParentDirectory().createDirectory()
        && groupDialog_->snapshot(file.getFullPathName().toRawUTF8());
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
    if(!tool_||!valid_)return;
    const auto index=*tool_;
    const auto& item=tools_[index];
    const auto supported=editable(item);
    const auto title = TRANS("Tool Properties");
    const auto name = names_[static_cast<int>(index)];
    const auto description = supported ? name : juce::String("Unsupported Tool. The stored class and data are retained.");
    const auto toolClass = guidText(item.classId);
    const auto routing = !item.enabled ? juce::String("None") : item.channels.empty() ? juce::String("All") : channelsText(item.channels);
    const auto gain = supported ? juce::String(dm::velocityToolGain(item), 8) : juce::String{};
    const auto apply = [safe = Reference(this), index, supported, routing, gain,
                        revision = document->revision()](const juce::String& routingInput,
                        const juce::String& nameInput, const juce::String& gainInput) {
        if (!safe || safe->document->revision() != revision) return;
        safe->commit("Tool Properties", [&](auto& root) {
            const auto text = routingInput.trim();
            if (text != routing) {
                const bool enabled = !text.equalsIgnoreCase("None");
                const auto channels = enabled && !text.equalsIgnoreCase("All") ? parseChannels(text) : std::vector<std::uint32_t>{};
                dm::setToolPChannelGroups(root, safe->groups_);
                dm::setToolChannels(root, index, channels, enabled);
            }
            if (!supported) return;
            const auto editedName = nameInput.trim();
            if (editedName != safe->names_[static_cast<int>(index)]) {
                if (safe->names_.contains(editedName, true)) throw std::runtime_error("A Tool already uses that name");
                dm::setToolName(root, index, editedName.toStdString());
            }
            const auto value = gainInput.trim();
            if (value == gain) return;
            std::istringstream input(value.toStdString());
            input.imbue(std::locale::classic());
            float editedGain = 0;
            if (!(input >> editedGain) || input.peek() != std::char_traits<char>::eof()
                || !std::isfinite(editedGain) || editedGain < 0 || editedGain > 1)
                throw std::runtime_error("Velocity Gain must be between 0 and 1");
            dm::setVelocityToolGain(root, index, editedGain);
        });
    };
    const auto descriptionWidth = desktop::sequence::measureText(description.toRawUTF8(), desktop::sequence::Font::caption, 15);
    const auto width = supported ? std::clamp(static_cast<int>(std::ceil(descriptionWidth)) + 20, 350, 560) : 400;
    const auto extra = supported ? 15 * (std::clamp(static_cast<int>(std::ceil(descriptionWidth / (width - 20))), 1, 3) - 1) : 0;
    const auto buttonTop = (supported ? 289.0f : 194.0f) + extra;
    const auto buttonLeft = static_cast<float>((width - 43 - 61 - 16) / 2);
    ToolPropertiesForm::Form form{width, (supported ? 334 : 234) + extra,
        {buttonLeft, buttonTop, 43, 28}, {buttonLeft + 59, buttonTop, 61, 28},
        title.toStdString(), description.toStdString(), "OK", "Cancel", "Tool Properties display unavailable",
        "PRODUCER_TOOL_PROPERTIES_SURFACE_FAILURE", "Tool Properties", false, true, 59.0f + extra};
    const auto fieldWidth = juce::roundToInt(width * 0.8f);
    const auto left = static_cast<float>((width - fieldWidth + 1) / 2);
    const auto field = [left, fieldWidth, extra](float top, const char* label, const juce::String& value,
                                               const char* accessibilityLabel) -> ToolPropertiesForm::Field {
        return {{left, top + extra, static_cast<float>(fieldWidth), 22}, label, value.toStdString(),
                accessibilityLabel, true};
    };
    auto classField = field(104, "Tool class", toolClass, "Tool class");
    classField.readOnly = true;
    classField.showEndWhenClipped = true;
    std::vector fields{std::move(classField),
                       field(154, "PChannels (All, None or list)", routing, "Tool PChannels")};
    if (supported) {
        fields.push_back(field(204, "Name", name, "Tool Name"));
        fields.push_back(field(254, "Velocity Gain (0 to 1)", gain, "Velocity Gain"));
    }
    const auto restoreAssignment = matrix_->nativeInputFocused();
    const auto restoreHeader = matrix_->nativeHeaderFocused();
    toolPropertiesSheet_.show(nativePresentationAnchor(), title.toRawUTF8(), true,
        [safe=Reference(this), apply, supported, restoreAssignment, restoreHeader]
        (std::optional<ToolPropertiesForm::Value> values) {
            if (safe && restoreHeader) safe->matrix_->focusNativeHeader();
            else if (safe && restoreAssignment) safe->matrix_->focusNativeInput();
            if (!values) return;
            apply(juce::String(std::get<std::string>((*values)[1])),
                  supported ? juce::String(std::get<std::string>((*values)[2])) : juce::String{},
                  supported ? juce::String(std::get<std::string>((*values)[3])) : juce::String{});
        }, std::move(form), std::move(fields));
}
void ToolGraphEditor::setPaneWidths(PaneWidths widths){
    widths.groups=std::clamp(widths.groups,minGroups,maxGroups);
    widths.palette=std::clamp(widths.palette,minPalette,maxPalette);
    paneWidths_=widths;
    resizeEditor(static_cast<int>(bounds_.width), static_cast<int>(bounds_.height));
}
void ToolGraphEditor::resizePane(std::size_t index, int width) {
    auto panes = currentPaneWidths_;
    const auto room = std::max(0, static_cast<int>(matrixFrame_.width) - minMatrix);
    auto& target = index == 0 ? panes.groups : panes.palette;
    const auto maximum = std::min(index == 0 ? maxGroups : maxPalette, target + room);
    const auto next = std::clamp(width, index == 0 ? minGroups : minPalette, maximum);
    if (target == next) return;
    target = next;
    setPaneWidths(panes);
}

void ToolGraphEditor::resizeEditor(int width, int height) {
    bounds_ = {0, 0, float(width), float(height)};
    auto area = bounds_.reduced(graphInset);
    auto top = area.removeFromTop(29);
    assign_.setVisible(isRootEditor());
    assignPath_.setVisible(isRootEditor());
    if (isRootEditor()) {
        assignPath_.bounds = top.removeFromRight(145).reduced(2);
        assign_.bounds = top.removeFromRight(132).reduced(2);
    }
    const auto status = area.removeFromBottom(22);
    auto footer = area.removeFromBottom(29);
    later_.bounds = footer.removeFromRight(30).reduced(2);
    earlier_.bounds = footer.removeFromRight(30).reduced(2);
    const auto buttonWidth = std::floor(footer.width / 5);
    for (auto* button : {&addGroup_, &editGroup_, &addTool_, &properties_, &removeTool_})
        button->bounds = footer.removeFromLeft(buttonWidth).reduced(2);

    const auto preferred = paneWidths_.value_or(PaneWidths{142, 144});
    const auto sideWidth = std::max(minGroups + minPalette, static_cast<int>(area.width) - 2 * dividerWidth - minMatrix);
    currentPaneWidths_.groups = std::min(preferred.groups, sideWidth - minPalette);
    currentPaneWidths_.palette = std::min(preferred.palette, sideWidth - currentPaneWidths_.groups);
    groupsFrame_ = area.removeFromLeft(static_cast<float>(currentPaneWidths_.groups));
    dividerFrames_[0] = area.removeFromLeft(dividerWidth);
    paletteFrame_ = area.removeFromRight(static_cast<float>(currentPaneWidths_.palette));
    dividerFrames_[1] = area.removeFromRight(dividerWidth);
    matrixFrame_ = area;
    chrome_->layout(bounds_, top.reduced(2), status);
    placeNativeControls();
}
