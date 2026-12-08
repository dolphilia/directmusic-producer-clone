#include "HalionReferenceWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include <juce_events/juce_events.h>

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <algorithm>
#include <array>
#include <thread>

@interface ProducerHalionReferenceView : NSView
@end
@implementation ProducerHalionReferenceView
- (BOOL)isFlipped { return YES; }
@end

@interface ProducerHalionReferenceActions : NSObject <NSTableViewDataSource,NSTableViewDelegate> {
@public
    std::function<void(id)> clicked;
    std::function<NSInteger()> rows;
    std::function<NSView*(NSTableColumn*,NSInteger)> cell;
}
- (void)activate:(id)sender;
@end
@implementation ProducerHalionReferenceActions
- (void)activate:(id)sender { if(clicked)clicked(sender); }
- (NSInteger)numberOfRowsInTableView:(NSTableView*)table { return rows?rows():0; }
- (NSView*)tableView:(NSTableView*)table viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    return cell?cell(column,row):nil;
}
- (void)tableViewSelectionDidChange:(NSNotification*)notice { [self activate:notice.object]; }
@end

namespace desktop {
namespace {
namespace fs=std::filesystem;
constexpr int width=960,height=524;
NSString* ns(const std::string& text){
    auto* value=[NSString stringWithUTF8String:text.c_str()];
    return value?value:@"";
}
}

struct HalionReferenceWindow::Impl : std::enable_shared_from_this<Impl> {
    AppKitModalWindow window;
    ProducerHalionReferenceView* root=[ProducerHalionReferenceView new];
    ProducerHalionReferenceActions* actions=[ProducerHalionReferenceActions new];
    NSTableView* table=nil;
    NSTextField* status=nil;
    NSTextField* current=nil;
    NSPopUpButton* candidate=nil;
    NSButton* search=nil;
    NSButton* file=nil;
    NSButton* apply=nil;
    NSOpenPanel* panel=nil;
    std::optional<HalionReferenceAudit> audit;
    HalionReferenceAudit::Candidates found;
    HalionReferenceAudit::Relinks queued;
    std::vector<fs::path> choices;
    std::shared_ptr<std::atomic_bool> cancelled=std::make_shared<std::atomic_bool>(false);
    std::function<bool()> canApply;
    std::function<void(std::size_t)> changed;
    bool scanning=false;

