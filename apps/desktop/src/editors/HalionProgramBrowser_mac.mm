#include "HalionProgramBrowser.h"

#include "../appearance/AppKitFilePanel.h"
#include "../appearance/AppKitModalWindow.h"
#include "../playback/HalionPresetCatalog.h"
#include <juce_events/juce_events.h>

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
using SoundList=std::vector<dm::HalionProgramReference>;
constexpr int width=840,height=519;
constexpr std::size_t recentLimit=32;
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
bool sameSound(const dm::HalionProgramReference& a,const dm::HalionProgramReference& b){
    return a.source==b.source&&a.location==b.location&&
        (!a.location.empty()||a==b);
}
auto findSound(const SoundList& sounds,const dm::HalionProgramReference& ref){
    return std::ranges::find_if(sounds,[&](const auto& sound){return sameSound(sound,ref);});
}
SoundList readSounds(const juce::XmlElement* xml,const char* group){
    SoundList sounds;
    if(!xml||!xml->hasTagName("HalionBrowser"))return sounds;
    if(const auto* list=xml->getChildByName(group)){
        for(const auto* item:list->getChildIterator()){
            if(!item->hasTagName("Sound"))continue;
            const auto source=item->getStringAttribute("source");
            if(source!="local"&&source!="factory")continue;
            dm::HalionProgramReference sound{source=="local"?dm::HalionProgramSource::localFile:dm::HalionProgramSource::factory,
                item->getStringAttribute("name").toStdString(),item->getStringAttribute("library").toStdString(),
                item->getStringAttribute("location").toStdString()};
            if(!sound.name.empty()&&!sound.location.empty()&&findSound(sounds,sound)==sounds.end())
                sounds.push_back(std::move(sound));
        }
    }
    return sounds;
}
void writeSounds(juce::XmlElement& xml,const char* group,const SoundList& sounds){
    auto* list=xml.createNewChildElement(group);
    for(const auto& sound:sounds){
        auto* item=list->createNewChildElement("Sound");
        item->setAttribute("source",sound.source==dm::HalionProgramSource::localFile?"local":"factory");
        item->setAttribute("name",juce::String(sound.name));
        item->setAttribute("library",juce::String(sound.library));
        item->setAttribute("location",juce::String(sound.location));
    }
}
}

struct HalionProgramBrowser::Impl : std::enable_shared_from_this<Impl> {
    AppKitModalWindow window;
    std::unique_ptr<AppKitOpenFileSheet> openFile;
    ProducerHalionBrowserView* root=[ProducerHalionBrowserView new];
    ProducerHalionBrowserActions* actions=[ProducerHalionBrowserActions new];
    NSSearchField* search=nil;
    NSPopUpButton* mode=nil;
    NSPopUpButton* collection=nil;
    NSPopUpButton* library=nil;
    std::array<NSPopUpButton*,4> filters{};
    NSTableView* table=nil;
    NSButton* choose=nil;
    NSButton* cancel=nil;
    NSButton* open=nil;
    NSButton* favorite=nil;
    NSButton* auditionButton=nil;
    NSButton* refreshIndex=nil;
    NSTextField* status=nil;
    std::vector<Entry> entries;
    std::vector<std::size_t> filtered;
    std::optional<dm::HalionProgramReference> current;
    std::optional<Entry> accepted;
    SoundList used,recent,favorites;
    SoundList openedFiles;
    BandSoundNames sonicGmSounds;
    juce::PropertySet* settings=nullptr;
    std::string indexStatus;
    HalionProduct product=HalionProduct::full;
    bool sonicDrums=false;
    Audition audition;
    std::function<void(bool)> stop;
    std::optional<std::size_t> auditionRow;
    std::string auditionStatus;
    std::uint64_t auditionGeneration=0;
    bool followSelection=false,updatingRows=false;

