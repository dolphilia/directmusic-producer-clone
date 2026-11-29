#include "ScriptEditor.h"
#include "../appearance/HelpWindow.h"
#include "../appearance/ReskiaRaster.h"

#include <producer/formats/script.h>
#include <producer/project/references.h>

#include <algorithm>
#include <cmath>
#include <locale>
#include <sstream>

namespace dm=producer::formats::directmusic;
namespace project=producer::project;
namespace {
std::string sourceFromFile(const std::filesystem::path& path) {
    auto bytes=producer::formats::readFile(path);
    if(bytes.size()>=2&&((bytes[0]==0xff&&bytes[1]==0xfe)||(bytes[0]==0xfe&&bytes[1]==0xff))){
        const bool bigEndian=bytes[0]==0xfe;
        bytes.erase(bytes.begin(),bytes.begin()+2);
        if(bytes.size()%2)throw std::runtime_error("External source has incomplete UTF-16 data");
        if(bigEndian)for(std::size_t i=0;i<bytes.size();i+=2)std::swap(bytes[i],bytes[i+1]);
        if(bytes.size()<2||producer::formats::read16(bytes,bytes.size()-2)!=0)bytes.insert(bytes.end(),2,0);
        return producer::formats::decodeUtf16le(bytes);
    }
    std::string utf8(bytes.begin(),bytes.end());
    if(utf8.starts_with("\xef\xbb\xbf"))utf8.erase(0,3);
    return utf8;
}
project::ScriptValue inputValue(const juce::AlertWindow& dialog) {
    const auto value=dialog.getTextEditorContents("value");
    const auto type=dialog.getComboBoxComponent("type")->getSelectedId();
    if(type==3)return value.toStdString();
    if(type==2){
        if(value.trim().equalsIgnoreCase("true"))return true;
        if(value.trim().equalsIgnoreCase("false"))return false;
        throw std::runtime_error("Enter True or False");
    }
    std::istringstream input(value.trim().toStdString());
    input.imbue(std::locale::classic());
    double number=0;
    if(!(input>>number)||!std::isfinite(number)||input.peek()!=std::char_traits<char>::eof())
        throw std::runtime_error("Enter a finite number");
    return number;
}
}

class ScriptEditor::Rows final : private juce::ListBoxModel {
    class List final : public juce::ListBox {
    public:
        using ListBox::ListBox;
    private:
        void paint(juce::Graphics& output) override {
            desktop::paintEditorRegion(output, getLocalBounds(), "Script routine list background",
                                       [this](juce::Graphics& g) { ListBox::paint(g); });
        }
    };
public:
    struct Routine {juce::String name;bool unsupported;};
    explicit Rows(const char* title):list(title,this){list.setTitle(title);list.setRowHeight(22);}
    ~Rows() override {list.setModel(nullptr);}
    std::vector<Routine> items;
    List list;
    std::function<void()> selected,activated;
    std::function<void(juce::Point<int>)> contextMenu;
    void refresh(){list.updateContent();list.repaint();}
    juce::StringArray selectedNames() const {
        juce::StringArray names;
        for(int i=0;i<list.getNumSelectedRows();++i){
            const auto row=list.getSelectedRow(i);
            if(juce::isPositiveAndBelow(row,static_cast<int>(items.size())))
                names.add(items[static_cast<std::size_t>(row)].name);
        }
        return names;
    }
private:
    int getNumRows() override{return static_cast<int>(items.size());}
    juce::String getNameForRow(int row) override {
        if(!juce::isPositiveAndBelow(row,getNumRows()))return {};
        const auto& item=items[static_cast<std::size_t>(row)];
        return item.name+(item.unsupported?"    [Unsupported]":"");
    }
    void selectedRowsChanged(int) override {if(selected)selected();}
    void listBoxItemClicked(int,const juce::MouseEvent& e) override {
        if(e.mods.isPopupMenu()&&contextMenu)contextMenu(e.getScreenPosition());
    }
    void listBoxItemDoubleClicked(int,const juce::MouseEvent& e) override {if(!e.mods.isPopupMenu()&&activated)activated();}
    void returnKeyPressed(int) override {if(activated)activated();}
    void paintListBoxItem(int row,juce::Graphics& output,int w,int h,bool active) override {
        desktop::paintEditorRegion(output, {0, 0, w, h}, "Script routine rows", [&](juce::Graphics& g) {
            g.fillAll(active?juce::Colour(0xff000080):juce::Colour(0xfff4f4f4));
            g.setColour(active?juce::Colours::white:juce::Colours::black);
            g.setFont(juce::FontOptions(12));
            g.drawText(getNameForRow(row),5,0,w-10,h,juce::Justification::centredLeft);
        });
    }
};

