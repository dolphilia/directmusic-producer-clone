#include "HalionProgramBrowser.h"

#include "../appearance/AppKitFilePanel.h"
#include "../appearance/AppKitModalWindow.h"
#include "../playback/HalionPresetCatalog.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <array>
#include <set>
#include <tuple>

@interface ProducerHalionBrowserView : NSView
@end
@implementation ProducerHalionBrowserView
- (BOOL)isFlipped { return YES; }
@end

@interface ProducerHalionBrowserActions : NSObject <NSTableViewDataSource,NSTableViewDelegate,NSSearchFieldDelegate> {
@public
    std::function<void(id)> change;
    std::function<void()> doubleClick;
    std::function<NSInteger()> count;
    std::function<NSView*(NSTableColumn*,NSInteger)> cell;
}
- (void)activate:(id)sender;
- (void)doubleClick:(id)sender;
@end
@implementation ProducerHalionBrowserActions
- (void)activate:(id)sender { if(change)change(sender); }
- (void)doubleClick:(id)sender { if(doubleClick)doubleClick(); }
- (NSInteger)numberOfRowsInTableView:(NSTableView*)table { return count?count():0; }
- (NSView*)tableView:(NSTableView*)table viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    return cell?cell(column,row):nil;
}
- (void)tableViewSelectionDidChange:(NSNotification*)notice { [self activate:notice.object]; }
- (void)controlTextDidChange:(NSNotification*)notice { [self activate:notice.object]; }
@end

namespace desktop {
namespace {
namespace dm=producer::formats::directmusic;
constexpr int width=840,height=480;
NSString* ns(const std::string& text){
    auto* value=[NSString stringWithUTF8String:text.c_str()];
    return value?value:@"";
}
bool contains(const std::string& value,NSString* query){
    return [ns(value) rangeOfString:query options:NSCaseInsensitiveSearch|NSDiacriticInsensitiveSearch].location!=NSNotFound;
}
struct Entry {
    dm::HalionProgramReference reference;
    std::array<std::string,4> tags;
    int gmNumber=0;
    HalionPresetKind kind=HalionPresetKind::program;
    bool available=true;
};
}

struct HalionProgramBrowser::Impl {
    AppKitModalWindow window;
    std::unique_ptr<AppKitOpenFileSheet> openFile;
    ProducerHalionBrowserView* root=[ProducerHalionBrowserView new];
    ProducerHalionBrowserActions* actions=[ProducerHalionBrowserActions new];
    NSSearchField* search=nil;
    NSPopUpButton* mode=nil;
    std::array<NSPopUpButton*,4> filters{};
    NSTableView* table=nil;
    NSButton* choose=nil;
    NSButton* cancel=nil;
    NSButton* open=nil;
    NSTextField* status=nil;
    std::vector<Entry> entries;
    std::vector<std::size_t> filtered;
    std::optional<dm::HalionProgramReference> current;
    std::optional<Entry> accepted;
    std::string indexStatus;
    HalionProduct product=HalionProduct::full;
    bool sonicDrums=false;

    Impl(){
        actions->change=[this](id sender){
            if(sender==table){updateSelection();return;}
            if(sender==choose){accept();return;}
            if(sender==cancel){window.finish(0);return;}
            if(sender==open){pickFile();return;}
            if(sender==mode||sender==filters[0]||sender==filters[2])updateFilters();
            filterRows();
        };
        actions->count=[this]{return static_cast<NSInteger>(filtered.size());};
        actions->cell=[this](NSTableColumn* column,NSInteger row){return cell(column,row);};
        actions->doubleClick=[this]{if(table.clickedRow>=0)accept();};

        search=[[NSSearchField alloc] initWithFrame:NSMakeRect(18,16,568,26)];
        search.placeholderString=@"Search program, library, or category";
        search.accessibilityLabel=@"Search HALion Programs";
        search.delegate=actions;
        [root addSubview:search];
        [search release];
        mode=popup(NSMakeRect(596,16,226,26),@"Sound type");
        [mode addItemsWithTitles:@[@"Programs",@"GM",@"Layers",@"Multis",@"All sound types"]];

        constexpr std::array labels{"Category","Sub Category","Style","Sub Style"};
        for(std::size_t i=0;i<filters.size();++i)
            filters[i]=popup(NSMakeRect(18+static_cast<CGFloat>(i)*203,55,196,26),
                [NSString stringWithUTF8String:labels[i]]);

        auto* scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(18,94,804,322)] autorelease];
        scroll.hasVerticalScroller=YES;
        scroll.borderType=NSBezelBorder;
        table=[[[NSTableView alloc] initWithFrame:scroll.bounds] autorelease];
        table.accessibilityLabel=@"HALion sounds";
        table.usesAlternatingRowBackgroundColors=YES;
        table.allowsMultipleSelection=NO;
        table.dataSource=actions;
        table.delegate=actions;
        table.target=actions;
        table.doubleAction=@selector(doubleClick:);
        for(const auto& [id,title,size]:std::array<std::tuple<NSString*,NSString*,CGFloat>,5>{{
            {@"name",@"Name",270},{@"library",@"Library",169},{@"category",@"Category",165},
            {@"style",@"Style",122},{@"kind",@"Type",69}}}){
            auto* column=[[[NSTableColumn alloc] initWithIdentifier:id] autorelease];
            column.title=title;
            column.width=size;
            [table addTableColumn:column];
        }
        scroll.documentView=table;
        [root addSubview:scroll];

