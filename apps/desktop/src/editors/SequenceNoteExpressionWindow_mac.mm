#include "SequenceNoteExpressionWindow.h"
#include "../appearance/AppKitModalWindow.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

@interface ProducerNoteExpressionActions : NSObject <NSTableViewDataSource,NSTableViewDelegate> {
@public
    std::function<NSInteger()> count;
    std::function<NSString*(NSTableColumn*,NSInteger)> text;
    std::function<void(id)> action;
}
-(void)activate:(id)sender;
@end

@implementation ProducerNoteExpressionActions
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table { return count?count():0; }
-(NSView*)tableView:(NSTableView*)table viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    return text?[NSTextField labelWithString:text(column,row)]:nil;
}
-(void)tableViewSelectionDidChange:(NSNotification*)notice { [self activate:notice.object]; }
-(void)activate:(id)sender { if(action)action(sender); }
@end

namespace desktop {
namespace {
using Point=producer::music::NoteExpressionPoint;
using Type=producer::music::NoteExpressionType;
using Tick=producer::music::Tick;
constexpr int width=626,height=350;
NSString* caption(Type type){return type==Type::volume?@"Volume":@"Pan";}
double displayValue(const Point& point){return point.type==Type::volume?point.value*400.0:point.value*200.0-100.0;}
auto key(const Point& point){return std::pair{point.offset,point.type};}

template<class T> T readNumber(NSTextField* field,const char* problem){
    const std::string input=[field.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet].UTF8String;
    std::istringstream parser(input);
    parser.imbue(std::locale::classic());
    T number{};
    if(!(parser>>number)||parser.peek()!=std::char_traits<char>::eof())throw std::runtime_error(problem);
    return number;
}
}

struct SequenceNoteExpressionWindow::Impl {
    std::vector<Note> notes;
    AppKitModalWindow window;
    ProducerNoteExpressionActions* actions=[ProducerNoteExpressionActions new];
    NSView* root=[[NSView alloc] initWithFrame:NSMakeRect(0,0,width,height)];
    NSPopUpButton *noteChoice=nullptr,*typeChoice=nullptr;
    NSTableView* table=nullptr;
    NSTextField *offset=nullptr,*value=nullptr,*valueCaption=nullptr,*status=nullptr;
    NSButton *update=nullptr,*remove=nullptr;

