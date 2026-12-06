#include "PatternEditor.h"
#include "../appearance/MenuModel.h"
#include "../appearance/ClassicWarningPaint.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/NativeFixedTable.h"
#include "../appearance/PartControlPaint.h"
#include "../appearance/ProducerNotice.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/ViewportWheel.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace dm=producer::formats::directmusic;
namespace {
using styleform::addMeter;
using styleform::integer;
using styleform::meter;
std::uint32_t hex(const juce::String& text) {
    auto input=text.trim().toStdString();if(input.starts_with("0x")||input.starts_with("0X"))input.erase(0,2);
    std::uint32_t value=0;const auto result=std::from_chars(input.data(),input.data()+input.size(),value,16);
    if(result.ec!=std::errc{}||result.ptr!=input.data()+input.size())throw std::runtime_error("Enter up to eight hexadecimal digits");
    return value;
}
namespace seq=desktop::sequence;
constexpr int motifRulerHeight=33,motifChordHeight=22,motifPartHeight=23;
constexpr int motifSwitchHeight=18,motifCCHeight=22,motifControlsHeight=124;
constexpr int variationButtonHeight=15;

}

namespace {
constexpr int variationPage=5,rollPage=6,notePage=3,groupPage=7,flagsPage=8;
constexpr std::uint32_t variationModeMask=0xa0000000u,directMusicMode=0x20000000u;
constexpr auto allDirectMusicChoices=UINT32_MAX&~0x80000000u;
constexpr const char* degrees[]{"I","II","III","IV","V","VI","VII"};
struct ChoiceColumn {int bit;const char* header;const char* description;};
constexpr ChoiceColumn additionalChoices[]{
    {21,"Scale","On scale"},{22,"Flat","Flat from scale"},{23,"Sharp","Sharp from scale"},
    {24,"Triad","Triad"},{25,"6/7","Sixth or seventh chord"},{26,"Complex","Complex chord"},
    {27,"Tonic","Destination tonic"},{28,"Dom","Destination dominant"},{30,"Other","Other destination"}};
bool directMusicChoices(std::uint32_t word){return (word&variationModeMask)==directMusicMode;}
bool matrixEditable(std::uint32_t word){return !word||word==UINT32_MAX||directMusicChoices(word);}

void paintVariationHeadingBackground(seq::Painter& painter, seq::Rect bounds) {
    const auto middle = std::floor(bounds.height / 2);
    painter.fill(bounds, 0xffffffff);
    painter.verticalGradient({bounds.x, bounds.y + middle, bounds.width, bounds.height - middle}, 0xffe8ebf9, 0xfff1f2f9);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0x33000000);
}

void paintVariationHeadingCell(seq::Painter& painter, seq::Rect cell, const juce::String& label, bool hovered, bool pressed) {
    if (cell.intersect(painter.dirty()).empty()) return;
    painter.fill({cell.right() - 1, cell.y, 1, cell.height}, 0x33000000);
    if (hovered) painter.fill(cell, pressed ? 0x8899aadd : 0x5599aadd);
    painter.text({cell.x + 4, cell.y, cell.width - 8, cell.height}, label.toRawUTF8(), seq::Font::captionBold,
                 cell.height / 2, 0xff000000);
}
}

class PatternVariationTable final
{
public:
    explicit PatternVariationTable([[maybe_unused]] PatternEditor& owner)
        : table_(columns(), {.rowHeight = 24, .headerHeight = 28,
              .rowSurface = "Pattern variation rows", .rowFailure = "PRODUCER_PATTERN_VARIATION_SURFACE_FAILURE",
              .rowUnavailable = "Pattern variations unavailable", .headerSurface = "Pattern variation heading",
              .headerFailure = "PRODUCER_TABLE_HEADER_SURFACE_FAILURE",
              .paintHeaderBackground = paintVariationHeadingBackground, .paintHeaderCell = paintVariationHeadingCell,
              .paintRow = [](seq::Painter& painter, seq::Rect bounds, int row, bool selected) {
                  painter.fill(bounds, selected ? 0xffd5e0f3 : row % 2 ? 0xffededed : 0xfffafafa);
              }, .paintCell = [this](auto& painter, auto bounds, int row, int column) {
                  paintChoiceCell(painter, bounds, row, columnId(column));
              }}, [this](int row, int column) { return choiceCaption(row, columnId(column)); }) {
        table_.setTableTitle("Part Variation Compatibility");
        table_.rowTitle = [](int row) { return "Row " + juce::String(row + 1); };
        table_.onSelectionChanged = [this](int row) { selectChoiceRow(row); };
        table_.setRowInput({
            .contextMenu = {},
            .cellClick = [this](int row, int column, seq::Point, bool context, bool doubleClick) {
                if (!context && !doubleClick) toggleChoice(row, columnId(column));
            },
            .cellAccessibility = [this](int row, int column, desktop::ClassicChoiceList::AccessibleCell& cell) {
                const int id = columnId(column);
                if (id <= 2 || !juce::isPositiveAndBelow(row, rowCount())) return;
                const auto word = words_[static_cast<std::size_t>(row)];
                if (!matrixEditable(word)) return;
                cell.checked = (word & (std::uint32_t{1} << (id - 3))) != 0;
                cell.activate = [this, row, id] {
                    table_.selectRow(row);
                    toggleChoice(row, id);
                };
            }
        });
    }

    std::function<void(std::size_t)> select;
    std::function<void(std::size_t, std::uint32_t)> change;

    void showChoices(const std::array<std::uint32_t, 32>& values, std::size_t row) {
        words_ = values;
        const juce::ScopedValueSetter guard(updating_, true);
        auto& rows = selection();
        rows.setRowCount(rowCount());
        if (rows.getSelectedRow() != static_cast<int>(row)) rows.selectRow(static_cast<int>(row));
        table_.repaintCells();
    }

    void* independentInputView() const { return table_.rowsView(); }
    bool focusIndependentInput() { return table_.focusRows(); }
    void setBounds(float x,float y,float width,float height) { bounds_={x,y,width,height}; }
    void setVisible(bool visible) { visible_=visible; }
    bool isVisible() const { return visible_; }
    void present(void* host, seq::Rect clip) {
        table_.present(visible_?host:nullptr,bounds_,clip);
    }

private:
    std::array<std::uint32_t, 32> words_{};
    bool updating_ = false;
    int rowCount() const { return static_cast<int>(words_.size()); }

    JUCE_DECLARE_WEAK_REFERENCEABLE(PatternVariationTable)
    using Reference = juce::WeakReference<PatternVariationTable>;
    seq::Rect bounds_;
    bool visible_ = false;
    desktop::NativeFixedTable table_;
    desktop::NativeFixedTable& selection() { return table_; }

    static std::vector<desktop::NativeFixedTable::Column> columns() {
        std::vector<desktop::NativeFixedTable::Column> result{{"Variation", 66, 66, 66}, {"Mode", 91, 91, 91}};
        for (int bit = 0; bit < 21; ++bit) {
            const auto group = bit < 7 ? "M " : bit < 14 ? "m " : "O ";
            result.push_back({juce::String(group) + degrees[bit % 7], 38, 38, 38});
        }
        for (const auto& choice : additionalChoices) result.push_back({choice.header, 54, 54, 54});
        return result;
    }

    static int columnId(int index) { return index < 23 ? index + 1 : additionalChoices[index - 23].bit + 3; }

    juce::String choiceCaption(int row, int column) const {
        if (!juce::isPositiveAndBelow(row, rowCount())) return {};
        if (column <= 2) return modeLabel(row, column, words_[static_cast<std::size_t>(row)]);
        return choiceDescription(column);
    }