        status=[NSTextField labelWithString:@""];
        status.frame=NSMakeRect(18,424,804,18);
        status.textColor=NSColor.secondaryLabelColor;
        status.lineBreakMode=NSLineBreakByTruncatingTail;
        [root addSubview:status];
        open=button(@"Open Preset File…",NSMakeRect(18,448,180,24),@"");
        cancel=button(@"Cancel",NSMakeRect(630,448,92,24),@"\033");
        choose=button(@"Choose",NSMakeRect(730,448,92,24),@"\r");
    }
    ~Impl(){
        openFile.reset();
        window.close();
        [root release];
        [actions release];
    }

    NSPopUpButton* popup(NSRect frame,NSString* label){
        auto* popup=[[[NSPopUpButton alloc] initWithFrame:frame pullsDown:NO] autorelease];
        popup.accessibilityLabel=label;
        popup.target=actions;
        popup.action=@selector(activate:);
        [root addSubview:popup];
        return popup;
    }
    NSButton* button(NSString* title,NSRect frame,NSString* key){
        auto* button=[NSButton buttonWithTitle:title target:actions action:@selector(activate:)];
        button.frame=frame;
        button.keyEquivalent=key;
        [root addSubview:button];
        return button;
    }

    void load(std::vector<dm::HalionProgramReference> registered,const BandSoundNames& sonicGmSounds){
        try{
            for(auto& preset:readHalionFactoryPresets(false)){
                if(product==HalionProduct::sonic){
                    if(preset.kind!=HalionPresetKind::program||preset.library!="Sonic Selection")continue;
                    if(sonicDrums&&preset.gmNumber!=129)continue;
                    if(!sonicDrums){
                        const auto number=halionGmMidiProgram(preset.gmNumber);
                        if(!number)continue;
                        const auto name=sonicGmSounds.find(*number);
                        if(name==sonicGmSounds.end()||name->second.toStdString()!=preset.name)continue;
                    }
                }
                entries.push_back({{dm::HalionProgramSource::factory,std::move(preset.name),
                    std::move(preset.library),std::move(preset.uri)},
                    {std::move(preset.category),std::move(preset.subCategory),std::move(preset.style),
                     std::move(preset.subStyle)},preset.gmNumber,preset.kind,true});
            }
        }catch(const std::exception& e){indexStatus=e.what();}
        const auto addStored=[&](dm::HalionProgramReference ref){
            if(std::ranges::any_of(entries,[&](const auto& e){
                return e.reference.source==ref.source&&e.reference.location==ref.location;
            }))return;
            const auto local=ref.source==dm::HalionProgramSource::localFile;
            std::error_code error;
            bool exists=local&&!sonicDrums&&std::filesystem::is_regular_file(ref.location,error);
            if(exists&&product==HalionProduct::sonic){
                try{readHalionProgramFile(ref.location,product);}
                catch(const std::exception&){exists=false;}
            }
            entries.push_back({std::move(ref),{},0,HalionPresetKind::program,exists});
        };
        if(current)addStored(*current);
        for(auto& ref:registered)addStored(std::move(ref));
        std::ranges::stable_sort(entries,[](const auto& a,const auto& b){
            const auto order=[ns(a.reference.name) localizedCaseInsensitiveCompare:ns(b.reference.name)];
            if(order!=NSOrderedSame)return order==NSOrderedAscending;
            return std::tie(a.reference.library,a.reference.location)<std::tie(b.reference.library,b.reference.location);
        });
    }
    bool showsType(const Entry& e) const{
        switch(mode.indexOfSelectedItem){
            case 1:return e.kind==HalionPresetKind::program&&e.gmNumber>0;
            case 2:return e.kind==HalionPresetKind::layer;
            case 3:return e.kind==HalionPresetKind::multi;
            case 4:return true;
            default:return e.kind==HalionPresetKind::program;
        }
    }
    void updateFilters(){
        const std::array names{@"All Categories",@"All Sub Categories",@"All Styles",@"All Sub Styles"};
        for(std::size_t i=0;i<filters.size();++i){
            auto* popup=filters[i];
            NSString* old=[[popup titleOfSelectedItem] copy];
            [popup removeAllItems];
            [popup addItemWithTitle:names[i]];
            std::set<std::string> values;
            for(const auto& entry:entries){
                if(!showsType(entry))continue;
                if((i==1||i==3)&&filters[i-1].indexOfSelectedItem>0&&
                    ![filters[i-1].titleOfSelectedItem isEqualToString:ns(entry.tags[i-1])])continue;
                if(!entry.tags[i].empty())values.insert(entry.tags[i]);
            }
            for(const auto& value:values)[popup addItemWithTitle:ns(value)];
            if(old&&[popup itemWithTitle:old])[popup selectItemWithTitle:old];
            [old release];
        }
    }
    void filterRows(){
        std::optional<std::size_t> previous;
        if(table.selectedRow>=0&&static_cast<std::size_t>(table.selectedRow)<filtered.size())
            previous=filtered[static_cast<std::size_t>(table.selectedRow)];
        const auto query=[search.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        filtered.clear();
        NSInteger selected=-1;
        for(std::size_t index=0;index<entries.size();++index){
            const auto& entry=entries[index];
            if(!showsType(entry))continue;
            bool visible=true;
            for(std::size_t tag=0;tag<filters.size();++tag)
                if(filters[tag].indexOfSelectedItem>0&&
                    ![filters[tag].titleOfSelectedItem isEqualToString:ns(entry.tags[tag])])visible=false;
            if(!visible)continue;
            if(query.length&&!contains(entry.reference.name,query)&&!contains(entry.reference.library,query)&&
                !std::ranges::any_of(entry.tags,[&](const auto& tag){return contains(tag,query);}))continue;
            if(previous==index||(!previous&&current&&entry.reference.location==current->location))
                selected=static_cast<NSInteger>(filtered.size());
            filtered.push_back(index);
        }
        [table reloadData];
        if(selected>=0){
            [table selectRowIndexes:[NSIndexSet indexSetWithIndex:static_cast<NSUInteger>(selected)] byExtendingSelection:NO];
            [table scrollRowToVisible:selected];
        }else [table deselectAll:nil];
        updateSelection();
    }
    NSTableCellView* cellView(NSTableColumn* column,NSString* value){
        auto* view=static_cast<NSTableCellView*>([table makeViewWithIdentifier:column.identifier owner:nil]);
        if(!view){
            view=[[[NSTableCellView alloc] initWithFrame:NSMakeRect(0,0,column.width,20)] autorelease];
            view.identifier=column.identifier;
            auto* label=[NSTextField labelWithString:@""];
            label.frame=NSInsetRect(view.bounds,3,1);
            label.autoresizingMask=NSViewWidthSizable;
            label.lineBreakMode=NSLineBreakByTruncatingTail;
            [view addSubview:label];
            view.textField=label;
        }
        view.textField.stringValue=value;
        view.toolTip=value;
        return view;
    }
    NSTableCellView* cell(NSTableColumn* column,NSInteger row){
        if(row<0||static_cast<std::size_t>(row)>=filtered.size())return nil;
        const auto& e=entries[filtered[static_cast<std::size_t>(row)]];
        NSString* value=@"";
        if([column.identifier isEqualToString:@"name"])value=ns(e.reference.name);
        if([column.identifier isEqualToString:@"library"])value=ns(e.reference.library);
        if([column.identifier isEqualToString:@"category"])
            value=ns(e.tags[1].empty()?e.tags[0]:e.tags[0]+" / "+e.tags[1]);
        if([column.identifier isEqualToString:@"style"])
            value=ns(e.tags[3].empty()?e.tags[2]:e.tags[2]+" / "+e.tags[3]);
        if([column.identifier isEqualToString:@"kind"])
            value=!e.available?@"Missing":e.kind==HalionPresetKind::layer?@"Layer":
                e.kind==HalionPresetKind::multi?@"Multi":@"Program";
        auto* view=cellView(column,value);
        if([column.identifier isEqualToString:@"name"])view.toolTip=ns(e.reference.location);
        return view;
    }
    const Entry* selection() const{
        const auto row=table.selectedRow;
        return row<0||static_cast<std::size_t>(row)>=filtered.size()?nullptr:&entries[filtered[static_cast<std::size_t>(row)]];
    }
    void updateSelection(){
        const auto* entry=selection();
        choose.enabled=entry&&entry->available&&entry->kind==HalionPresetKind::program;
        if(entry&&!entry->available)status.stringValue=@"This sound is unavailable. Choose an installed sound or locate the preset file.";
        else if(entry&&entry->kind==HalionPresetKind::multi)status.stringValue=@"Load a Multi from Plug-in Instruments.";
        else if(entry&&entry->kind==HalionPresetKind::layer)status.stringValue=@"Choose a Program for this MIDI part.";
        else if(!indexStatus.empty())status.stringValue=ns(indexStatus);
        else if(product==HalionProduct::sonic&&entries.empty())status.stringValue=@"Enable GM Mode and register GM Sound Names, or open a local Sonic Program.";
        else status.stringValue=filtered.size()==1?@"1 sound":[NSString stringWithFormat:@"%zu sounds",filtered.size()];
    }
    void accept(){
        const auto* entry=selection();
        if(!entry||!choose.enabled)return;
        accepted=*entry;
        window.finish(1);
    }
    void pickFile(){
        if(openFile)return;
        constexpr const char* types[]{"vstpreset"};
        openFile=std::make_unique<AppKitOpenFileSheet>(root,"Open HALion Program",types,[this](auto,auto,auto path){
            openFile.reset();
            if(path.empty())return;
            try{readHalionProgramFile(path,product);}
            catch(const std::exception& e){status.stringValue=ns(e.what());return;}
            accepted=Entry{{dm::HalionProgramSource::localFile,path.stem().string(),"Local Presets",path.string()},{}};
            window.finish(1);
        });
        if(openFile->startError()){
            openFile.reset();
            status.stringValue=@"Could not open the preset file chooser.";
        }
    }
};