    Impl(){
        status=label(NSMakeRect(18,15,924,26));
        auto* scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(18,48,924,336)] autorelease];
        scroll.borderType=NSBezelBorder;
        scroll.hasVerticalScroller=YES;
        table=[[[NSTableView alloc] initWithFrame:scroll.bounds] autorelease];
        table.accessibilityLabel=@"HALion Program references";
        table.usesAlternatingRowBackgroundColors=YES;
        table.dataSource=actions;
        table.delegate=actions;
        table.columnAutoresizingStyle=NSTableViewLastColumnOnlyAutoresizingStyle;
        constexpr std::array columns{"Document","Band","PCh","Program","Source","Status"};
        constexpr std::array sizes{138,112,42,201,147,239};
        for(std::size_t i=0;i<columns.size();++i){
            auto* column=[[[NSTableColumn alloc] initWithIdentifier:ns(columns[i])] autorelease];
            column.title=ns(columns[i]);
            column.width=sizes[i];
            [table addTableColumn:column];
        }
        scroll.documentView=table;
        [root addSubview:scroll];
        current=label(NSMakeRect(18,392,924,22));
        candidate=[[[NSPopUpButton alloc] initWithFrame:NSMakeRect(18,422,924,26) pullsDown:NO] autorelease];
        candidate.accessibilityLabel=@"Replacement file";
        candidate.target=actions;
        candidate.action=@selector(activate:);
        [root addSubview:candidate];
        search=button(NSMakeRect(18,475,150,28),@"Search Folder…");
        file=button(NSMakeRect(176,475,136,28),@"Choose File…");
        apply=button(NSMakeRect(784,475,158,28),@"Apply Relinks");
        auto* cancel=button(NSMakeRect(672,475,104,28),@"Cancel");
        cancel.keyEquivalent=@"\033";
        actions->clicked=[this,cancel](id sender){
            if(sender==cancel){window.finish(0);return;}
            if(sender==table){updateSelection();return;}
            if(sender==search||sender==file){pick(sender==search);return;}
            if(sender==apply){applyRelinks();return;}
            if(sender==candidate)selectCandidate();
        };
        actions->rows=[this]{return audit?static_cast<NSInteger>(audit->rows().size()):0;};
        actions->cell=[this](NSTableColumn* column,NSInteger index)->NSView*{
            const auto& row=audit->rows().at(static_cast<std::size_t>(index));
            const auto* key=column.identifier.UTF8String;
            std::string value;
            if(std::string_view(key)=="Document")value=row.document->name();
            else if(std::string_view(key)=="Band")value=row.band;
            else if(std::string_view(key)=="PCh")value=std::to_string(std::uint64_t(row.pchannel)+1);
            else if(std::string_view(key)=="Program")value=row.sound;
            else if(std::string_view(key)=="Source")value=row.source;
            else value=queued.contains(static_cast<std::size_t>(index))?"Relink queued":row.status;
            auto* cell=[NSTextField labelWithString:ns(value)];
            cell.lineBreakMode=NSLineBreakByTruncatingTail;
            cell.toolTip=ns(value);
            return cell;
        };
    }

    ~Impl(){
        window.close();
        table.dataSource=nil;
        table.delegate=nil;
        [actions release];
        [root release];
    }

    NSTextField* label(NSRect rect){
        auto* view=[NSTextField labelWithString:@""];
        view.frame=rect;
        view.lineBreakMode=NSLineBreakByTruncatingMiddle;
        [root addSubview:view];
        return view;
    }
    NSButton* button(NSRect rect,NSString* title){
        auto* view=[NSButton buttonWithTitle:title target:actions action:@selector(activate:)];
        view.frame=rect;
        view.bezelStyle=NSBezelStyleRounded;
        [root addSubview:view];
        return view;
    }
    void message(const std::string& text){
        status.stringValue=ns(text);
        status.toolTip=ns(text);
    }
    void updateSelection(){
        const auto index=table.selectedRow;
        choices.clear();
        [candidate removeAllItems];
        [candidate addItemWithTitle:@"Keep current reference"];
        file.enabled=NO;
        candidate.enabled=NO;
        current.stringValue=@"";
        current.toolTip=nil;
        if(index>=0&&static_cast<std::size_t>(index)<audit->rows().size()){
            const auto& row=audit->rows()[index];
            const auto path=!row.resolved.empty()?row.resolved.string():row.reference?row.reference->location:row.source;
            current.stringValue=ns(path);
            current.toolTip=current.stringValue;
            file.enabled=row.relinkable();
            if(row.relinkable()){
                const auto matches=found.find(row.filename());
                if(matches!=found.end())choices=matches->second;
                const auto pending=queued.find(index);
                if(pending!=queued.end()&&std::ranges::find(choices,pending->second)==choices.end())
                    choices.push_back(pending->second);
                for(const auto& choice:choices)[candidate addItemWithTitle:ns(choice.string())];
                candidate.enabled=!choices.empty();
                if(pending!=queued.end())
                    [candidate selectItemAtIndex:1+std::ranges::distance(choices.begin(),std::ranges::find(choices,pending->second))];
            }
        }
        apply.enabled=!queued.empty();
        apply.title=queued.empty()?@"Apply Relinks":ns("Apply "+std::to_string(queued.size())+(queued.size()==1?" Relink":" Relinks"));
    }
    void selectCandidate(){
        const auto row=table.selectedRow;
        const auto selection=candidate.indexOfSelectedItem;
        if(row<0||selection<0)return;
        if(selection==0)queued.erase(row);
        else queued[row]=choices.at(static_cast<std::size_t>(selection-1));
        [table reloadDataForRowIndexes:[NSIndexSet indexSetWithIndex:row]
            columnIndexes:[NSIndexSet indexSetWithIndexesInRange:NSMakeRange(0,table.numberOfColumns)]];
        updateSelection();
    }
    void pick(bool directory){
        if(panel||(scanning&&directory))return;
        const auto row=table.selectedRow;
        if(!directory&&row<0)return;
        panel=[[NSOpenPanel openPanel] retain];
        panel.title=directory?@"Search for HALion Programs":@"Choose a replacement Program";
        panel.canChooseDirectories=directory;
        panel.canChooseFiles=!directory;
        panel.allowsMultipleSelection=NO;
        if(!directory)panel.allowedContentTypes=@[[UTType typeWithFilenameExtension:@"vstpreset"]];
        const auto parent=audit->projectFile().parent_path();
        if(!parent.empty())panel.directoryURL=[NSURL fileURLWithPath:ns(parent.string()) isDirectory:YES];
        const auto weak=weak_from_this();
        [panel beginSheetModalForWindow:root.window completionHandler:^(NSModalResponse response){
            const auto state=weak.lock();
            if(!state||!state->panel)return;
            fs::path selected;
            if(response==NSModalResponseOK)
                if(const auto* path=state->panel.URL.fileSystemRepresentation)selected=path;
            [state->panel release];
            state->panel=nil;
            if(selected.empty())return;
            if(directory)state->searchFolder(std::move(selected));
            else state->selectFile(static_cast<std::size_t>(row),std::move(selected));
        }];
    }
    void selectFile(std::size_t row,fs::path path){
        try{
            readHalionProgramFile(path,audit->product());
            queued[row]=std::move(path);
            [table reloadDataForRowIndexes:[NSIndexSet indexSetWithIndex:row]
                columnIndexes:[NSIndexSet indexSetWithIndexesInRange:NSMakeRange(0,table.numberOfColumns)]];
            updateSelection();
        }catch(const std::exception& error){message(error.what());}
    }
    void searchFolder(fs::path directory){
        std::vector<std::string> names;
        for(const auto& row:audit->rows())if(row.relinkable())names.push_back(row.filename());
        const auto product=audit->product();
        const auto stop=cancelled;
        const auto weak=weak_from_this();
        message("Searching "+directory.string());
        scanning=true;
        search.enabled=NO;
        std::thread([weak,stop,product,names=std::move(names),directory=std::move(directory)]{
            HalionReferenceAudit::Candidates matches;
            std::string failure;
            try{matches=HalionReferenceAudit::findCandidates(directory,names,product,stop.get());}
            catch(const std::exception& error){failure=error.what();}
            if(stop->load(std::memory_order_relaxed)||weak.expired())return;
            juce::MessageManager::callAsync([weak,matches=std::move(matches),failure=std::move(failure)]() mutable{
                const auto state=weak.lock();
                if(!state||!state->window.active())return;
                state->scanning=false;
                state->search.enabled=YES;
                if(!failure.empty()){state->message(failure);return;}
                state->found=std::move(matches);
                state->message(state->found.empty()?"No compatible files with matching names.":"Select a reference and choose its replacement file.");
                state->updateSelection();
            });
        }).detach();
    }
    void applyRelinks(){
        try{
            if(canApply&&!canApply())
                throw std::runtime_error("Stop playback or capture before applying HALion relinks.");
            const auto count=audit->apply(queued);
            auto notify=changed;
            window.finish(1);
            if(count&&notify)notify(count);
        }catch(const std::exception& error){message(error.what());}
    }
    void detach(){
        cancelled->store(true,std::memory_order_relaxed);
        if(panel){
            auto* open=panel;
            panel=nil;
            [open cancel:nil];
            [open release];
        }
        [root removeFromSuperview];
    }
};