class ScriptEditor::Variables final : private juce::TableListBoxModel {
public:
    explicit Variables(ScriptEditor& owner):owner_(owner),table(*this) {
        table.setTitle("Script Variables");
        table.setRowHeight(22);
        table.setHeaderHeight(22);
        table.getHeader().addColumn("Name",1,118,60,-1,juce::TableHeaderComponent::visible);
        table.getHeader().addColumn("Value",2,118,60,-1,juce::TableHeaderComponent::visible);
        table.getHeader().setStretchToFitActive(true);
        table.getHeader().setLookAndFeel(&headerLook_);
    }
    ~Variables() override {
        table.getHeader().setLookAndFeel(nullptr);
        table.setModel(nullptr);
    }
    std::function<void()> selected;
    void refresh(const project::ScriptSession* session) {
        const auto selected=cell(table.getSelectedRow(),1);
        values_.clear();
        if(session){
            const auto& variables=session->initialized()?session->variables():session->declaredVariables();
            for(const auto& [key,variable]:variables)
                values_.emplace_back(variable.name,std::holds_alternative<std::monostate>(variable.value)
                    ?"<Empty>":project::scriptValueText(variable.value));
        }
        table.updateContent();
        const auto found=std::find_if(values_.begin(),values_.end(),[&](const auto& row){return row.first==selected;});
        if(found!=values_.end())table.selectRow(static_cast<int>(found-values_.begin()),true);
        else table.deselectAllRows();
        table.repaint();
    }
private:
    class Table final : public juce::TableListBox {
    public:
        explicit Table(Variables& rows):TableListBox({},&rows),rows_(rows) {}
    private:
        void paint(juce::Graphics& output) override {
            desktop::paintEditorRegion(output, getLocalBounds(), "Script variable table background",
                                       [this](juce::Graphics& g) { juce::ListBox::paint(g); });
        }
        juce::String getNameForRow(int row) override {return rows_.cell(row,1)+": "+rows_.cell(row,2);}
        Variables& rows_;
    };
    ScriptEditor& owner_;
    std::vector<std::pair<juce::String,juce::String>> values_;
    ProducerTableHeaderLook headerLook_;
public:
    Table table;
private:
    int getNumRows() override {return static_cast<int>(values_.size());}
    juce::String cell(int row,int column) const {
        if(!juce::isPositiveAndBelow(row,static_cast<int>(values_.size())))return {};
        const auto& item=values_[static_cast<std::size_t>(row)];
        return column==1?item.first:item.second;
    }
    void paintRowBackground(juce::Graphics& output,int,int w,int h,bool selected) override {
        desktop::paintEditorRegion(output, {0, 0, w, h}, "Script variable rows", [&](juce::Graphics& g) {
            g.fillAll(selected?juce::Colour(0xff000080):juce::Colour(0xfff4f4f4));
        });
    }
    void paintCell(juce::Graphics& output,int row,int column,int w,int h,bool selected) override {
        desktop::paintEditorRegion(output, {0, 0, w, h}, "Script variable cells", [&](juce::Graphics& g) {
            g.setColour(selected?juce::Colours::white:juce::Colours::black);
            g.setFont(juce::FontOptions(12));
            g.drawText(cell(row,column),5,0,w-10,h,juce::Justification::centredLeft);
        });
    }
    void selectedRowsChanged(int) override {if(selected)selected();}
    void returnKeyPressed(int) override {owner_.changeVariable();}
    void cellClicked(int row,int column,const juce::MouseEvent& e) override {
        if(!juce::isPositiveAndBelow(row,getNumRows()))return;
        if(e.mods.isPopupMenu()){
            juce::PopupMenu menu;
            menu.setLookAndFeel(&owner_.getLookAndFeel());
            menu.addItem(1,TRANS("Set Variable..."));
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&table).withMousePosition(),
                [safe=juce::Component::SafePointer<ScriptEditor>(&owner_)](int result){
                    if(safe&&result==1)safe->changeVariable();
                });
        }else if(column==2&&!e.mods.isMiddleButtonDown())owner_.changeVariable();
    }
};

