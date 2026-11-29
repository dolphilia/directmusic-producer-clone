#include "ObjectGraphEditor.h"
#include "FilePropertyDetails.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"

#include <producer/formats/container.h>
#include <producer/project/container_resolver.h>
#include <producer/project/references.h>

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace dm=producer::formats::directmusic;
namespace project=producer::project;
namespace {
std::vector<project::DocumentSnapshot> snapshots(const ObjectGraphEditor::Documents& documents) {
    std::vector<project::DocumentSnapshot> result;
    for(const auto& document:documents)result.push_back(document->snapshot());
    return result;
}

juce::String containedName(const dm::ContainedObject& item) {
    if(item.payload)return dm::documentName(*item.payload);
    if(item.reference){
        if(!item.reference->name.empty())return item.reference->name;
        if(!item.reference->filename.empty())return item.reference->filename;
    }
    return item.alias.empty()?juce::String("(unnamed)"):juce::String(item.alias);
}

class ContainerObjectPages final : public ProducerPropertyPages {
public:
    ContainerObjectPages(const dm::ContainedObject& item,bool script) {
        addPropertyPage(TRANS("Design"), design_);
        addPropertyPage(TRANS("Runtime"), runtime_);
        addPropertyPage(TRANS("Cache"), cache_);
        design_.addAndMakeVisible(name_);
        design_.addAndMakeVisible(source_);
        design_.addAndMakeVisible(aliasLabel_);
        design_.addAndMakeVisible(alias_);
        runtime_.addAndMakeVisible(membership_);
        cache_.addAndMakeVisible(keep_);
        cache_.addAndMakeVisible(cacheNote_);
        name_.setText(containedName(item)+" ("+juce::String(dm::kindName(item.type))+")",juce::dontSendNotification);
        source_.setText(item.payload?TRANS("Stored in this document"):juce::String(item.reference->filename),juce::dontSendNotification);
        source_.setTooltip(source_.getText());
        membership_.setText(TRANS(item.referenceAtRuntime?"Reference Runtime":"Embed Runtime"),juce::dontSendNotification);
        aliasLabel_.setText(TRANS(script?"Content Identifier":"Alias"),juce::dontSendNotification);
        alias_.setTitle(aliasLabel_.getText());
        useReskiaTextEditor(alias_, script ? "Script content identifier" : "Container reference alias");
        alias_.setText(item.alias,false);
        alias_.setReadOnly(script);
        keep_.setToggleState(item.flags&dm::containedKeep,juce::dontSendNotification);
        cacheNote_.setText(TRANS("Saved in the runtime file. Mac resolves objects when needed."),juce::dontSendNotification);
        cacheNote_.setFont(juce::FontOptions(12));
        setSize(440,146);
    }
    ~ContainerObjectPages() override {clearTabs();}
    void showDesignFile(const juce::String& storedPath,const juce::File& resolvedFile) {
        for(auto* field:std::array<juce::Component*,4>{&name_,&source_,&aliasLabel_,&alias_})
            field->setVisible(false);
        design_.addAndMakeVisible(file_);
        file_.update(resolvedFile==juce::File{}?storedPath:resolvedFile.getFullPathName(),resolvedFile);
        resized();
    }
    void enableLiveCache(int tab,std::function<void(bool)> update) {
        alias_.setReadOnly(true);
        keep_.onClick=[this,update=std::move(update)]{update(keep());};
        setCurrentTabIndex(tab,juce::dontSendNotification);
    }
    void resized() override {
        ProducerPropertyPages::resized();
        file_.setBounds(design_.getLocalBounds());
        auto body=design_.getLocalBounds().reduced(8);
        name_.setBounds(body.removeFromTop(25));source_.setBounds(body.removeFromTop(25));
        auto line=body.removeFromTop(25);
        aliasLabel_.setBounds(line.removeFromLeft(125));alias_.setBounds(line);
        membership_.setBounds(runtime_.getLocalBounds().reduced(8).removeFromTop(25));
        body=cache_.getLocalBounds().reduced(8);
        keep_.setBounds(body.removeFromTop(28));cacheNote_.setBounds(body.removeFromTop(25));
    }
    std::string alias() const{return alias_.getText().trim().toStdString();}
    bool keep() const noexcept{return keep_.getToggleState();}
private:
    juce::Component design_,runtime_,cache_;
    juce::Label name_,source_,aliasLabel_,membership_,cacheNote_;
    juce::TextEditor alias_;
    producer::desktop::FilePropertyDetails file_;
    juce::ToggleButton keep_{TRANS("Keep cached after release of container")};
};

class ContainerFiles final : public juce::Component {
public:
    ContainerFiles(const producer::formats::Chunk& content,const project::Document& owner,ObjectGraphEditor::Documents choices)
        : original_(content),draft_(content),owner_(owner),
          available_(*this,"Available Files in Project"),embed_(*this,"Embed Runtime"),reference_(*this,"Reference Runtime") {
        for(auto& doc:choices){
            if(doc.get()==&owner_||doc->kind()==dm::Kind::project||doc->kind()==dm::Kind::unknown)continue;
            const auto size=doc->bytes().size();
            choices_.push_back({std::move(doc),size});
        }
        for(auto* component:std::initializer_list<Component*>{&available_,&embed_,&reference_,&addEmbed_,&removeEmbed_,
            &addReference_,&removeReference_,&reset_,&sort_,&sortLabel_,&notice_})addAndMakeVisible(component);
        reference_.setEnabled(owner_.kind()!=dm::Kind::segment);
        addEmbed_.onClick=[this]{add(false);};
        addReference_.onClick=[this]{add(true);};
        addEmbed_.setTitle("Add to Embed Runtime");
        addReference_.setTitle("Add to Reference Runtime");
        removeEmbed_.setTitle("Remove from Embed Runtime");
        removeReference_.setTitle("Remove from Reference Runtime");
        removeEmbed_.onClick=[this]{remove(embed_);};
        removeReference_.onClick=[this]{remove(reference_);};
        reset_.onClick=[this]{draft_=original_;lastAdded_.reset();refresh();};
        sort_.addItemList({"Name","Type","Size"},1);
        sort_.setSelectedId(1,juce::dontSendNotification);
        sort_.setTitle("Sort By");
        sort_.onChange=[this]{refresh();};
        notice_.setColour(juce::Label::textColourId,juce::Colour(0xff821111));
        setSize(704,300);
        refresh();
    }
    const auto& draft() const noexcept{return draft_;}
    auto lastAdded() const noexcept{return lastAdded_;}
    void resized() override {
        auto area=getLocalBounds().reduced(4);
        auto footer=area.removeFromBottom(30);
        sort_.setBounds(footer.removeFromRight(110).reduced(2));
        sortLabel_.setBounds(footer.removeFromRight(52));
        reset_.setBounds(footer.removeFromRight(66).reduced(2));
        notice_.setBounds(footer.reduced(3));
        const auto width=(area.getWidth()-148)/3;
        available_.setBounds(area.removeFromLeft(width));
        const auto buttons=[](juce::Rectangle<int> column,juce::Button& add,juce::Button& remove){
            column=column.withSizeKeepingCentre(column.getWidth(),54).reduced(3,0);
            add.setBounds(column.removeFromTop(26));remove.setBounds(column);
        };
        buttons(area.removeFromLeft(74),addEmbed_,removeEmbed_);
        embed_.setBounds(area.removeFromLeft(width));
        buttons(area.removeFromLeft(74),addReference_,removeReference_);
        reference_.setBounds(area);
    }
private:
    struct Row {std::size_t index,size;juce::String name,type,label;};
    class Rows final : public juce::Component, private juce::ListBoxModel {
    public:
        Rows(ContainerFiles& owner,const juce::String& name):owner_(owner),label_({},name),list_(name,this){
            addAndMakeVisible(label_);addAndMakeVisible(list_);
            list_.setTitle(name);
            list_.setRowHeight(22);
            list_.setMultipleSelectionEnabled(true);
            list_.setColour(juce::ListBox::outlineColourId,juce::Colours::grey);
            list_.setOutlineThickness(1);
        }
        ~Rows() override {list_.setModel(nullptr);}
        void resized() override {
            auto bounds=getLocalBounds();
            label_.setBounds(bounds.removeFromTop(22));list_.setBounds(bounds);
        }
        void refresh(const std::vector<std::size_t>& selection) {
            list_.deselectAllRows();
            list_.updateContent();
            juce::SparseSet<int> selected;
            for(int row=0;row<getNumRowsValue();++row)
                if(std::ranges::find(selection,rows[static_cast<std::size_t>(row)].index)!=selection.end())
                    selected.addRange({row,row+1});
            if(!selected.isEmpty()){
                list_.setSelectedRows(selected,juce::dontSendNotification);
                list_.scrollToEnsureRowIsOnscreen(selected[0]);
            }
            list_.repaint();
        }
        std::vector<std::size_t> selection() const {
            const auto selected=list_.getSelectedRows();
            std::vector<std::size_t> result;
            for(int i=0;i<selected.size();++i)if(const auto index=selected[i];juce::isPositiveAndBelow(index,getNumRowsValue()))
                result.push_back(rows[static_cast<std::size_t>(index)].index);
            return result;
        }
        std::vector<Row> rows;
    private:
        int getNumRowsValue() const{return static_cast<int>(rows.size());}
        int getNumRows() override{return getNumRowsValue();}
        juce::String getNameForRow(int i) override{return rows[static_cast<std::size_t>(i)].label;}
        void selectedRowsChanged(int) override {owner_.sync();}
        void paintListBoxItem(int i,juce::Graphics& output,int w,int h,bool selected) override {
            if(!juce::isPositiveAndBelow(i,getNumRowsValue()))return;
            desktop::paintEditorRegion(output, {0, 0, w, h}, "Container file chooser rows", [&](juce::Graphics& g) {
                g.fillAll(selected?juce::Colour(0xff000080):juce::Colour(0xfffafafa));
                g.setColour(!isEnabled()?juce::Colours::grey:selected?juce::Colours::white:juce::Colours::black);
                g.setFont(juce::FontOptions(12));
                g.drawText(getNameForRow(i),5,0,w-10,h,juce::Justification::centredLeft);
            });
        }
        ContainerFiles& owner_;
        juce::Label label_;
        juce::ListBox list_;
    };
    struct Choice {std::shared_ptr<project::Document> doc;std::size_t size;};
    using Chunk=producer::formats::Chunk;
    const Chunk original_;
    Chunk draft_;
    const project::Document& owner_;
    std::optional<std::size_t> lastAdded_;
    std::vector<Choice> choices_;
    Rows available_,embed_,reference_;
    juce::TextButton addEmbed_{"Add >"},removeEmbed_{"< Remove"},addReference_{"Add >"},removeReference_{"< Remove"},reset_{"Reset"};
    juce::ComboBox sort_;
    juce::Label sortLabel_{{},"Sort By"},notice_;
    bool updating_=false;
    void add(bool reference) {
        if(reference&&!reference_.isEnabled())return;
        try{
            auto next=draft_;
            std::vector<std::size_t> added;
            for(auto index:available_.selection())
                if(!project::containsContainerDocument(next,*choices_[index].doc,reference,owner_.kind()==dm::Kind::script))
                    added.push_back(project::addContainerDesignLink(next,owner_,*choices_[index].doc,reference));
            if(added.empty())return;
            draft_=std::move(next);
            lastAdded_=added.back();
            if(owner_.kind()!=dm::Kind::container)refresh();
            else if(reference)refresh(embed_.selection(),added);
            else refresh(added,reference_.selection());
        }catch(const std::exception& e){notice_.setText(e.what(),juce::dontSendNotification);}
    }
    void remove(const Rows& rows) {
        if(!rows.isEnabled())return;
        auto selected=rows.selection();
        std::sort(selected.rbegin(),selected.rend());
        for(auto index:selected){
            dm::removeContainedObject(draft_,index);
            if(lastAdded_==index)lastAdded_.reset();
            else if(lastAdded_&&index<*lastAdded_)--*lastAdded_;
        }
        refresh();
    }
    void sync() {
        if(updating_)return;
        const auto selected=available_.selection();
        const auto canAdd=[&](bool reference){
            return std::any_of(selected.begin(),selected.end(),[&](auto index){
                return !project::containsContainerDocument(draft_,*choices_[index].doc,reference,owner_.kind()==dm::Kind::script);
            });
        };
        addEmbed_.setEnabled(canAdd(false));
        addReference_.setEnabled(reference_.isEnabled()&&canAdd(true));
        removeEmbed_.setEnabled(!embed_.selection().empty());
        removeReference_.setEnabled(reference_.isEnabled()&&!reference_.selection().empty());
    }
    void refresh(const std::vector<std::size_t>& embedSelection={},const std::vector<std::size_t>& referenceSelection={}) {
        updating_=true;
        available_.rows.clear();embed_.rows.clear();reference_.rows.clear();
        const auto view=dm::inspectContainer(draft_);
        const bool standalone=owner_.kind()==dm::Kind::container;
        for(std::size_t i=0;i<choices_.size();++i){
            const auto& source=*choices_[i].doc;
            if(standalone&&std::ranges::any_of(view.objects,[&](const auto& item){
                return project::containerObjectMatchesDocument(item,source);
            }))continue;
            const auto filename=documentDesignFileName(source);
            const juce::String name=filename;
            const auto extension=juce::String(std::filesystem::path(filename).extension().string()).toLowerCase();
            available_.rows.push_back({i,choices_[i].size,name,extension,name});
        }
        for(std::size_t i=0;i<view.objects.size();++i){
            const auto& item=view.objects[i];
            const auto name=containedName(item);
            const juce::String type=dm::kindName(item.type);
            const auto id=item.reference?item.reference->identity:dm::objectIdentity(*item.payload);
            const auto source=std::find_if(choices_.begin(),choices_.end(),[&](const auto& choice){
                return id?dm::objectIdentity(choice.doc->root())==id:
                    standalone&&project::containerObjectMatchesDocument(item,*choice.doc);
            });
            const auto size=item.payload?item.payload->encode().size():source!=choices_.end()?source->size:0;
            auto& rows=item.referenceAtRuntime?reference_.rows:embed_.rows;
            auto display=name;
            if(standalone&&item.reference){
                if(!item.reference->filename.empty())
                    display=juce::String(item.reference->filename).replaceCharacter('\\','/').fromLastOccurrenceOf("/",false,false);
                else if(source!=choices_.end())display=documentDesignFileName(*source->doc);
            }
            const auto label=item.alias.empty()||juce::String(item.alias)==name?display:juce::String(item.alias)+" — "+display;
            rows.push_back({i,size,name,type,label});
        }
        for(auto* list:{&available_,&embed_,&reference_}){
            std::stable_sort(list->rows.begin(),list->rows.end(),[&](const auto& a,const auto& b){
                if(sort_.getSelectedId()==3&&a.size!=b.size)return a.size<b.size;
                if(sort_.getSelectedId()==2&&a.type!=b.type)return a.type<b.type;
                return a.name.compareNatural(b.name)<0;
            });
        }
        available_.refresh({});
        embed_.refresh(embedSelection);
        reference_.refresh(referenceSelection);
        updating_=false;
        notice_.setText({},juce::dontSendNotification);
        sync();
    }
};
}