HalionReferenceWindow::HalionReferenceWindow():impl_(std::make_shared<Impl>()){}
HalionReferenceWindow::~HalionReferenceWindow()=default;
bool HalionReferenceWindow::active() const{return impl_->window.active();}
bool HalionReferenceWindow::show(void* owner,const std::string& title,HalionReferenceAudit audit,
        std::function<bool()> canApply,std::function<void(std::size_t)> changed){
    auto& ui=*impl_;
    ui.audit.emplace(std::move(audit));
    ui.canApply=std::move(canApply);
    ui.changed=std::move(changed);
    const auto& rows=ui.audit->rows();
    ui.message(rows.empty()?"No HALion Program references in this Project.":std::to_string(rows.size())+" HALion Program references");
    ui.search.enabled=std::ranges::any_of(rows,&HalionReferenceRow::relinkable);
    [ui.table reloadData];
    if(!rows.empty())[ui.table selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
    ui.updateSelection();
    return ui.window.show(owner,title.c_str(),width,height,[&ui](void* anchor){
        auto* parent=static_cast<NSView*>(anchor);
        ui.root.frame=parent.bounds;
        [parent addSubview:ui.root];
        [parent.window makeFirstResponder:ui.table];
        return true;
    },[&ui]{ui.detach();},{},AppKitModalCaption::system);
}
}