void ScriptEditor::PaneLabel::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output, getLocalBounds(), "Script pane labels",
                               [this](juce::Graphics& g) { juce::Label::paint(g); });
}

void ScriptEditor::SourceEditor::setTemporaryUnderlining(const juce::Array<juce::Range<int>>& ranges) {
    // macOS may clear a composition with a single empty range.
    markedText = std::ranges::any_of(ranges, [](const auto& range) { return !range.isEmpty(); });
    juce::TextEditor::setTemporaryUnderlining(ranges);
}

bool ScriptEditor::SourceEditor::keyPressed(const juce::KeyPress& key) {
    const auto command = juce::ModifierKeys::commandModifier;
    if (!isReadOnly() && key == juce::KeyPress('z', command, 0)) {
        performPopupMenuAction(juce::StandardApplicationCommandIDs::undo);
        return true;
    }
    if (!isReadOnly() && (key == juce::KeyPress('y', command, 0) ||
                         key == juce::KeyPress('z', command | juce::ModifierKeys::shiftModifier, 0))) {
        performPopupMenuAction(juce::StandardApplicationCommandIDs::redo);
        return true;
    }
    return juce::TextEditor::keyPressed(key);
}

void ScriptEditor::SourceEditor::addPopupMenuItems(juce::PopupMenu& menu, const juce::MouseEvent* event) {
    juce::TextEditor::addPopupMenuItems(menu, event);
    for (juce::PopupMenu::MenuItemIterator items(menu); items.next();) {
        auto& item = items.getItem();
        if (item.itemID == juce::StandardApplicationCommandIDs::undo)
            item.isEnabled = !hasMarkedText() && (owner.draft_ || owner.document->canUndo());
        if (item.itemID == juce::StandardApplicationCommandIDs::redo)
            item.isEnabled = !hasMarkedText() && !owner.draft_ && owner.document->canRedo();
    }
}

void ScriptEditor::SourceEditor::performPopupMenuAction(int item) {
    const bool redo = item == juce::StandardApplicationCommandIDs::redo;
    if (redo || item == juce::StandardApplicationCommandIDs::undo) {
        // JUCE's local history includes the temporary text supplied by the IME.
        if (owner.changeSourceHistory && owner.flushSource()) owner.changeSourceHistory(redo);
        return;
    }
    juce::TextEditor::performPopupMenuAction(item);
}

