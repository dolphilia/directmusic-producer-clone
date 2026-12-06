#include "StyleEditor.h"
#include "../appearance/MenuModel.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/BeatDivisionPaint.h"
#include "../appearance/ChoiceListPaint.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/NativeFixedTable.h"
#include "../appearance/PropertyFrame.h"

#include <algorithm>
#include <cmath>

namespace dm=producer::formats::directmusic;
namespace {
using styleform::addMeter;
using styleform::meter;
constexpr std::array styleHeadings{"Name","Length","Time Sig","Groove Range","Dest Range","Embellishment","Chord Rhythm"};
// The captions and row values have separate offsets in Producer.
constexpr std::array styleHeadingOffsets{3,93,135,201,296,381,477};
constexpr std::array<std::pair<unsigned,char>,4> embellishmentSlots{{{4,'I'},{1,'F'},{2,'B'},{8,'E'}}};
constexpr int styleTempoWidth=80,styleTempoSpinWidth=16;
void paintStyleHeadings(desktop::sequence::Painter& painter, desktop::sequence::Rect bounds,
                        int scrollLeft) {
    desktop::paintClassicHeader(painter, bounds);
    for (std::size_t index = 0; index < styleHeadings.size(); ++index) {
        const auto offset = static_cast<float>(styleHeadingOffsets[index] - scrollLeft);
        if (offset >= bounds.width) break;
        painter.text({bounds.x + offset, bounds.y, bounds.width - offset, bounds.height},
                     styleHeadings[index], desktop::sequence::Font::caption, 11, 0xff000000);
    }
}

namespace seq=desktop::sequence;

void paintStyleInset(seq::Painter& painter,seq::Rect bounds) {
    painter.fill({bounds.x,bounds.y,bounds.width,1},0xff737373);
    painter.fill({bounds.x,bounds.y,1,bounds.height},0xff737373);
    painter.fill({bounds.x,bounds.bottom()-1,bounds.width,1},0xffffffff);
}
}



class StyleEditor::List final
{
    static std::vector<desktop::NativeFixedTable::Column> columns() {
        constexpr std::array widths{85, 37, 55, 78, 69, 83, 160};
        std::vector<desktop::NativeFixedTable::Column> result;
        for (std::size_t column = 0; column < styleHeadings.size(); ++column)
            result.push_back({styleHeadings[column], widths[column], widths[column],
                column + 1 == styleHeadings.size() ? std::numeric_limits<int>::max() : widths[column]});
        return result;
    }
public:
    List(StyleEditor& owner, bool motifs) : owner_(owner), motifs_(motifs),
        table_(columns(), {.rowHeight = 14, .headerHeight = motifs ? 0 : 19, .reservedColumnSpace = 14,
              .fillRowToViewport = true, .selection = 0xff000080,
              .rowSurface = motifs ? "Style Motif rows" : "Style Pattern rows",
              .rowFailure = motifs ? "PRODUCER_STYLE_MOTIFS_SURFACE_FAILURE" : "PRODUCER_STYLE_PATTERNS_SURFACE_FAILURE",
              .rowUnavailable = motifs ? "Motifs unavailable" : "Patterns unavailable",
              .headerSurface = "Style patterns heading", .headerFailure = "PRODUCER_TABLE_HEADER_SURFACE_FAILURE",
              .paintHeaderBackground = [this](auto& painter, auto bounds) {
                  paintStyleHeadings(painter, bounds, table_.horizontalOffset());
              }, .paintHeaderCell = [](auto&, auto, const auto&, bool, bool) {},
              .paintCell = [this](auto& painter, auto bounds, int row, int column) {
                  paintListCell(painter, bounds, row, column + 1);
              }}, [this](int row, int column) { return cellCaption(row, column + 1); }) {
        table_.setTableTitle(motifs ? "Motifs" : "Patterns");
        table_.rowTitle = [this](int row) { return cellCaption(row, 1); };
        table_.onSelectionChanged = [this](int row) { selectListRow(row); };
        table_.onActivate = [this](int row) { openListRow(row); };
        table_.setRowInput({
            .contextMenu = [this](int row, seq::Point screen) {
                showActions(row,{screen.x,screen.y,1,1});
            },
            .cellShortcut = [this](auto key) {
                if(key.code!=109||!key.shift||key.command||key.option||key.control)return false;
                const auto row=table_.getSelectedRow();
                const auto body=table_.bodyBounds();
                const auto bounds=desktop::NativeAppKitWindow::viewBoundsOnScreen(table_.rowsView(),
                    {0,0,body.width,row<0?1.0f:body.height});
                showActions(row,bounds);
                return true;
            }
        });
    }