    void paintChoiceCell(seq::Painter& painter, seq::Rect box, int row, int column) const {
        if (!juce::isPositiveAndBelow(row, rowCount())) return;
        const auto word = words_[static_cast<std::size_t>(row)];
        if (column <= 2) {
            const auto label = modeLabel(row, column, word);
            painter.text({box.x + 4, box.y, box.width - 8, box.height}, label.toRawUTF8(), seq::Font::caption, 12, 0xff000000);
        } else {
            const seq::Rect mark{box.x + std::floor((box.width - 12) / 2), box.y + std::floor((box.height - 12) / 2), 12, 12};
            if (matrixEditable(word) && (word & (std::uint32_t{1} << (column - 3)))) {
                painter.fill(mark, 0xff23674c);
                const seq::Point tick[]{{mark.x + 2, mark.y + 6}, {mark.x + 5, mark.y + 9}, {mark.right() - 2, mark.y + 3}};
                painter.stroke(tick, 1.4f, 0xffffffff);
            } else painter.outline(mark, matrixEditable(word) ? 0xff888888 : 0xffc9c9c9);
        }
        painter.fill({box.right() - 1, box.y, 1, box.height}, 0xffd2d2d2);
    }
    static juce::String modeLabel(int row,int column,std::uint32_t word) {
        return column==1?juce::String(row+1):juce::String(!word?"Disabled":word==UINT32_MAX?"Any":
                                                        directMusicChoices(word)?"DirectMusic":"Legacy");
    }
    static juce::String choiceDescription(int column) {
        const int bit=column-3;
        if(bit>=0&&bit<21)
            return juce::String(bit<7?"Major degree ":bit<14?"Minor degree ":"Other chord on degree ")+degrees[bit%7];
        for(const auto& choice:additionalChoices)if(choice.bit==bit)return choice.description;
        return {};
    }
    void selectChoiceRow(int row) {
        if (updating_ || row < 0) return;
        juce::MessageManager::callAsync([safe=Reference(this),row]{
            if(safe&&safe->selection().getSelectedRow()==row&&safe->select)safe->select(static_cast<std::size_t>(row));
        });
    }
    void toggleChoice(int row, int column) {
        if (column <= 2 || !juce::isPositiveAndBelow(row, rowCount())) return;
        const auto index=static_cast<std::size_t>(row);
        const auto word=words_.at(index);
        if(!matrixEditable(word))return;
        const auto value=((word==UINT32_MAX?allDirectMusicChoices:word)^(std::uint32_t{1}<<(column-3)))|directMusicMode;
        juce::MessageManager::callAsync([safe=Reference(this),index,word,value]{
            if(!safe)return;
            if(!safe->visible_||!desktop::NativeAppKitWindow::viewIsShowing(safe->table_.rowsView()))return;
            if(safe->words_[index]==word&&safe->change)safe->change(index,value);
        });
    }
};

#include "EmbeddedVariationChoices.inc"

#include "PatternDesignerChrome.inc"

PatternEditor::PatternEditor(std::shared_ptr<producer::project::Document> source,std::size_t at,std::optional<std::size_t> track,
                             bool choicesWindow,std::function<juce::String(std::uint32_t)> channelName)
    :DocumentEditor(std::move(source)),pattern(at),embeddedTrack(track),channelName_(std::move(channelName)){
    if(choicesWindow&&embeddedTrack){
        embeddedChoices_=std::make_unique<EmbeddedVariationChoices>(*this);
        embeddedChoices_->change=[this](auto label,auto rows,const auto& words){
            commit(label,[&](auto& root){
                editSelectedPart(root,[&](auto& payload,auto part){
                    dm::setEmbeddedPatternVariationChoices(payload,part,rows,words);
                });
            });
        };
        embeddedChoices_->selectionChanged=[this]{if(selectionChanged)selectionChanged();};
        embeddedChoices_->clipboard=[this]() -> EditorClipboard* {return variationClipboard?&variationClipboard():nullptr;};
        resizeEditor(790,600);
        refreshDocument();
        return;
    }
    variationTable_=std::make_unique<PatternVariationTable>(*this);
    page_.setTitle("Pattern property page");page_.addItemList({"Pattern","Part","Note","Motif Band","Variation","Piano Roll"},1);page_.setSelectedId(rollPage,juce::dontSendNotification);
    if(embeddedTrack){
        page_.addItem(TRANS("Track Group Assignment"),groupPage);page_.addItem(TRANS("Flags"),flagsPage);
        resetVariation_.onClick=[this]{
            commit("Pattern Variation Order",[this](auto& root){dm::setStyleVariationReset(root,pattern,resetVariation_.getToggleState());});
        };
        const auto setFlag=[this](std::uint32_t flag,bool enabled){
            try{
                if(document->apply("Pattern Track Flags",[&](auto& root){dm::setTrackFlag(root,*embeddedTrack,flag,enabled);})&&changed)changed();
                else refreshDocument();
            }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
        };
        enablePlay_.onClick=[this,setFlag]{setFlag(dm::trackPlayEnabled,enablePlay_.getToggleState());};
        notifications_.onClick=[this,setFlag]{setFlag(dm::trackNotificationEnabled,notifications_.getToggleState());};
    }
    part_.setTitle("Pattern Part Reference");note_.setTitle("Style Note");
    page_.onChange=[this]{configure();};part_.onChange=[this]{if(!configuring_){reference_=static_cast<std::size_t>(std::max(0,part_.getSelectedId()-1));noteIndex_=0;partExpanded_.reset();configure();}};
    note_.onChange=[this]{if(!configuring_){auto& index=page_.getSelectedId()==5?variationIndex_:noteIndex_;index=static_cast<std::size_t>(std::max(0,note_.getSelectedId()-1));configure();}};
    form_.useNativeFields({"Pattern fields unavailable",{},false,"PRODUCER_PATTERN_FIELDS_SURFACE_FAILURE",
        "Pattern and Motif fields"},[this]{if(nativeInputFocusChanged)nativeInputFocusChanged();});
    form_.useVerticalScrollbar("Pattern form vertical scroll","Pattern form vertical scrollbar",
        [this]{if(chrome_)chrome_->reconnectKeyViews();});
    form_.apply=[this]{apply();};form_.cancel=[this]{configure();};apply_.onClick=form_.apply;
    unique_.onClick=[this]{commit("Make Part Unique",[&](auto& root){dm::unshareStylePart(root,pattern,reference_);});};
    addNote_.onClick=[this]{notes(0);};cloneNote_.onClick=[this]{notes(1);};deleteNote_.onClick=[this]{notes(2);};
    const auto allNoteVariations = TRANS("All Note Variations");
    visibleVariation_.setTitle("Visible Note Variation");visibleVariation_.addItem(allNoteVariations,1);
    for(int i=1;i<=32;++i)visibleVariation_.addItem("Show Variation "+juce::String(i),i+1);
    visibleVariation_.setSelectedId(1,juce::dontSendNotification);visibleVariation_.onChange=[this]{configure();};
    noteProperties_.onClick=[this]{openNoteProperties();};zoomIn_.onClick=[this]{zoomRoll(1.5);};
    zoomOut_.onClick=[this]{zoomRoll(1/1.5);};
    partProperties_.onClick=[this]{showPartPage(reference_,PatternEditorPage::part);};
    motifScroll_.setVisible(false);
    motifSwitchCaption_.setVisible(false);
    motifCCSummary_.setVisible(false);
    enablePlay_.setVisible(false);
    notifications_.setVisible(false);
    partDisclosure_.onClick=[this]{
        partExpanded_=!partDisclosure_.getToggleState();
        configure();
    };
    styleVariationChoices_.setTitle("Variation Choices");
    styleVariationChoices_.onClick=[this]{showPartPage(reference_,PatternEditorPage::variations);};
    for(std::size_t i=0;i<styleVariations_.size();++i){
        auto& button=styleVariations_[i];
        const auto number=juce::String(i+1);
        button.setButtonText(number);
        button.setTitle("Pattern Variation "+number);
    }
    roll_.selectionChanged=[this](auto selected){setRollSelection(selected);};
    roll_.openProperties=[this]{openNoteProperties();};
    roll_.deleteSelected=[this]{perform(editDelete);};
    roll_.failure=[this](const auto& message){if(failure)failure(message);};
    roll_.insert=[this](auto value){
        std::size_t index=0;
        if(commit("Insert Pattern Note",[&](auto& root){
            editSelectedPart(root,[&](auto& data,auto part){
                index=dm::insertStyleNote(data,part,value);
                dm::refreshAutomaticStylePartInversion(data,part);
            });
        }))
            roll_.selectOnly(index);
    };
    roll_.edit=[this](const auto& edited,bool resize){
        commit(resize?"Resize Pattern Notes":"Move Pattern Notes",[&](auto& root){
            editSelectedPart(root,[&](auto& data,auto part){
                for(const auto& [index,value]:edited)dm::changeStyleNote(data,part,index,value);
                if(!resize)dm::refreshAutomaticStylePartInversion(data,part);
            });
        });
    };
    variationTable_->select=[this](auto row){if(page_.getSelectedId()==variationPage&&row!=variationIndex_){variationIndex_=row;configure();}};
    variationTable_->change=[this](auto row,auto word){changeChoices(row,word);};
    allowAll_.onClick=[this]{changeChoices(variationIndex_,allDirectMusicChoices);};
    disableVariation_.onClick=[this]{changeChoices(variationIndex_,0);};
    convertChoices_.onClick=[this]{
        const auto word=view_.parts.at(selectedPart()).variationChoices[variationIndex_];
        changeChoices(variationIndex_,(word&~variationModeMask)|directMusicMode);
    };
    membershipLabel_.setText("Note Membership",juce::dontSendNotification);
    for(std::size_t i=0;i<membership_.size();++i){
        auto& button=membership_[i];
        button.setButtonText(juce::String(i+1));button.setTitle("Note Membership Variation "+juce::String(i+1));
        button.onClick=[this,i]{
            commit("Change Note Variation Membership",[&](auto& root){
                auto value=view_.parts.at(selectedPart()).notes.at(noteIndex_);
                value.variations^=std::uint32_t{1}<<i;
                editSelectedPart(root,[&](auto& data,auto part){dm::changeStyleNote(data,part,noteIndex_,value);});
            });
        };
    }
    assignBand_.onClick=[this]{if(chooseMotifBand)chooseMotifBand();};editBand_.onClick=[this]{if(openBand)openBand(dm::BandAddress::motifBand(pattern));};
    motifProperties_.onClick=[this]{if(requestMotifProperties)requestMotifProperties();};
    const auto automaticVariation = TRANS("Variation Auto");
    previewVariation_.setTitle("Audition Variation");previewVariation_.addItem(automaticVariation,1);
    for(int i=1;i<=32;++i)previewVariation_.addItem("Variation "+juce::String(i),i+1);
    previewVariation_.setSelectedId(1,juce::dontSendNotification);
    previewBand_.setTitle("Audition Band");boundary_.setTitle("Motif start boundary");
    boundary_.addItemList({"Saved Boundary","Now","Next Beat","Next Bar","Next Grid"},1);boundary_.setSelectedId(1,juce::dontSendNotification);
    for (auto* choice : {&page_, &part_, &note_, &visibleVariation_, &previewVariation_, &previewBand_, &boundary_})
        choice->clipAlignedPopupAtScreenBottom = true;
    const auto reserveJapaneseLabel = [](desktop::AppKitEditorChoice& choice, const juce::String& label) {
        // The Japanese labels use full-width cells in the classic variation menus.
        if (producerJapaneseTextHeight(label, 12.0f, 11.0f) == 11.0f)
            choice.minimumPopupWidth = label.length() * 11 + 39;
    };
    reserveJapaneseLabel(visibleVariation_, allNoteVariations);
    reserveJapaneseLabel(previewVariation_, automaticVariation);
    loop_.setToggleState(true,juce::dontSendNotification);
    stop_.setEnabled(false);stop_.onClick=[this]{if(stopAudition)stopAudition();};
    audition_.onClick=[this]{
        const auto when=boundary_.isVisible()?static_cast<unsigned>(std::max(0,boundary_.getSelectedId()-1)):1u;
        if(audition)audition(auditionOptions(),when);
    };
    chrome_=std::make_unique<ChromeFace>(*this);
    resizeEditor(760,540);
    refreshDocument();
}