ScriptEditor::ScriptEditor(std::shared_ptr<project::Document> owner,std::function<void(const std::string&,bool)> message,
    std::function<void(const juce::StringArray&)> diagnostic)
    :DocumentEditor(std::move(owner)),routines_(std::make_unique<Rows>("Script Routines")),
    variables_(std::make_unique<Variables>(*this)),report_(std::move(message)),reportDiagnostic_(std::move(diagnostic)) {
    for(auto* component:std::initializer_list<juce::Component*>{&sourceLabel_,&routinesLabel_,&variablesLabel_,&state_,
        &source_,&messages_,&routines_->list,&variables_->table,&refresh_,&initialize_,&call_,&variable_,&properties_,&container_,&adopt_})
        addAndMakeVisible(component);
    int focusOrder=1;
    for(auto* component:std::initializer_list<juce::Component*>{&properties_,&container_,&messages_,&adopt_,
        &refresh_,&routines_->list,&call_,&initialize_,&variables_->table,&variable_,&source_})
        component->setExplicitFocusOrder(focusOrder++);
    sourceLabel_.setText("Source",juce::dontSendNotification);
    routinesLabel_.setText("Routines",juce::dontSendNotification);
    variablesLabel_.setText("Variables",juce::dontSendNotification);
    source_.setName("Script Source");
    source_.setTitle("Script Source");
    useReskiaTextEditor(source_);
    source_.setMultiLine(true,false);
    source_.setScrollbarsShown(true);
    source_.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(),13,juce::Font::plain));
    source_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
    source_.setReturnKeyStartsNewLine(true);
    source_.setTabKeyUsedAsCharacter(true);
    source_.onTextChange=[this]{draft_=true;startTimer(450);};
    source_.onFocusLost=[this]{flushSource();};
    refresh_.onClick=[this]{refreshSource();};
    initialize_.onClick=[this]{resetOrInitialize();};
    call_.onClick=[this]{callRoutines();};
    variable_.onClick=[this]{changeVariable();};
    properties_.onClick=[this]{if(flushSource()&&openProperties)openProperties();};
    container_.onClick=[this]{if(openContainer)openContainer();};
    adopt_.onClick=[this]{adoptSource();};
    messages_.setMouseClickGrabsKeyboardFocus(false);
    messages_.onClick=[this]{if(openMessages)openMessages();};
    routines_->list.setMultipleSelectionEnabled(true);
    routines_->selected=[this]{syncControls();};
    variables_->selected=[this]{syncControls();};
    routines_->activated=[this]{callRoutines();};
    routines_->contextMenu=[this](juce::Point<int> position){
        auto& list=routines_->list;
        juce::PopupMenu menu;
        menu.setLookAndFeel(&getLookAndFeel());
        menu.addItem(1,TRANS("Call Routine(s)"),call_.isEnabled());
        const auto options=juce::PopupMenu::Options().withTargetComponent(&list)
            .withTargetScreenArea({position.x,position.y,1,1})
            .withParentComponent(getTopLevelComponent());
        menu.showMenuAsync(options,
            [safe=juce::Component::SafePointer<ScriptEditor>(this)](int result){
                if(!safe)return;
                auto& rows=safe->routines_->list;
                if(rows.hasKeyboardFocus(true)&&!rows.isCurrentlyBlockedByAnotherModalComponent())
                    if(auto* accessibility=rows.getAccessibilityHandler())accessibility->grabFocus();
                if(result==1)safe->callRoutines();
            });
    };
    setName(title());
    setSize(865,580);
    refreshDocument(SessionUpdate::opening);
}
ScriptEditor::~ScriptEditor(){stopTimer();}
void ScriptEditor::resized() {
    auto area=getLocalBounds().reduced(8);
    auto header=area.removeFromTop(29);
    properties_.setBounds(header.removeFromLeft(137).reduced(2));
    container_.setBounds(header.removeFromLeft(90).reduced(2));
    messages_.setBounds(header.removeFromLeft(130).reduced(2));
    if(adopt_.isVisible())adopt_.setBounds(header.removeFromLeft(133).reduced(2));
    state_.setBounds(header);
    auto left=area.removeFromLeft(std::max(0,area.getWidth()-std::max(225,area.getWidth()*2/5)));
    sourceLabel_.setBounds(left.removeFromTop(22));
    source_.setBounds(left.reduced(2));
    auto top=area.removeFromTop(area.getHeight()/2);
    auto routinesHeader=top.removeFromTop(26);
    refresh_.setBounds(routinesHeader.removeFromRight(87).reduced(2));
    routinesLabel_.setBounds(routinesHeader);
    call_.setBounds(top.removeFromBottom(26).removeFromRight(112).reduced(2));
    routines_->list.setBounds(top.reduced(2));
    auto variablesHeader=area.removeFromTop(26);
    initialize_.setBounds(variablesHeader.removeFromRight(101).reduced(2));
    variablesLabel_.setBounds(variablesHeader);
    variable_.setBounds(area.removeFromBottom(26).removeFromRight(119).reduced(2));
    variables_->table.setBounds(area.reduced(2));
}
void ScriptEditor::report(const std::string& text,bool selectMessage) {
    if(report_)report_(text,selectMessage);
}
void ScriptEditor::reportSyntaxError(const std::string& issue,
    const std::optional<project::ScriptSourcePosition>& position,SessionUpdate update) {
    if(!position||!reportDiagnostic_){
        report("Refresh — "+issue);
        return;
    }
    const auto formatNumber=[](std::size_t value){return juce::String(static_cast<juce::int64>(value));};
    const auto fileName=update==SessionUpdate::opening
        ?juce::String{}:juce::String(document->path().filename().string());
    reportDiagnostic_({
        "Script error in "+fileName+
            ", line "+formatNumber(position->line)+", column "+formatNumber(position->column)+".",
        "Near: "+juce::String(position->token),
        "Microsoft AudioVBScript syntax error: Invalid expression or missing line break",
        "Error Code: 0x88781223"
    });
}
void ScriptEditor::refreshDocument() {
    refreshDocument(SessionUpdate::replacing);
}
void ScriptEditor::refreshDocument(SessionUpdate update) {
    const auto data=dm::inspectScript(document->root());
    if(data.source!=sourceText_||data.language!=language_){
        const bool sourceChanged=data.source!=sourceText_;
        sourceText_=data.source;
        language_=data.language;
        if(sourceChanged&&!draft_){
            const auto text=juce::String(sourceText_.value_or(""));
            const auto normalized=text.replace("\r\n","\n").replaceCharacter('\r','\n');
            if(source_.getText()!=normalized)source_.setText(normalized,false);
        }
        rebuildSession(update);
    }
    adopt_.setVisible(!sourceText_);
    source_.setReadOnly(!sourceText_);
    state_.setText(sourceText_?juce::String(language_)+(session_&&session_->initialized()?"  •  Initialized":""):
        "External source: "+juce::String(data.sourceFile),juce::dontSendNotification);
    syncControls();
    resized();
}
void ScriptEditor::syncControls() {
    const bool ready=session_&&session_->initialized();
    refresh_.setEnabled(sourceText_.has_value());
    initialize_.setEnabled(bool(session_));
    initialize_.setButtonText(ready?"Reinitialize":"Initialize");
    call_.setEnabled(session_&&routines_->list.getSelectedRow()>=0);
    variable_.setEnabled(ready&&variables_->table.getSelectedRow()>=0);
}
void ScriptEditor::refreshVariables() {
    variables_->refresh(session_?&*session_:nullptr);
    syncControls();
}
void ScriptEditor::rebuildSession(SessionUpdate update) {
    const auto selection=routines_->selectedNames();
    std::optional<project::ScriptSession> compiled;
    if(sourceText_)try{
        compiled.emplace(language_,*sourceText_);
        if(const auto* error=compiled->firstSyntaxError()){
            reportSyntaxError(error->issue,error->syntaxPosition,update);
            compiled.reset();
        }
    }catch(const project::ScriptError& e){reportSyntaxError(e.what(),e.position(),update);}
    catch(const std::exception& e){report(std::string("Refresh — ")+e.what());}
    if(update!=SessionUpdate::refreshing||!compiled||!session_)session_=std::move(compiled);
    auto& items=routines_->items;
    items.clear();
    if(session_)for(const auto& routine:session_->routines())
        items.push_back({juce::String(routine.name),!routine.issue.empty()});
    std::ranges::sort(items,[](const auto& left,const auto& right){
        return left.name.compareIgnoreCase(right.name)<0;
    });
    juce::SparseSet<int> rows;
    for(std::size_t i=0;i<items.size();++i)
        if(selection.contains(items[i].name))rows.addRange({static_cast<int>(i),static_cast<int>(i)+1});
    routines_->refresh();
    if(rows.isEmpty()&&!items.empty())rows.addRange({0,1});
    routines_->list.setSelectedRows(rows);
    refreshVariables();
}
void ScriptEditor::recheckSavedSource() {
    if(sourceText_&&!session_)rebuildSession(SessionUpdate::replacing);
}
void ScriptEditor::refreshSource() {
    const bool pending=draft_;
    if(!flushSource())return;
    if(!pending)rebuildSession(SessionUpdate::refreshing);
    try{
        if(refreshReferences)refreshReferences();
    }catch(const std::exception& e){report(std::string("Refresh — ")+e.what());}
    refreshDocument();
}
bool ScriptEditor::keyPressed(const juce::KeyPress& key) {
    if(routines_->list.hasKeyboardFocus(true)&&
        (key==juce::KeyPress::spaceKey||key==juce::KeyPress('r',juce::ModifierKeys::ctrlModifier,0))){
        callRoutines();
        return true;
    }
    if(key==juce::KeyPress('e',juce::ModifierKeys::ctrlModifier,0)&&variables_->table.hasKeyboardFocus(true)){
        changeVariable();
        return true;
    }
    return false;
}
void ScriptEditor::timerCallback(){
    if(!source_.getProperties().contains(desktop::helpFocusTransfer)||source_.hasKeyboardFocus(false))flushSource();
}
bool ScriptEditor::flushSource() {
    // The editor buffer includes the IME preedit. Keep the timer running until the IME commits or cancels it.
    if(source_.hasMarkedText())return false;
    stopTimer();
    if(!draft_)return true;
    try {
        const auto entered=source_.getText();
        auto value=entered.toStdString();
        if(sourceText_&&sourceText_->find("\r\n")!=std::string::npos)
            value=entered.replace("\n","\r\n").toStdString();
        const bool applied=document->apply("Edit Script Source",[&](auto& root){dm::setScriptSource(root,value);});
        draft_=false;
        if(applied&&changed)changed();
        else refreshDocument();
        return true;
    }catch(const std::exception& e){report(e.what());return false;}
}
bool ScriptEditor::initialize(bool reportSuccess) {
    try {
        auto trial=*session_;
        const auto notifications=performActions(trial.initialize(isPlaying));
        session_=std::move(trial);
        for(const auto& notification:notifications)report("Initialize — "+notification);
        if(reportSuccess)report("Initialized");
        refreshDocument();
        refreshVariables();
        return true;
    }catch(const std::exception& e){report(std::string("Initialize — ")+e.what());return false;}
}
void ScriptEditor::resetOrInitialize() {
    if(!flushSource()||!session_||!performActions)return;
    if(!session_->initialized()){initialize(true);return;}
    session_->reset();
    report("Reinitialized — variables cleared");
    refreshDocument();
    refreshVariables();
}
void ScriptEditor::callRoutines() {
    if(!flushSource()||!session_||!performActions)return;
    const auto names=routines_->selectedNames();
    if(names.isEmpty()||(!session_->initialized()&&!initialize(false)))return;
    for(const auto& selected:names){
        const auto name=selected.toStdString();
        try{
            auto trial=*session_;
            const auto notifications=performActions(trial.call(name,isPlaying));
            session_=std::move(trial);
            if(notifications.empty())report("Called "+name,true);
            else for(std::size_t index=0;index<notifications.size();++index)
                report(name+" — "+notifications[index],index+1==notifications.size());
        }catch(const std::exception& e){report(name+" — "+e.what());}
    }
    refreshVariables();
}
void ScriptEditor::changeVariable() {
    if(!flushSource()||!session_||!session_->initialized())return;
    const auto row=variables_->table.getSelectedRow();
    if(row<0||static_cast<std::size_t>(row)>=session_->variables().size())return;
    const auto& selected=std::next(session_->variables().begin(),row)->second;
    dialog_=std::make_unique<ProducerAlertWindow>("Set Script Variable",selected.name,juce::MessageBoxIconType::NoIcon,this);
    dialog_->setLookAndFeel(&getLookAndFeel());
    dialog_->addComboBox("type",{"Number","Boolean","Text"},"Type");
    dialog_->getComboBoxComponent("type")->setSelectedId(std::holds_alternative<bool>(selected.value)?2:
        std::holds_alternative<std::string>(selected.value)?3:1,juce::dontSendNotification);
    dialog_->addTextEditor("value",project::scriptValueText(selected.value),"Value");
    dialog_->addButton("Set",1,juce::KeyPress(juce::KeyPress::returnKey));
    dialog_->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    dialog_->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ScriptEditor>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(dialog_.get()),name=selected.name](int choice){
            if(dialog)dialog->setVisible(false);
            if(!safe||!dialog||choice!=1||!safe->session_)return;
            try{safe->session_->setValue(name,inputValue(*dialog));safe->refreshVariables();}
            catch(const std::exception& e){safe->report(e.what());}
        }),false);
}
void ScriptEditor::adoptSource() {
    const auto data=dm::inspectScript(document->root());
    if(data.source)return;
    if(document->path().empty()||data.sourceFile.empty()){
        report("The external source has no local file reference.");
        return;
    }
    const auto resolution=project::resolveReference(document->path(),data.sourceFile);
    if(!resolution.path){report(resolution.problem);return;}
    dialog_=std::make_unique<ProducerAlertWindow>("Use Inline Source",
        "Copy the referenced file into this Script. Undo restores the external reference.",juce::MessageBoxIconType::NoIcon,this);
    dialog_->setLookAndFeel(&getLookAndFeel());
    dialog_->addButton("Copy Source",1,juce::KeyPress(juce::KeyPress::returnKey));
    dialog_->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    dialog_->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ScriptEditor>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(dialog_.get()),
            path=*resolution.path,revision=document->revision()](int choice){
            if(dialog)dialog->setVisible(false);
            if(!safe||choice!=1||safe->document->revision()!=revision)return;
            try{
                const auto text=sourceFromFile(path);
                if(safe->document->apply("Use Inline Script Source",[&](auto& root){dm::setScriptSource(root,text);})&&safe->changed)safe->changed();
            }catch(const std::exception& e){safe->report(e.what());}
        }),false);
}