    void update(){
        const juce::ScopedValueSetter<bool> guard(selecting_,true);
        indices_.clear();
        for(std::size_t i=0;i<owner_.view_.patterns.size();++i)
            if(owner_.view_.patterns[i].isMotif()==motifs_)indices_.push_back(i);
        if(!motifs_)std::stable_partition(indices_.begin(),indices_.end(),[this](auto index){
            return owner_.view_.patterns[index].settings.embellishment==0;
        });
        table_.setRowCount(rowCount());
        select(owner_.selectedPattern_);
    }
    void select(std::optional<std::size_t> index){
        const juce::ScopedValueSetter<bool> guard(selecting_,true);
        const auto found=index?std::find(indices_.begin(),indices_.end(),*index):indices_.end();
        auto& rows = selection();
        if (found == indices_.end()) rows.deselectAllRows();
        else rows.selectRow(static_cast<int>(found - indices_.begin()));
        repaintRows();
    }
    int contentHeight() { return (motifs_ ? 0 : 19) + 14 * rowCount(); }
    bool snapshotContextMenu(const juce::File& file) const { return contextMenu_.snapshot(file); }
    void* nativeKeyView() const { return table_.rowsView(); }
    bool focusNativeRows() { return table_.focusRows(); }
    void setBounds(seq::Rect bounds) { bounds_=bounds; }
    seq::Rect bounds() const { return bounds_; }
    void present(void* host, seq::Rect clip) {
        if(!host)contextMenu_.close();
        table_.present(host,bounds_.reduced(2),clip);
    }
private:
    StyleEditor& owner_;
    bool motifs_,selecting_=false;
    desktop::NativeFixedTable table_;
    seq::Rect bounds_;
    desktop::ClassicContextMenu contextMenu_;
    desktop::NativeFixedTable& selection() { return table_; }
    void repaintRows() { table_.repaintCells(); }
    std::vector<std::size_t> indices_;
    int rowCount() const { return static_cast<int>(indices_.size()); }
    juce::String cellText(const dm::StylePattern& p,int column) const {
        const auto& info=p.settings;
        switch(column){
            case 1:return juce::String(p.name);
            case 2:return juce::String(info.measures);
            case 3:return juce::String(info.meter.beats)+"/"+juce::String(info.meter.denominator);
            default:break;
        }
        if(motifs_)return {};
        if(column==4)return juce::String(info.grooveLow)+" "+juce::String(info.grooveHigh);
        if(column==5){
            const auto [low,high]=p.destinationGroove.value_or(std::pair{0u,100u});
            return juce::String(low)+" "+juce::String(high);
        }
        if(column==6){
            juce::String result;
            for(const auto& [flag,letter]:embellishmentSlots)
                if(info.embellishment&flag)result<<letter;
            if(const auto other=info.embellishment&~15u)result+=" 0x"+juce::String::toHexString(other).toUpperCase();
            return result.trim();
        }
        return {};
    }
    juce::String cellCaption(int row, int column) const {
        return juce::isPositiveAndBelow(row, rowCount())
            ? cellText(owner_.view_.patterns[indices_[static_cast<std::size_t>(row)]], column) : juce::String{};
    }