    Impl(std::vector<Note> items,std::size_t selected):notes(std::move(items)){
        label(NSMakeRect(16,311,77,22),@"Note");
        noteChoice=popup(NSMakeRect(95,310,515,25),@"Note");
        std::size_t initial=0;
        for(std::size_t i=0;i<notes.size();++i){
            const auto& item=notes[i];
            if(item.index==selected)initial=i;
            [noteChoice addItemWithTitle:[NSString stringWithFormat:@"Note %zu · PChannel %u · MIDI key %u · Start %lld · Length %lld %@",
                item.index+1,item.note.channel+1,static_cast<unsigned>(item.note.pitch),
                static_cast<long long>(item.note.time),static_cast<long long>(item.note.duration),item.note.milliseconds?@"ms":@"ticks"]];
        }
        [noteChoice selectItemAtIndex:initial];
        auto* scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(16,137,594,163)] autorelease];
        scroll.hasVerticalScroller=YES;scroll.borderType=NSBezelBorder;
        table=[[[NSTableView alloc] initWithFrame:scroll.bounds] autorelease];
        table.usesAlternatingRowBackgroundColors=YES;
        table.accessibilityLabel=@"Expression points";
        constexpr std::array<CGFloat,3> widths{182,187,201};
        const std::array<NSString*,3> columns{@"Offset",@"Expression",@"Value"};
        for(std::size_t i=0;i<columns.size();++i){
            auto* column=[[[NSTableColumn alloc] initWithIdentifier:columns[i]] autorelease];
            column.title=columns[i];column.width=widths[i];[table addTableColumn:column];
        }
        table.delegate=actions;table.dataSource=actions;
        scroll.documentView=table;[root addSubview:scroll];
        label(NSMakeRect(16,106,132,21),notes.front().note.milliseconds?@"Offset (ms)":@"Offset (ticks)");
        offset=field(NSMakeRect(16,82,124,24),@"Offset");
        label(NSMakeRect(153,106,142,21),@"Expression");
        typeChoice=popup(NSMakeRect(153,82,148,25),@"Expression");
        [typeChoice addItemWithTitle:caption(Type::volume)];
        [typeChoice addItemWithTitle:caption(Type::pan)];
        valueCaption=label(NSMakeRect(312,106,294,21),@"");
        value=field(NSMakeRect(312,82,144,24),@"Value");
        auto* add=button(NSMakeRect(478,80,132,28),@"Add Point");
        update=button(NSMakeRect(16,45,129,28),@"Update Point");
        remove=button(NSMakeRect(153,45,139,28),@"Delete Point");
        status=[NSTextField wrappingLabelWithString:@""];
        status.frame=NSMakeRect(16,10,380,32);[root addSubview:status];
        auto* cancel=button(NSMakeRect(410,14,90,28),@"Cancel");
        auto* apply=button(NSMakeRect(508,14,102,28),@"Apply");
        cancel.keyEquivalent=@"\033";
        actions->count=[this]{return static_cast<NSInteger>(current().points.size());};
        actions->text=[this](NSTableColumn* column,NSInteger row){
            const auto& point=current().points.at(row);
            if([column.identifier isEqualToString:@"Offset"])return [NSString stringWithFormat:@"%lld",static_cast<long long>(point.offset)];
            if([column.identifier isEqualToString:@"Expression"])return caption(point.type);
            return [NSString stringWithFormat:@"%.6g %@",displayValue(point),point.type==Type::volume?@"%":@""];
        };
        actions->action=[this,add,cancel,apply](id sender){
            try{
                status.stringValue=@"";
                if(sender==cancel){window.finish(0);return;}
                if(sender==apply){window.finish(1);return;}
                if(sender==noteChoice){reload();return;}
                if(sender==typeChoice){setValueHelp(true);return;}
                if(sender==table){showSelection();return;}
                if(sender==add||sender==update)editPoint(sender==update);
                else if(sender==remove&&table.selectedRow>=0){
                    current().points.erase(current().points.begin()+table.selectedRow);
                    current().changed=true;
                    reload();
                }
            }catch(const std::exception& error){status.stringValue=[NSString stringWithUTF8String:error.what()];}
        };
        reload();
    }
    ~Impl(){
        window.close();
        table.delegate=nil;table.dataSource=nil;
        [actions release];[root release];
    }

    Note& current(){return notes.at(noteChoice.indexOfSelectedItem);}
    Type type() const {return typeChoice.indexOfSelectedItem==0?Type::volume:Type::pan;}
    NSTextField* label(NSRect frame,NSString* text){
        auto* view=[NSTextField labelWithString:text];view.frame=frame;[root addSubview:view];return view;
    }
    NSTextField* field(NSRect frame,NSString* label){
        auto* view=[[[NSTextField alloc] initWithFrame:frame] autorelease];view.accessibilityLabel=label;
        [root addSubview:view];return view;
    }
    NSButton* button(NSRect frame,NSString* text){
        auto* view=[NSButton buttonWithTitle:text target:actions action:@selector(activate:)];
        view.frame=frame;view.bezelStyle=NSBezelStyleRounded;[root addSubview:view];return view;
    }
    NSPopUpButton* popup(NSRect frame,NSString* label){
        auto* view=[[[NSPopUpButton alloc] initWithFrame:frame pullsDown:NO] autorelease];
        view.target=actions;view.action=@selector(activate:);view.accessibilityLabel=label;
        [root addSubview:view];return view;
    }
    void setValueHelp(bool reset){
        const bool volume=type()==Type::volume;
        valueCaption.stringValue=volume?@"Volume (0–400%, 100% = 0 dB)":@"Pan (−100 left, 0 center, +100 right)";
        if(reset)value.stringValue=volume?@"100":@"0";
    }
    void showSelection(){
        const auto row=table.selectedRow;
        const bool selected=row>=0&&static_cast<std::size_t>(row)<current().points.size();
        update.enabled=remove.enabled=selected;
        if(!selected)return;
        const auto& point=current().points[row];
        offset.stringValue=[NSString stringWithFormat:@"%lld",static_cast<long long>(point.offset)];
        [typeChoice selectItemAtIndex:point.type==Type::volume?0:1];
        value.stringValue=[NSString stringWithFormat:@"%.12g",displayValue(point)];
        setValueHelp(false);
    }
    void reload(){
        [table deselectAll:nil];[table reloadData];
        offset.stringValue=@"0";
        setValueHelp(true);showSelection();
    }
    void editPoint(bool replace){
        auto& note=current();
        const auto position=readNumber<Tick>(offset,"Enter a whole-number offset within the note.");
        if(position<0||position>=note.note.duration)throw std::runtime_error("Enter an offset within the note.");
        const auto percent=readNumber<double>(value,"Enter a numeric expression value.");
        const auto expression=type();
        const bool volume=expression==Type::volume;
        if(!std::isfinite(percent)||percent<(volume?0:-100)||percent>(volume?400:100))
            throw std::runtime_error("Enter a value within the displayed range.");
        const Point point{position,expression,volume?percent/400.0:(percent+100.0)/200.0};
        auto next=note.points;
        if(replace&&table.selectedRow>=0)next.erase(next.begin()+table.selectedRow);
        const auto existing=std::ranges::lower_bound(next,key(point),{},key);
        if(existing!=next.end()&&key(*existing)==key(point))*existing=point;
        else next.insert(existing,point);
        if(next.size()>4096)throw std::runtime_error("A note can contain up to 4096 expression points.");
        note.changed|=next!=note.points;
        note.points=std::move(next);
        const auto row=std::ranges::lower_bound(note.points,key(point),{},key)-note.points.begin();
        [table reloadData];[table selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
        showSelection();
    }
};

SequenceNoteExpressionWindow::SequenceNoteExpressionWindow(std::vector<Note> notes,std::size_t selected)
    :impl_(std::make_shared<Impl>(std::move(notes),selected)){}
SequenceNoteExpressionWindow::~SequenceNoteExpressionWindow(){impl_->window.close();}
bool SequenceNoteExpressionWindow::active() const{return impl_->window.active();}
bool SequenceNoteExpressionWindow::show(void* owner,Complete complete){
    const std::weak_ptr<Impl> weak=impl_;
    return impl_->window.show(owner,"Note Expression",width,height,[weak](void* anchor){
        const auto state=weak.lock();
        if(!state)return false;
        [static_cast<NSView*>(anchor) addSubview:state->root];
        return true;
    },[weak]{if(const auto state=weak.lock())[state->root removeFromSuperview];},
    [weak,complete=std::move(complete)](int result){
        if(const auto state=weak.lock();state&&result==1)complete(std::move(state->notes));
    });
}
}
