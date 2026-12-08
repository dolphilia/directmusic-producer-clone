#include "SequenceArticulationWindow.h"
#include "../appearance/AppKitModalWindow.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <stdexcept>

@interface ProducerArticulationActions : NSObject <NSTableViewDataSource,NSTableViewDelegate> {
@public
    std::function<NSInteger(NSTableView*)> count;
    std::function<NSString*(NSTableView*,NSTableColumn*,NSInteger)> text;
    std::function<void(id)> action;
}
-(void)activate:(id)sender;
@end

@implementation ProducerArticulationActions
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table {return count?count(table):0;}
-(NSView*)tableView:(NSTableView*)table viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    if(!text)return nil;
    auto* field=[NSTextField labelWithString:text(table,column,row)];
    field.lineBreakMode=NSLineBreakByTruncatingTail;
    field.toolTip=field.stringValue;
    return field;
}
-(void)tableViewSelectionDidChange:(NSNotification*)notice {[self activate:notice.object];}
-(void)activate:(id)sender {if(action)action(sender);}
@end

namespace desktop {
namespace dm=producer::formats::directmusic;
namespace {
using Mode=producer::music::ArticulationMode;
constexpr int width=740,height=474;
constexpr std::array modes{Mode::keySwitch,Mode::heldKey,Mode::controller};
NSString* ns(const std::string& value){
    auto* text=[NSString stringWithUTF8String:value.c_str()];
    return text?text:@"";
}
NSString* modeName(Mode mode){
    if(mode==Mode::controller)return @"MIDI CC";
    if(mode==Mode::heldKey)return @"Hold key";
    return @"Key switch";
}
std::string valueOf(NSTextField* field){
    return [field.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet].UTF8String;
}
long long number(NSTextField* field,long long minimum,long long maximum,const char* problem){
    const auto value=valueOf(field);
    long long result=0;
    const auto [end,status]=std::from_chars(value.data(),value.data()+value.size(),result);
    if(status!=std::errc{}||end!=value.data()+value.size()||result<minimum||result>maximum)
        throw std::runtime_error(problem);
    return result;
}
}

struct SequenceArticulationWindow::Impl {
    Articulations lane;
    Context context;
    std::vector<std::size_t> definitions,points;
    AppKitModalWindow window;
    ProducerArticulationActions* actions=[ProducerArticulationActions new];
    NSView* root=[[NSView alloc] initWithFrame:NSMakeRect(0,0,width,height)];
    NSTableView *mapping=nullptr,*events=nullptr;
    NSTextField *name=nullptr,*key=nullptr,*velocity=nullptr,*position=nullptr,*status=nullptr;
    NSPopUpButton* mode=nullptr;
    NSButton *add=nullptr,*update=nullptr,*remove=nullptr,*place=nullptr,*release=nullptr,*erase=nullptr;

    Impl(Articulations existing,Context selected):lane(std::move(existing)),context(std::move(selected)){
        status=label(NSMakeRect(16,17,484,50),@"");
        auto* cancel=button(NSMakeRect(516,18,96,28),@"Cancel");
        auto* accept=button(NSMakeRect(620,18,104,28),@"Apply");
        cancel.keyEquivalent=@"\033";
        label(NSMakeRect(16,438,708,22),ns("PChannel "+std::to_string(context.pchannel+1)+" · "+context.programName));
        mapping=table(NSMakeRect(16,292,708,136),@"Articulation mappings",
            {@"Name",@"Program",@"Action",@"Number",@"Value"},{169,258,117,67,72});
        name=field(NSMakeRect(16,254,215,24),@"Articulation name");
        mode=[[[NSPopUpButton alloc] initWithFrame:NSMakeRect(239,254,142,25) pullsDown:NO] autorelease];
        for(const auto type:modes)[mode addItemWithTitle:modeName(type)];
        mode.accessibilityLabel=@"MIDI action";
        [root addSubview:mode];
        key=field(NSMakeRect(390,254,65,24),@"Key or CC");
        velocity=field(NSMakeRect(463,254,60,24),@"Value");
        key.stringValue=@"24";velocity.stringValue=@"100";
        add=button(NSMakeRect(532,252,192,28),@"Register Mapping");
        update=button(NSMakeRect(532,220,92,28),@"Update");
        remove=button(NSMakeRect(632,220,92,28),@"Delete");
        events=table(NSMakeRect(16,104,708,106),@"Articulation positions",
            {@"Position",@"Name",@"Action",@"Program status"},{112,229,111,234});
        const auto unit=context.milliseconds?@"Position (ms)":@"Position (ticks)";
        label(NSMakeRect(16,72,111,22),unit);
        position=field(NSMakeRect(129,72,102,24),unit);
        position.stringValue=ns(std::to_string(context.position));
        place=button(NSMakeRect(242,70,152,28),@"Place Articulation");
        release=button(NSMakeRect(402,70,150,28),@"Place Key Release");
        erase=button(NSMakeRect(567,70,157,28),@"Delete Position");
        actions->count=[this](NSTableView* table){return static_cast<NSInteger>(table==mapping?definitions.size():points.size());};
        actions->text=[this](NSTableView* table,NSTableColumn* column,NSInteger row){return cell(table,column.identifier,row);};
        actions->action=[this,cancel,accept](id sender){
            try{
                if(sender==cancel){window.finish(0);return;}
                if(sender==accept){window.finish(1);return;}
                if(sender==mapping){fillFields();refreshControls();return;}
                if(sender==events){selectPoint();refreshControls();return;}
                if(sender==add||sender==update)storeMapping(sender==update);
                else if(sender==remove)deleteMapping();
                else if(sender==place||sender==release)storePoint(sender==release);
                else if(sender==erase){
                    if(const auto index=selectedPoint())lane.points.erase(lane.points.begin()+*index);
                    reload(selectedMapping());
                }
                status.stringValue=@"";
            }catch(const std::exception& error){status.stringValue=ns(error.what());}
        };
        reload();
    }
    ~Impl(){
        window.close();
        mapping.delegate=events.delegate=nil;
        mapping.dataSource=events.dataSource=nil;
        [actions release];[root release];
    }