    template<typename Line>
    void chordRhythm(std::size_t index,int width,Line draw) const {
        const auto& pattern=owner_.view_.patterns[index];
        const auto* rhythm=dm::stylePatternAt(owner_.document->root(),index).find("rhtm");
        if(!rhythm||rhythm->data.size()!=pattern.settings.measures*4u)return;
        const auto beats=std::min(pattern.settings.meter.beats,32u);
        int x=2;
        for(unsigned bar=0;bar<pattern.settings.measures&&x<width-4;++bar){
            const auto value=producer::formats::read32(rhythm->data,bar*4);
            for(unsigned beat=0;beat<beats&&x<width-4;++beat,x+=3)
                draw(x,(value&(std::uint32_t{1}<<beat))!=0?4.0f:1.0f);
            x+=3;
        }
    }
    void paintValue(seq::Painter& painter,seq::Rect box,const juce::String& text,int column,std::uint32_t ink) const {
        box.x+=3;
        box.width-=5;
        const auto draw=[&](seq::Rect area,const juce::String& label) {
            painter.text(area,label.toRawUTF8(),seq::Font::caption,11,ink);
        };
        if(column==4||column==5) {
            draw({box.x,box.y,26,box.height},text.upToFirstOccurrenceOf(" ",false,false));
            draw({box.x+26,box.y,box.width-26,box.height},text.fromLastOccurrenceOf(" ",false,false));
        }else if(column==6) {
            const auto raw=text.indexOf("0x");
            const auto flags=raw<0?text:text.substring(0,raw);
            for(const auto& [_,letter]:embellishmentSlots){
                if(flags.containsChar(letter))draw({box.x,box.y,12,box.height},juce::String::charToString(letter));
                box.x+=12;
                box.width-=12;
            }
            if(raw>=0)draw(box,text.substring(raw));
        }else draw(box,text);
    }

    void paintListCell(seq::Painter& painter, seq::Rect box, int row, int column) const {
        if (!juce::isPositiveAndBelow(row, rowCount())) return;
        const auto index = indices_[static_cast<std::size_t>(row)];
        const auto ink = table_.isRowSelected(row) ? 0xffffffffu : 0xff000000u;
        if (column == 7 && !motifs_) {
            chordRhythm(index, static_cast<int>(box.width), [&](int x, float half) {
                painter.fill({box.x + x, box.y + box.height / 2 - half, 1, 2 * half}, ink);
            });
        } else if (const auto text = cellCaption(row, column); text.isNotEmpty()) {
            painter.clip(box, [&] { paintValue(painter, box, text, column, ink); });
        }
    }
    void selectListRow(int row) {
        repaintRows();
        if (!selecting_ && juce::isPositiveAndBelow(row, rowCount())) owner_.selected(indices_[static_cast<std::size_t>(row)]);
    }
    void showActions(int row,MenuAnchor anchor) {
        const auto index=row>=0&&row<rowCount()?std::optional(indices_[static_cast<std::size_t>(row)]):std::nullopt;
        if(index)owner_.selected(*index);
        const Reference safe(&owner_);
        desktop::MenuModel menu;
        menu.addItem(motifs_?"New Motif":"New Pattern",[safe,motifs=motifs_]{if(safe)safe->addPattern(motifs);});
        if(index){
            menu.addSeparator();
            menu.addItem(TRANS("Duplicate"),[safe,index]{if(safe&&safe->selectedPattern()==index)safe->duplicatePattern();});
            menu.addItem(motifs_?"Delete Motif":"Delete Pattern",[safe,index]{if(safe&&safe->selectedPattern()==index)safe->removePattern();});
        }
        contextMenu_.openOnScreen(owner_.directEditorView(),anchor,menu, "Style list menu", "PRODUCER_STYLE_LIST_POPUP_SURFACE_FAILURE", {.fontHeight = 12},
            [safe] { return safe != nullptr; });
    }
    void openListRow(int row) {
        if (juce::isPositiveAndBelow(row, rowCount()) && owner_.openPattern)
            owner_.openPattern(indices_[static_cast<std::size_t>(row)]);
    }
};

namespace {
desktop::ClassicTextInput::Style styleTempoInput() {
    desktop::ClassicTextInput::Style style;
    style.size=10.5f;
    style.textInset=style.editingInset={3,0};
    style.selection=0xff0066b8;
    style.selectionInk=0xffffffff;
    style.border=desktop::ClassicTextInput::Border::simpleInset;
    style.allowTextPaste=true;
    return style;
}
}

#include "StyleDesignerChrome.inc"