void PatternEditor::setDirectEditorView(void* view) {
    directView_=view;
    if(!view){
        roll_.present(nullptr, {});
        roll_.dismissContextMenu();
    }
    if(embeddedChoices_)embeddedChoices_->present(view);
    else if(chrome_)chrome_->present(view);
}
seq::Point PatternEditor::preferredEditorSize() const {
    return embeddedChoices_ ? seq::Point{790,600} : seq::Point{760,540};
}
void PatternEditor::resizeEditor(int width,int height) {
    width_=width;
    height_=height;
    layout();
}
bool PatternEditor::focusDirectEditor() {
    if(embeddedChoices_)return embeddedChoices_->focusIndependentInput();
    if(roll_.isVisible()) {
        roll_.focusInput();
        if(roll_.hasInputFocus())return true;
    }
    if(collapsedMotif_&&chrome_&&chrome_->focusDisclosure())return true;
    if(variationTable_&&variationTable_->isVisible()&&variationTable_->focusIndependentInput())return true;
    return page_.focus();
}
bool PatternEditor::scrollDirectEditor(seq::Point position,float x,float y,bool shift) {
    if(!embeddedChoices_)return form_.scroll(position,x,y,shift);
    return embeddedChoices_->scrollAt(position,x,y,shift);
}

bool PatternEditor::hasNativeContent() const {
    return embeddedChoices_ ? embeddedChoices_->hasNativeContent() : chrome_ && chrome_->attached();
}
bool PatternEditor::hasNativeInputFocus() const{return form_.hasNativeInputFocus();}

bool PatternEditor::snapshotChoices(const juce::File& file) const {
    for (const auto* choice : {&page_, &part_, &note_, &visibleVariation_, &previewVariation_, &previewBand_, &boundary_})
        if (choice->snapshot(file)) return true;
    return form_.snapshotChoices(file);
}
bool PatternEditor::snapshotContextMenu(const juce::File& file) const {
    return roll_.snapshotContextMenu(file) || (embeddedChoices_ && embeddedChoices_->snapshotContextMenu(file));
}