    NSTextField* label(NSRect frame,NSString* text){
        auto* view=[NSTextField wrappingLabelWithString:text];
        view.frame=frame;[root addSubview:view];return view;
    }
    NSTextField* field(NSRect frame,NSString* caption){
        auto* edit=[[[NSTextField alloc] initWithFrame:frame] autorelease];
        edit.placeholderString=caption;edit.accessibilityLabel=caption;
        [root addSubview:edit];return edit;
    }
    NSButton* button(NSRect frame,NSString* caption){
        auto* view=[NSButton buttonWithTitle:caption target:actions action:@selector(activate:)];
        view.frame=frame;view.bezelStyle=NSBezelStyleRounded;
        [root addSubview:view];return view;
    }
    NSTableView* table(NSRect frame,NSString* caption,const std::array<NSString*,5>& titles,
            const std::array<CGFloat,5>& widths){
        auto* scroll=[[[NSScrollView alloc] initWithFrame:frame] autorelease];
        scroll.hasVerticalScroller=YES;scroll.borderType=NSBezelBorder;
        auto* result=[[[NSTableView alloc] initWithFrame:scroll.bounds] autorelease];
        result.usesAlternatingRowBackgroundColors=YES;result.accessibilityLabel=caption;
        result.delegate=actions;result.dataSource=actions;
        for(std::size_t i=0;i<titles.size()&&titles[i];++i){
            auto* column=[[[NSTableColumn alloc] initWithIdentifier:titles[i]] autorelease];
            column.title=titles[i];column.width=widths[i];[result addTableColumn:column];
        }
        scroll.documentView=result;[root addSubview:scroll];return result;
    }
    NSString* cell(NSTableView* table,NSString* column,NSInteger row){
        if(table==mapping){
            const auto& item=lane.definitions[definitions.at(row)];
            if([column isEqualToString:@"Name"])return ns(item.name);
            if([column isEqualToString:@"Program"])return item.program?ns(item.program->name):
                ns("MIDI Program "+std::to_string(item.patch+1));
            if([column isEqualToString:@"Action"])return modeName(item.mode);
            return ns(std::to_string([column isEqualToString:@"Number"]?item.number:item.value));
        }
        const auto& point=lane.points[points.at(row)];
        const auto& item=lane.definitions[point.definition];
        if([column isEqualToString:@"Position"])return ns(std::to_string(point.time));
        if([column isEqualToString:@"Name"])return ns(item.name);
        if([column isEqualToString:@"Action"])return point.release?@"Release":modeName(item.mode);
        if(point.time>=context.limit)return @"Outside Segment";
        return context.matchesProgram(item,point.time)?@"Matches Band":@"Different Program";
    }
    std::optional<std::size_t> selectedMapping() const {
        const auto row=mapping.selectedRow;
        if(row<0||static_cast<std::size_t>(row)>=definitions.size())return {};
        return definitions[row];
    }
    std::optional<std::size_t> selectedPoint() const {
        const auto row=events.selectedRow;
        if(row<0||static_cast<std::size_t>(row)>=points.size())return {};
        return points[row];
    }
    void selectMapping(std::size_t index){
        if(const auto row=std::ranges::find(definitions,index);row!=definitions.end())
            [mapping selectRowIndexes:[NSIndexSet indexSetWithIndex:row-definitions.begin()] byExtendingSelection:NO];
    }
    void fillFields(){
        if(const auto selected=selectedMapping()){
            const auto& item=lane.definitions[*selected];
            name.stringValue=ns(item.name);key.stringValue=ns(std::to_string(item.number));
            velocity.stringValue=ns(std::to_string(item.value));
            [mode selectItemWithTitle:modeName(item.mode)];
        }
    }
    void selectPoint(){
        if(const auto selected=selectedPoint()){
            const auto& point=lane.points[*selected];
            position.stringValue=ns(std::to_string(point.time));
            selectMapping(point.definition);
        }
    }
    void reload(std::optional<std::size_t> selected={}){
        definitions.clear();points.clear();
        for(std::size_t i=0;i<lane.definitions.size();++i)
            if(lane.definitions[i].pchannel==context.pchannel)definitions.push_back(i);
        for(std::size_t i=0;i<lane.points.size();++i)
            if(lane.definitions[lane.points[i].definition].pchannel==context.pchannel)points.push_back(i);
        std::stable_sort(points.begin(),points.end(),[this](auto a,auto b){return lane.points[a].time<lane.points[b].time;});
        [mapping reloadData];[events reloadData];[events deselectAll:nil];[mapping deselectAll:nil];
        if(selected)selectMapping(*selected);
        fillFields();refreshControls();
    }
    void refreshControls(){
        const auto selected=selectedMapping();
        add.enabled=context.currentProgram.has_value();
        update.enabled=remove.enabled=selected.has_value();
        place.enabled=selected.has_value()&&context.limit>0;
        release.enabled=place.enabled&&lane.definitions[*selected].mode==Mode::heldKey;
        erase.enabled=selectedPoint().has_value();
    }
    void storeMapping(bool change){
        const auto selected=change?selectedMapping():std::nullopt;
        auto item=selected?lane.definitions[*selected]:*context.currentProgram;
        item.name=valueOf(name);
        item.mode=modes.at(mode.indexOfSelectedItem);
        item.number=static_cast<std::uint8_t>(number(key,0,127,"Enter a key or CC number from 0 to 127."));
        item.value=static_cast<std::uint8_t>(number(velocity,item.mode==Mode::controller?0:1,127,"Enter a valid MIDI value."));
        if(item.name.empty()||item.name.size()>512)throw std::runtime_error("Enter an articulation name.");
        const auto index=selected.value_or(lane.definitions.size());
        const auto program=dm::bandProgramKey(item.patch,item.program?&*item.program:nullptr);
        for(std::size_t i=0;i<lane.definitions.size();++i){
            const auto& other=lane.definitions[i];
            if(i!=index&&item.pchannel==other.pchannel&&item.name==other.name&&
                dm::bandProgramKey(other.patch,other.program?&*other.program:nullptr)==program)
                throw std::runtime_error("This Program already has a mapping with that name.");
        }
        if(selected){
            if(item.mode!=Mode::heldKey&&std::ranges::any_of(lane.points,[index](const auto& point){
                return point.release&&point.definition==index;
            }))throw std::runtime_error("Delete this mapping's release positions before changing its action.");
            lane.definitions[index]=std::move(item);
        }else lane.definitions.push_back(std::move(item));
        reload(index);
    }
    void deleteMapping(){
        const auto index=selectedMapping().value();
        std::erase_if(lane.points,[index](const auto& point){return point.definition==index;});
        for(auto& point:lane.points)if(point.definition>index)--point.definition;
        lane.definitions.erase(lane.definitions.begin()+index);
        reload();
    }
    void storePoint(bool release){
        const auto index=selectedMapping().value();
        const auto at=number(position,0,context.limit-1,"Enter a position within the Segment.");
        const dm::SequenceArticulationPoint point{at,index,release};
        if(std::ranges::find(lane.points,point)==lane.points.end())lane.points.push_back(point);
        reload(index);
    }
};

SequenceArticulationWindow::SequenceArticulationWindow(Articulations lane,Context context):
    impl_(std::make_shared<Impl>(std::move(lane),std::move(context))){}
SequenceArticulationWindow::~SequenceArticulationWindow(){impl_->window.close();}
bool SequenceArticulationWindow::active() const{return impl_->window.active();}
bool SequenceArticulationWindow::show(void* owner,Complete complete){
    const std::weak_ptr<Impl> weak=impl_;
    return impl_->window.show(owner,"Sequence Articulations",width,height,[weak](void* anchor){
        const auto state=weak.lock();
        if(!state)return false;
        auto* parent=static_cast<NSView*>(anchor);
        state->root.frame=parent.bounds;[parent addSubview:state->root];
        return true;
    },[weak]{if(const auto state=weak.lock())[state->root removeFromSuperview];},
    [weak,complete=std::move(complete)](int result){
        if(const auto state=weak.lock();state&&result==1)complete(std::move(state->lane));
    });
}
}