ObjectGraphEditor::ObjectGraphEditor(std::shared_ptr<project::Document> source,Location place)
    :DocumentEditor(std::move(source)),location(place),
     list_("Container objects",this),add_("Add/Remove Files...") {
    for(auto* child:std::initializer_list<juce::Component*>{&name_,&list_,&notice_,&noLoads_,&add_,&properties_,&remove_,
        &embed_,&resolve_,&play_,&assign_,&locate_,&export_})addAndMakeVisible(child);
    list_.setTitle(list_.getName());
    list_.setRowHeight(24);
    list_.setColour(juce::ListBox::backgroundColourId,juce::Colour(0xfff4f4f4));
    name_.setName("Container Name");
    useReskiaTextEditor(name_, "Container name");
    name_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
    name_.onReturnKey=[this]{
        const auto name=name_.getText().trim().toStdString();
        if(!name.empty())commit("Rename",[&](auto& root){dm::setDocumentName(root,name);});
    };
    name_.onEscapeKey=[this]{name_.setText(nameText_,false);};
    noLoads_.onClick=[this]{commit("Container No Loads",[&](auto& root){dm::setContainerNoLoads(root,noLoads_.getToggleState());});};
    add_.onClick=[this]{addObject();};
    properties_.onClick=[this]{properties();};
    remove_.onClick=[this]{
        if(!selected_)return;
        const auto index=*selected_;
        commit("Remove Object",[&](auto& root){dm::removeContainedObject(root,index);});
    };
    embed_.onClick=[this]{resolve(true);};
    resolve_.onClick=[this]{resolve(false);};
    play_.onClick=[this]{if(playAlias)playAlias(alias_.toStdString());};
    assign_.onClick=[this]{if(assignToPrimary)assignToPrimary();};
    locate_.onClick=[this]{if(locateObject&&selected_)locateObject(*selected_);};
    export_.onClick=[this]{if(exportContainer)exportContainer();};
    setSize(720,380);
    refreshDocument();
}
ObjectGraphEditor::~ObjectGraphEditor(){list_.setModel(nullptr);}
std::string ObjectGraphEditor::title() const {
    if(isRootEditor())return DocumentEditor::title();
    return (TRANS("Container")+": "+document->name()).toStdString();
}
const ObjectGraphEditor::Chunk* ObjectGraphEditor::content(const Chunk& root) const {
    return isRootEditor()?&root:dm::embeddedContainer(root);
}
void ObjectGraphEditor::refreshDocument() {
    rows_.clear();
    valid_=false;
    notice_.setText({},juce::dontSendNotification);
    try {
        const auto* root=content(document->root());
        if(!root)throw std::runtime_error("The embedded document has been removed.");
        nameText_=dm::documentName(*root);
        const auto data=dm::inspectContainer(*root);
        noLoads_.setToggleState(data.flags&dm::containerNoLoads,juce::dontSendNotification);
        for(const auto& object:data.objects){
            auto line=juce::String(object.alias.empty()?"(no alias)":object.alias);
            line+="    "+juce::String(dm::kindName(object.type));
            line+=object.referenceAtRuntime?"    Reference Runtime   ":"    Embed Runtime   ";
            line+=containedName(object);
            rows_.add(line);
        }
        valid_=true;
    }catch(const std::exception& e){notice_.setText(e.what(),juce::dontSendNotification);}
    if(!name_.hasKeyboardFocus(true))name_.setText(nameText_,false);
    updating_=true;
    list_.updateContent();
    if(selected_&&*selected_<static_cast<std::size_t>(rows_.size()))list_.selectRow(static_cast<int>(*selected_));
    else{selected_.reset();list_.deselectAllRows();}
    updating_=false;
    list_.repaint();
    sync();
}
void ObjectGraphEditor::sync() {
    const auto row=valid_&&selected_.has_value();
    const auto* root=valid_?content(document->root()):nullptr;
    alias_.clear();
    bool link=false,segment=false;
    if(row){
        const auto item=dm::inspectContainer(*root).objects.at(*selected_);
        alias_=item.alias;
        link=item.reference.has_value();
        segment=item.type==dm::Kind::segment;
    }
    add_.setEnabled(valid_);
    name_.setEnabled(valid_);
    noLoads_.setEnabled(valid_);
    properties_.setEnabled(row);
    remove_.setEnabled(row);
    embed_.setEnabled(link);
    resolve_.setEnabled(row);
    play_.setEnabled(segment&&alias_.isNotEmpty()&&bool(playAlias));
    assign_.setEnabled(valid_&&bool(assignToPrimary));
    locate_.setEnabled(row&&bool(locateObject));
    export_.setEnabled(valid_&&bool(exportContainer));
    resized();
}
void ObjectGraphEditor::resized() {
    auto area=getLocalBounds().reduced(8);
    auto top=area.removeFromTop(28);
    assign_.setVisible(isRootEditor());
    if(isRootEditor())assign_.setBounds(top.removeFromRight(132).reduced(2));
    noLoads_.setBounds(top.removeFromRight(86).reduced(2));
    export_.setVisible(bool(exportContainer));
    if(exportContainer)export_.setBounds(top.removeFromRight(128).reduced(2));
    name_.setBounds(top.reduced(2));
    notice_.setBounds(area.removeFromBottom(23));
    auto buttons=area.removeFromBottom(29);
    add_.setBounds(buttons.removeFromLeft(132).reduced(2));
    properties_.setBounds(buttons.removeFromLeft(90).reduced(2));
    remove_.setBounds(buttons.removeFromLeft(72).reduced(2));
    for(auto [button,width]:std::initializer_list<std::pair<juce::TextButton*,int>>{
        {&embed_,94},{&resolve_,64},{&play_,76},{&locate_,106}})
        button->setBounds(buttons.removeFromLeft(width).reduced(2));
    list_.setBounds(area.reduced(2));
}
int ObjectGraphEditor::getNumRows(){return rows_.size();}
juce::String ObjectGraphEditor::getNameForRow(int row){return rows_[row];}
void ObjectGraphEditor::selectedRowsChanged(int row) {
    if(updating_)return;
    selected_=row>=0?std::optional(static_cast<std::size_t>(row)):std::nullopt;
    sync();
}
void ObjectGraphEditor::listBoxItemDoubleClicked(int,const juce::MouseEvent&){if(selected_)properties();}
void ObjectGraphEditor::paintListBoxItem(int row,juce::Graphics& output,int width,int height,bool selected) {
    if(!juce::isPositiveAndBelow(row,getNumRows()))return;
    desktop::paintEditorRegion(output, {0, 0, width, height}, "Container object rows", [&](juce::Graphics& g) {
        if(selected)g.fillAll(juce::Colour(0xff000080));
        g.setColour(selected?juce::Colours::white:juce::Colours::black);
        g.setFont(juce::FontOptions(12));
        g.drawText(rows_[row],5,0,width-10,height,juce::Justification::centredLeft);
    });
}
bool ObjectGraphEditor::commit(const std::string& label,const Mutation& mutation) {
    const auto previous=selected_;
    try {
        const bool applied=document->apply(label,[&](auto& root){
            auto* target=const_cast<Chunk*>(content(root));
            if(!target)throw std::runtime_error("The embedded document has been removed.");
            mutation(*target);
            (void)dm::inspectContainer(*target);
        });
        if(applied&&changed)changed();
        else refreshDocument();
        return applied;
    }catch(const std::exception& e){selected_=previous;refreshDocument();if(failure)failure(e.what());return false;}
}
void ObjectGraphEditor::show(const juce::String& title,const juce::String& message,
    const std::function<void(juce::AlertWindow&)>& setup,DialogAction apply) {
    dialog_=std::make_unique<AppOwnedAlertWindow>(title,message,juce::MessageBoxIconType::NoIcon,this);
    dialog_->setLookAndFeel(&getLookAndFeel());
    setup(*dialog_);
    dialog_->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
    dialog_->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    dialog_->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ObjectGraphEditor>(this),window=juce::Component::SafePointer<juce::AlertWindow>(dialog_.get()),
         apply=std::move(apply)](int result){
            if(window){
                window->setVisible(false);
                while(window->getNumCustomComponents())window->removeCustomComponent(0);
            }
            if(!safe||!window||result!=1)return;
            try{apply(*safe,*window);}
            catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        }),false);
}
void ObjectGraphEditor::addObject() {
    if(!valid_||!projectDocuments)return;
    try{
        const auto* root=content(document->root());
        if(!root)return;
        dialog_=openFilesDialog(*this,document,*root,projectDocuments(),
            [safe=juce::Component::SafePointer<ObjectGraphEditor>(this)](const auto& draft,auto lastAdded){
                if(!safe||!safe->commit("Add/Remove Container Files",[&](auto& root){root=draft;}))return;
                if(safe&&lastAdded&&safe->containerFilesApplied){
                    safe->selectContainerObject(*lastAdded);
                    safe->containerFilesApplied(*lastAdded);
                }
            },failure);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
std::unique_ptr<juce::AlertWindow> ObjectGraphEditor::openFilesDialog(
    juce::Component& parent,std::shared_ptr<project::Document> owner,const Chunk& root,Documents choices,
    std::function<void(const Chunk&,std::optional<std::size_t>)> commit,std::function<void(const std::string&)> failure) {
    auto panel=std::make_shared<ContainerFiles>(root,*owner,std::move(choices));
    const auto named=owner->kind()==dm::Kind::segment||owner->kind()==dm::Kind::container;
    const auto title=named?
        "Add/Remove "+juce::String(owner->name())+" Container Files":juce::String("Add/Remove Container Files");
    auto window=std::make_unique<ProducerAlertWindow>(title,juce::String{},
        juce::MessageBoxIconType::NoIcon,&parent);
    window->setLookAndFeel(&parent.getLookAndFeel());
    window->addCustomComponent(panel.get());
    window->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    const auto revision=owner->revision();
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<juce::AlertWindow>(window.get()),owner=std::move(owner),
         panel=std::move(panel),revision,commit=std::move(commit),failure=std::move(failure)](int result){
            if(!safe)return;
            safe->setVisible(false);
            while(safe->getNumCustomComponents())safe->removeCustomComponent(0);
            if(result!=1)return;
            try{
                if(owner->revision()!=revision)
                    throw std::runtime_error("The Container changed. Reopen Add/Remove Files.");
                commit(panel->draft(),panel->lastAdded());
            }catch(const std::exception& e){if(failure)failure(e.what());}
        }),false);
    return window;
}
std::unique_ptr<juce::TabbedComponent> ObjectGraphEditor::modelessReferenceProperties(
    const project::Document& owner,const dm::ContainedObject& item,const juce::File& designFile,
    int tab,std::function<void(bool)> update) {
    auto pages=std::make_unique<ContainerObjectPages>(item,false);
    const auto caption=TRANS("Container")+": "+juce::String(owner.name())+" - '"+containedName(item)+"' "+
        TRANS(juce::String(dm::kindName(item.type)));
    pages->setName(TRANS("%s Properties").replaceFirstOccurrenceOf("%s",caption));
    if(item.reference)pages->showDesignFile(juce::String(item.reference->filename),designFile);
    pages->enableLiveCache(tab,std::move(update));
    return pages;
}
void ObjectGraphEditor::selectContainerObject(std::size_t index,bool showProperties){
    if(index>=static_cast<std::size_t>(rows_.size()))return;
    list_.selectRow(static_cast<int>(index));
    if(showProperties)properties();
}
void ObjectGraphEditor::changeContentIdentifier(){
    if(!selected_||location!=Location::scriptContainer)return;
    const auto index=*selected_;
    const auto revision=document->revision();
    const auto item=dm::inspectContainer(*content(document->root())).objects.at(index);
    show("Change Content Identifier",{},[&](auto& dialog){dialog.addTextEditor("alias",item.alias,"Content Identifier");},
        [index,revision,keep=bool(item.flags&dm::containedKeep),runtime=item.referenceAtRuntime](auto& self,const auto& dialog){
            if(self.document->revision()!=revision)throw std::runtime_error("The Script Content changed");
            self.commit("Change Content Identifier",[&](auto& root){
                dm::setContainedProperties(root,index,dialog.getTextEditorContents("alias").trim().toStdString(),keep,runtime);
            });
        });
}
void ObjectGraphEditor::properties() {
    const auto index=*selected_;
    const auto* root=content(document->root());
    const auto item=dm::inspectContainer(*root).objects.at(index);
    const bool script=location==Location::scriptContainer;
    auto pages=std::make_shared<ContainerObjectPages>(item,script);
    show(TRANS("Container Reference Properties"),{},[&](auto& dialog){
        dialog.setColour(juce::AlertWindow::backgroundColourId, ProducerPropertyTabLook::windowColour());
        dialog.addCustomComponent(pages.get());
    },
        [index,pages,revision=document->revision(),runtime=item.referenceAtRuntime,
         script,oldAlias=item.alias](auto& self,const auto&){
            if(self.document->revision()!=revision)throw std::runtime_error("The Container changed");
            self.commit("Container Reference Properties",[&](auto& content){
                dm::setContainedProperties(content,index,script?oldAlias:pages->alias(),pages->keep(),runtime);
            });
        });
}
void ObjectGraphEditor::resolve(bool embed) {
    if(!selected_||!projectDocuments)return;
    try {
        const auto catalog=snapshots(projectDocuments());
        project::ContainerResolver resolver(catalog);
        const auto& source=resolver.entry(document->snapshot(),*selected_);
        if(embed){
            auto copy=source.root();
            if(!source.path().empty())project::Document::rewriteReferenceFiles(copy,[&](const auto&,const auto& stored){
                const auto from=source.path().parent_path();
                if(!document->path().empty())return project::rebaseRelativeReference(from,document->path().parent_path(),stored);
                const auto resolved=project::resolveReference(source.path(),stored);
                return resolved.path?resolved.path->generic_string():stored;
            });
            commit("Embed Container Copy",[&](auto& root){
                const auto index=*selected_;
                const auto item=dm::inspectContainer(root).objects.at(index);
                dm::embedContainedCopy(root,index,copy);
                dm::setContainedProperties(root,index,item.alias,item.flags&dm::containedKeep,false);
            });
        }
        else notice_.setText("Resolved "+juce::String(dm::documentName(source.root())),juce::dontSendNotification);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