StyleEditor::StyleEditor(std::shared_ptr<producer::project::Document> source,std::function<juce::String()> displayName)
    :DocumentEditor(std::move(source)),displayName_(std::move(displayName)),
     patterns_(std::make_unique<List>(*this,false)),motifs_(std::make_unique<List>(*this,true)),
     tempo_("Style Tempo","",desktop::ClassicTextInput::Actions{
         .submit=[this](std::string) {
             juce::MessageManager::callAsync([safe=Reference(this)]{if(safe)safe->applyTempo();});
         },
         .cancel=[this](bool restore) {if(restore)tempo_.setText(juce::String(view_.settings.tempo,2).toStdString());},
         .tab=[this](bool backwards) {
             desktop::NativeAppKitWindow::focusSiblingView(tempo_.accessibilityHandle(),backwards);
         },
         .focusChanged=[this] {if(nativeInputFocusChanged)nativeInputFocusChanged();}
     },styleTempoInput()) {
    form_.useNativeFields({"Style Settings unavailable",{},false,"PRODUCER_STYLE_SETTINGS_SURFACE_FAILURE",
        "Style Settings fields"},[this]{if(nativeInputFocusChanged)nativeInputFocusChanged();});
    form_.apply=[this]{applyStyle();};
    form_.cancel=[this]{refreshDocument();};
    bands_.setTitle("Style Bands");
    bands_.onChange=[this]{updateBandControls();};
    bands_.setContextMenu([this](auto anchor){showBandActions(anchor);});
    chrome_=std::make_unique<ChromeFace>(*this);
    const auto size=preferredEditorSize();
    bounds_={0,0,size.x,size.y};
    refreshDocument();
}

StyleEditor::~StyleEditor() {
    nativeInputFocusChanged={};
    setDirectEditorView(nullptr);
}

std::string StyleEditor::title() const {return (TRANS("Style")+": "+displayName_()).toStdString();}
bool StyleEditor::hasCommittedTempoFocus() const {
    const auto editing=tempo_.focused();
    return editing&&tempoText()==juce::String(view_.settings.tempo,2);
}
void StyleEditor::refreshDocument(){
    const auto hadFormFocus=form_.hasNativeInputFocus();
    view_=dm::inspectStyle(document->root());bandValues_=dm::inspectStyleBands(document->root());
    std::erase_if(bandValues_,[](const auto& b){return b.address.scope!=dm::BandScope::style;});
    tempo_.setText(juce::String(view_.settings.tempo,2).toStdString());
    form_.clear();form_.add("Style Name",displayName_());form_.add("Tempo (BPM)",juce::String(view_.settings.tempo,3));addMeter(form_,view_.settings.meter);
    const int band=bands_.getSelectedId();
    bands_.clear(juce::dontSendNotification);
    for(std::size_t i=0;i<bandValues_.size();++i)bands_.addItem(bandValues_[i].name,static_cast<int>(i)+1);
    bands_.setSelectedId(bandValues_.empty()?0:std::clamp(band,1,static_cast<int>(bandValues_.size())),juce::dontSendNotification);
    updateBandControls();
    if(selectedPattern_&&*selectedPattern_>=view_.patterns.size())selectedPattern_.reset();
    patterns_->update();motifs_->update();
    layout();
    if(hadFormFocus&&nativeInputFocusChanged)nativeInputFocusChanged();
}
void StyleEditor::selectPattern(std::size_t index){
    if(index>=view_.patterns.size())return;
    selectedPattern_=index;
    patterns_->select(index);motifs_->select(index);
}
void StyleEditor::selected(std::size_t index){
    selectPattern(index);
    if(locatePattern)locatePattern(index);
}
void StyleEditor::updateBandControls(){
    bands_.setEnabled(!bandValues_.empty());
    if(chrome_)chrome_->present(directView_);
}

void StyleEditor::makeDefaultBand() {
    const int id=bands_.getSelectedId();
    if(id>1){
        const auto address=bandValues_.at(static_cast<std::size_t>(id-1)).address;
        bands_.setSelectedId(1,juce::dontSendNotification);
        commit("Set Default Style Band",[&](auto& root){dm::setDefaultStyleBand(root,address);},true);
    }
    updateBandControls();
}