HalionProgramBrowser::HalionProgramBrowser():impl_(std::make_unique<Impl>()){}
HalionProgramBrowser::~HalionProgramBrowser()=default;
bool HalionProgramBrowser::show(void* owner,std::uint32_t pchannel,HalionProduct product,BandSoundNames sonicGmSounds,
        std::optional<dm::HalionProgramReference> current,std::vector<dm::HalionProgramReference> registered,
        HalionProgramSelected complete){
    auto* ui=impl_.get();
    ui->product=product;
    ui->sonicDrums=product==HalionProduct::sonic&&pchannel==9;
    if(product==HalionProduct::sonic){
        [ui->mode removeAllItems];
        [ui->mode addItemsWithTitles:@[@"Programs",@"GM"]];
        ui->open.hidden=ui->sonicDrums;
    }
    ui->current=std::move(current);
    ui->load(std::move(registered),sonicGmSounds);
    ui->updateFilters();
    ui->filterRows();
    const auto title=std::string(product==HalionProduct::sonic?"HALion Sonic Program — PChannel ":"HALion Program — PChannel ")+
        std::to_string(std::uint64_t(pchannel)+1);
    return ui->window.show(owner,title.c_str(),width,height,[ui](void* anchor){
        auto* parent=static_cast<NSView*>(anchor);
        ui->root.frame=parent.bounds;
        [parent addSubview:ui->root];
        [parent.window makeFirstResponder:ui->search];
        return true;
    },[ui]{[ui->root removeFromSuperview];},[ui,complete=std::move(complete)](int result){
        if(result==1&&ui->accepted&&complete)
            complete(std::move(ui->accepted->reference),ui->accepted->gmNumber);
    },AppKitModalCaption::system);
}
bool HalionProgramBrowser::active() const{return impl_->window.active();}
}