desktop::StylePreviewOptions PatternEditor::auditionOptions() const {
    desktop::StylePreviewOptions options;
    options.variation=static_cast<unsigned>(std::max(0,previewVariation_.getSelectedId()-1));
    const auto band=previewBand_.getSelectedId()-2;
    if(band>=0&&static_cast<std::size_t>(band)<previewBands_.size())options.band=previewBands_[static_cast<std::size_t>(band)];
    options.loopPattern=loop_.getToggleState();
    if(stylePattern_){
        options.harmony=dm::stylePatternCompositionHarmony();
        if(!options.variation&&std::has_single_bit(styleVariationMask_))
            options.variation=std::countr_zero(styleVariationMask_)+1;
    }
    return options;
}
void PatternEditor::setPatternPlayback(std::span<const std::uint32_t> variations,std::optional<producer::music::Tick> tick) {
    if(!stylePattern_)return;
    roll_.setStylePlaybackPosition(tick);
    const auto mask=reference_<variations.size()?variations[reference_]:0u;
    bool updated = false;
    for(std::size_t row=0;row<styleVariations_.size();++row) {
        const bool playing = (mask&(std::uint32_t{1}<<row))!=0;
        if (styleVariations_[row].playing == playing) continue;
        updated = true;
        styleVariations_[row].setPlaying(playing);
    }
    if (updated && chrome_) chrome_->repaintVariations();
}
PatternEditor::~PatternEditor(){
    setDirectEditorView(nullptr);
    chrome_.reset();
}
bool PatternEditor::hasPatternKeyboardFocus() const {
    return desktop::NativeAppKitWindow::viewHasKeyboardFocus(directView_) || roll_.hasInputFocus();
}
bool PatternEditor::isMotif() const noexcept {
    return !embeddedTrack&&pattern<view_.patterns.size()&&view_.patterns[pattern].isMotif();
}
void PatternEditor::setAuditionActive(bool active) {
    const auto wasEnabled=stop_.isEnabled();
    stop_.setEnabled(active);
    if(wasEnabled!=stop_.isEnabled())repaintChrome();
}
std::string PatternEditor::title() const{
    if(embeddedChoices_){
        if(pattern>=view_.patterns.size())return TRANS("Variation Choices").toStdString();
        const auto& settings=view_.patterns[pattern];
        auto title=(TRANS("Variation Choices")+": "+document->name()+" - "+settings.name).toStdString();
        if(reference_<settings.parts.size()){
            const auto& ref=settings.parts[reference_];
            title+=" ("+ref.name.value_or(view_.parts[ref.part].name)+")";
        }
        return title;
    }
    if(pattern>=view_.patterns.size())return TRANS(embeddedTrack?"Pattern Track":"Pattern").toStdString();
    const auto kind=TRANS(embeddedTrack?"Pattern Track":view_.patterns[pattern].isMotif()?"Motif":"Pattern");
    return (kind+": "+document->name()+" - "+view_.patterns[pattern].name).toStdString();
}
const producer::formats::Chunk& PatternEditor::content() const {
    return embeddedTrack?dm::patternTrackAt(document->root(),*embeddedTrack):document->root();
}
void PatternEditor::refreshDocument(){
    try{
        view_=dm::inspectStyle(content());
        if(embeddedTrack)trackFlags_=dm::trackFlags(document->root(),*embeddedTrack);
    }
    catch(const std::exception& e){
        if(!embeddedTrack)throw;
        view_={};
        enabled_=false;
        configure();
        status_.setText(e.what(),juce::dontSendNotification);
        repaintChrome();
        return;
    }
    enabled_=true;
    const auto old=previewBand_.getSelectedId();previewBands_.clear();previewBand_.clear(juce::dontSendNotification);
    previewBand_.addItem(TRANS("Default Band"),1);
    if(!embeddedTrack)for(const auto& band:dm::inspectStyleBands(document->root()))if(band.address.scope==dm::BandScope::style){
        previewBands_.push_back(band.address);
        previewBand_.addItem(band.name,static_cast<int>(previewBands_.size())+1);
    }
    previewBand_.setSelectedId(std::clamp(old,1,static_cast<int>(previewBands_.size())+1),juce::dontSendNotification);
    previewBand_.setVisible(!previewBands_.empty());configure();
}
void PatternEditor::configure(){
    if(embeddedChoices_){
        const bool valid=pattern<view_.patterns.size()&&!view_.patterns[pattern].parts.empty();
        embeddedChoices_->setVisible(valid);
        if(valid){
            reference_=std::min(reference_,view_.patterns[pattern].parts.size()-1);
            embeddedChoices_->showChoices(view_.parts[selectedPart()]);
        }
        return;
    }
    configuring_=true;
    const auto hadFormFocus=form_.hasNativeInputFocus();
    form_.clear();part_.clear(juce::dontSendNotification);note_.clear(juce::dontSendNotification);
    const bool valid=pattern<view_.patterns.size();
    if(!valid){
        audition_.setEnabled(false);roll_.showPart(nullptr,0,UINT32_MAX);
        collapsedMotif_=false;
        motifRoll_=false;
        motifScroll_.setVisible(false);
        motifSwitchCaption_.setVisible(false);
        motifCCSummary_.setVisible(false);
        status_.setVisible(true);
        partDisclosure_.setVisible(false);
        styleVariationChoices_.setVisible(false);
        for(auto& button:styleVariations_)button.setVisible(false);
        status_.setText("The Pattern was removed. Reopen it from the Project Tree.",juce::dontSendNotification);
        configuring_=false;
        layout();
        return;
    }
    const auto& value=view_.patterns[pattern];const auto& settings=value.settings;
    stylePattern_=!embeddedTrack&&!value.isMotif();
    roll_.setStylePatternEditing(stylePattern_);
    for(std::size_t i=0;i<value.parts.size();++i){const auto& ref=value.parts[i];
        const auto& part=view_.parts[ref.part];
        part_.addItem("Part "+juce::String(static_cast<int>(ref.part)+1)+" / "+juce::String(ref.name.value_or(part.name)),static_cast<int>(i)+1);}
    if(!value.parts.empty())reference_=std::min(reference_,value.parts.size()-1);
    const dm::StylePartRef* ref=reference_<value.parts.size()?&value.parts[reference_]:nullptr;
    const dm::StylePart* part=ref?&view_.parts[ref->part]:nullptr;
    part_.setSelectedId(ref?static_cast<int>(reference_)+1:0,juce::dontSendNotification);
    const auto page=page_.getSelectedId();
    const bool piano=page==rollPage,choices=page==variationPage;
    motifRoll_=piano&&isMotif()&&part;
    const bool expanded=partExpanded_.value_or(!motifRoll_&&part&&!part->notes.empty());
    collapsedMotif_=motifRoll_&&!expanded;
    motifScroll_.setVisible(motifRoll_);
    motifSwitchCaption_.setVisible(motifRoll_&&expanded);
    motifCCSummary_.setVisible(motifRoll_&&expanded);
    if(motifRoll_){
        const auto channel=ref->pchannel.value_or(ref->logicalPart);
        const auto number=juce::String(static_cast<juce::int64>(channel)+1);
        const auto channelName=channelName_(channel);
        auto partName=juce::String(ref->name.value_or(part->name));
        if(partName.isEmpty()||(!ref->name&&partName==juce::String(dm::kindName(dm::Kind::unknown))))
            partName=juce::String(static_cast<int>(ref->logicalPart)+1);
        motifPartCaption_=number+" ("+(channelName.isNotEmpty()?channelName:number)+"): "+
                          partName;
        motifCCSummary_.setText(part->hasCurves?"CC Tracks":"No CC Tracks",juce::dontSendNotification);
        motifFirstTick_=0;
        for(const auto& item:part->notes)
            motifFirstTick_=std::min(motifFirstTick_,dm::styleGridTime(part->meter,item.grid)+item.offset);
    }
    page_.setVisible(!collapsedMotif_);
    audition_.setVisible(!collapsedMotif_);
    stop_.setVisible(!collapsedMotif_);
    status_.setVisible(!collapsedMotif_);
    if(choices&&part)for(int i=1;i<=32;++i)note_.addItem("Variation "+juce::String(i),i);
    if(page==notePage&&part)for(std::size_t i=0;i<part->notes.size();++i)note_.addItem("Note "+juce::String(static_cast<int>(i)+1)+" / Grid "+juce::String(part->notes[i].grid),static_cast<int>(i)+1);
    if(part&&!part->notes.empty())noteIndex_=std::min(noteIndex_,part->notes.size()-1);
    const bool hasNote=part&&noteIndex_<part->notes.size();
    note_.setSelectedId(part&&choices?static_cast<int>(variationIndex_)+1:page==notePage&&hasNote?static_cast<int>(noteIndex_)+1:0,juce::dontSendNotification);
    note_.setTitle(choices?"Variation Choice":"Style Note");
    page_.setItemEnabled(4,value.isMotif());
    audition_.setEnabled(!value.parts.empty());audition_.setButtonText(embeddedTrack?"Play Segment":value.isMotif()?"Play Motif":"Audition");
    stop_.setButtonText(embeddedTrack?"Stop Segment":"Stop");
    previewVariation_.setVisible(!embeddedTrack&&!collapsedMotif_);
    previewBand_.setVisible(!previewBands_.empty()&&!collapsedMotif_);
    boundary_.setVisible(value.isMotif()&&!embeddedTrack&&!collapsedMotif_);loop_.setVisible(!value.isMotif()&&!embeddedTrack);
    part_.setVisible(!collapsedMotif_&&(page==2||page==notePage||choices||piano));note_.setVisible(page==notePage||choices);
    partProperties_.setVisible(!embeddedTrack&&piano&&part&&!collapsedMotif_);
    const bool variationButtons=(piano&&stylePattern_&&part)||motifRoll_;
    partDisclosure_.setVisible(variationButtons);
    partDisclosure_.setToggleState(expanded,juce::dontSendNotification);
    partDisclosure_.setTitle(expanded?"Collapse Pattern Part":"Expand Pattern Part");
    partDisclosure_.setDescription(motifRoll_?motifPartCaption_:juce::String{});
    styleVariationChoices_.setVisible(variationButtons&&expanded);
    std::uint32_t usedVariations=0;
    if(variationButtons)for(const auto& item:part->notes)usedVariations|=item.variations;
    if(motifRoll_){
        // Legacy Motif Parts can leave the upper 16 choice words unused.
        const auto upperChoices=std::any_of(part->variationChoices.begin()+16,part->variationChoices.end(),
            [](auto word){return word!=0&&word!=0x60000000u;});
        motifVariationCount_=upperChoices||(usedVariations&0xffff0000u)?32:16;
    }
    for(std::size_t i=0;i<styleVariations_.size();++i){
        auto& button=styleVariations_[i];
        button.setVisible(variationButtons&&expanded&&(!motifRoll_||i<static_cast<std::size_t>(motifVariationCount_)));
        if(!variationButtons)continue;
        const auto bit=std::uint32_t{1}<<i;
        const bool used=(usedVariations&bit)!=0;
        button.setPatternContent(used,(part->disabledVariations&bit)!=0);
        button.setToggleState((styleVariationMask_&bit)!=0,juce::dontSendNotification);
    }
    visibleVariation_.setVisible(piano&&!stylePattern_&&!motifRoll_);
    roll_.setVisible(piano&&(!stylePattern_||expanded)&&!collapsedMotif_);
    std::size_t uses=0;if(ref)for(const auto& p:view_.patterns)for(const auto& r:p.parts)if(r.part==ref->part)++uses;
    unique_.setVisible(page==2||page==notePage||(piano&&!collapsedMotif_));unique_.setEnabled(uses>1);
    addNote_.setVisible(page==notePage);cloneNote_.setVisible(page==notePage);deleteNote_.setVisible(page==notePage);
    addNote_.setEnabled(part!=nullptr);cloneNote_.setEnabled(hasNote);deleteNote_.setEnabled(hasNote);
    assignBand_.setVisible(page==4&&value.isMotif());editBand_.setVisible(page==4&&value.isMotif());editBand_.setEnabled(value.hasBand);
    motifProperties_.setVisible(page==4&&value.isMotif());
    apply_.setVisible(!piano&&page!=4&&page!=flagsPage);
    apply_.setEnabled(page==1||(page==2&&part)||(page==notePage&&hasNote)||(choices&&part)||page==groupPage);
    resetVariation_.setVisible(embeddedTrack&&page==1);
    if(embeddedTrack){
        enablePlay_.setVisible(page==flagsPage);notifications_.setVisible(page==flagsPage);
        resetVariation_.setToggleState(value.resetVariationOnPlay,juce::dontSendNotification);
        enablePlay_.setToggleState((trackFlags_&dm::trackPlayEnabled)!=0,juce::dontSendNotification);
        notifications_.setToggleState((trackFlags_&dm::trackNotificationEnabled)!=0,juce::dontSendNotification);
    }
    for(auto* c:{&noteProperties_,&zoomIn_,&zoomOut_})c->setVisible(roll_.isVisible());
    for(auto* c:{&allowAll_,&disableVariation_,&convertChoices_}){c->setVisible(choices);c->setEnabled(part!=nullptr);}
    variationTable_->setVisible(choices&&part);
    const bool showMembership=page==notePage&&hasNote;
    membershipLabel_.setVisible(showMembership);
    for(std::size_t i=0;i<membership_.size();++i){
        membership_[i].setVisible(showMembership);
        membership_[i].setToggleState(showMembership&&(part->notes[noteIndex_].variations&(std::uint32_t{1}<<i)),juce::dontSendNotification);
    }
    const auto filter=visibleVariation_.getSelectedId()-2;
    roll_.showPart(part,ref?ref->subChordLevel:0,stylePattern_||isMotif()?styleVariationMask_:
                   filter>=0?std::uint32_t{1}<<filter:UINT32_MAX,
                   ref?ref->noteColours:dm::StyleNoteColours{});
    status_.setText({},juce::dontSendNotification);
    if(piano){
        const auto& selection=roll_.selection();
        setRollSelection(selection.empty()?std::nullopt:std::optional(*selection.begin()));
    }else if(page==1){
        form_.add("Pattern Name",value.name);form_.add("Measures",juce::String(settings.measures));addMeter(form_,settings.meter);
        form_.add("Groove Low (0-100)",juce::String(settings.grooveLow));form_.add("Groove High (0-100)",juce::String(settings.grooveHigh));
        form_.add("Embellishment (hex)",juce::String::toHexString(settings.embellishment));
    }else if(page==2&&part){
        form_.add("Part Name",ref->name.value_or(part->name));form_.add("Measures",juce::String(part->measures));addMeter(form_,part->meter);
        form_.add("Part Play Mode (0-255)",juce::String(part->playMode));form_.add("PChannel (1-based)",juce::String(static_cast<juce::int64>(ref->pchannel.value_or(ref->logicalPart))+1));
        if(embeddedTrack){
            form_.add("Variation Lock",juce::String(ref->variationLock));
            form_.add("Variation Mode",juce::String(ref->variationMode));
        }else{
            using Mode=producer::music::VariationMode;
            const std::pair<int,juce::String> modes[]{
                {static_cast<int>(Mode::random),"in random order"},
                {static_cast<int>(Mode::sequential),"in order from first"},
                {static_cast<int>(Mode::randomStart),"in order from random"},
                {static_cast<int>(Mode::noRepeat),"with no repeats"},
                {static_cast<int>(Mode::randomRow),"by shuffling"}};
            std::vector<std::pair<int,juce::String>> locks{{0,"None"}};
            for(const auto& entry:view_.patterns)
                for(const auto& partRef:entry.parts)
                    if(partRef.variationLock&&std::ranges::none_of(locks,[id=partRef.variationLock](const auto& item){return item.first==id;}))
                        locks.emplace_back(partRef.variationLock,juce::String(partRef.variationLock));
            if(locks.size()<=UINT8_MAX){
                std::ranges::sort(locks,{},&std::pair<int,juce::String>::first);
                unsigned nextLock=1;
                while(nextLock<locks.size()&&locks[nextLock].first==static_cast<int>(nextLock))++nextLock;
                locks.emplace_back(static_cast<int>(nextLock),juce::String(nextLock)+"-create");
            }
            form_.addChoice("Lock ID",locks,ref->variationLock);
            form_.addChoice("Play",modes,ref->variationMode);
        }
        form_.add("SubChord Level (1-32)",juce::String(static_cast<unsigned>(ref->subChordLevel)+1));
        if(!embeddedTrack){
            const std::pair<int,juce::String> inversionModes[]{{0,"Manual"},{1,"Automatic"}};
            form_.addChoice("Inversion Boundaries",inversionModes,part->inversion.automatic);
            form_.add("Low Inversion Boundary (MIDI)",juce::String(part->inversion.range.low));
            form_.add("High Inversion Boundary (MIDI)",juce::String(part->inversion.range.high));
        }
        status_.setText("Part "+juce::String(static_cast<int>(ref->part)+1)+" is used by "+juce::String(uses)+" reference(s).",juce::dontSendNotification);
    }else if(page==notePage&&hasNote){
        const auto& n=part->notes[noteIndex_];
        form_.add("Grid Start",juce::String(n.grid));form_.add("Duration (ticks)",juce::String(n.duration));
        form_.add("Variations (hex)",juce::String::toHexString(n.variations));form_.add("Offset (ticks)",juce::String(n.offset));
        form_.add("Music Value (0-65535)",juce::String(n.musicValue));form_.add("Velocity (1-127)",juce::String(n.velocity));
        form_.add("Note Play Mode (0-255)",juce::String(n.playMode));
    }else if(page==4&&value.isMotif()){
        status_.setText(value.hasBand?"This Motif has its own Band.":"This Motif uses the Style's Default Band.",juce::dontSendNotification);
    }else if(page==groupPage&&embeddedTrack){
        const auto& tracks=document->segment().tracks;
        const auto track=std::find_if(tracks.begin(),tracks.end(),[&](const auto& item){return item.index==*embeddedTrack;});
        if(track!=tracks.end()){
            juce::StringArray groups;
            for(unsigned bit=0;bit<32;++bit)if(track->groups&(std::uint32_t{1}<<bit))groups.add(juce::String(bit+1));
            form_.add("Track Groups (1-32)",groups.joinIntoString(", "));
        }
    }else if(choices&&part){
        const auto word=part->variationChoices[variationIndex_];
        form_.add("Chord Compatibility Flags (hex)",juce::String::toHexString(word));
        convertChoices_.setEnabled(!matrixEditable(word));disableVariation_.setEnabled(word!=0);
        variationTable_->showChoices(part->variationChoices,variationIndex_);
    }
    configuring_=false;
    layout();
    if(selectionChanged)selectionChanged();
    if(hadFormFocus&&nativeInputFocusChanged)nativeInputFocusChanged();
}
std::size_t PatternEditor::selectedPart() const{return view_.patterns.at(pattern).parts.at(reference_).part;}
void PatternEditor::setRollSelection(std::optional<std::size_t> selected){
    if(selected)noteIndex_=*selected;
    noteProperties_.setEnabled(selected.has_value());
    if(page_.getSelectedId()==rollPage){
        const auto count=roll_.selection().size();
        const auto summary=count?juce::String(count)+(count==1?" note selected  |  ":" notes selected  |  "):juce::String{};
        juce::String settings;
        if(stylePattern_&&pattern<view_.patterns.size()&&reference_<view_.patterns[pattern].parts.size()){
            const auto& ref=view_.patterns[pattern].parts[reference_];
            const auto mode=view_.parts.at(ref.part).playMode;
            const auto name=mode==dm::stylePlayChordScale?juce::String("Chord/Scale"):
                mode==dm::stylePlayFixed?juce::String("Fixed"):"Play Mode "+juce::String(mode);
            settings="PChannel "+juce::String(static_cast<juce::int64>(ref.pchannel.value_or(ref.logicalPart))+1)
                +"  |  "+name+"  |  Chord Level "+juce::String(static_cast<int>(ref.subChordLevel)+1)+"  |  ";
        }
        status_.setText(summary+settings+(stylePattern_?"Chords for Composition 2CM7":"C major pitch reference"),
            juce::dontSendNotification);
        if(!configuring_)repaintChrome();
    }
    if(!configuring_&&selectionChanged)selectionChanged();
}
void PatternEditor::openNoteProperties(){
    if(roll_.selection().empty())return;
    if(requestNoteProperties&&selectedPatternNote()){
        requestNoteProperties();
        return;
    }
    page_.setSelectedId(notePage,juce::dontSendNotification);configure();
}
std::optional<PatternRoll::NoteSelection> PatternEditor::selectedPatternNote() const {
    if(embeddedTrack||page_.getSelectedId()!=rollPage||collapsedMotif_)return {};
    return roll_.selectedNote();
}
void PatternEditor::editSelectedPatternNote(dm::StyleNote note,std::optional<std::uint8_t> pitch){
    if(!selectedPatternNote())return;
    const auto index=*roll_.selection().begin();
    if(pitch)roll_.setNotePitch(note,*pitch);
    commit("Pattern Note Properties",[&](auto& root){
        const auto part=selectedPart();
        dm::changeStyleNote(root,part,index,note);
        dm::refreshAutomaticStylePartInversion(root,part);
    });
}
juce::String PatternEditor::notePropertiesTitle() const {
    const auto& selected=view_.patterns.at(pattern);
    const auto& ref=selected.parts.at(reference_);
    auto name=juce::String(ref.name.value_or(view_.parts.at(ref.part).name));
    if(name.isEmpty())name=juce::String(static_cast<juce::int64>(reference_)+1);
    return juce::String(document->name())+" - "+juce::String(selected.name)+" - "+name+" Note Properties";
}
bool PatternEditor::canCommand(int command) const{
    if(embeddedChoices_)return embeddedChoices_->isVisible()&&embeddedChoices_->canCommand(command);
    if(page_.getSelectedId()!=rollPage||!roll_.isVisible())return false;
    if(command==editInsertNote)return roll_.canInsertAtPatternCursor();
    return command==editSelectAll?roll_.hasVisibleNotes():command==editDelete&&!roll_.selection().empty();
}
void PatternEditor::perform(int command){
    if(!canCommand(command))return;
    if(embeddedChoices_){embeddedChoices_->perform(command);return;}
    if(command==editInsertNote){roll_.insertAtPatternCursor();return;}
    if(command==editSelectAll){roll_.selectAll();return;}
    const auto selection=roll_.selection();
    if(commit("Delete Pattern Notes",[&](auto& root){
        editSelectedPart(root,[&](auto& data,auto part){
            for(auto i=selection.rbegin();i!=selection.rend();++i)dm::deleteStyleNote(data,part,*i);
            dm::refreshAutomaticStylePartInversion(data,part);
        });
    }))roll_.clearSelection();
}
void PatternEditor::clearSelection(){
    if(embeddedChoices_)embeddedChoices_->clearSelection();
    else roll_.clearSelection();
}
void PatternEditor::focusEditor(){
    focusDirectEditor();
}
void PatternEditor::showPartPage(std::size_t reference,PatternEditorPage page){
    if(embeddedChoices_){
        if(reference_!=reference)embeddedChoices_->clearSelection();
        reference_=reference;
        configure();
        return;
    }
    reference_=reference;
    noteIndex_=0;
    const auto id=page==PatternEditorPage::variations?variationPage:page==PatternEditorPage::part?2:rollPage;
    page_.setSelectedId(id,juce::dontSendNotification);
    configure();
}
void PatternEditor::changeChoices(std::size_t row,std::uint32_t word){
    variationIndex_=row;
    commit("Change Part Variation Compatibility",[&](auto& root){
        editSelectedPart(root,[&](auto& data,auto part){dm::setStylePartVariation(data,part,row,word);});
    });
}
void PatternEditor::changeVisibleVariation(std::size_t index,bool solo) {
    const auto bit=std::uint32_t{1}<<index;
    if(solo)styleVariationMask_=(styleVariationMask_^bit)==bit?UINT32_MAX:bit;
    else styleVariationMask_^=bit;
    configure();
    if(stylePattern_&&selectPatternTransport)selectPatternTransport();
}
void PatternEditor::editSelectedPart(producer::formats::Chunk& root,
    const std::function<void(producer::formats::Chunk&,std::size_t)>& edit){
    if(embeddedTrack)dm::editEmbeddedPatternPart(root,reference_,edit);
    else edit(root,selectedPart());
}
bool PatternEditor::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& action){
    try{
        const bool edited=document->apply(label,[&](auto& root){action(embeddedTrack?dm::patternTrackAt(root,*embeddedTrack):root);});
        if(edited&&changed)changed();else refreshDocument();
        return edited;
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
void PatternEditor::apply(){
    if(embeddedTrack&&page_.getSelectedId()==groupPage){
        try{
            std::uint32_t groups=0;
            for(const auto& item:juce::StringArray::fromTokens(form_.value(0),",",""))
                groups|=std::uint32_t{1}<<(integer(item,1,32)-1);
            if(document->apply("Pattern Track Groups",[&](auto& root){dm::setTrackGroups(root,*embeddedTrack,groups);})&&changed)changed();
            else refreshDocument();
        }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
        return;
    }
    commit("Pattern Properties",[&](auto& root){
        const auto& selected=view_.patterns.at(pattern);const auto page=page_.getSelectedId();
        if(page==1){auto settings=selected.settings;
            settings.measures=static_cast<unsigned>(integer(form_.value(1),1,65535));settings.meter=meter(form_,2);
            settings.grooveLow=static_cast<unsigned>(integer(form_.value(5),0,100));settings.grooveHigh=static_cast<unsigned>(integer(form_.value(6),0,100));
            const auto embellishment=hex(form_.value(7));if(embellishment>UINT16_MAX)throw std::runtime_error("Embellishment needs a WORD value");
            settings.embellishment=static_cast<std::uint16_t>(embellishment);dm::changeStylePattern(root,pattern,form_.value(0).toStdString(),settings);
        }else if(page==2){
            auto ref=selected.parts.at(reference_);
            const auto& part=view_.parts.at(ref.part);
            const auto name=form_.value(0).toStdString();
            const dm::StylePartSettings settings{embeddedTrack?part.name:name,meter(form_,2),
                static_cast<unsigned>(integer(form_.value(1),1,65535)),static_cast<std::uint8_t>(integer(form_.value(5),0,255))};
            auto inversion=part.inversion;
            if(!embeddedTrack){
                inversion.automatic=integer(form_.value(10),0,1)!=0;
                if(!inversion.automatic){
                    inversion.range.low=static_cast<std::uint8_t>(integer(form_.value(11),0,127));
                    inversion.range.high=static_cast<std::uint8_t>(integer(form_.value(12),0,127));
                }
            }
            editSelectedPart(root,[&](auto& data,auto index){
                dm::changeStylePart(data,index,settings);
                if(inversion!=part.inversion)dm::setStylePartInversion(data,index,inversion);
            });
            if(embeddedTrack&&name!=ref.name.value_or(part.name))dm::renameEmbeddedPatternPartRef(root,reference_,name);
            const auto channel=static_cast<std::uint32_t>(integer(form_.value(6),1,0xfffffffcu)-1);
            if(channel!=ref.pchannel.value_or(ref.logicalPart))ref.pchannel=channel;
            ref.variationLock=static_cast<std::uint8_t>(integer(form_.value(7),0,255));ref.variationMode=static_cast<std::uint8_t>(integer(form_.value(8),0,255));
            const auto level=integer(form_.value(9),1,256)-1;
            if(level>=32&&level!=ref.subChordLevel)throw std::runtime_error("Choose SubChord Level 1 to 32");
            ref.subChordLevel=static_cast<std::uint8_t>(level);
            if(embeddedTrack)ref.part=dm::inspectStyle(root).patterns.at(pattern).parts.at(reference_).part;
            dm::changeStylePartRef(root,pattern,reference_,ref);
        }else if(page==3){
            dm::StyleNote note;
            note.grid=static_cast<std::int32_t>(integer(form_.value(0),INT32_MIN,INT32_MAX));note.duration=static_cast<std::int32_t>(integer(form_.value(1),1,INT32_MAX));
            note.variations=hex(form_.value(2));note.offset=static_cast<std::int16_t>(integer(form_.value(3),INT16_MIN,INT16_MAX));
            note.musicValue=static_cast<std::uint16_t>(integer(form_.value(4),0,UINT16_MAX));note.velocity=static_cast<std::uint8_t>(integer(form_.value(5),1,127));
            note.playMode=static_cast<std::uint8_t>(integer(form_.value(6),0,255));
            editSelectedPart(root,[&](auto& data,auto part){
                dm::changeStyleNote(data,part,noteIndex_,note);
                dm::refreshAutomaticStylePartInversion(data,part);
            });
        }else if(page==5)editSelectedPart(root,[&](auto& data,auto part){
            dm::setStylePartVariation(data,part,variationIndex_,hex(form_.value(0)));
        });
    });
}
void PatternEditor::notes(int action){
    commit(action==0?"Add Style Note":action==1?"Clone Style Note":"Delete Style Note",[&](auto& root){
        editSelectedPart(root,[&](auto& data,auto part){
            if(action==2)dm::deleteStyleNote(data,part,noteIndex_);
            else {
                const auto value=action==1?view_.parts.at(selectedPart()).notes.at(noteIndex_):dm::StyleNote{};
                noteIndex_=dm::insertStyleNote(data,part,value,action==1?std::optional(noteIndex_):std::nullopt);
            }
            dm::refreshAutomaticStylePartInversion(data,part);
        });
    });
}
int PatternEditor::motifPartHeaderHeight() const {
    return collapsedMotif_?motifPartHeight:3+2*variationButtonHeight*(motifVariationCount_/16);
}
int PatternEditor::motifKeyboardHeight() const {
    const auto available=getHeight()-motifRulerHeight-motifChordHeight-motifPartHeaderHeight()
                                      -motifSwitchHeight-motifCCHeight-motifControlsHeight-6;
    return std::clamp(available,1,170);
}
seq::Rect PatternEditor::motifTimelineBounds() const {
    const auto expandedHeight=collapsedMotif_?0:motifKeyboardHeight()+motifSwitchHeight+motifCCHeight;
    return {8,0,static_cast<float>(std::max(0,getWidth()-26)),
            static_cast<float>(motifRulerHeight+motifChordHeight+motifPartHeaderHeight()+expandedHeight)};
}
void PatternEditor::moveMotifScroll(double offset) {
    if(!motifRoll_)return;
    auto& scroll=motifScroll_;
    scroll.range=scroll.limits.constrainRange(scroll.range.movedToStartAt(scroll.limits.getStart()+offset));
    layoutMotifTimeline();
    repaintChrome();
}
void PatternEditor::zoomRoll(double factor){
    if(!motifRoll_){roll_.zoomBy(factor);return;}
    motifTicksPerPoint_=std::clamp(motifTicksPerPoint_/factor,0.75,24.0);
    layoutMotifTimeline();
    repaintChrome();
}
void PatternEditor::repaintChrome(){
    if(chrome_)chrome_->present(directView_);
}
void PatternEditor::layoutMotifTimeline(){
    const auto rows=motifTimelineBounds();
    const auto left=8;
    const auto width=std::max(0,getWidth()-26);
    const auto divider=left+PatternRoll::stylePianoWidth;
    const auto visibleWidth=std::max(1,width-PatternRoll::stylePianoWidth);
    const auto visibleTicks=visibleWidth*motifTicksPerPoint_;
    const auto& settings=view_.patterns[pattern].settings;
    const auto length=dm::stylePatternLength(settings.meter,settings.measures);
    motifScroll_.setBounds(left,getHeight()-16,width,16);
    motifScroll_.limits={static_cast<double>(motifFirstTick_),std::max(static_cast<double>(length),visibleTicks)};
    motifScroll_.range=motifScroll_.limits.constrainRange(
        juce::Range<double>::withStartAndLength(motifScroll_.getCurrentRangeStart(),visibleTicks));
    const auto partTop=static_cast<int>(rows.y)+motifRulerHeight+motifChordHeight;
    const auto first=static_cast<producer::music::Tick>(motifScroll_.getCurrentRangeStart());
    const auto remaining=std::clamp((length-first)/motifTicksPerPoint_,16.0,static_cast<double>(std::max(16,visibleWidth)));
    partDisclosure_.setBounds(divider+juce::roundToInt(remaining)-17,partTop+3,16,16);
    if(collapsedMotif_)return;
    const auto step=std::clamp((visibleWidth-56)/16,9,17);
    for(int i=0;i<motifVariationCount_;++i)
        styleVariations_[static_cast<std::size_t>(i)].setBounds(divider+7+step*(i%16),
            partTop+2+2*variationButtonHeight*(i/16),step,2*variationButtonHeight);
    styleVariationChoices_.setBounds(divider+9+step*16,partTop+2,24,2*variationButtonHeight);
    const auto rollTop=partTop+motifPartHeaderHeight();
    roll_.setBounds(left,rollTop,width,motifKeyboardHeight());
    roll_.followMotifTimeline(first,motifTicksPerPoint_,length);
    motifSwitchCaption_.setBounds(left,roll_.getBottom(),PatternRoll::stylePianoWidth,motifSwitchHeight);
    motifCCSummary_.setBounds(divider,roll_.getBottom()+motifSwitchHeight,visibleWidth,motifCCHeight);

    // Keep the authoring and audition controls reachable below the musical display.
    const auto toolsTop=getHeight()-motifControlsHeight;
    page_.setBounds(6,toolsTop,120,24);
    part_.setBounds(134,toolsTop,std::max(100,getWidth()-240),24);
    partProperties_.setBounds(getWidth()-100,toolsTop,94,24);
    const auto auditionY=toolsTop+28;
    audition_.setBounds(6,auditionY,88,24);stop_.setBounds(98,auditionY,58,24);
    previewVariation_.setBounds(162,auditionY,128,24);boundary_.setBounds(296,auditionY,138,24);
    previewBand_.setBounds(440,auditionY,std::max(100,getWidth()-446),24);
    const auto actionsY=toolsTop+56;
    unique_.setBounds(6,actionsY,140,24);noteProperties_.setBounds(152,actionsY,108,24);
    zoomOut_.setBounds(266,actionsY,75,24);zoomIn_.setBounds(347,actionsY,75,24);
    status_.setBounds(6,actionsY+26,getWidth()-12,22);
}
void PatternEditor::layout(){
    if(embeddedChoices_){
        embeddedChoices_->resize(localBounds());
        return;
    }
    if(motifRoll_){layoutMotifTimeline();repaintChrome();return;}
    const auto page=page_.getSelectedId();
    const bool piano=page==rollPage,choices=page==variationPage,styleRoll=piano&&stylePattern_;
    const int width=std::max(100,getWidth()-12);
    const auto pageWidth=embeddedTrack?176:120;
    const int partButtonWidth=partProperties_.isVisible()?100:0;
    page_.setBounds(6,4,pageWidth,24);part_.setBounds(pageWidth+14,4,std::max(100,getWidth()-pageWidth-20-partButtonWidth),24);
    partProperties_.setBounds(getWidth()-partButtonWidth,4,std::max(0,partButtonWidth-6),24);
    note_.setBounds(6,34,width,24);visibleVariation_.setBounds(6,34,170,24);
    const bool wrap=(getWidth()<512&&page==notePage)||(getWidth()<465&&choices)||(getWidth()<445&&piano);
    const int y=getHeight()-(wrap?58:30);
    const bool bandOnAuditionRow=styleRoll&&getWidth()>=540;
    const int auditionY=styleRoll?std::max(115,y-(bandOnAuditionRow?56:85)):63;
    audition_.setBounds(6,auditionY,embeddedTrack?106:88,24);stop_.setBounds(embeddedTrack?118:98,auditionY,embeddedTrack?103:58,24);previewVariation_.setBounds(162,auditionY,128,24);
    boundary_.setBounds(296,auditionY,138,24);loop_.setBounds(296,auditionY,98,24);
    previewBand_.setBounds(bandOnAuditionRow?396:6,bandOnAuditionRow?auditionY:auditionY+29,
        std::max(100,getWidth()-(bandOnAuditionRow?402:12)),24);
    int top=previewBand_.isVisible()?122:93;
    if(membershipLabel_.isVisible()){
        membershipLabel_.setBounds(6,top,130,20);top+=22;
        constexpr int buttonWidth=44,buttonHeight=22;
        const auto perRow=std::max(1,std::min(32,width/buttonWidth));
        for(std::size_t i=0;i<membership_.size();++i)
            membership_[i].setBounds(6+static_cast<int>(i)%perRow*buttonWidth,
                top+static_cast<int>(i)/perRow*buttonHeight,buttonWidth,buttonHeight);
        top+=(31/perRow+1)*buttonHeight+4;
    }
    if(resetVariation_.isVisible()){
        resetVariation_.setBounds(6,top,width,24);
        top+=28;
    }
    enablePlay_.setBounds(6,top,width,24);notifications_.setBounds(6,top+27,width,24);
    const int formWidth=std::max(100,getWidth()-16);
    const int formExtent=choices?46:std::max(20,y-top-28);
    const int formHeight=choices?45:page==2&&!embeddedTrack?336:264;
    form_.setVisible(!piano&&page!=flagsPage);
    form_.setBounds({0,static_cast<float>(top),static_cast<float>(getWidth()),static_cast<float>(formExtent)},formWidth,formHeight);
    if(styleRoll){
        const int left=6+PatternRoll::stylePianoWidth;
        const int step=std::clamp((getWidth()-left-48)/16,9,17);
        for(std::size_t i=0;i<styleVariations_.size();++i)
            styleVariations_[i].setBounds(left+step*static_cast<int>(i%16),34+15*static_cast<int>(i/16),step,15);
        styleVariationChoices_.setBounds(left+step*16+2,34,24,30);
        partDisclosure_.setBounds(std::min(left+370,getWidth()-22),34,16,16);
        roll_.setBounds(6,65,width,std::clamp(auditionY-69,20,205));
    }else roll_.setBounds(6,top,width,std::max(20,y-top-26));
    variationTable_->setBounds(6,top+48,width,std::max(20,y-top-51));
    status_.setBounds(6,y-25,getWidth()-12,24);
    apply_.setBounds(6,y,70,24);unique_.setBounds(82,y,140,24);
    const auto noteX=wrap?6:228,noteY=wrap?y+28:y;
    addNote_.setBounds(noteX,noteY,85,24);cloneNote_.setBounds(noteX+91,noteY,90,24);deleteNote_.setBounds(noteX+187,noteY,90,24);
    motifProperties_.setBounds(6,y,88,24);assignBand_.setBounds(100,y,110,24);editBand_.setBounds(216,y,140,24);
    if(piano)unique_.setBounds(6,y,140,24);
    noteProperties_.setBounds(152,y,108,24);
    zoomOut_.setBounds(wrap?6:266,wrap?y+28:y,75,24);zoomIn_.setBounds(wrap?87:347,wrap?y+28:y,75,24);
    allowAll_.setBounds(82,y,80,24);disableVariation_.setBounds(168,y,76,24);
    convertChoices_.setBounds(wrap?6:250,wrap?y+28:y,145,24);
    repaintChrome();
}