void StyleEditor::showBandActions(MenuAnchor anchor) {
    const auto selected = bands_.getSelectedId();
    const auto address = selected > 0 ? bandValues_.at(static_cast<std::size_t>(selected - 1)).address : dm::BandAddress{};
    const std::array captions{TRANS("New Band"), TRANS("Open Band"), TRANS("Delete Band")};
    const auto count = selected > 0 ? captions.size() : std::size_t{1};
    const Reference safe(this);
    const auto perform = [safe, selected, address](int choice) {
        if (!safe) return;
        if (!desktop::NativeAppKitWindow::viewIsShowing(safe->directView_)) return;
        switch (choice) {
            case 1: safe->addBand(); break;
            case 2: if (safe->openBand) safe->openBand(address); break;
            case 3: if (safe->bands_.getSelectedId() == selected) safe->removeBand(); break;
            default: break;
        }
    };
    auto* host=directView_;
    if(!desktop::NativeAppKitWindow::viewIsShowing(host)||(bandActions_&&bandActions_->visible()))return;
    const auto position=desktop::NativeAppKitWindow::viewPointFromScreen(host,{anchor.x,anchor.y});
    const seq::Rect local{position.x,position.y,anchor.width,anchor.height};
    std::vector<desktop::ClassicPopupItem> items;
    int width = 0;
    for (std::size_t row = 0; row < count; ++row) {
        const auto caption = captions[row].toStdString();
        const auto textHeight = producerJapaneseTextHeight(captions[row], 12.0f, 11.0f);
        auto textWidth = desktop::sequence::measureText(caption, desktop::sequence::Font::caption, textHeight);
        // The Japanese action labels reserve one full-width cell per character in the classic menu.
        if (textHeight == 11.0f)
            textWidth = std::max(textWidth, captions[row].length() * textHeight);
        width = std::max(width, static_cast<int>(std::ceil(textWidth)) + 39);
        items.push_back({static_cast<int>(row + 1), caption, textHeight, true});
    }
    desktop::ClassicPopupOptions options{local,
        17, width, 0, 0xff2d91e8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", desktop::ClassicPopupStyle::compactMenu};
    options.embedWhenFits = true;
    options.accessibilityLabel = "Style Band actions";
    if (!bandActions_) bandActions_ = std::make_unique<desktop::ClassicChoicePopup>();
    if (bandActions_->open(host, options, std::move(items), perform))
        juce::Logger::writeToLog(juce::String("Style Band actions: dedicated Reskia NSView in ")
            + (bandActions_->embedded() ? "owner AppKit window" : "AppKit panel"));
}

void StyleEditor::setDirectEditorView(void* view) {
    directView_=view;
    if(!desktop::NativeAppKitWindow::viewIsShowing(view)&&bandActions_)bandActions_->close();
    chrome_->present(view);
}

void StyleEditor::resizeEditor(int width,int height) {
    bounds_={0,0,static_cast<float>(width),static_cast<float>(height)};
    layout();
}

bool StyleEditor::focusDirectEditor() {
    return patterns_->focusNativeRows()||motifs_->focusNativeRows()||tempo_.focus();
}
bool StyleEditor::hasNativeContent() const {return chrome_&&chrome_->attached();}
bool StyleEditor::hasNativeInputFocus() const {return tempo_.focused()||form_.hasNativeInputFocus();}

bool StyleEditor::snapshotBandChoices(const juce::File& file) const {
    if (bandActions_ && bandActions_->visible())
        return file.getParentDirectory().createDirectory() && bandActions_->writePNG(file.getFullPathName().toRawUTF8());
    return bands_.snapshot(file);
}
bool StyleEditor::snapshotContextMenu(const juce::File& file) const {
    return patterns_->snapshotContextMenu(file) || motifs_->snapshotContextMenu(file);
}

void StyleEditor::addBand() {
    dm::BandAddress address;
    if(commit("Add Style Band",[&](auto& root){address=dm::addStyleBand(root,"Band "+std::to_string(bandValues_.size()+1),true);})&&openBand)
        openBand(address);
}
bool StyleEditor::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit,bool ownership){
    try{const bool edited=document->apply(label,edit);if(edited&&ownership&&ownershipChanged)ownershipChanged();refreshDocument();if(edited&&changed)changed();return edited;}
    catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
namespace {
double styleTempo(const juce::String& value){
    const auto text=value.trim().toStdString();std::size_t used=0;
    const auto bpm=std::stod(text,&used);
    if(used!=text.size())throw std::runtime_error("Enter a numeric tempo");
    return bpm;
}
}
juce::String StyleEditor::tempoText() const {
    return juce::String(tempo_.text());
}

void StyleEditor::applyTempo(){
    const auto value=tempoText();
    if(value==juce::String(view_.settings.tempo,2))return;
    commit("Style Tempo",[&](auto& root){dm::changeStyleTiming(root,{view_.settings.meter,styleTempo(value)});});
}

void StyleEditor::stepTempo(int step){
    const auto bpm=std::clamp(view_.settings.tempo+step,1.0,1000.0);
    if(commit("Style Tempo",[&](auto& root){dm::changeStyleTiming(root,{view_.settings.meter,bpm});})){
        tempo_.focus();
    }
}
void StyleEditor::applyStyle(){
    commit("Style Settings",[&](auto& root){
        const auto displayed=juce::String(view_.settings.tempo,3);
        const auto value=form_.value(1);
        const auto tempo=value==displayed?view_.settings.tempo:styleTempo(value);
        const auto name=form_.value(0);
        const dm::StyleSettings settings{meter(form_,2),tempo};
        if(name==displayName_())dm::changeStyleTiming(root,settings);
        else dm::changeStyleSettings(root,name.toStdString(),settings);
    });
}
void StyleEditor::addPattern(bool motif){
    std::size_t index=SIZE_MAX;
    const juce::String prefix=motif?"Motif":"Pattern";
    unsigned next=1;
    while(std::any_of(view_.patterns.begin(),view_.patterns.end(),[&](const auto& p){return juce::String(p.name)==prefix+juce::String(next);}))++next;
    if(commit(motif?"New Motif":"New Pattern",[&](auto& root){
        index=dm::addStylePattern(root,(prefix+juce::String(next)).toStdString(),0,motif);
        if(motif)dm::changeStyleMotifSettings(root,index,{0,0,0,0,dm::triggerBeat});
    })&&openPattern)
        openPattern(index);
}
void StyleEditor::duplicatePattern(){
    if(!selectedPattern_)return;
    const auto selected=*selectedPattern_;
    const bool motif=view_.patterns.at(selected).isMotif();
    std::size_t index=SIZE_MAX;
    if(commit(motif?"Duplicate Motif":"Duplicate Pattern",[&](auto& root){index=dm::duplicateStylePattern(root,selected,view_.patterns.at(selected).name+" Copy");})&&openPattern)
        openPattern(index);
}
void StyleEditor::removePattern(){
    if(!selectedPattern_)return;
    const auto selected=*selectedPattern_;
    commit(view_.patterns.at(selected).isMotif()?"Delete Motif":"Delete Pattern",
        [&,selected](auto& root){dm::deleteStylePattern(root,selected);},true);
}
void StyleEditor::removeBand(){
    const int selected=bands_.getSelectedId()-1;
    if(selected<0)return;
    const auto address=bandValues_.at(static_cast<std::size_t>(selected)).address;
    commit("Delete Style Band",[&](auto& root){dm::deleteStyleBand(root,address);},true);
}
void StyleEditor::layout(){
    const int w=juce::roundToInt(bounds_.width);
    auto bar=bounds_.reduced(3).removeFromTop(20);
    settingsBounds_=bar.removeFromLeft(90);
    bar.removeFromLeft(15);
    tempoLabelBounds_=bar.removeFromLeft(41);
    auto tempo=bar.removeFromLeft(styleTempoWidth);
    auto spin=tempo.removeFromRight(styleTempoSpinWidth).reduced(2);
    tempoBounds_=tempo;
    tempoUpBounds_=spin.removeFromTop(std::floor(spin.height/2));
    tempoDownBounds_=spin;
    bar.removeFromLeft(17);
    bandLabelBounds_=bar.removeFromLeft(36);
    bands_.setBounds(bar.removeFromLeft(std::clamp(bar.width-64,0.0f,212.0f)));
    bar.removeFromLeft(10);
    defaultBandBounds_=bar.removeFromLeft(58);
    form_.setVisible(settingsVisible_);
    if(settingsVisible_){
        form_.setBounds({0,34,static_cast<float>(w),146},w,146);
        applyBounds_={6,180,100,24};
    }
    const auto top=settingsVisible_?208:25;
    const auto bottom=juce::roundToInt(bounds_.height)-3;
    const auto height=std::max(0,bottom-top);
    constexpr int minimumPatternPaneHeight=182;
    const auto upper=std::clamp(patterns_->contentHeight()+15,std::min(height/2,minimumPatternPaneHeight),height*3/4);
    const auto split=top+upper;
    patterns_->setBounds({3,static_cast<float>(top),static_cast<float>(w-6),static_cast<float>(std::max(0,split-top-2))});
    motifs_->setBounds({3,static_cast<float>(split+2),static_cast<float>(w-6),static_cast<float>(std::max(0,bottom-split-2))});
    chrome_->present(directView_);
}