    Impl(){
        actions->change=[this](id sender){
            if(sender==table){if(!updatingRows)updateSelection();return;}
            if(sender==choose){accept();return;}
            if(sender==cancel){window.finish(0);return;}
            if(sender==open){pickFile();return;}
            if(sender==refreshIndex){reload();return;}
            if(sender==favorite){toggleFavorite();return;}
            if(sender==auditionButton){
                if(followSelection)stopAudition(false);
                else{followSelection=true;updateSelection();}
                return;
            }
            if(sender==mode||sender==collection||sender==library||sender==filters[0]||sender==filters[2])updateFilters();
            filterRows();
        };
        actions->count=[this]{return static_cast<NSInteger>(filtered.size());};
        actions->cell=[this](NSTableColumn* column,NSInteger row){return cell(column,row);};
        actions->doubleClick=[this]{if(table.clickedRow>=0)accept();};

        search=[[NSSearchField alloc] initWithFrame:NSMakeRect(18,16,404,26)];
        search.placeholderString=@"Search program, library, or category";
        search.accessibilityLabel=@"Search HALion Programs";
        search.delegate=actions;
        [root addSubview:search];
        [search release];
        collection=popup(NSMakeRect(432,16,154,26),@"Sound collection");
        [collection addItemsWithTitles:@[@"All Sounds",@"Used in Project",@"Recent",@"Favorites"]];
        mode=popup(NSMakeRect(596,16,226,26),@"Sound type");
        [mode addItemsWithTitles:@[@"Programs",@"GM",@"Layers",@"Multis",@"All sound types"]];

        library=popup(NSMakeRect(18,55,390,26),@"Sound library");
        refreshIndex=button(@"Refresh Library List",NSMakeRect(642,55,180,26),@"");
        constexpr std::array labels{"Category","Sub Category","Style","Sub Style"};
        for(std::size_t i=0;i<filters.size();++i)
            filters[i]=popup(NSMakeRect(18+static_cast<CGFloat>(i)*203,94,196,26),
                [NSString stringWithUTF8String:labels[i]]);

        auto* scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(18,133,804,322)] autorelease];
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
        status.frame=NSMakeRect(18,463,804,18);
        status.textColor=NSColor.secondaryLabelColor;
        status.lineBreakMode=NSLineBreakByTruncatingTail;
        [root addSubview:status];
        open=button(@"Open Preset File…",NSMakeRect(18,487,180,24),@"");
        favorite=button(@"Add to Favorites",NSMakeRect(208,487,184,24),@"");
        auditionButton=button(@"Audition",NSMakeRect(402,487,138,24),@"");
        cancel=button(@"Cancel",NSMakeRect(630,487,92,24),@"\033");
        choose=button(@"Choose",NSMakeRect(730,487,92,24),@"\r");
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

    juce::String settingsKey() const{
        return product==HalionProduct::sonic?"halion-browser-sonic":"halion-browser-full";
    }
    void saveLists(){
        juce::XmlElement xml("HalionBrowser");
        writeSounds(xml,"Recent",recent);
        writeSounds(xml,"Favorites",favorites);
        settings->setValue(settingsKey(),&xml);
    }
    void remember(const dm::HalionProgramReference& ref){
        if(const auto old=findSound(recent,ref);old!=recent.end())recent.erase(old);
        recent.insert(recent.begin(),ref);
        if(recent.size()>recentLimit)recent.resize(recentLimit);
        saveLists();
    }
    void toggleFavorite(){
        const auto* entry=selection();
        if(!entry||!favorite.enabled)return;
        if(const auto old=findSound(favorites,entry->reference);old!=favorites.end())favorites.erase(old);
        else favorites.push_back(entry->reference);
        saveLists();
        updateFilters();
        filterRows();
    }
    void reload(){
        std::optional<dm::HalionProgramReference> selected;
        if(const auto* entry=selection())selected=entry->reference;
        if(followSelection)stopAudition(false);
        [table deselectAll:nil];
        filtered.clear();
        load();
        updateFilters();
        filterRows(std::move(selected));
    }
    void load(){
        entries.clear();
        indexStatus.clear();
        try{
            for(auto& preset:readHalionFactoryPresets(product,false)){
                if(product==HalionProduct::sonic){
                    if(sonicDrums&&(preset.kind!=HalionPresetKind::program||preset.library!="Sonic Selection"||
                        preset.gmNumber!=129))continue;
                }
                entries.push_back({{dm::HalionProgramSource::factory,std::move(preset.name),
                    std::move(preset.library),std::move(preset.uri)},
                    {std::move(preset.category),std::move(preset.subCategory),std::move(preset.style),
                     std::move(preset.subStyle)},preset.gmNumber,preset.kind,true});
            }
        }catch(const std::exception& e){indexStatus=e.what();}
        if(product==HalionProduct::sonic&&!sonicDrums){
            for(const auto& [number,name]:sonicGmSounds){
                const auto displayNumber=static_cast<int>(number)+1;
                if(std::ranges::any_of(entries,[&](const auto& entry){
                    return entry.gmNumber==displayNumber&&entry.reference.library=="Sonic Selection"&&
                        entry.reference.name==name.toStdString();
                }))continue;
                const auto label="GM "+juce::String(displayNumber).paddedLeft('0',3);
                entries.push_back({{dm::HalionProgramSource::factory,name.toStdString(),label.toStdString(),{}},{},displayNumber});
            }
        }
        const auto addStored=[&](const dm::HalionProgramReference& ref){
            if(std::ranges::any_of(entries,[&](const auto& e){
                return sameSound(e.reference,ref);
            }))return;
            const auto local=ref.source==dm::HalionProgramSource::localFile;
            std::error_code error;
            const std::filesystem::path path(ref.location);
            bool exists=local&&!sonicDrums&&path.is_absolute()&&std::filesystem::is_regular_file(path,error);
            if(exists&&product==HalionProduct::sonic){
                try{readHalionProgramFile(ref.location,product);}
                catch(const std::exception&){exists=false;}
            }
            entries.push_back({ref,{},0,HalionPresetKind::program,exists});
        };
        if(current)addStored(*current);
        for(const auto* list:{&used,&recent,&favorites,&openedFiles}){
            for(const auto& ref:*list)addStored(ref);
        }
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
    const SoundList* selectedCollection() const{
        switch(collection.indexOfSelectedItem){
            case 1:return &used;
            case 2:return &recent;
            case 3:return &favorites;
            default:return nullptr;
        }
    }
    bool showsCollection(const Entry& entry) const{
        const auto* list=selectedCollection();
        return !list||findSound(*list,entry.reference)!=list->end();
    }
    bool showsLibrary(const Entry& entry) const{
        return library.indexOfSelectedItem<=0||[library.titleOfSelectedItem isEqualToString:ns(entry.reference.library)];
    }
    void populate(NSPopUpButton* popup,NSString* all,const std::set<std::string>& values){
        NSString* old=[[popup titleOfSelectedItem] copy];
        [popup removeAllItems];
        [popup addItemWithTitle:all];
        for(const auto& value:values)[popup addItemWithTitle:ns(value)];
        if(old&&[popup itemWithTitle:old])[popup selectItemWithTitle:old];
        [old release];
    }
    void updateFilters(){
        std::set<std::string> libraries;
        for(const auto& entry:entries)
            if(!entry.reference.library.empty()&&showsType(entry)&&showsCollection(entry))
                libraries.insert(entry.reference.library);
        populate(library,@"All Libraries",libraries);
        const std::array names{@"All Categories",@"All Sub Categories",@"All Styles",@"All Sub Styles"};
        for(std::size_t i=0;i<filters.size();++i){
            std::set<std::string> values;
            for(const auto& entry:entries){
                if(!showsType(entry)||!showsCollection(entry)||!showsLibrary(entry))continue;
                if((i==1||i==3)&&filters[i-1].indexOfSelectedItem>0&&
                    ![filters[i-1].titleOfSelectedItem isEqualToString:ns(entry.tags[i-1])])continue;
                if(!entry.tags[i].empty())values.insert(entry.tags[i]);
            }
            populate(filters[i],names[i],values);
        }
    }
    void filterRows(std::optional<dm::HalionProgramReference> selectedSound={}){
        const juce::ScopedValueSetter guard(updatingRows,true);
        std::optional<std::size_t> previous;
        if(table.selectedRow>=0&&static_cast<std::size_t>(table.selectedRow)<filtered.size())
            previous=filtered[static_cast<std::size_t>(table.selectedRow)];
        const auto query=[search.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        filtered.clear();
        for(std::size_t index=0;index<entries.size();++index){
            const auto& entry=entries[index];
            if(!showsType(entry)||!showsCollection(entry)||!showsLibrary(entry))continue;
            bool visible=true;
            for(std::size_t tag=0;tag<filters.size();++tag)
                if(filters[tag].indexOfSelectedItem>0&&
                    ![filters[tag].titleOfSelectedItem isEqualToString:ns(entry.tags[tag])])visible=false;
            if(!visible)continue;
            if(query.length&&!contains(entry.reference.name,query)&&!contains(entry.reference.library,query)&&
                !std::ranges::any_of(entry.tags,[&](const auto& tag){return contains(tag,query);}))continue;
            filtered.push_back(index);
        }
        if(selectedCollection()==&recent){
            std::ranges::sort(filtered,{},[&](auto index){return findSound(recent,entries[index].reference)-recent.begin();});
        }
        const auto selected=std::ranges::find_if(filtered,[&](auto index){
            if(selectedSound)return sameSound(entries[index].reference,*selectedSound);
            return previous==index||(!previous&&current&&sameSound(entries[index].reference,*current));
        });
        [table reloadData];
        if(selected!=filtered.end()){
            const auto row=static_cast<NSUInteger>(selected-filtered.begin());
            [table selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
            [table scrollRowToVisible:static_cast<NSInteger>(row)];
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
    void stopAudition(bool close){
        followSelection=false;
        auditionRow.reset();
        auditionStatus.clear();
        ++auditionGeneration;
        if(stop)stop(close);
        if(!close)updateSelection();
    }
    void auditionSelection(const Entry* entry){
        if(!followSelection)return;
        const auto row=entry?std::optional<std::size_t>(entry-entries.data()):std::nullopt;
        if(row&&auditionRow==row)return;
        const auto request=++auditionGeneration;
        if(stop)stop(false);
        auditionRow=row;
        if(!entry){auditionStatus.clear();return;}
        auditionStatus="Preparing audition…";
        juce::Timer::callAfterDelay(100,[weak=weak_from_this(),request,program=entry->reference,gm=entry->gmNumber]{
            const auto self=weak.lock();
            if(!self||!self->window.active()||self->auditionGeneration!=request||!self->audition)return;
            self->audition(program,gm,[weak,request,name=program.name](bool playing,std::string error){
                const auto self=weak.lock();
                if(!self||!self->window.active()||self->auditionGeneration!=request)return;
                if(!error.empty()){
                    self->followSelection=false;
                    self->auditionRow.reset();
                    self->auditionStatus=std::move(error);
                }else self->auditionStatus=playing?"Auditioning "+name+"…":std::string{};
                self->updateSelection();
            });
        });
    }
    void updateSelection(){
        const auto* entry=selection();
        choose.enabled=entry&&entry->available&&entry->kind==HalionPresetKind::program;
        auditionSelection(choose.enabled?entry:nullptr);
        auditionButton.enabled=followSelection||(choose.enabled&&bool(audition));
        auditionButton.title=followSelection?@"Stop Audition":@"Audition";
        const bool saved=entry&&findSound(favorites,entry->reference)!=favorites.end();
        favorite.title=saved?@"Remove from Favorites":@"Add to Favorites";
        favorite.enabled=saved||(choose.enabled&&!entry->reference.location.empty());
        if(entry&&!entry->available)status.stringValue=@"This sound is unavailable. Choose an installed sound or locate the preset file.";
        else if(entry&&entry->kind==HalionPresetKind::multi)status.stringValue=@"Load a Multi from Plug-in Instruments.";
        else if(entry&&entry->kind==HalionPresetKind::layer)status.stringValue=@"Choose a Program for this MIDI part.";
        else if(!auditionStatus.empty())status.stringValue=ns(auditionStatus);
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
        stopAudition(false);
        constexpr const char* types[]{"vstpreset"};
        openFile=std::make_unique<AppKitOpenFileSheet>(root,"Open HALion Program",types,[this](auto,auto,auto path){
            openFile.reset();
            if(path.empty())return;
            try{readHalionProgramFile(path,product);}
            catch(const std::exception& e){status.stringValue=ns(e.what());return;}
            const dm::HalionProgramReference file{dm::HalionProgramSource::localFile,path.stem().string(),"Local Presets",path.string()};
            if(findSound(openedFiles,file)==openedFiles.end())openedFiles.push_back(file);
            const auto existing=std::ranges::find_if(entries,[&](const auto& entry){return sameSound(file,entry.reference);});
            const auto index=static_cast<std::size_t>(existing-entries.begin());
            if(existing==entries.end())entries.push_back({file,{}});
            else existing->available=true;
            [collection selectItemAtIndex:0];
            [mode selectItemAtIndex:0];
            [library selectItemAtIndex:0];
            search.stringValue=@"";
            updateFilters();
            for(auto* filter:filters)[filter selectItemAtIndex:0];
            filterRows();
            const auto row=std::ranges::find(filtered,index)-filtered.begin();
            [table selectRowIndexes:[NSIndexSet indexSetWithIndex:static_cast<NSUInteger>(row)] byExtendingSelection:NO];
            [table scrollRowToVisible:row];
        });
        if(openFile->startError()){
            openFile.reset();
            status.stringValue=@"Could not open the preset file chooser.";
        }
    }
};

HalionProgramBrowser::HalionProgramBrowser():impl_(std::make_shared<Impl>()){}
HalionProgramBrowser::~HalionProgramBrowser()=default;
bool HalionProgramBrowser::show(void* owner,std::uint32_t pchannel,HalionProduct product,BandSoundNames sonicGmSounds,
        std::optional<dm::HalionProgramReference> current,SoundList used,juce::PropertySet& settings,Audition preview,
        std::function<void(bool)> stop,
        std::function<bool(const dm::HalionProgramReference&,int)> complete){
    auto* ui=impl_.get();
    ui->product=product;
    ui->audition=std::move(preview);
    ui->stop=std::move(stop);
    ui->sonicDrums=product==HalionProduct::sonic&&pchannel==9;
    if(ui->sonicDrums){
        [ui->mode removeAllItems];
        [ui->mode addItemsWithTitles:@[@"Programs",@"GM"]];
        ui->open.hidden=YES;
    }
    ui->current=std::move(current);
    ui->used=std::move(used);
    ui->settings=&settings;
    const auto saved=settings.getXmlValue(ui->settingsKey());
    ui->recent=readSounds(saved.get(),"Recent");
    ui->favorites=readSounds(saved.get(),"Favorites");
    ui->sonicGmSounds=std::move(sonicGmSounds);
    ui->load();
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
    },[ui]{ui->stopAudition(true);[ui->root removeFromSuperview];},[ui,complete=std::move(complete)](int result){
        if(result==1&&ui->accepted&&complete&&complete(ui->accepted->reference,ui->accepted->gmNumber)&&
            !ui->accepted->reference.location.empty())ui->remember(ui->accepted->reference);
    },AppKitModalCaption::system);
}
bool HalionProgramBrowser::active() const{return impl_->window.active();}
void HalionProgramBrowser::stopAudition(){impl_->stopAudition(false);}
}
