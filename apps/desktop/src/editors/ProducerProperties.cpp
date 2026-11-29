#include "ProducerProperties.h"
#include "../appearance/HelpWindow.h"
#include "../appearance/IconAssets.h"
#include "BandInstruments.h"
#include "ChordMapEditor.h"
#include "DlsEditor.h"
#include "FilePropertyDetails.h"
#include "NoteColourDialog.h"
#include "WaveEditor.h"
#include "SegmentCreation.h"
#include "StyleEditor.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <producer/formats/audio_path.h>
#include <producer/formats/chord_map.h>
#include <producer/formats/container.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/script.h>
#include <producer/formats/tool_graph.h>
#include <producer/formats/style.h>
#include <producer/formats/wave_edit.h>
#include <producer/music/variation.h>
#include <bit>
#include <bitset>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <tuple>

namespace dm=producer::formats::directmusic;
namespace music=producer::music;
using Tick=music::Tick;
namespace {
constexpr int motifPage=19;
constexpr int styleSeedPage=22;
constexpr int chordMapPage=23,trackFlagsPage=24,paramObjectPage=25;
constexpr int containerPage=26,objectInfoPage=27,toolGraphPage=28,scriptPage=29;
constexpr int sequencePartPage=30;
bool hasTimingTrackFlags(std::uint32_t type) noexcept {
    return type==dm::sequenceTrackClass||type==dm::tempoTrackClass||
        type==dm::bandTrackClass||type==dm::meterTrackClass;
}
constexpr int bandEventPage=31;
constexpr int pchannelPage=32,bandDetailsPage=33;
constexpr int dlsRegionPage=34,dlsSamplePage=35;
constexpr int dlsWavePage=36,dlsWaveInfoPage=37,dlsWaveCompressionPage=38;
constexpr int patternTrackPatternPage=39,patternTrackPartPage=40;
constexpr int chordInversionPage=41;
constexpr auto signpostChordPropertiesTitle="Signpost Chord Scale/Inversion Properties";
bool transposeMapSignpost(music::Harmony& harmony,int semitones) {
    if(harmony.subChords.empty()||!std::ranges::all_of(harmony.subChords,[semitones](const auto& sub){
        const auto root=sub.root+semitones;
        return sub.root<=23&&sub.scaleRoot<=23&&root>=0&&root<=23;
    }))return false;
    for(auto& sub:harmony.subChords){
        sub.root=static_cast<std::uint8_t>(sub.root+semitones);
        auto scaleRoot=sub.scaleRoot+semitones;
        if(scaleRoot<0)scaleRoot+=12;
        else if(scaleRoot>23)scaleRoot-=12;
        sub.scaleRoot=static_cast<std::uint8_t>(scaleRoot);
    }
    return true;
}
constexpr int patternCurveVariationsPage=42;
constexpr int patternSwitchPage=43;
constexpr int patternNotePage=44,patternNoteVariationsPage=45;
constexpr int chordKeyPage=46;
constexpr int signpostAuditionPage=47;
constexpr int groovePage=9,lyricPage=11;
const auto segmentPageColour = ProducerPropertyTabLook::pageColour();
constexpr std::array cutOffFlags{dm::triggerNoInvalidate, dm::triggerInvalidatePrimary, std::uint32_t{0}};
Tick integer(const juce::String& input,Tick low,Tick high) {
    const auto text=input.trim().toStdString();std::size_t used=0;Tick value=0;
    try{value=std::stoll(text,&used,10);}catch(...){throw std::runtime_error("Enter a whole number");}
    if(used!=text.size()||value<low||value>high)throw std::runtime_error("Value is outside the allowed range");return value;
}
music::MeterMap patternNoteMeter(dm::StyleMeter meter) {
    return music::MeterMap({{0,static_cast<std::uint8_t>(meter.beats),
        static_cast<std::uint8_t>(meter.denominator),static_cast<std::uint16_t>(meter.grids)}});
}
Tick clampGridPosition(const music::MeterMap& map,const std::array<Tick,4>& values,Tick last) {
    const auto bar=std::clamp<Tick>(values[0],1,map.gridPosition(last).measure);
    const auto barStart=map.gridTime({bar,1,1,0});
    const auto barLast=std::min(last,map.boundaryAtOrAfter(barStart+1,music::Pulse::measure)-1);
    const auto beat=static_cast<int>(std::clamp<Tick>(values[1],1,map.gridPosition(barLast).beat));
    const auto beatStart=map.gridTime({bar,beat,1,0});
    const auto beatLast=std::min(barLast,map.boundaryAtOrAfter(beatStart+1,music::Pulse::beat)-1);
    const auto grid=static_cast<int>(std::clamp<Tick>(values[2],1,map.gridPosition(beatLast).grid));
    const auto gridStart=map.gridTime({bar,beat,grid,0});
    const auto gridLast=std::min(beatLast,map.boundaryAtOrAfter(gridStart+1,music::Pulse::grid)-1);
    return gridStart+std::clamp<Tick>(values[3],0,gridLast-gridStart);
}
music::GridPosition displayedSegmentStart(const dm::SegmentView& segment,const music::MeterMap& map) {
    const auto position=map.gridPosition(segment.start);
    if(segment.referenceLength||segment.length<=0||segment.start<segment.length)return position;
    return map.gridPosition(clampGridPosition(map,{position.measure,position.beat,position.grid,position.tick},segment.length-1));
}
double decimal(const juce::String& input,double low,double high) {
    const auto text=input.trim().toStdString();std::size_t used=0;double value=0;
    try{value=std::stod(text,&used);}catch(...){throw std::runtime_error("Enter a number");}
    if(used!=text.size()||!std::isfinite(value)||value<low||value>high)throw std::runtime_error("Value is outside the allowed range");return value;
}
juce::String position(const music::MeterMap& map,Tick tick) {const auto p=map.position(tick);return juce::String(static_cast<juce::int64>(p.measure))+":"+juce::String(p.beat)+":"+juce::String(static_cast<juce::int64>(p.tick));}
music::MusicalPosition bandStartPosition(const music::MeterMap& map,Tick physical) {
    if(physical<0)return {1,1,physical};
    // A preroll tick is displayed relative to the beat it leads into.
    auto next=map.position(physical+1);
    if(next.tick==0){next.tick=-1;return next;}
    return map.position(physical);
}
Tick parsePosition(const music::MeterMap& map,const juce::String& text) {
    if(!text.containsChar(':'))return integer(text,INT32_MIN-32768LL,INT32_MAX+32767LL);
    const auto tokens=juce::StringArray::fromTokens(text,":","");if(tokens.size()!=3)throw std::runtime_error("Use measure:beat:tick");
    return map.time({integer(tokens[0],-100000000,100000000),static_cast<int>(integer(tokens[1],1,255)),integer(tokens[2],0,3071)});
}
juce::String gridPosition(const music::MeterMap& map,Tick tick) {
    const auto p=map.gridPosition(tick);
    return juce::String(static_cast<juce::int64>(p.measure))+":"+juce::String(p.beat)+":"+juce::String(p.grid)+":"+juce::String(p.tick);
}
Tick parseGridPosition(const music::MeterMap& map,const juce::String& text) {
    const auto tokens=juce::StringArray::fromTokens(text,":","");
    if(tokens.size()!=4)return parsePosition(map,text);
    return map.gridTime({integer(tokens[0],-100000000,100000000),static_cast<int>(integer(tokens[1],1,255)),
        static_cast<int>(integer(tokens[2],1,3072)),0})+integer(tokens[3],-3071,3071);
}
juce::String groups(std::uint32_t mask) {
    if(mask==UINT32_MAX)return "All";juce::StringArray values;for(int i=0;i<32;++i)if(mask&(std::uint32_t(1)<<i))values.add(juce::String(i+1));return values.joinIntoString(", ");
}
std::uint32_t parseGroups(const juce::String& text) {
    if(text.trim().equalsIgnoreCase("All"))return UINT32_MAX;
    const auto tokens=juce::StringArray::fromTokens(text,",","");std::uint32_t value=0;
    for(const auto& token:tokens)value|=std::uint32_t(1)<<(integer(token,1,32)-1);if(!value)throw std::runtime_error("Choose at least one track group");return value;
}
std::uint32_t pattern(const juce::String& input,std::uint32_t limit) {
    auto value=input.trim();
    if(value.startsWithIgnoreCase("0x"))value=value.substring(2);
    if(value.isEmpty()||value.length()>8||!value.containsOnly("0123456789abcdefABCDEF"))
        throw std::runtime_error("Enter a hexadecimal pattern");
    const auto result=static_cast<std::uint32_t>(value.getHexValue64());
    if(result>limit)throw std::runtime_error("Pattern is outside the allowed range");
    return result;
}
using Choices=std::vector<std::pair<juce::String,juce::String>>;
bool canReverseParameterTime(music::ParameterShape shape) noexcept {
    return shape==music::ParameterShape::linear||shape==music::ParameterShape::sine;
}
juce::String guidText(const producer::formats::Guid& id) {
    const auto part=[&](std::size_t offset,std::size_t length,bool reverse=false) {
        juce::String result;
        for(std::size_t i=0;i<length;++i)
            result+=juce::String::toHexString(id[offset+(reverse?length-i-1:i)]).paddedLeft('0',2);
        return result.toUpperCase();
    };
    return "{"+part(0,4,true)+"-"+part(4,2,true)+"-"+part(6,2,true)+"-"+part(8,2)+"-"+part(10,6)+"}";
}
}
class ProducerProperties::Tabs final : public juce::TabbedButtonBar {
public:
    Tabs() : TabbedButtonBar(juce::TabbedButtonBar::TabsAtTop) { setLookAndFeel(&look); }
    ~Tabs() override { setLookAndFeel(nullptr); }

    void setSegmentStyle(bool enabled) { setStyle(enabled ? Style::segment : Style::general); }
    void setMotifStyle() { setStyle(Style::motif); }
    bool usesSegmentStyle() const { return style == Style::segment; }
    bool usesArrowNavigation() const { return style != Style::general; }
    std::function<void(int, bool)> onChange;

    void currentTabChanged(int index, const juce::String&) override {
        if (usesArrowNavigation()) {
            for (int i = 0; i < getNumTabs(); ++i)
                getTabButton(i)->setWantsKeyboardFocus(i == index);
        }
        if (onChange) onChange(index, movingByArrow);
    }

    juce::TabBarButton* createTabButton(const juce::String& name,int index) override {
        const auto caption=TRANS(name);
        if (usesArrowNavigation()) return new Heading(caption, *this);
        auto* button=TabbedButtonBar::createTabButton(caption,index);
        button->setWantsKeyboardFocus(true);
        return button;
    }

private:
    void visibilityChanged() override {
        if (auto* parent = getParentComponent()) parent->repaint();
    }

    enum class Style { general, segment, motif };
    void setStyle(Style next) {
        if (style == next) return;
        style = next;
        look.setStyle(style);
        setTitle(style == Style::motif ? TRANS("Motif Properties tabs")
                                      : usesSegmentStyle() ? TRANS("Segment Properties tabs") : juce::String{});
        setFocusContainerType(usesArrowNavigation() ? FocusContainerType::focusContainer
                                                    : FocusContainerType::keyboardFocusContainer);
        resized();
        repaint();
        if (auto* parent = getParentComponent()) parent->repaint();
    }
    class Heading final : public juce::TabBarButton {
    public:
        Heading(const juce::String& name, Tabs& bar) : TabBarButton(name, bar), tabs(bar) {}

    private:
        bool keyPressed(const juce::KeyPress& key) override {
            if (key.getModifiers().isAnyModifierKeyDown()
                || (!key.isKeyCode(juce::KeyPress::leftKey) && !key.isKeyCode(juce::KeyPress::rightKey)))
                return TabBarButton::keyPressed(key);

            const int offset = key.isKeyCode(juce::KeyPress::leftKey) ? -1 : 1;
            const int next = getIndex() + offset;
            if (next >= 0 && next < tabs.getNumTabs()) {
                const juce::ScopedValueSetter guard(tabs.movingByArrow, true);
                tabs.setCurrentTabIndex(next);
            }
            return true;
        }

        Tabs& tabs;
    };

    class PropertyTabLook final : public ProducerPropertyTabLook {
    public:
        void setStyle(Style style) {
            style_ = style;
            captionInset = style_ == Style::motif ? 7 : 6;
        }

    private:
        int getTabButtonBestWidth(juce::TabBarButton& button, int depth) override {
            const auto& caption = button.getButtonText();
            if (style_ == Style::general || producerJapaneseTextHeight(caption, 12.0f, 11.0f) == 11.0f)
                return ProducerPropertyTabLook::getTabButtonBestWidth(button, depth);
            if (style_ == Style::motif) {
                constexpr std::array widths{51,46,63};
                return widths.at(static_cast<std::size_t>(button.getIndex()));
            }
            if(button.getButtonText()=="Time Signature")return 92;
            if(button.getButtonText()=="Sequence")return 66;
            if(button.getButtonText()=="Chordmap")return 68;
            if(button.getButtonText()=="Audiopath")return 69;
            if(button.getButtonText()=="Signpost Group")return 96;
            if(button.getButtonText()=="Chord/Scale")return 76;
            if(button.getButtonText()=="Chord Inversion")return 96;
            if(button.getButtonText()=="Connection Properties")return 134;
            if(button.getButtonText()=="Track Group Assignment")return 140;
            if(button.getButtonText()=="Audition Settings")return 104;
            if(button.getButtonText()=="Seed Variations")return 94;
            if(button.getButtonText()=="PChannel")return 64;
            if(button.getButtonText()=="Region")return 54;
            if(button.getButtonText()=="Variations")return 64;
            if(button.getButtonText()=="Variations/Flags")return 100;
            if(button.getButtonText()=="Marker(s)")return 70;
            if(button.getButtonText()=="Marker/Enter Switch Point")return 153;
            if(button.getButtonText()=="Sample/Playback")return 110;
            if(button.getButtonText()=="Compression/Streaming")return 148;
            if(button.getButtonText()=="Part"||button.getButtonText()=="Flags"||
               button.getButtonText()=="Band"||button.getButtonText()=="Key")return 48;
            constexpr std::array widths{58, 48, 48, 64};
            const int index = button.getIndex();
            return index >= 0 && index < static_cast<int>(widths.size())
                ? widths[static_cast<std::size_t>(index)] : ProducerPropertyTabLook::getTabButtonBestWidth(button, depth);
        }

        Style style_ = Style::general;
    };

    PropertyTabLook look;
    Style style = Style::general;
    bool movingByArrow = false;
};

namespace {
struct BoundaryMode {
    std::uint32_t flags;
    const char* name;
};
constexpr BoundaryMode boundaryModes[]{
    {0, "Immediate"}, {dm::triggerGrid, "Grid"}, {dm::triggerBeat, "Beat"}, {dm::triggerBar, "Barline"},
    {dm::triggerAlign | dm::triggerBeat, "Align to Beat"},
    {dm::triggerAlign | dm::triggerBar, "Align to Barline"},
    {dm::triggerAlign | dm::triggerSegmentEnd, "Align to Segment"},
    {dm::triggerSegmentEnd, "End of Segment"}, {dm::triggerQueue, "End of Segment Queue"}
};
constexpr std::array alignOptions{dm::triggerValidTick, dm::triggerValidGrid, dm::triggerValidBeat, dm::triggerValidBar};
const juce::String alignExplanation = "If no enter switchpoints\n(destination), switch:";

void drawBoundaryGroupFrame(juce::Graphics& output, juce::Rectangle<int> area, const juce::String& title) {
    const juce::Font font(juce::FontOptions(11.0f));
    const int captionWidth = juce::GlyphArrangement::getStringWidthInt(font, title);
    const juce::Rectangle<int> caption{area.getX() + 7, area.getY(), captionWidth + 5, 12};
    desktop::paintClassicControl(output, area.getUnion(caption), "Boundary property group frames", [&](juce::Graphics& g) {
        const auto border = area.withTrimmedTop(6);
        g.setColour(juce::Colours::white);
        g.drawRect(border.withTrimmedLeft(1).withTrimmedTop(1));
        g.setColour(juce::Colour(0xffa0a0a0));
        g.drawRect(border.withTrimmedRight(1).withTrimmedBottom(1));
        g.setColour(segmentPageColour);
        g.fillRect(caption);
        g.setColour(juce::Colours::black);
        g.setFont(font);
        g.drawText(title, area.getX() + 9, area.getY(), captionWidth + 2, 12, juce::Justification::centredLeft);
    });
}

}

class ProducerProperties::BoundaryRadioGroup final : public juce::Component {
public:
    BoundaryRadioGroup(const juce::String& title, bool framed, std::initializer_list<const char*> labels,
                       const juce::String& explanation = {})
        : explanation_(TRANS(explanation)), framed_(framed), compact_(explanation.isNotEmpty()) {
        setTitle(TRANS(title));
        for (const auto* label : labels) {
            const int index = choices_.size();
            auto* choice = choices_.add(std::make_unique<Choice>(TRANS(label)));
            choice->setClickingTogglesState(false);
            choice->setRadioGroupId(1, juce::dontSendNotification);
            choice->onClick = [this, index] { select(index); };
            choice->onArrow = [this, index](int step) {
                select((index + step + choices_.size()) % choices_.size());
            };
            addAndMakeVisible(*choice);
        }
    }

    void showSelection(std::optional<int> index) {
        showSelection(index, index.has_value());
    }

    void showSelection(std::optional<int> index, bool enabled) {
        setEnabled(enabled);
        auto* selected = choices_[index.value_or(-1)];
        auto* focusable = selected ? selected : choices_[0];
        for (auto* choice : choices_) {
            choice->setToggleState(choice == selected, juce::dontSendNotification);
            choice->setWantsKeyboardFocus(enabled && choice == focusable);
        }
        if (enabled && hasKeyboardFocus(true) && !focusable->hasKeyboardFocus(false))
            focusable->grabKeyboardFocus();
    }

    void setExplanation(const juce::String& text) {
        if (explanation_ == text) return;
        explanation_ = text;
        repaint();
    }

    int heightForWidth(int width) const {
        int height = startY() + (framed_ ? 3 : 2);
        for (auto* choice : choices_) height += choice->heightForWidth(choiceWidth(width), compact_ ? 13 : 16);
        return height;
    }

    std::function<void(int)> onChange;
    std::function<void(juce::Rectangle<int>)> onFocus;

private:
    class Choice final : public juce::ToggleButton {
    public:
        explicit Choice(const juce::String& name) : ToggleButton(name) { setTitle(name); }
        std::function<void(int)> onArrow;
        int heightForWidth(int width, int singleLine) const {
            return labelWidth() <= width - 19 ? singleLine : 28;
        }

    private:
        class Accessibility final : public juce::AccessibilityHandler {
        public:
            explicit Accessibility(Choice& choice)
                : AccessibilityHandler(choice, juce::AccessibilityRole::radioButton, actions(choice)), choice_(choice) {}

            juce::AccessibleState getCurrentState() const override {
                const auto state = AccessibilityHandler::getCurrentState().withCheckable();
                return choice_.getToggleState() ? state.withChecked() : state;
            }

        private:
            static juce::AccessibilityActions actions(Choice& choice) {
                const auto activate = [&choice]{ if (choice.isEnabled()) choice.triggerClick(); };
                return juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, activate)
                    .addAction(juce::AccessibilityActionType::toggle, activate);
            }
            Choice& choice_;
        };

        std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override {
            return std::make_unique<Accessibility>(*this);
        }

        const juce::Font font{juce::FontOptions(11.0f)};
        int labelWidth() const { return juce::GlyphArrangement::getStringWidthInt(font, getButtonText()); }

        void paintButton(juce::Graphics& output, bool, bool down) override {
            const auto bounds = getLocalBounds();
            desktop::paintClassicControl(output, bounds, "Boundary property radio buttons", [&](juce::Graphics& g) {
                const juce::Rectangle<float> circle(2.0f, bounds.getHeight() == 13 ? 1.0f : 2.5f, 11.0f, 11.0f);
                drawProducerRadioIndicator(g, circle, isEnabled(), getToggleState(), down);
                g.setColour(isEnabled() ? juce::Colours::black : juce::Colours::grey);

                const auto label = bounds.withTrimmedLeft(17).withTrimmedRight(2);
                g.setFont(font);
                g.drawFittedText(getButtonText(), label, juce::Justification::centredLeft, bounds.getHeight() > 16 ? 2 : 1, 1.0f);
                if (hasKeyboardFocus(false))
                    drawProducerFocusDots(g, label.withWidth(std::min(label.getWidth(), labelWidth())).expanded(1, -1));
            });
        }

        bool keyPressed(const juce::KeyPress& key) override {
            if (!key.getModifiers().isAnyModifierKeyDown()) {
                const int code = key.getKeyCode();
                if (code == juce::KeyPress::upKey || code == juce::KeyPress::leftKey) {
                    onArrow(-1);
                    return true;
                }
                if (code == juce::KeyPress::downKey || code == juce::KeyPress::rightKey) {
                    onArrow(1);
                    return true;
                }
                if (code == juce::KeyPress::spaceKey) {
                    triggerClick();
                    return true;
                }
            }
            return ToggleButton::keyPressed(key);
        }
    };

    void select(int index) {
        if (!isEnabled()) return;
        auto* choice = choices_[index];
        if (!choice->getToggleState() && onChange) onChange(index);
        if (choice->getToggleState() && choice->isShowing()) choice->grabKeyboardFocus();
    }

    void focusOfChildComponentChanged(FocusChangeType) override {
        if (hasKeyboardFocus(true) && onFocus) onFocus(getBounds());
    }

    void enablementChanged() override { repaint(); }

    int choiceWidth(int width) const { return std::max(0, width - (framed_ ? 24 : 2)); }
    int startY() const { return compact_ ? 38 : framed_ ? 11 : 0; }

    void resized() override {
        const int width = choiceWidth(getWidth());
        int y = startY();
        for (auto* choice : choices_) {
            const int height = choice->heightForWidth(width, compact_ ? 13 : 16);
            choice->setBounds(framed_ ? 20 : 0, y, width, height);
            y += height;
        }
    }

    void paint(juce::Graphics& g) override {
        if (!framed_) return;
        drawBoundaryGroupFrame(g, getLocalBounds(), getTitle());
        if (compact_) {
            g.setColour(isEnabled() ? juce::Colours::black : juce::Colours::grey);
            g.setFont(juce::FontOptions(11.0f));
            g.drawFittedText(explanation_, getLocalBounds().reduced(10, 0).withY(12).withHeight(25),
                             juce::Justification::centredLeft, 2);
        }
    }

    juce::OwnedArray<Choice> choices_;
    juce::String explanation_;
    const bool framed_, compact_;
};

class ProducerProperties::BoundarySettingsPanel final : public juce::Component {
public:
    BoundarySettingsPanel() {
        setTitle(TRANS("Performance Boundary settings"));
        name_.setFont(juce::FontOptions(11.0f));
        name_.setBorderSize(juce::BorderSize<int>(0, 1, 0, 1));
        combo_.setTitle(TRANS("Performance Boundary"));
        for (int i = 0; const auto& mode : boundaryModes) combo_.addItem(TRANS(mode.name), ++i);
        marker_.setExplicitFocusOrder(1);
        combo_.setExplicitFocusOrder(2);
        align_.setExplicitFocusOrder(3);
        useDefault_.setEnabled(false);
        for (auto* child : std::initializer_list<juce::Component*>{&name_, &marker_, &useDefault_, &combo_, &align_})
            addAndMakeVisible(*child);
        marker_.onClick = [this]{
            marker_.grabKeyboardFocus();
            onChange("boundary.marker", marker_.getToggleState() ? 1 : 0);
        };
        combo_.onChange = [this]{
            if (const int index = combo_.getSelectedItemIndex(); index >= 0)
                onChange("boundary.mode", boundaryModes[index].flags);
        };
        align_.onChange = [this](int index) {
            onChange("boundary.validStart", alignOptions[static_cast<std::size_t>(index)]);
        };
    }

    static constexpr int height = 110;
    std::function<void(const char*, std::uint32_t)> onChange;
    std::function<void(juce::Rectangle<int>)> onFocus;

    void update(const juce::String& name, std::uint32_t flags, bool editable) {
        name_.setText(name, juce::dontSendNotification);
        const auto mode = flags & (dm::segmentBoundaryMask | dm::triggerAlign | dm::unsupportedSegmentBoundaryMask);
        const auto entry = std::find_if(std::begin(boundaryModes), std::end(boundaryModes),
                                        [mode](const auto& option){ return option.flags == mode; });
        if (entry == std::end(boundaryModes))
            combo_.setText("Preserved: " + juce::String(mode), juce::dontSendNotification);
        else
            combo_.setSelectedId(static_cast<int>(entry - std::begin(boundaryModes)) + 1, juce::dontSendNotification);
        combo_.setEnabled(editable);
        const bool aligned = (flags & dm::triggerAlign) != 0;
        marker_.setEnabled(editable && !aligned && !(mode & dm::triggerQueue));
        marker_.setToggleState((flags & dm::triggerMarker) != 0, juce::dontSendNotification);
        useDefault_.setToggleState((flags & dm::triggerDefault) != 0, juce::dontSendNotification);
        const auto valid = flags & dm::validStartMask;
        const auto selected = std::find(alignOptions.begin(), alignOptions.end(), valid);
        const auto selection = aligned && selected != alignOptions.end()
            ? std::optional(static_cast<int>(selected - alignOptions.begin())) : std::nullopt;
        align_.setExplanation(aligned && valid == 0 ? "By Boundary (saved)" : alignExplanation);
        align_.showSelection(selection, editable && aligned && (valid == 0 || selection.has_value()));
    }

    bool focusFirst() {
        if (marker_.isEnabled()) marker_.grabKeyboardFocus();
        else if (combo_.isEnabled()) combo_.grabKeyboardFocus();
        return hasKeyboardFocus(true);
    }

    void dismissPopup() { combo_.hidePopup(); }

private:
    int leftWidth() const { return std::min(191, getWidth() / 2 + 16); }
    void resized() override {
        const int left = leftWidth();
        name_.setBounds(0, 0, getWidth(), 16);
        marker_.setBounds(9, 32, left - 15, 18);
        useDefault_.setBounds(9, 64, left - 15, 18);
        combo_.setBounds(13, 86, left - 25, 16);
        align_.setBounds(left + 7, 14, getWidth() - left - 7, height - 14);
    }
    void paint(juce::Graphics& g) override {
        drawBoundaryGroupFrame(g, {0, 14, leftWidth(), height - 14}, TRANS("Performance Boundary"));
    }
    void focusOfChildComponentChanged(FocusChangeType) override {
        if (hasKeyboardFocus(true) && onFocus) onFocus(getBounds());
    }
    void visibilityChanged() override {
        if (!isVisible()) dismissPopup();
    }

    ProducerClassicComboBox combo_;
    juce::Label name_;
    ProducerCheckBox marker_{TRANS("Start at next marker")}, useDefault_{TRANS("Use Segment's Default")};
    BoundaryRadioGroup align_{"Align Options", true,
        {"at any Time", "on any Grid", "on any Beat", "on any Barline"}, alignExplanation};
};

class ProducerProperties::Row final : public juce::Component {
public:
    class Text final : public juce::TextEditor {
    public:
        std::function<void(int)> step;
        bool insetFrame = false;
    private:
        void paintOverChildren(juce::Graphics& g) override {
            if(insetFrame)drawProducerInsetTextFrame(g,getLocalBounds(),isEnabled());
        }

        bool keyPressed(const juce::KeyPress& key) override {
            if(step&&(key.isKeyCode(juce::KeyPress::upKey)||key.isKeyCode(juce::KeyPress::downKey))){
                step(key.isKeyCode(juce::KeyPress::upKey)?1:-1);
                return true;
            }
            if(isMultiLine()&&key.isKeyCode(juce::KeyPress::returnKey)&&key.getModifiers().isCommandDown()){
                if(onReturnKey)onReturnKey();
                return true;
            }
            return TextEditor::keyPressed(key);
        }
    };
    Row(){
        addAndMakeVisible(label);addAndMakeVisible(text);addAndMakeVisible(choice);addChildComponent(check);
        useReskiaTextEditor(text);
        for(auto* button:{&up,&down}){
            addChildComponent(button);button->setWantsKeyboardFocus(false);button->setMouseClickGrabsKeyboardFocus(false);
        }
        up.onClick=[this]{if(text.step)text.step(1);};down.onClick=[this]{if(text.step)text.step(-1);};
        label.setFont(juce::FontOptions(12));text.setFont(juce::FontOptions(12));
        text.setColour(juce::TextEditor::textColourId,juce::Colours::black);text.setSelectAllWhenFocused(true);
    }
    juce::Label label;Text text;juce::ComboBox choice;juce::ToggleButton check;std::string field;Choices options;
    ProducerSpinButton up{true},down{false};
    const juce::BorderSize<int> defaultLabelBorder=label.getBorderSize();
    const int defaultIndent=text.getLeftIndent(),defaultTopIndent=text.getTopIndent();
    std::function<void(const std::string&,const juce::String&)> commit;
    bool tempoField() const { return field.starts_with("tempo."); }
    bool timingField() const { return tempoField()||field.starts_with("meter."); }
    bool markerField() const {return field.starts_with("marker.");}
    void configure(std::string id,const juce::String& title,const juce::String& value,Choices choices,bool enabled,bool preserveFocusedText) {
        const bool preserve=preserveFocusedText&&id==field&&choices.empty()&&text.hasKeyboardFocus(true);
        field=std::move(id);options=std::move(choices);
        const bool timing=timingField(),marker=markerField(),classic=timing||marker;
        const auto caption=TRANS(title);
        label.setText(field=="tempo.bpm"||marker?caption+TRANS(":"):caption,juce::dontSendNotification);
        label.setBorderSize(marker?juce::BorderSize<int>{}:defaultLabelBorder);
        text.setMultiLine(field=="info.UCMT",true);
        text.setReturnKeyStartsNewLine(field=="info.UCMT");
        text.setTooltip(field=="info.UCMT"?"Command-Return commits. Escape restores.":juce::String{});
        const bool checkbox=field=="curve.resetEnabled";
        const bool hasSpin=tempoField()||field=="meter.measure"||(marker&&field!="marker.kind");
        const bool spin=enabled&&hasSpin;
        const bool unavailableNote=!enabled&&field.starts_with("note.");
        text.setEnabled((!classic&&!unavailableNote)||enabled);
        text.insetFrame=classic;
        label.setFont(juce::FontOptions(classic?10.5f:12.0f));
        text.setFont(juce::FontOptions(classic?10.5f:12.0f));
        text.setIndents(classic?3:defaultIndent,classic?1:defaultTopIndent);
        text.setColour(juce::TextEditor::textColourId,timing&&!text.isEnabled()?juce::Colour(0xff666666):juce::Colours::black);
        if(unavailableNote||(classic&&!enabled)||(timing&&value=="None"))text.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xffe9e9e9));
        else text.removeColour(juce::TextEditor::backgroundColourId);
        text.setInputRestrictions(spin?10:0,spin&&field!="tempo.bpm"?"0123456789":juce::String{});
        up.setTitle("Increase "+title);down.setTitle("Decrease "+title);
        up.setVisible(hasSpin);down.setVisible(hasSpin);
        up.setEnabled(spin);down.setEnabled(spin);
        text.step=spin?std::function<void(int)>([this,value](int delta){
            if(!commit)return;
            const auto id=field;
            if(id=="tempo.bpm"){
                commit(id,juce::String(std::clamp(std::trunc(value.getDoubleValue())+delta,1.0,1000.0),2));
            }else{
                const auto low=id=="tempo.tick"||id=="marker.tick"?0:1;
                commit(id,juce::String(std::clamp<juce::int64>(text.getText().getLargeIntValue()+delta,low,INT32_MAX)));
            }
        }):nullptr;
        label.setVisible(!checkbox&&!field.starts_with("info.version")&&field!="chord.name");
        text.setVisible(!checkbox&&options.empty());choice.setVisible(!checkbox&&!options.empty());text.setReadOnly(!enabled);
        check.setVisible(checkbox);
        if(checkbox){
            check.setButtonText(caption);check.setTitle(caption);check.setEnabled(enabled);
            check.setToggleState(value=="1",juce::dontSendNotification);
            check.onClick=[this]{const auto id=field;if(commit)commit(id,check.getToggleState()?"1":"0");};
        }
        if(!preserve)text.setText(classic&&!enabled&&value=="None"?TRANS("None"):value,juce::dontSendNotification);
        text.setTextToShowWhenEmpty({},juce::Colours::grey);
        text.onReturnKey=[this,value]{
            const auto id=field;
            const auto input=text.getText();
            if(commit&&(id!="tempo.bpm"||input!=value))commit(id,input);
        };
        const bool commitTextOnFocusChange=field=="name"||field=="info.USBJ";
        text.onFocusLost=(classic||commitTextOnFocusChange)&&enabled?std::function<void()>([this,value]{
            const auto id=field;const auto input=text.getText();
            if(commit&&input!=value)commit(id,input);
        }):nullptr;
        text.onEscapeKey=commitTextOnFocusChange||classic?std::function<void()>([this,value]{text.setText(value,false);}):nullptr;
        choice.clear(juce::dontSendNotification);int selected=0;
        for(std::size_t i=0;i<options.size();++i){choice.addItem(TRANS(options[i].second),static_cast<int>(i)+1);if(options[i].first==value)selected=static_cast<int>(i)+1;}
        if(!options.empty()&&!selected){options.push_back({value,TRANS("Preserved: ")+value});choice.addItem(options.back().second,static_cast<int>(options.size()));selected=static_cast<int>(options.size());}
        choice.setSelectedId(selected,juce::dontSendNotification);choice.setEnabled(enabled);
        choice.onChange=[this]{const auto i=choice.getSelectedId()-1;if(i>=0&&i<static_cast<int>(options.size())&&commit){const auto id=field;const auto value=options[static_cast<std::size_t>(i)].first;commit(id,value);}};
        text.setTitle(caption);choice.setTitle(caption);setTitle(caption);
    }
    void resized() override {
        if(field=="chord.name"){
            text.setBounds(getLocalBounds());
            return;
        }
        if(timingField()||markerField()){
            const int x=markerField()?52:tempoField()?47:96;
            const int textWidth=field=="marker.kind"?224:field=="tempo.bpm"?52:42;
            label.setBounds(0,0,x-1,16);
            text.setBounds(x,0,textWidth,16);
            up.setBounds(x+textWidth,0,16,8);
            down.setBounds(x+textWidth,8,16,8);
            return;
        }
        const bool inlineLabel=field=="name"||field.starts_with("info.");
        const auto labelWidth=field=="name"?44:field.starts_with("info.version")?0:76;
        const auto editor=inlineLabel?getLocalBounds().withTrimmedLeft(labelWidth):
            juce::Rectangle<int>(3,19,getWidth()-6,24);
        label.setBounds(0,0,inlineLabel?std::max(0,labelWidth-2):getWidth(),inlineLabel?24:18);
        label.setVisible(!check.isVisible()&&!field.starts_with("info.version"));
        text.setBounds(editor);choice.setBounds(editor);
        check.setBounds(getLocalBounds().withHeight(24));
    }
};
namespace {
    class PropertyNumberEditor final : public juce::TextEditor {
    public:
        PropertyNumberEditor() { useReskiaTextEditor(*this); }

        std::function<void(int)> submit;
        std::function<void()> cancel;
        bool submitOnFocusLoss=true;
        bool insetFrame=false;
    private:
        void paintOverChildren(juce::Graphics& g) override {
            TextEditor::paintOverChildren(g);
            if(insetFrame)drawProducerInsetTextFrame(g,getLocalBounds(),isEnabled());
        }
        bool keyPressed(const juce::KeyPress& key) override {
            if(key.isKeyCode(juce::KeyPress::upKey)||key.isKeyCode(juce::KeyPress::downKey)){
                if(submit)submit(key.isKeyCode(juce::KeyPress::upKey)?1:-1);
                selectAll();
                return true;
            }
            if(key.isKeyCode(juce::KeyPress::returnKey)){
                if(submit)submit(0);
                return true;
            }
            if(key.isKeyCode(juce::KeyPress::escapeKey)){
                if(cancel)cancel();
                return true;
            }
            return TextEditor::keyPressed(key);
        }
        void focusLost(FocusChangeType cause) override {
            TextEditor::focusLost(cause);
            if(getProperties().contains(desktop::helpFocusTransfer))return;
            setCaretPosition(getCaretPosition());
            if(submitOnFocusLoss&&submit)submit(0);
        }
    };
}
class ProducerProperties::StartPanel final : public juce::Component {
    struct Field {
        juce::Label label;
        PropertyNumberEditor editor;
        ProducerSpinButton up{true},down{false};
        juce::String committed;
    };
public:
    StartPanel() {
        addAndMakeVisible(group_);
        const char* labels[]{"Bar","Beat","Grid","Tick"};
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            const juce::String label=labels[i];
            field.label.setText(TRANS(label),juce::dontSendNotification);
            field.label.setFont(juce::FontOptions(10.5f));
            field.label.setBorderSize({0,0,0,0});
            field.editor.setTitle("Start "+label);
            field.editor.setFont(juce::FontOptions(11));
            field.editor.setIndents(3,0);
            field.editor.insetFrame=true;
            field.editor.setColour(juce::TextEditor::textColourId,juce::Colours::black);
            field.editor.setSelectAllWhenFocused(true);
            field.editor.setInputRestrictions(10,"0123456789");
            field.editor.submit=[this,i](int delta){
                auto& input=fields_[i];
                const auto text=input.editor.getText();
                if(commit&&(delta||text!=input.committed))commit(i,text,delta);
            };
            field.editor.cancel=[this]{if(cancel)cancel();};
            field.up.setTitle("Increase Start "+label);
            field.down.setTitle("Decrease Start "+label);
            field.up.onClick=[&field]{spin(field,1);};
            field.down.onClick=[&field]{spin(field,-1);};
            for(auto* button:{&field.up,&field.down}){
                button->setWantsKeyboardFocus(false);
                button->setMouseClickGrabsKeyboardFocus(false);
            }
            for(auto* component:std::initializer_list<juce::Component*>{&field.label,&field.editor,&field.up,&field.down})
                addAndMakeVisible(component);
        }
        for(auto* label:{&at_,&timeSig_}){
            label->setFont(juce::FontOptions(11));
            addAndMakeVisible(*label);
        }
        auto& group=propertyGroup_;
        group.editor.setTitle(TRANS("Time Signature Track Group"));
        group.editor.setFont(juce::FontOptions(11));
        group.editor.setIndents(3,0);
        group.editor.insetFrame=true;
        group.editor.setInputRestrictions(2,"0123456789");
        group.editor.setSelectAllWhenFocused(true);
        group.editor.submit=[this](int delta){
            const auto text=propertyGroup_.editor.getText();
            if(groupChanged&&(delta||text!=propertyGroup_.committed))groupChanged(text,delta);
        };
        group.editor.cancel=[this]{if(cancel)cancel();};
        group.up.setTitle(TRANS("Increase Time Signature Track Group"));
        group.down.setTitle(TRANS("Decrease Time Signature Track Group"));
        group.up.onClick=[this]{spin(propertyGroup_,1);};
        group.down.onClick=[this]{spin(propertyGroup_,-1);};
        for(auto* button:{&group.up,&group.down}){
            button->setWantsKeyboardFocus(false);
            button->setMouseClickGrabsKeyboardFocus(false);
            addAndMakeVisible(*button);
        }
        addAndMakeVisible(group.editor);
        addAndMakeVisible(extendTimeSig_);
        extendTimeSig_.onClick=[this]{if(extendChanged)extendChanged(extendTimeSig_.getToggleState());};
        addAndMakeVisible(playInAudioPath_);
        playInAudioPath_.onClick=[this]{if(audioPathChanged)audioPathChanged(playInAudioPath_.getToggleState());};
    }
    std::function<void(std::size_t,const juce::String&,int)> commit;
    std::function<void()> cancel;
    std::function<void(const juce::String&,int)> groupChanged;
    std::function<void(bool)> extendChanged;
    std::function<void(bool)> audioPathChanged;
    static int heightFor(int width) {return width>=340?92:111;}
    void setStartEditable(bool editable) {
        at_.setEnabled(editable);
        timeSig_.setEnabled(editable);
        for(auto* control:std::initializer_list<juce::Component*>{&propertyGroup_.editor,&propertyGroup_.up,&propertyGroup_.down,&extendTimeSig_})
            control->setEnabled(editable);
        for(auto& field:fields_){
            field.label.setEnabled(editable);
            field.editor.setEnabled(editable);
            field.up.setEnabled(editable);
            field.down.setEnabled(editable);
        }
    }
    void update(const music::GridPosition& p,unsigned propertyGroup,bool extend,bool hasAudioPath,bool useAudioPath,bool preserveFocus) {
        const music::Tick values[]{p.measure,p.beat,p.grid,p.tick};
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            field.committed=juce::String(static_cast<juce::int64>(values[i]));
            if((!preserveFocus||!field.editor.hasKeyboardFocus(false))&&field.editor.getText()!=field.committed)
                field.editor.setText(field.committed,juce::dontSendNotification);
        }
        propertyGroup_.committed=juce::String(propertyGroup);
        if(!preserveFocus||!propertyGroup_.editor.hasKeyboardFocus(false))
            propertyGroup_.editor.setText(propertyGroup_.committed,juce::dontSendNotification);
        extendTimeSig_.setToggleState(extend,juce::dontSendNotification);
        playInAudioPath_.setEnabled(hasAudioPath);
        playInAudioPath_.setToggleState(useAudioPath,juce::dontSendNotification);
    }
    void resized() override {
        const bool compact=getWidth()<340;
        const int left=std::min(85,getWidth()/3);
        const int cell=std::clamp((getWidth()-left-12)/4,26,60);
        group_.setBounds(7,10,getWidth()-14,compact?77:58);
        at_.setBounds(24,32,left-26,18);
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            const int x=left+static_cast<int>(i)*cell;
            const int entryWidth=cell-24;
            field.label.setBounds(x,18,cell-5,14);
            field.editor.setBounds(x,32,entryWidth,16);
            field.up.setBounds(x+entryWidth,32,16,8);
            field.down.setBounds(x+entryWidth,40,16,8);
        }
        timeSig_.setBounds(24,50,144,16);
        propertyGroup_.editor.setBounds(169,50,22,16);
        propertyGroup_.up.setBounds(191,50,16,8);
        propertyGroup_.down.setBounds(191,58,16,8);
        extendTimeSig_.setBounds(compact?24:215,compact?67:47,146,20);
        playInAudioPath_.setBounds(4,compact?89:70,getWidth()-4,22);
    }
private:
    static void spin(Field& field,int delta) {
        field.editor.grabKeyboardFocus();
        if(field.editor.submit)field.editor.submit(delta);
        field.editor.selectAll();
    }
    std::array<Field,4> fields_;
    Field propertyGroup_;
    ProducerGroupFrame group_{TRANS("Start Time")};
    juce::Label at_{"",TRANS("Start at")},timeSig_{"",TRANS("Use TimeSig of Track Group")};
    ProducerCheckBox extendTimeSig_{TRANS("Extend Primary TimeSig")},playInAudioPath_{TRANS("Play on new instance of embedded audiopath")};
};

namespace {
struct PropertyNumberField {
    class SpinButton final : public juce::Button {
    public:
        explicit SpinButton(bool up)
            : Button(up?"Increase":"Decrease"),up_(up) {}
        bool compact=false;
    private:
        void paintButton(juce::Graphics& g,bool,bool down) override {
            if (!compact) {
                static const auto up = desktop::controlIconOutline("property-arrow-up");
                static const auto downArrow = desktop::controlIconOutline("property-arrow-down");
                auto shape = up_ ? up : downArrow;
                const auto offset = down ? 1.0f : 0.0f;
                shape.applyTransform(shape.getTransformToScaleToFit(offset, offset, getWidth() - 3.0f,
                                                                    getHeight() - 3.0f, false));
                juce::DropShadow(juce::Colours::black.withAlpha(0.3f), down ? 2 : 4, {}).drawForPath(g, shape);
                g.setColour(juce::Colours::black);
                g.fillPath(shape);
                return;
            }
            const auto face=getLocalBounds();
            g.fillAll(juce::Colour(down?0xffd9d9d9:0xffededed));
            g.setColour(down?juce::Colours::grey:juce::Colours::white);
            g.fillRect(face.withHeight(1));
            g.fillRect(face.withWidth(1));
            g.setColour(down?juce::Colours::white:juce::Colour(0xff777777));
            g.fillRect(face.withTop(face.getBottom()-1));
            g.fillRect(face.withLeft(face.getRight()-1));
            const auto center=face.getCentre();
            desktop::drawControlIcon(g, up_ ? "spin-up" : "spin-down", center.x - 1, center.y - (up_ ? 1 : 0));
        }
        const bool up_;
    };
    PropertyNumberEditor editor;
    SpinButton up{true},down{false};
    juce::String saved;
    juce::Colour disabledBackground{0xffd4d0c8};
    void setup(juce::Component& owner,const juce::String& title,bool arrows=true,bool compactArrows=false) {
        editor.setTitle(title);
        editor.setFont(juce::FontOptions(12));
        editor.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        editor.setSelectAllWhenFocused(true);
        editor.setInputRestrictions(arrows?10:20,arrows?"0123456789":"0123456789.");
        owner.addAndMakeVisible(editor);
        if(!arrows)return;
        for(auto* button:{&up,&down}){
            button->compact=compactArrows;
            button->setTitle((button==&up?"Increase ":"Decrease ")+title);
            button->setWantsKeyboardFocus(false);
            button->setMouseClickGrabsKeyboardFocus(false);
            const int delta=button==&up?1:-1;
            button->onClick=[this,delta]{editor.grabKeyboardFocus();editor.submit(delta);editor.selectAll();};
            owner.addAndMakeVisible(*button);
        }
    }
    void show(juce::String value,bool enabled,bool preserve) {
        saved=std::move(value);
        if((!preserve||!editor.hasKeyboardFocus(false))&&editor.getText()!=saved)editor.setText(saved,juce::dontSendNotification);
        const bool changed=editor.isEnabled()!=enabled;
        if(changed){
            editor.setColour(juce::TextEditor::backgroundColourId,enabled?juce::Colours::white:disabledBackground);
            const auto colour=juce::Colour(enabled?0xff000000:0xff646464);
            editor.setColour(juce::TextEditor::textColourId,colour);
            editor.applyColourToAllText(colour,true);
            up.setAlpha(enabled?1.0f:0.4f);down.setAlpha(enabled?1.0f:0.4f);
        }
        editor.setEnabled(enabled);up.setEnabled(enabled);down.setEnabled(enabled);
        if(changed)editor.invalidateAccessibilityHandler();
    }
    void place(int x,int y,int width,int height=22,bool arrowsOnLeft=false) {
        const auto arrowWidth=up.isVisible()?15:0;
        const auto edit=width-arrowWidth;
        const int half=height/2;
        editor.setBounds(x+(arrowsOnLeft?arrowWidth:0),y,edit,height);
        const auto arrowX=arrowsOnLeft?x:x+edit;
        up.setBounds(arrowX,y,15,half);down.setBounds(arrowX,y+half,15,height-half);
    }
};
}
class ProducerProperties::ConnectionPanel final : public juce::Component {
public:
    ConnectionPanel() {
        tabs_.setSegmentStyle(true);
        tabs_.setTitle(TRANS("Connection Properties tabs"));
        tabs_.addTab("Connection Properties",juce::Colour(0xfff0f0f0),0);
        addAndMakeVisible(tabs_);
        addAndMakeVisible(weightGroup_);
        addAndMakeVisible(lengthGroup_);
        for(auto* label:{&hint_,&minLabel_,&maxLabel_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({0,0,0,0});
            addAndMakeVisible(*label);
        }
        hint_.setJustificationType(juce::Justification::centred);
        setup(weight_,"Connection Weight",&dm::ChordMapConnection::weight);
        setup(minimum_,"Min Beats",&dm::ChordMapConnection::minBeats);
        setup(maximum_,"Max Beats",&dm::ChordMapConnection::maxBeats);
    }
    void bind(ChordMapEditor& map) {
        editor_=&map;
        selection_=map.selectedPathConnection();
        showValues();
    }
    void paint(juce::Graphics& g) override {
        drawProducerPropertyPage(g, tabs_, getHeight() - 4);
    }
    void resized() override {
        tabs_.setBounds(7,4,getWidth()-14,23);
        weightGroup_.setBounds(39,41,113,getHeight()-48);
        lengthGroup_.setBounds(162,41,getWidth()-199,getHeight()-48);
        weight_.place(65,88,58,18);
        hint_.setBounds(208,63,getWidth()-240,18);
        minLabel_.setBounds(191,94,60,16);
        maxLabel_.setBounds(191,125,60,16);
        minimum_.place(254,94,58,18);
        maximum_.place(254,125,58,18);
    }
private:
    void setup(PropertyNumberField& field,const char* title,std::uint16_t dm::ChordMapConnection::*member) {
        field.setup(*this,title,true,true);
        field.editor.setFont(juce::FontOptions(11));
        field.editor.insetFrame=true;
        field.editor.setIndents(3,0);
        field.editor.submit=[this,&field,member](int delta){
            if(!editor_||!selection_||!isShowing()||!field.editor.isEnabled())return;
            const auto live=editor_->selectedPathConnection();
            if(!live||live->address!=selection_->address)return;
            auto value=live->connection;
            auto& fieldValue=value.*member;
            const int low=member==&dm::ChordMapConnection::maxBeats?value.minBeats:0;
            const int high=member==&dm::ChordMapConnection::weight?100:
                member==&dm::ChordMapConnection::minBeats?value.maxBeats:UINT16_MAX;
            const auto text=field.editor.getText().trim();
            try{
                const auto edited=delta?std::clamp<int>(fieldValue+delta,low,high):
                    static_cast<int>(integer(text,low,high));
                if(edited!=fieldValue){
                    fieldValue=static_cast<std::uint16_t>(edited);
                    editor_->editPathConnection(live->address,value);
                }
            }catch(const std::exception&){}
            field.editor.setText(field.saved,false);
        };
        field.editor.cancel=[&field]{field.editor.setText(field.saved,false);};
    }
    void showValues() {
        const auto value=selection_?selection_->connection:dm::ChordMapConnection{};
        const bool variable=selection_&&editor_&&
            dm::chordMapEditMode(editor_->document->root())==dm::ChordMapEditMode::variable;
        weight_.show(selection_?juce::String(value.weight):juce::String{},selection_.has_value(),false);
        minimum_.show(variable?juce::String(value.minBeats):juce::String{},variable,false);
        maximum_.show(variable?juce::String(value.maxBeats):juce::String{},variable,false);
    }
    Tabs tabs_;
    ProducerGroupFrame weightGroup_{TRANS("Connection Weight")},lengthGroup_{TRANS("Connection Length")};
    juce::Label hint_{"",TRANS("(variable mode only)")},minLabel_{"",TRANS("Min Beats:")},maxLabel_{"",TRANS("Max Beats:")};
    PropertyNumberField weight_,minimum_,maximum_;
    juce::Component::SafePointer<ChordMapEditor> editor_;
    std::optional<ChordMapEditor::ConnectionSelection> selection_;
};
juce::Component& ProducerProperties::bindChordConnection(ChordMapEditor& editor) {
    if(!connectionPanel_)connectionPanel_=std::make_unique<ConnectionPanel>();
    connectionPanel_->bind(editor);
    return *connectionPanel_;
}
class ProducerProperties::ChordMapPanel final : public juce::Component {
public:
    explicit ChordMapPanel(ProducerProperties& owner):owner_(owner) {
        tabs_.setSegmentStyle(true);
        tabs_.setTitle(TRANS("Chordmap Properties tabs"));
        tabs_.addTab("Chordmap",juce::Colour(0xfff0f0f0),0);
        nameLabel_.setFont(juce::FontOptions(11));
        nameLabel_.setBorderSize({0,0,0,0});
        name_.setTitle(TRANS("Chordmap Name"));
        useReskiaTextEditor(name_, "Chordmap Properties name field");
        name_.setFont(juce::FontOptions(11));
        name_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        name_.setIndents(3,0);
        name_.setSelectAllWhenFocused(true);
        name_.onReturnKey=name_.onFocusLost=[this]{
            if(!document_||!isShowing())return;
            if(name_.getText().toStdString()==dm::chordMapName(document_->root()))return;
            const auto name=name_.getText().trim().toStdString();
            edit("Chordmap Name",[&](auto& root){dm::setChordMapName(root,name);});
        };
        name_.onEscapeKey=[this]{if(document_)bind(document_);};
        for(auto* choice:{&fixed_,&variable_}){
            const auto mode=choice==&fixed_?dm::ChordMapEditMode::fixed:dm::ChordMapEditMode::variable;
            choice->setRadioGroupId(1,juce::dontSendNotification);
            choice->onClick=[this,choice,mode]{if(choice->getToggleState())setMode(mode);};
            choice->moveSelection=[this,choice](int){
                const bool nextVariable=choice==&fixed_;
                auto& next=nextVariable?variable_:fixed_;
                setMode(nextVariable?dm::ChordMapEditMode::variable:dm::ChordMapEditMode::fixed);
                next.grabKeyboardFocus();
            };
        }
        for(auto* item:std::initializer_list<juce::Component*>{&tabs_,&nameLabel_,&name_,&mode_,&fixed_,&variable_})
            addAndMakeVisible(*item);
    }
    void bind(const std::shared_ptr<producer::project::Document>& document) {
        document_=document;
        const auto& root=document->root();
        const auto name=juce::String(dm::chordMapName(root));
        if(name_.getText()!=name)name_.setText(name,false);
        const bool variable=dm::chordMapEditMode(root)==dm::ChordMapEditMode::variable;
        fixed_.setToggleState(!variable,juce::dontSendNotification);
        variable_.setToggleState(variable,juce::dontSendNotification);
    }
    void paint(juce::Graphics& g) override {
        drawProducerPropertyPage(g, tabs_, getHeight() - 4);
    }
    void resized() override {
        tabs_.setBounds(7,4,getWidth()-14,23);
        nameLabel_.setBounds(39,31,34,16);
        name_.setBounds(73,31,118,17);
        mode_.setBounds(15,113,77,53);
        fixed_.setBounds(20,125,66,17);
        variable_.setBounds(20,142,66,17);
    }
private:
    void edit(const char* label,const std::function<void(producer::formats::Chunk&)>& change) {
        try{
            if(document_->apply(label,change)&&owner_.changed)owner_.changed();
        }catch(const std::exception& e){
            if(owner_.failure)owner_.failure(e.what());
        }
        bind(document_);
    }
    void setMode(dm::ChordMapEditMode mode) {
        if(document_&&isShowing())
            edit("Chordmap Edit Mode",[&](auto& root){dm::setChordMapEditMode(root,mode);});
    }
    ProducerProperties& owner_;
    std::shared_ptr<producer::project::Document> document_;
    Tabs tabs_;
    juce::Label nameLabel_{"",TRANS("Name:")};
    juce::TextEditor name_;
    ProducerGroupFrame mode_{TRANS("Edit Mode")};
    ProducerRadioButton fixed_{TRANS("Fixed")},variable_{TRANS("Variable")};
};
juce::Component& ProducerProperties::bindChordMap(const std::shared_ptr<producer::project::Document>& document) {
    if(!chordMapPanel_)chordMapPanel_=std::make_unique<ChordMapPanel>(*this);
    chordMapPanel_->bind(document);
    return *chordMapPanel_;
}
class ProducerProperties::EmbeddedAudioPathPanel final : public juce::Component {
public:
    EmbeddedAudioPathPanel() {
        tabs_.setSegmentStyle(true);
        tabs_.setTitle(TRANS("Audiopath Properties tabs"));
        for(const auto* name:{"Audiopath","Info"})tabs_.addTab(name,juce::Colour(0xffd4d0c8),-1);
        addAndMakeVisible(tabs_);
        addAndMakeVisible(label_);
        addAndMakeVisible(value_);
        label_.setFont(juce::FontOptions(11.0f));
        label_.setBorderSize({0,0,0,0});
        value_.setFont(juce::FontOptions(11.0f));
        value_.setBorderSize({0,3,0,3});
        value_.setColour(juce::Label::textColourId,juce::Colour(0xff686868));
        tabs_.onChange=[this](int index,bool byArrow){
            showPage(index);
            if(byArrow)tabs_.getTabButton(index)->grabKeyboardFocus();
        };
    }
    void bind(const producer::formats::Chunk& path,bool openOnFirstTab) {
        name_=dm::documentName(path);
        const auto id=dm::objectIdentity(path);
        guid_=id?guidText(*id):juce::String{};
        if(openOnFirstTab)tabs_.setCurrentTabIndex(0,juce::dontSendNotification);
        showPage(tabs_.getCurrentTabIndex());
    }
    void paint(juce::Graphics& g) override {
        drawProducerPropertyPage(g, tabs_, getHeight() - 4);
        drawProducerInsetTextFrame(g,value_.getBounds(),false);
    }
    void resized() override {
        tabs_.setBounds(7,9,getWidth()-14,23);
        label_.setBounds(20,40,52,16);
        value_.setBounds(73,40,getWidth()-84,16);
    }
private:
    void showPage(int index) {
        const bool info=index==1;
        const juce::String label=info?"GUID":"Name";
        label_.setText(TRANS(label),juce::dontSendNotification);
        value_.setTitle(label);
        value_.setText(info?guid_:name_,juce::dontSendNotification);
    }
    Tabs tabs_;
    juce::Label label_,value_;
    juce::String name_,guid_;
};
juce::Component& ProducerProperties::bindEmbeddedAudioPath(const producer::formats::Chunk& path,bool openOnFirstTab) {
    if(!embeddedAudioPathPanel_)embeddedAudioPathPanel_=std::make_unique<EmbeddedAudioPathPanel>();
    embeddedAudioPathPanel_->bind(path,openOnFirstTab);
    return *embeddedAudioPathPanel_;
}
class ProducerProperties::BandPanel final : public juce::Component {
public:
    BandPanel() {
        for(auto* label:{&nameLabel_,&startLabel_,&belongsLabel_,&bar_,&beat_,&tick_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({0,0,0,0});
            addAndMakeVisible(*label);
        }
        name_.setTitle(TRANS("Band Name"));
        name_.setFont(juce::FontOptions(11.0f));
        name_.setIndents(3,0);
        name_.setSelectAllWhenFocused(true);
        name_.setExplicitFocusOrder(1);
        name_.onReturnKey=name_.onFocusLost=[this]{
            if(rename&&name_.getText()!=savedName_)rename(name_.getText());
        };
        name_.onEscapeKey=[this]{name_.setText(savedName_,false);};
        addAndMakeVisible(name_);
        constexpr const char* titles[]{"Start Time Bar","Start Time Beat","Start Time Tick","Belongs To Bar","Belongs To Beat"};
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            field.setup(*this,titles[i],true,true);
            field.editor.setFont(juce::FontOptions(11.0f));
            field.editor.setIndents(3,0);
            field.editor.insetFrame=true;
            field.editor.setExplicitFocusOrder(static_cast<int>(i)+2);
            if(i==2)field.editor.setInputRestrictions(11,"-0123456789");
            field.editor.submit=[this,i](int delta){
                const auto text=fields_[i].editor.getText();
                if(commit&&(delta||text!=fields_[i].saved))commit(i,text,delta);
            };
            field.editor.cancel=[field=&field]{field->editor.setText(field->saved,false);};
        }
    }

    static constexpr int height=97;
    std::function<void(const juce::String&)> rename;
    std::function<void(std::size_t,const juce::String&,int)> commit;

    void update(const dm::BandEvent& event,const music::MeterMap& map,bool preserveFocus) {
        savedName_=event.band.name;
        if((!preserveFocus||!name_.hasKeyboardFocus(false))&&name_.getText()!=savedName_)
            name_.setText(savedName_,false);
        const auto start=bandStartPosition(map,event.physical);
        const auto belongs=map.position(event.logical);
        const Tick values[]{start.measure,start.beat,start.tick,belongs.measure,belongs.beat};
        for(std::size_t i=0;i<fields_.size();++i)
            fields_[i].show(juce::String(static_cast<juce::int64>(values[i])),true,preserveFocus);
    }

    void resized() override {
        constexpr int left=85,step=67,fieldWidth=58;
        nameLabel_.setBounds(15,4,65,17);
        name_.setBounds(left,4,std::max(fieldWidth,getWidth()-left-8),17);
        bar_.setBounds(left,28,fieldWidth,14);
        beat_.setBounds(left+step,28,fieldWidth,14);
        tick_.setBounds(left+2*step,28,fieldWidth,14);
        startLabel_.setBounds(15,43,67,16);
        belongsLabel_.setBounds(15,67,67,16);
        for(std::size_t i=0;i<fields_.size();++i){
            const bool belongs=i>=3;
            fields_[i].place(left+step*static_cast<int>(belongs?i-3:i),belongs?67:43,fieldWidth,16);
        }
    }

private:
    juce::Label nameLabel_{"","Band:"},startLabel_{"",TRANS("Start Time:")},belongsLabel_{"",TRANS("Belongs To:")};
    juce::Label bar_{"",TRANS("Bar")},beat_{"",TRANS("Beat")},tick_{"",TRANS("Tick")};
    ProducerInsetTextEditor name_;
    juce::String savedName_;
    std::array<PropertyNumberField,5> fields_;
};
class ProducerProperties::LyricPanel final : public juce::Component {
    class LyricTextEditor final : public juce::TextEditor {
        void paintOverChildren(juce::Graphics& g) override {
            juce::TextEditor::paintOverChildren(g);
            drawProducerInsetTextFrame(g,getLocalBounds(),isEnabled());
        }
    };
public:
    LyricPanel() {
        for(auto* label:{&lyricLabel_,&startLabel_,&belongsLabel_,&bar_,&beat_,&tick_,&savedTiming_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({0,0,0,0});
            addAndMakeVisible(*label);
        }
        text_.setTitle(TRANS("Lyric Text"));
        useReskiaTextEditor(text_, "Lyric Properties text field");
        text_.setFont(juce::FontOptions(11.0f));
        text_.setIndents(3,0);
        text_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        text_.setTextToShowWhenEmpty("Empty",juce::Colours::black);
        text_.setExplicitFocusOrder(1);
        text_.onReturnKey=text_.onFocusLost=[this]{
            if(change&&text_.getText()!=savedText_)change("lyric.text",text_.getText());
        };
        text_.onEscapeKey=[this]{text_.setText(savedText_,false);};
        addAndMakeVisible(text_);
        constexpr const char* titles[]{"Start Time Bar","Start Time Beat","Start Time Tick","Belongs To Bar","Belongs To Beat"};
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            field.setup(*this,titles[i],true,true);
            field.editor.setFont(juce::FontOptions(11.0f));
            field.editor.setIndents(3,0);
            field.editor.insetFrame=true;
            field.editor.setExplicitFocusOrder(static_cast<int>(i)+2);
            field.editor.submit=[this,i](int delta){
                auto& input=fields_[i];
                if(commitTime&&(delta||input.editor.getText()!=input.saved))
                    commitTime(i,input.editor.getText(),delta);
            };
            field.editor.cancel=[field=&field]{field->editor.setText(field->saved,false);};
        }
        addAndMakeVisible(timingGroup_);
        for(std::size_t i=0;i<timing_.size();++i){
            auto& button=timing_[i];
            button.setRadioGroupId(1);
            button.setExplicitFocusOrder(static_cast<int>(i)+7);
            button.onClick=[this,i]{
                if(change&&timing_[i].getToggleState())
                    change("lyric.timing",juce::String(timingFlags[i]));
            };
            button.moveSelection=[this,i](int direction){
                const auto count=static_cast<int>(timing_.size());
                auto& next=timing_[static_cast<std::size_t>((static_cast<int>(i)+direction+count)%count)];
                next.grabKeyboardFocus();
                next.triggerClick();
            };
            addAndMakeVisible(button);
        }
    }

    std::function<void(const char*,const juce::String&)> change;
    std::function<void(std::size_t,const juce::String&,int)> commitTime;

    int update(const dm::LyricEvent& event,const music::MeterMap& map,bool preserveFocus) {
        savedText_=juce::String::fromUTF8(event.text.c_str());
        if((!preserveFocus||!text_.hasKeyboardFocus(false))&&text_.getText()!=savedText_)
            text_.setText(savedText_,false);
        const auto start=map.position(event.time),belongs=map.position(event.logical);
        const Tick values[]{start.measure,start.beat,start.tick,belongs.measure,belongs.beat};
        for(std::size_t i=0;i<fields_.size();++i)
            fields_[i].show(juce::String(static_cast<juce::int64>(values[i])),true,preserveFocus);
        for(std::size_t i=0;i<timing_.size();++i)
            timing_[i].setToggleState(event.timing==timingFlags[i],juce::dontSendNotification);
        const bool saved=std::ranges::find(timingFlags,event.timing)==timingFlags.end();
        savedTiming_.setVisible(saved);
        if(saved)savedTiming_.setText("Saved timing: "+juce::String(event.timing),juce::dontSendNotification);
        return saved?167:145;
    }

    void resized() override {
        constexpr int left=73,step=68,fieldWidth=58;
        lyricLabel_.setBounds(6,7,65,17);
        text_.setBounds(left,7,std::max(fieldWidth,getWidth()-left-8),17);
        bar_.setBounds(left,28,fieldWidth,14);
        beat_.setBounds(left+step,28,fieldWidth,14);
        tick_.setBounds(left+2*step,28,fieldWidth,14);
        startLabel_.setBounds(6,44,67,16);
        belongsLabel_.setBounds(6,66,67,16);
        for(std::size_t i=0;i<fields_.size();++i){
            const bool belongs=i>=3;
            fields_[i].place(left+step*static_cast<int>(belongs?i-3:i),belongs?66:44,fieldWidth,16);
        }
        timingGroup_.setBounds(left,90,194,55);
        for(std::size_t i=0;i<timing_.size();++i)
            timing_[i].setBounds(left+48,102+14*static_cast<int>(i),141,14);
        savedTiming_.setBounds(left,147,194,17);
    }

private:
    static constexpr std::array<std::uint32_t,3> timingFlags{4,8,16};
    juce::Label lyricLabel_{"",TRANS("Lyric:")},startLabel_{"",TRANS("Start Time:")},belongsLabel_{"",TRANS("Belongs To:")};
    juce::Label bar_{"",TRANS("Bar")},beat_{"",TRANS("Beat")},tick_{"",TRANS("Tick")},savedTiming_;
    LyricTextEditor text_;
    juce::String savedText_;
    std::array<PropertyNumberField,5> fields_;
    ProducerGroupFrame timingGroup_{TRANS("Timing")};
    std::array<ProducerRadioButton,3> timing_{ProducerRadioButton{"Quick response"},
        ProducerRadioButton{"Before Time Stamp"},ProducerRadioButton{"At Time Stamp"}};
};
class ProducerProperties::PChannelPanel final : public juce::Component {
public:
    PChannelPanel() {
        setup(channel_,"PChannel","band.channel",1,dm::bandChannelLimit);
        setup(volume_,"Volume","band.volume",0,127);
        setup(pan_,"Pan","band.pan",0,127,true);
        setup(octave_,"Transpose Octave","band.transposeOctave",-10,10);
        setup(interval_,"Transpose Interval","band.transposeInterval",-11,11);
        interval_.editor.setInputRestrictions(5,"-0123456789Nnone");
        pbOctave_.setTitle(TRANS("Pitch Bend Range Octave"));
        pbInterval_.setTitle(TRANS("Pitch Bend Range Interval"));
        highKey_.setTitle(TRANS("Download Range High"));
        lowKey_.setTitle(TRANS("Download Range Low"));
        for(auto* label:{&patchNumbers_,&channelName_,&priorityLevel_,&priorityValue_,&octLabel_,&intLabel_,
                        &bendOctLabel_,&bendIntLabel_,&hiLabel_,&loLabel_,&pbOctave_,&pbInterval_,&highKey_,&lowKey_}){
            label->setFont(juce::FontOptions(11));
            label->setBorderSize({0,0,0,0});
            addAndMakeVisible(*label);
        }
        channelName_.setTitle(TRANS("PChannel Name"));
        priorityLevel_.setTitle(TRANS("Priority Level"));
        priorityValue_.setTitle(TRANS("Priority Value"));
        addAndMakeVisible(patch);
        patch.setTooltip(TRANS("Choose a General MIDI, GS or DLS instrument"));
        patch.paintLabel=[this](juce::Graphics& g,juce::Rectangle<int> bounds){
            g.drawText(patch.getButtonText(),bounds.reduced(5,0),juce::Justification::centredLeft);
        };
        toggle(instrumentEnabled_,"band.patchEnabled","Instrument enabled");
        toggle(volumeEnabled_,"band.volumeEnabled","Volume enabled");
        toggle(panEnabled_,"band.panEnabled","Pan enabled");
        toggle(transposeEnabled_,"band.transposeEnabled","Transpose enabled");
        toggle(rangeEnabled_,"band.keysEnabled","Download Range enabled");
        addAndMakeVisible(priorityEnabled_);
        addAndMakeVisible(bendEnabled_);
        priorityEnabled_.setEnabled(false);
        bendEnabled_.setEnabled(false);
    }

    static constexpr int width=367,height=134;
    ProducerDialogButton patch{""};
    std::function<void(const char*,const juce::String&)> commit;

    void update(const dm::BandInstrument& instrument,bool preserveFocus) {
        const auto enabled=[&](unsigned flag){return (instrument.flags&flag)!=0;};
        channel_.show(juce::String(instrument.pchannel+1),true,preserveFocus);
        channelName_.setText(channel_.saved,juce::dontSendNotification);
        volume_.show(juce::String(instrument.volume),enabled(0x40),preserveFocus);
        pan_.show(desktop::bandPanName(instrument.pan),enabled(0x20),preserveFocus);
        const auto shift=instrument.transpose.value_or(0);
        octave_.show(juce::String(shift/12),enabled(0x80),preserveFocus);
        interval_.show(shift%12?juce::String(shift%12):juce::String("None"),enabled(0x80),preserveFocus);
        instrumentEnabled_.setToggleState(enabled(1),juce::dontSendNotification);
        volumeEnabled_.setToggleState(enabled(0x40),juce::dontSendNotification);
        panEnabled_.setToggleState(enabled(0x20),juce::dontSendNotification);
        transposeEnabled_.setToggleState(enabled(0x80),juce::dontSendNotification);
        rangeEnabled_.setToggleState(enabled(0x10),juce::dontSendNotification);
        priorityEnabled_.setToggleState(enabled(0x800),juce::dontSendNotification);
        bendEnabled_.setToggleState(enabled(0x2000),juce::dontSendNotification);
        priorityLevel_.setText(enabled(0x800)?"Custom":"Standard",juce::dontSendNotification);
        priorityValue_.setText(instrument.priority&&enabled(0x800)?juce::String(*instrument.priority):juce::String{},
            juce::dontSendNotification);
        const auto bend=enabled(0x2000)?instrument.pitchBendRange.value_or(2):2;
        pbOctave_.setText(juce::String(bend/12),juce::dontSendNotification);
        pbInterval_.setText(bend%12==2?juce::String("+Ma2"):juce::String(bend%12),juce::dontSendNotification);
        int low=0,high=127;
        if(enabled(0x10)){
            while(low<=high&&!music::contains(instrument.keys,static_cast<unsigned>(low)))++low;
            while(high>=low&&!music::contains(instrument.keys,static_cast<unsigned>(high)))--high;
        }
        lowKey_.setText(low<=high?juce::MidiMessage::getMidiNoteName(low,true,true,5):juce::String{},juce::dontSendNotification);
        highKey_.setText(low<=high?juce::MidiMessage::getMidiNoteName(high,true,true,5):juce::String{},juce::dontSendNotification);
        const auto name=desktop::bandPatchName(instrument);
        patch.setButtonText(name);
        patch.setTitle("Choose Instrument, "+name);
        patch.setEnabled(enabled(1));
        const auto source=instrument.collection?"DLS":enabled(0x200)?"GS":"GM";
        patchNumbers_.setText(juce::String(source)+" ("+juce::String((instrument.patch>>16)&127u)+", "+
            juce::String((instrument.patch>>8)&127u)+", "+juce::String(instrument.patch&127u)+")",juce::dontSendNotification);
    }

    void resized() override {
        const int right=std::max(width,getWidth());
        channel_.place(6,2,47,19);
        channelName_.setBounds(59,2,90,19);
        priorityEnabled_.setBounds(153,1,60,19);
        priorityLevel_.setBounds(214,2,81,18);
        priorityValue_.setBounds(301,2,right-306,18);
        instrumentEnabled_.setBounds(8,23,84,17);
        patch.setBounds(8,42,122,22);
        patchNumbers_.setBounds(137,42,right-148,22);
        volumeEnabled_.setBounds(1,86,43,17);
        panEnabled_.setBounds(1,105,43,17);
        volume_.place(45,86,48,17);
        pan_.place(45,105,48,17);
        transposeEnabled_.setBounds(103,69,81,17);
        octLabel_.setBounds(104,86,23,17);
        intLabel_.setBounds(104,105,23,17);
        octave_.place(127,86,54,17);
        interval_.place(127,105,54,17);
        bendEnabled_.setBounds(193,69,79,17);
        bendOctLabel_.setBounds(194,86,22,17);
        bendIntLabel_.setBounds(194,105,22,17);
        pbOctave_.setBounds(217,86,51,17);
        pbInterval_.setBounds(217,105,51,17);
        rangeEnabled_.setBounds(282,69,73,17);
        hiLabel_.setBounds(283,86,26,17);
        loLabel_.setBounds(283,105,26,17);
        highKey_.setBounds(309,86,right-314,17);
        lowKey_.setBounds(309,105,right-314,17);
    }

private:
    void setup(PropertyNumberField& field,const char* title,const char* id,Tick min,Tick max,bool pan=false) {
        field.setup(*this,title,true,true);
        field.editor.setFont(juce::FontOptions(11));
        field.editor.setIndents(3,0);
        field.editor.insetFrame=true;
        field.editor.submitOnFocusLoss=false;
        if(min<0)field.editor.setInputRestrictions(4,"-0123456789");
        if(pan)field.editor.setInputRestrictions(3,"LlRrCc0123456789");
        field.editor.submit=[this,&field,id,min,max,pan](int delta){
            const auto text=field.editor.getText().trim();
            if(!commit||(!delta&&text==field.saved))return;
            auto value=text;
            if(delta){
                const auto saved=field.saved;
                const auto base=pan?panNumber(saved):saved.getLargeIntValue();
                value=juce::String(std::clamp<Tick>(base+delta,min,max));
            }else if(pan&&(text.startsWithIgnoreCase("L")||text.startsWithIgnoreCase("R")||text.equalsIgnoreCase("C"))){
                if(!text.equalsIgnoreCase("C")&&(text.length()<2||!text.substring(1).containsOnly("0123456789"))){
                    field.editor.setText(field.saved,false);
                    return;
                }
                value=juce::String(panNumber(text));
            }
            commit(id,value);
        };
        field.editor.cancel=[&field]{field.editor.setText(field.saved,false);};
    }
    static int panNumber(const juce::String& text) {
        if(text.equalsIgnoreCase("C"))return 63;
        if(text.startsWithIgnoreCase("L"))return 63-text.substring(1).getIntValue();
        if(text.startsWithIgnoreCase("R"))return 63+text.substring(1).getIntValue();
        return text.getIntValue();
    }
    void toggle(ProducerCheckBox& button,const char* id,const char* title) {
        button.setTitle(title);
        button.onClick=[this,&button,id]{if(commit)commit(id,button.getToggleState()?"1":"0");};
        addAndMakeVisible(button);
    }
    void paint(juce::Graphics& g) override {
        const auto right=std::max(width,getWidth());
        const auto frame=[&](juce::Rectangle<int> bounds,const juce::Component* caption){
            const juce::Graphics::ScopedSaveState state(g);
            if(caption)g.excludeClipRegion(caption->getBounds().withTrimmedLeft(2));
            g.setColour(juce::Colours::white);
            g.drawRect(bounds.translated(1,1));
            g.setColour(juce::Colour(0xffa0a0a0));
            g.drawRect(bounds);
        };
        frame({0,31,right-1,37},&instrumentEnabled_);
        frame({0,78,97,52},nullptr);
        frame({100,77,87,53},&transposeEnabled_);
        frame({190,77,85,53},&bendEnabled_);
        frame({278,77,right-279,53},&rangeEnabled_);
        for(auto* label:{&channelName_,&priorityLevel_,&priorityValue_,&patchNumbers_,&pbOctave_,&pbInterval_,&highKey_,&lowKey_})
            drawProducerInsetTextFrame(g,label->getBounds(),label==&channelName_);
    }
    ProducerCheckBox instrumentEnabled_{TRANS("Instrument")},volumeEnabled_{TRANS("Vol:")},panEnabled_{TRANS("Pan:")},
        transposeEnabled_{TRANS("Transpose")},rangeEnabled_{TRANS("Range")},priorityEnabled_{TRANS("Priority:")},bendEnabled_{"PB Range"};
    PropertyNumberField channel_,volume_,pan_,octave_,interval_;
    juce::Label patchNumbers_,channelName_,priorityLevel_,priorityValue_,pbOctave_,pbInterval_,highKey_,lowKey_;
    juce::Label octLabel_{"","Oct:"},intLabel_{"","Int:"},bendOctLabel_{"","Oct:"},bendIntLabel_{"","Int:"},
        hiLabel_{"","Hi:"},loLabel_{"",TRANS("Low:")};
};
class ProducerProperties::NotePanel final : public juce::Component {
public:
    enum Field : std::size_t { pitch, octave, velocity, start, end=start+4, duration=end+4,
                              belongsBar=duration+4, belongsBeat, fieldCount };
    static constexpr int height=133;
    static constexpr int sequenceHeight=height+20;
    static constexpr std::array pitchNames{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

    NotePanel() {
        const juce::Font font{juce::FontOptions(11.0f)};
        const auto addLabel=[&](juce::Label& label,const char* title){
            label.setText(TRANS(title),juce::dontSendNotification);
            label.setFont(font);
            label.setColour(juce::Label::textColourId,juce::Colours::black);
            label.setBorderSize({});
            addAndMakeVisible(label);
        };
        addLabel(pitchLabel_,"MIDI Note");
        addLabel(velocityLabel_,"Velocity:");
        addLabel(belongsLabel_,"Belongs to Beat");
        constexpr std::array names{"Bar","Beat","Grid","Tick"};
        constexpr std::array timeNames{"Start Time","End Time","Duration"};
        for(std::size_t column=0;column<names.size();++column)addLabel(columns_[column],names[column]);
        for(std::size_t row=0;row<timeNames.size();++row)addLabel(times_[row],timeNames[row]);
        for(std::size_t index=0;index<fields_.size();++index){
            auto& field=fields_[index];
            const auto title=index<start?juce::String(std::array{"MIDI Note","Octave","Velocity"}[index]):
                index<belongsBar?juce::String(timeNames[(index-start)/4])+" "+names[(index-start)%4]:
                index==belongsBar?juce::String("Belongs to Beat Bar"):juce::String("Belongs to Beat Beat");
            field.setup(*this,title,true,true);
            field.editor.setFont(font);
            field.editor.setIndents(2,1);
            field.editor.setInputRestrictions(index==pitch?3:11,
                index==pitch?"0123456789ABCDEFGabcdefg#":"0123456789-");
            field.editor.submit=[this,index] (int delta) {
                const auto& current=fields_[index];
                const auto value=current.editor.getText();
                if(commit&&(delta||value!=current.saved))commit(index,value,delta);
            };
            field.editor.cancel=[this]{if(cancel)cancel();};
        }
    }

    std::function<void(std::size_t,const juce::String&,int)> commit;
    std::function<void()> cancel;

    static music::MeterMap durationMeter(const music::MeterMap& map,Tick startTime) {
        auto signature=map.at(startTime);
        signature.time=0;
        return music::MeterMap({signature});
    }
    static std::array<Tick,4> timeValues(const music::MeterMap& map,Tick time,bool nearest,bool forwardOnTie=false) {
        auto position=map.gridPosition(time);
        if(nearest&&position.tick>0){
            const auto next=map.boundaryAtOrAfter(time+1,music::Pulse::grid);
            const auto distance=next-time;
            if(distance<position.tick||(forwardOnTie&&distance==position.tick)){
                position=map.gridPosition(next);
                position.tick=time-next;
            }
        }
        return {position.measure,position.beat,position.grid,position.tick};
    }
    static std::array<Tick,4> durationValues(const music::MeterMap& map,Tick time,bool forwardOnTie=false) {
        auto position=timeValues(map,time,true,forwardOnTie);
        for(std::size_t i=0;i<3;++i)--position[i];
        return position;
    }
    void update(const std::vector<dm::NoteRef>& notes,const music::MeterMap& meter,bool preserve,
                bool showOwnership,bool showEmptySequence=false) {
        belongsLabel_.setVisible(showOwnership);
        std::array<std::optional<Tick>,fieldCount> common;
        for(std::size_t i=0;i<notes.size();++i){
            const auto& note=notes[i].note;
            std::array<Tick,fieldCount> values{note.pitch%12,note.pitch/12,note.velocity};
            const auto begin=timeValues(meter,note.time,showOwnership,showOwnership);
            const auto finish=timeValues(meter,note.time+note.duration,true,showOwnership);
            const auto length=durationValues(durationMeter(meter,note.time),note.duration,showOwnership);
            std::copy(begin.begin(),begin.end(),values.begin()+start);
            std::copy(finish.begin(),finish.end(),values.begin()+end);
            std::copy(length.begin(),length.end(),values.begin()+duration);
            if(showOwnership){
                const auto owner=meter.position(note.logicalTime);
                values[belongsBar]=owner.measure;
                values[belongsBeat]=owner.beat;
            }
            for(std::size_t column=0;column<values.size();++column){
                if(i==0)common[column]=values[column];
                else if(common[column]!=values[column])common[column].reset();
            }
        }
        const auto dash=juce::String::fromUTF8("—");
        for(std::size_t index=0;index<fields_.size();++index){
            auto& field=fields_[index];
            if(index>=belongsBar){
                field.editor.setVisible(showOwnership);
                field.up.setVisible(showOwnership);
                field.down.setVisible(showOwnership);
                if(!showOwnership)continue;
            }
            const auto value=common[index];
            const auto empty=showEmptySequence?(index==pitch?juce::String{}:juce::String("0")):dash;
            field.show(value?(index==pitch?juce::String(pitchNames[static_cast<std::size_t>(*value)]):
                juce::String(static_cast<juce::int64>(*value))):empty,!notes.empty(),preserve);
        }
    }

private:
    void paint(juce::Graphics& g) override {g.fillAll(segmentPageColour);}
    void resized() override {
        pitchLabel_.setBounds(16,13,78,17);
        fields_[pitch].place(106,13,40,16,true);
        fields_[octave].place(151,13,37,16);
        const auto velocityX=std::min(264,getWidth()-42);
        velocityLabel_.setBounds(velocityX-46,13,44,17);
        fields_[velocity].place(velocityX,13,42,16);
        constexpr std::array x{99,155,198,248};
        constexpr std::array widths{51,37,43,43};
        for(std::size_t column=0;column<x.size();++column)columns_[column].setBounds(x[column],50,widths[column],15);
        for(std::size_t row=0;row<times_.size();++row){
            const auto y=68+static_cast<int>(row)*20;
            times_[row].setBounds(11,y,86,16);
            for(std::size_t column=0;column<x.size();++column)
                fields_[start+row*4+column].place(x[column],y,widths[column],16);
        }
        const auto belongsY=68+static_cast<int>(times_.size())*20;
        belongsLabel_.setBounds(11,belongsY,86,16);
        fields_[belongsBar].place(x[0],belongsY,widths[0],16);
        fields_[belongsBeat].place(x[1],belongsY,widths[1],16);
    }

    std::array<PropertyNumberField,fieldCount> fields_;
    juce::Label pitchLabel_,velocityLabel_,belongsLabel_;
    std::array<juce::Label,4> columns_;
    std::array<juce::Label,3> times_;
};
class ProducerProperties::CurvePanel final : public juce::Component {
public:
    enum Field : std::size_t { start, end=start+4, duration=end+4, resetDuration=duration+4,
                              startValue=resetDuration+4, endValue, resetValue, count };
    CurvePanel() {
        const char* columnNames[]{"Bar","Beat","Grid","Tick"};
        const char* rowNames[]{"Start Time","End Time","Duration","Reset Duration"};
        for(std::size_t i=0;i<columns_.size();++i) {
            addLabel(columns_[i],columnNames[i]);
            addLabel(rowLabels_[i],rowNames[i]);
        }
        addLabel(startLabel_,"Start Value");addLabel(endLabel_,"End Value");
        addLabel(resetLabel_,"Reset Value");addLabel(typeLabel_,"Type");
        addLabel(variationPitch_, "");
        addLabel(explanation_,"");
        const char* valueNames[]{"Start Value","End Value","Reset Value"};
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            const auto name=i<startValue?juce::String(rowNames[i/4])+" "+columnNames[i%4]:juce::String(valueNames[i-startValue]);
            field.setup(*this,name,true,true);
            field.editor.setFont(juce::FontOptions(11.0f));
            field.editor.setInputRestrictions(12,"0123456789-");
            field.editor.submit=[this,i](int delta){
                const auto& input=fields_[i];
                const auto text=input.editor.getText();
                if(commit&&(delta||text!=input.saved))commit(i,text,delta,false);
            };
            field.editor.cancel=[this]{if(cancel)cancel();};
            if(i==startValue||i==endValue)field.editor.onTextChange=[this,i]{
                auto& input=fields_[i];
                const auto text=input.editor.getText();
                const auto digits=text.startsWithChar('-')?text.substring(1):text;
                if(liveEndpoints_&&input.editor.hasKeyboardFocus(false)&&commit&&text!=input.saved&&
                   digits.isNotEmpty()&&digits.containsOnly("0123456789"))commit(i,text,0,true);
            };
        }
        type_.setTitle(TRANS("Type"));
        type_.addItemList({"Sine","Logarithmic","Exponential","Instant","Linear"},1);
        type_.onChange=[this]{if(change&&type_.getSelectedId()>0)change("curve.shape",juce::String(5-type_.getSelectedId()));};
        enableReset_.onClick=[this]{if(change)change("curve.resetEnabled",enableReset_.getToggleState()?"1":"0");};
        addAndMakeVisible(type_);addAndMakeVisible(enableReset_);
        addChildComponent(flipVertical_);addChildComponent(flipHorizontal_);
        flipVertical_.onClick=[this]{if(change)change("curve.flipVertical",{});};
        flipHorizontal_.onClick=[this]{if(change)change("curve.flipHorizontal",{});};
        for(std::size_t i=0;i<variationButtons_.size();++i){
            auto& item=variationButtons_[i];
            item.setButtonText(juce::String(i+1));
            item.setTitle("Variation "+juce::String(i+1));
            item.onClick=[this]{
                std::uint32_t mask=0;
                for(std::size_t index=0;index<variationButtons_.size();++index)
                    if(variationButtons_[index].getToggleState())mask|=std::uint32_t{1}<<index;
                if(change)change(variationPitch_.isVisible()?"patternNote.variations":"curve.variations",juce::String(mask));
            };
            addChildComponent(item);
        }
    }

    std::function<void(std::size_t,const juce::String&,int,bool)> commit;
    std::function<void(const char*,const juce::String&)> change;
    std::function<void()> cancel;
    static int heightFor(bool reset) {return reset?128:126;}

    static std::array<Tick,4> values(const music::MeterMap& map,const music::Curve& curve,std::size_t row) {
        if(row==start||row==end)return NotePanel::timeValues(map,row==start?curve.time:curve.time+curve.duration,true);
        return NotePanel::durationValues(NotePanel::durationMeter(map,curve.time),row==duration?curve.duration:curve.resetDuration);
    }

    void update(std::span<const dm::CurveRef> refs,const music::MeterMap& map,bool resetPage,bool preserve,bool pattern=false) {
        variationPage_=false;
        variationPitch_.setVisible(false);
        resetPage_=resetPage;
        const bool editable=!refs.empty()&&std::ranges::all_of(refs,[](const auto& ref){return ref.supported;});
        const bool single=editable&&refs.size()==1;
        const bool resets=!refs.empty()&&std::ranges::all_of(refs,[](const auto& ref){return (ref.curve.flags&1)!=0;});
        const bool sequenceCutoff=!pattern&&!refs.empty()&&std::ranges::all_of(refs,[](const auto& ref){
            const auto c=ref.curve.controller;
            return c.type==3||(c.type==4&&c.data==11);
        });
        explanation_.setText(sequenceCutoff?
            "Reset applies when playback cuts the curve during the curve\nor within the Reset Duration after it ends.":
            "Reset returns the controller to the Reset Value when the\ncurve is cut off or the Reset Duration expires.",juce::dontSendNotification);
        liveEndpoints_=single&&!pattern&&!resetPage;
        const auto mixed=[](const auto& value){return value?juce::String(static_cast<juce::int64>(*value)):
            juce::String::fromUTF8("—");};
        std::array<std::optional<Tick>,count> common;
        std::optional<int> shape;
        for(std::size_t i=0;i<refs.size();++i){
            const auto& curve=refs[i].curve;
            std::array<Tick,count> current;
            for(std::size_t row=0;row<4;++row){
                const auto numbers=values(map,curve,row*4);
                std::copy(numbers.begin(),numbers.end(),current.begin()+row*4);
            }
            current[startValue]=curve.start;current[endValue]=curve.end;current[resetValue]=curve.reset;
            for(std::size_t field=0;field<current.size();++field){
                if(i==0)common[field]=current[field];
                else if(common[field]!=current[field])common[field].reset();
            }
            if(i==0)shape=curve.shape;
            else if(shape!=curve.shape)shape.reset();
        }
        for(std::size_t row=0;row<4;++row){
            for(std::size_t column=0;column<4;++column){
                const auto value=row==3&&!resets?std::nullopt:common[row*4+column];
                fields_[row*4+column].show(refs.empty()?juce::String{}:mixed(value),single&&(row!=3||resets),preserve);
            }
            rowLabels_[row].setVisible(resetPage==(row==3));
        }
        for(std::size_t i=startValue;i<count;++i){
            const auto value=i==resetValue&&!resets?std::nullopt:common[i];
            fields_[i].show(refs.empty()?juce::String{}:mixed(value),single&&(i!=resetValue||resets),preserve);
        }
        for(std::size_t i=0;i<fields_.size();++i){
            const bool visible=resetPage==((i>=resetDuration&&i<startValue)||i==resetValue);
            for(auto* control:std::initializer_list<juce::Component*>{&fields_[i].editor,&fields_[i].up,&fields_[i].down})
                control->setVisible(visible);
        }
        for(auto* control:std::initializer_list<juce::Component*>{&type_,&typeLabel_,&startLabel_,&endLabel_})
            control->setVisible(!resetPage);
        resetLabel_.setVisible(resetPage);enableReset_.setVisible(resetPage);explanation_.setVisible(resetPage);
        enableReset_.setEnabled(single);enableReset_.setToggleState(resets,juce::dontSendNotification);
        type_.setEnabled(single);
        type_.setTextWhenNothingSelected(refs.empty()?juce::String{}:juce::String::fromUTF8("—"));
        type_.setSelectedId(shape?5-*shape:0,juce::dontSendNotification);
        for(auto& item:variationButtons_)item.setVisible(false);
        for(auto& label:columns_)label.setVisible(true);
        flipVertical_.setVisible(!resetPage);flipVertical_.setEnabled(editable);
        flipHorizontal_.setVisible(!resetPage);
        flipHorizontal_.setEnabled(editable&&std::ranges::any_of(refs,[](const auto& ref){return ref.curve.shape!=1;}));
        resized();
    }
    void updateVariations(std::optional<std::uint32_t> mask,const juce::String& pitch={}) {
        variationPage_=true;
        liveEndpoints_=false;
        for(auto* child:getChildren())child->setVisible(false);
        variationPitch_.setText(pitch.isEmpty()?juce::String{}:pitch+" belongs to the following variation(s)",
                                juce::dontSendNotification);
        variationPitch_.setVisible(pitch.isNotEmpty());
        for(std::size_t i=0;i<variationButtons_.size();++i){
            auto& item=variationButtons_[i];
            item.setVisible(true);item.setEnabled(mask.has_value());
            item.setToggleState((mask.value_or(0)&(std::uint32_t{1}<<i))!=0,juce::dontSendNotification);
        }
        resized();
    }

private:
    void addLabel(juce::Label& label,const char* text){
        label.setText(TRANS(text),juce::dontSendNotification);label.setFont(juce::FontOptions(11.0f));
        label.setBorderSize({0,0,0,0});addAndMakeVisible(label);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xffa0a0a0));
        g.drawRect(4,3,getWidth()-8,variationPage_?(variationPitch_.isVisible()?121:100):resetPage_?89:78);
    }
    void resized() override {
        const int width=getWidth(), left=91, cell=std::min(64,std::max(37,(width-left-10)/4));
        if(variationPage_){
            const auto step=(width-20)/8;
            const auto top=variationPitch_.isVisible()?32:12;
            variationPitch_.setBounds(10,8,width-20,18);
            for(std::size_t i=0;i<variationButtons_.size();++i)
                variationButtons_[i].setBounds(10+static_cast<int>(i%8)*step,top+22*static_cast<int>(i/8),step,18);
            return;
        }
        for(std::size_t i=0;i<columns_.size();++i){
            const int x=left+static_cast<int>(i)*cell;
            columns_[i].setBounds(x,resetPage_?44:5,cell-6,14);
            for(std::size_t row=0;row<4;++row)
                fields_[row*4+i].place(x,row==3?59:19+20*static_cast<int>(row),cell-6,16);
        }
        for(std::size_t row=0;row<4;++row)rowLabels_[row].setBounds(13,row==3?59:19+20*static_cast<int>(row),78,16);
        startLabel_.setBounds(5,84,66,16);fields_[startValue].place(70,84,58,16);
        endLabel_.setBounds(5,104,66,16);fields_[endValue].place(70,104,58,16);
        constexpr int typeWidth=114;
        const auto typeLeft=std::clamp(width-typeWidth-3,183,234);
        typeLabel_.setBounds(typeLeft-42,84,40,16);
        type_.setBounds(typeLeft,84,std::clamp(width-typeLeft-3,70,typeWidth),16);
        flipVertical_.setBounds(width-166,104,79,18);
        flipHorizontal_.setBounds(width-84,104,81,18);
        enableReset_.setBounds(12,5,100,16);
        resetLabel_.setBounds(13,25,78,16);fields_[resetValue].place(left,25,58,16);
        explanation_.setBounds(8,94,width-16,31);
    }
    std::array<PropertyNumberField,count> fields_;
    std::array<juce::Label,4> columns_,rowLabels_;
    juce::Label startLabel_,endLabel_,resetLabel_,typeLabel_,explanation_,variationPitch_;
    ProducerListComboBox type_{11, 5};
    ProducerCheckBox enableReset_{TRANS("Enable Reset")};
    ProducerDialogButton flipVertical_{TRANS("Flip Vertical")},flipHorizontal_{TRANS("Flip Horizontal")};
    std::array<ProducerCheckBox,32> variationButtons_;
    bool resetPage_=false,variationPage_=false,liveEndpoints_=false;
};

class ProducerProperties::SwitchPointPanel final : public juce::Component {
public:
    SwitchPointPanel(){
        enterChord_.setTitle(TRANS("Enter Trigger only with Chord Change"));
        exitChord_.setTitle(TRANS("Exit Trigger only with Chord Change"));
        for(auto* component:std::initializer_list<juce::Component*>{
                &enter_,&exit_,&enterChord_,&exitChord_,&group_,&description_})addAndMakeVisible(*component);
        description_.setFont(juce::FontOptions(11.0f));
        description_.setBorderSize({0,0,0,0});
        enter_.onClick=[this]{editDirection(false);};
        exit_.onClick=[this]{editDirection(true);};
        enterChord_.onClick=[this]{editTrigger(false);};
        exitChord_.onClick=[this]{editTrigger(true);};
        for(std::size_t i=0;i<variations_.size();++i){
            auto& item=variations_[i];
            item.setButtonText(juce::String(i+1));
            item.setTitle("Variation "+juce::String(i+1));
            item.onClick=[this,i]{editVariation(i);};
            addAndMakeVisible(item);
        }
    }
    std::function<void(const std::vector<dm::StyleSwitchPoint>&)> change;
    void update(const std::vector<dm::StyleSwitchPoint>& values){
        points_=values;
        setCheckFromSelection(enter_,[](const auto& point){return point.enter!=0;});
        setCheckFromSelection(exit_,[](const auto& point){return point.exit!=0;});
        setTrigger(enterChord_,&dm::StyleSwitchPoint::enter,&dm::StyleSwitchPoint::enterChord);
        setTrigger(exitChord_,&dm::StyleSwitchPoint::exit,&dm::StyleSwitchPoint::exitChord);
        for(std::size_t i=0;i<variations_.size();++i){
            const auto bit=std::uint32_t{1}<<i;
            setCheckFromSelection(variations_[i],[bit](const auto& point){return (point.variations()&bit)!=0;});
        }
    }
private:
    void setCheckFromSelection(ProducerCheckBox& button,const auto& checked){
        const auto any=std::ranges::any_of(points_,checked);
        const auto all=!points_.empty()&&std::ranges::all_of(points_,checked);
        button.setEnabled(!points_.empty());
        button.setToggleState(all,juce::dontSendNotification);
        button.setMixed(any&&!all);
    }
    void setTrigger(ProducerCheckBox& button,std::uint32_t dm::StyleSwitchPoint::* direction,
        std::uint32_t dm::StyleSwitchPoint::* chord){
        const auto hasDirection=std::ranges::any_of(points_,[direction](const auto& point){return point.*direction!=0;});
        const auto any=std::ranges::any_of(points_,[chord](const auto& point){return point.*chord!=0;});
        const auto all=hasDirection&&std::ranges::all_of(points_,[=](const auto& point){
            return point.*direction!=0&&point.*chord==point.*direction;
        });
        button.setEnabled(hasDirection);
        button.setToggleState(all,juce::dontSendNotification);
        button.setMixed(any&&!all);
    }
    void editDirection(bool exit){
        if(points_.empty()||!change)return;
        auto values=points_;
        const auto enabled=exit?exit_.getToggleState():enter_.getToggleState();
        for(auto& value:values){
            auto& direction=exit?value.exit:value.enter;
            auto& chord=exit?value.exitChord:value.enterChord;
            direction=enabled?value.variations():0;
            chord&=direction;
        }
        change(values);
    }
    void editTrigger(bool exit){
        if(points_.empty()||!change)return;
        auto values=points_;
        const auto enabled=exit?exitChord_.getToggleState():enterChord_.getToggleState();
        for(auto& value:values)
            if(exit)value.exitChord=enabled?value.exit:0;
            else value.enterChord=enabled?value.enter:0;
        change(values);
    }
    void editVariation(std::size_t index){
        if(points_.empty()||!change)return;
        auto values=points_;
        const auto bit=std::uint32_t{1}<<index;
        const auto enabled=variations_[index].getToggleState();
        for(auto& value:values){
            const auto previous=value.variations();
            const auto mask=enabled?previous|bit:previous&~bit;
            if(!mask){update(points_);return;}
            const auto added=mask&~previous;
            const auto extend=[&](std::uint32_t& direction,std::uint32_t& chord){
                const auto newChord=direction&&chord==direction?added:0u;
                chord=(chord&mask)|newChord;
                direction=(direction&mask)|(direction?added:0u);
            };
            extend(value.enter,value.enterChord);
            extend(value.exit,value.exitChord);
        }
        change(values);
    }
    void resized() override {
        const auto half=getWidth()/2;
        enter_.setBounds(9,2,half-8,16);enterChord_.setBounds(9,18,half-8,16);
        exit_.setBounds(half+3,2,half-4,16);exitChord_.setBounds(half+3,18,half-4,16);
        const auto width=std::min(311,getWidth()-12);
        group_.setBounds(4,34,width,96);
        description_.setBounds(11,45,width-15,16);
        const auto cell=(width-14)/8;
        for(std::size_t i=0;i<variations_.size();++i)
            variations_[i].setBounds(12+static_cast<int>(i%8)*cell,62+static_cast<int>(i/8)*16,cell,15);
    }
    ProducerCheckBox enter_{TRANS("Enter")},exit_{TRANS("Exit")},enterChord_{TRANS("Trigger only with Chord Change")},
        exitChord_{TRANS("Trigger only with Chord Change")};
    juce::GroupComponent group_{"","Variations"};
    juce::Label description_{"","The selected marker(s) belongs to the following variation(s)"};
    std::array<ProducerCheckBox,32> variations_;
    std::vector<dm::StyleSwitchPoint> points_;
};

namespace {
class ClockTimeWarning final : public juce::DialogWindow {
public:
    explicit ClockTimeWarning(juce::Component& owner)
        : DialogWindow("Segment Designer", juce::Colour(0xfff0f0f0), false, false) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        message_.setFont(juce::FontOptions(11.0f));
        message_.setColour(juce::Label::textColourId, juce::Colours::black);
        message_.setBorderSize({0, 0, 0, 0});
        juce::Component::addAndMakeVisible(message_);
        juce::Component::addAndMakeVisible(ok_);
        ok_.isDefault = [] { return true; };
        ok_.onClick = [this] { closeButtonPressed(); };
        ok_.addShortcut(juce::KeyPress(juce::KeyPress::returnKey));
        auto* window = dynamic_cast<juce::TopLevelWindow*>(owner.getTopLevelComponent());
        auto* workspace = window ? window->getAssociatedComponent() : nullptr;
        centreAroundComponent(workspace ? workspace : &owner, 221, 122);
        desktop::addAppOwnedWindowToDesktop(*this, "Clock time warning");
    }

    void focusOk() { ok_.grabKeyboardFocus(); }

private:
    void closeButtonPressed() override { exitModalState(0); }

    void resized() override {
        DialogWindow::resized();
        message_.setBounds(62, 24, 151, 32);
        ok_.setBounds(getWidth() - 91, getHeight() - 33, 75, 23);
    }

    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "Clock time warning background", [&](juce::Graphics& g) {
            g.fillAll(juce::Colour(0xfff0f0f0));
            g.setColour(juce::Colours::white);
            g.fillRect(getLocalBounds().withHeight(79));
            desktop::drawControlIcon(g, "invalid-number", 20, 26);
        });
    }

    struct Message final : juce::Label {
        Message() : juce::Label({}, "Enter a nonnegative number.") {}
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, getLocalBounds(), "Clock time warning message",
                [this](juce::Graphics& g) { juce::Label::paint(g); });
        }
    } message_;
    ProducerDialogButton ok_{"OK"};
};
}

class ProducerProperties::LoopPanel final : public juce::Component {
    using Change=std::function<void(dm::SegmentLoopSettings&,const dm::SegmentView&)>;
    using Number=PropertyNumberField;
    static constexpr int stackedClockOffset=49;
    static constexpr int musicOffset=49;
    static constexpr int musicHeight=84;
    static constexpr int errorHeight=34;
    static constexpr Tick maximumRepeat=32767;

public:
    LoopPanel() {
        for(auto* box:{&repeatGroup_,&clockGroup_,&musicGroup_})addAndMakeVisible(*box);
        for(auto* button:std::initializer_list<juce::Button*>{&infinite_,&clock_,&reset_})addAndMakeVisible(*button);
        clock_.setTitle(TRANS("Clock Time Looping"));
        repeat_.setup(*this,"Repeat",true,true);
        repeat_.editor.setExplicitFocusOrder(1);
        infinite_.setExplicitFocusOrder(2);
        clock_.setExplicitFocusOrder(3);
        reset_.setExplicitFocusOrder(14);
        listen(repeat_,[](auto& loop,const auto&,const auto& input,int delta){
            const auto value=integer(input,0,9999999999LL);
            if(delta>0&&value>maximumRepeat&&value==loop.repeats)return;
            loop.repeats=static_cast<std::uint32_t>(std::clamp<Tick>(value+delta,0,maximumRepeat));
        });
        infinite_.onClick=[this]{
            if(commit)commit([this](auto& loop,const auto&){loop.repeats=infinite_.getToggleState()?UINT32_MAX:finiteRepeats_;});
            infinite_.grabKeyboardFocus();
        };
        clock_.onClick=[this]{
            if(commit)commit([this](auto& loop,const auto&){loop.clock=clock_.getToggleState();});
            if(clockFields_[0].editor.isEnabled())clockFields_[0].editor.grabKeyboardFocus();
            else clock_.grabKeyboardFocus();
        };
        reset_.onClick=[this]{
            if(commit)commit([](auto& loop,const auto& segment){
                // The original resets the musical bounds even while Clock Time is selected.
                loop.start=0;
                loop.end=segment.length;
            });
            if(reset_.isShowing()&&reset_.isEnabled())reset_.grabKeyboardFocus();
        };
        const char* names[]{"Bar","Beat","Grid","Tick"};
        for(std::size_t column=0;column<headings_.size();++column){
            headings_[column].setText(names[column],juce::dontSendNotification);
            headings_[column].setFont(juce::FontOptions(11.0f));
            addAndMakeVisible(headings_[column]);
        }
        for(std::size_t row=0;row<2;++row){
            musicLabels_[row].setFont(juce::FontOptions(11.0f));
            clockLabels_[row].setFont(juce::FontOptions(11.0f));
            addAndMakeVisible(musicLabels_[row]);addAndMakeVisible(clockLabels_[row]);
            const juce::String title=row?"End":"Start";
            auto& clockField=clockFields_[row];
            clockField.setup(*this,"Clock Time "+title+" (ms)",false);
            clockField.editor.setFont(juce::FontOptions(10.5f));
            clockField.editor.setIndents(3,1);
            clockField.editor.setInputRestrictions(20,"-0123456789.");
            clockField.editor.setExplicitFocusOrder(4+static_cast<int>(row));
            clockField.editor.cancel=[this]{if(cancel)cancel();};
            clockField.editor.submit=[this,row](int delta){submitClock(row,delta);};
            for(std::size_t column=0;column<4;++column){
                auto& number=musicFields_[row][column];
                number.setup(*this,"Loop "+title+" "+names[column],true,true);
                number.editor.insetFrame=true;
                number.editor.setFont(juce::FontOptions(11.0f));
                number.editor.setExplicitFocusOrder(6+static_cast<int>(row*4+column));
                listen(number,[this,row,column](auto& loop,const auto& segment,const auto& input,int delta){
                    if(segment.length<=0)throw std::runtime_error("Music Time Looping requires a positive Segment length");
                    const auto map=dm::segmentPropertyMeter(segment);
                    const auto end=loop.end?loop.end:segment.length;
                    const auto current=row?end:musicStartForDisplay(loop.start);
                    const auto p=map.gridPosition(current);
                    std::array<Tick,4> values{p.measure,p.beat,p.grid,p.tick};
                    values[column]=integer(input,0,9999999999LL)+delta;
                    const auto time=clampGridPosition(map,values,segment.length-(row?0:1));
                    if(time==current)return;

                    if(row){
                        loop.end=time;
                        if(time<=loop.start){
                            const auto displayStart=std::max<Tick>(0,time-1);
                            const auto cellEnd=std::min(map.boundaryAtOrAfter(time+1,music::Pulse::grid),segment.length);
                            // A strictly earlier End on a grid boundary is confirmed using the
                            // preceding cell, while the native file keeps the last tick of End's cell.
                            if(time>0&&time<loop.start&&map.gridPosition(time).tick==0&&cellEnd>time+1){
                                loop.start=cellEnd-1;
                                earlierEnd_=EarlierEnd{displayStart,document_,revision_+1};
                            }else loop.start=displayStart;
                            loop.end=std::max<Tick>(1,time);
                        }
                    }else{
                        loop.start=time;
                        if(time>=end)loop.end=time+1;
                    }
                });
            }
        }
        addAndMakeVisible(error_);
        error_.setColour(juce::Label::textColourId,juce::Colour(0xff821b14));
        error_.setJustificationType(juce::Justification::topLeft);
    }
    std::function<void(Change)> commit;
    std::function<void()> cancel;
    static int heightFor(int width,bool hasError){
        return clockTop(width)+musicOffset+musicHeight+(hasError?errorHeight:0);
    }
    void focusFirst(){
        if(repeat_.editor.isEnabled())repeat_.editor.grabKeyboardFocus();
        else infinite_.grabKeyboardFocus();
    }
    void clearEarlierEnd(){earlierEnd_.reset();}
    void update(const producer::project::Document& document,std::optional<std::uint32_t> finite,
                const juce::String& error,bool preserve){
        document_=&document;
        revision_=document.revision();
        if(earlierEnd_&&(earlierEnd_->document!=document_||earlierEnd_->revision!=revision_))clearEarlierEnd();
        const auto& segment=document.segment();
        finiteRepeats_=finite.value_or(0);
        const auto loop=dm::segmentLoop(segment);
        const auto map=dm::segmentPropertyMeter(segment);
        const bool infinite=loop.repeats==UINT32_MAX;
        infinite_.setToggleState(infinite,juce::dontSendNotification);
        clock_.setToggleState(loop.clock,juce::dontSendNotification);
        repeat_.show(finite?juce::String(*finite):juce::String{},!infinite,preserve);
        const auto end=loop.end==0&&loop.repeats!=0?segment.length:loop.end;
        const music::GridPosition positions[]{map.gridPosition(musicStartForDisplay(loop.start)),map.gridPosition(end)};
        for(std::size_t row=0;row<2;++row){
            const auto& p=positions[row];
            const Tick values[]{p.measure,p.beat,p.grid,p.tick};
            for(std::size_t column=0;column<4;++column)
                musicFields_[row][column].show(juce::String(static_cast<juce::int64>(values[column])),!loop.clock&&loop.repeats,preserve);
            clockFields_[row].show(clockText(row?loop.clockEnd:loop.clockStart),loop.clock&&loop.repeats,preserve);
        }
        reset_.setEnabled(loop.repeats!=0);
        error_.setText(error,juce::dontSendNotification);
    }
    void resized() override {
        const int clockY=clockTop(getWidth());
        const int repeatWidth=147;
        const int clockLeft=clockY>0?0:repeatWidth+7;
        const int musicY=clockY+musicOffset;
        repeatGroup_.setBounds(6,8,repeatWidth-6,39);
        repeat_.place(22,23,52,16);infinite_.setBounds(87,21,58,20);
        clockGroup_.setBounds(clockLeft,clockY+8,getWidth()-clockLeft,39);
        clock_.setBounds(clockLeft+10,clockY+21,20,20);
        const int half=(getWidth()-clockLeft-43)/2;
        for(std::size_t row=0;row<2;++row){
            const int x=clockLeft+33+static_cast<int>(row)*half;
            const int labelWidth=row?26:33;
            const int fieldRight=row?getWidth()-5:x+half-2;
            clockLabels_[row].setBounds(x,clockY+23,labelWidth,16);
            clockFields_[row].place(x+labelWidth,clockY+23,fieldRight-x-labelWidth,16);
        }
        musicGroup_.setBounds(6,musicY,getWidth()-6,musicHeight);
        const int left=102,cell=std::min(57,(getWidth()-left-9)/4);
        for(std::size_t column=0;column<4;++column){
            const int x=left+static_cast<int>(column)*cell;
            headings_[column].setBounds(x,musicY+10,cell,14);
            for(std::size_t row=0;row<2;++row)musicFields_[row][column].place(x,musicY+25+static_cast<int>(row)*20,cell-10,17);
        }
        for(std::size_t row=0;row<2;++row)musicLabels_[row].setBounds(34,musicY+25+static_cast<int>(row)*20,left-37,17);
        reset_.setBounds((getWidth()+left)/2-98,musicY+67,152,16);
        error_.setBounds(2,musicY+musicHeight,getWidth()-4,errorHeight);
    }
private:
    struct EarlierEnd {
        Tick displayedStart;
        const producer::project::Document* document;
        std::uint64_t revision;
    };
    Tick musicStartForDisplay(Tick saved) const {return earlierEnd_?earlierEnd_->displayedStart:saved;}
    void visibilityChanged() override {if(!isVisible())clearEarlierEnd();}
    static int clockTop(int width){return width<345?stackedClockOffset:0;}
    void submitClock(std::size_t row,int delta){
        auto& field=clockFields_[row];
        const auto input=field.editor.getText();
        if(!commit||clockWarningOpen_||!field.editor.isEnabled()||(!delta&&input==field.saved))return;
        if(input.trimStart().startsWithChar('-')){
            clockWarningOpen_=true;
            auto* warning = new ClockTimeWarning(*this);
            warning->enterModalState(true, juce::ModalCallbackFunction::create(
                [safe=juce::Component::SafePointer<LoopPanel>(this),row,input](int){
                    if(!safe)return;
                    auto& editor=safe->clockFields_[row].editor;
                    if(editor.isShowing()&&editor.isEnabled()&&editor.getText()==input){
                        editor.grabKeyboardFocus();
                        editor.selectAll();
                    }
                    safe->clockWarningOpen_=false;
                }), true);
            warning->focusOk();
            return;
        }
        commit([row,input,delta](auto& loop,const auto&){
            const auto value=parseClock(input);
            if(delta<0&&value<10000)throw std::runtime_error("Clock Time must be nonnegative");
            (row?loop.clockEnd:loop.clockStart)=value+static_cast<std::int64_t>(delta)*10000;
        });
    }
    template<class F>void listen(Number& number,F apply){
        number.editor.cancel=[this]{if(cancel)cancel();};
        number.editor.submit=[this,&number,apply](int delta){
            const auto input=number.editor.getText();
            if(commit&&number.editor.isEnabled()&&(delta||input!=number.saved))commit([&](auto& loop,const auto& segment){apply(loop,segment,input,delta);});
        };
    }
    static juce::String clockText(std::uint64_t reference){
        auto text=juce::String(std::to_string(reference/10000));
        if(const auto fraction=reference%10000)text+="."+juce::String(static_cast<int>(fraction)).paddedLeft('0',4).trimCharactersAtEnd("0");
        return text;
    }
    static std::uint64_t parseClock(const juce::String& raw){
        const auto input=raw.trim();
        const auto whole=input.upToFirstOccurrenceOf(".",false,false);
        const auto fractional=input.fromFirstOccurrenceOf(".",false,false);
        if(!whole.containsOnly("0123456789")||fractional.length()>4||!fractional.containsOnly("0123456789"))
            throw std::runtime_error("Enter milliseconds with up to four decimal places");
        const auto milliseconds=integer(whole,0,INT64_MAX/10000);
        return std::uint64_t(milliseconds)*10000+static_cast<unsigned>(fractional.paddedRight('0',4).getIntValue());
    }
    ProducerGroupFrame repeatGroup_{TRANS("Repeat")},clockGroup_{TRANS("Clock Time Looping (Mils)")},musicGroup_{TRANS("Music Time Looping")};
    ProducerCheckBox infinite_{TRANS("Infinite")},clock_;
    ProducerDialogButton reset_{TRANS("Reset Loop to Entire Segment")};
    std::array<juce::Label,2> musicLabels_{juce::Label{"","Loop Start"},juce::Label{"","Loop End"}};
    std::array<juce::Label,2> clockLabels_{juce::Label{"","Start"},juce::Label{"","End"}};
    std::array<juce::Label,4> headings_;
    std::array<std::array<Number,4>,2> musicFields_;
    std::array<Number,2> clockFields_;
    Number repeat_;
    juce::Label error_;
    std::uint32_t finiteRepeats_=0;
    const producer::project::Document* document_=nullptr;
    std::uint64_t revision_=0;
    std::optional<EarlierEnd> earlierEnd_;
    bool clockWarningOpen_=false;
};
class ProducerProperties::MotifPanel final : public juce::Component {
    static constexpr auto boundaryMask=dm::segmentBoundaryMask|dm::triggerAlign;
    static constexpr std::array<std::uint32_t,8> boundaries{0,dm::triggerGrid,dm::triggerBeat,dm::triggerBar,
        dm::triggerSegmentEnd,dm::triggerAlign|dm::triggerBeat,dm::triggerAlign|dm::triggerBar,dm::triggerAlign|dm::triggerSegmentEnd};
    static constexpr std::array<const char*,4> units{"Bar","Beat","Grid","Tick"};
public:
    using Edit=std::function<void(producer::formats::Chunk&,std::size_t)>;
    std::function<void(const std::string&,const Edit&)> commit;
    std::function<void()> requestLength;
    std::function<void(juce::Rectangle<int>)> revealBoundaryGroup;
    MotifPanel(){
        for(auto& page:pages_)addChildComponent(page);
        for(auto* c:std::initializer_list<juce::Component*>{&nameLabel_,&name_,&lengthLabel_,&length_,
                &measures_,&resetOrder_,&startGroup_})
            pages_[0].addAndMakeVisible(c);
        for(auto* label:{&nameLabel_,&lengthLabel_,&measures_})label->setFont(juce::FontOptions(11));
        name_.setTitle(TRANS("Motif Name"));
        name_.setFont(juce::FontOptions(11));
        name_.setIndents(3,1);
        name_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        name_.setSelectAllWhenFocused(true);
        name_.setExplicitFocusOrder(1);
        name_.onReturnKey=name_.onFocusLost=[this]{
            if(updating_||!name_.isShowing()||name_.getText()==juce::String(state_.name))return;
            changeNameOrLength(name_.getText().toStdString(),state_.settings.measures);
        };
        name_.onEscapeKey=[this]{name_.setText(state_.name,juce::dontSendNotification);};
        length_.setExplicitFocusOrder(2);
        length_.onClick=[this]{if(requestLength)requestLength();};
        resetOrder_.setExplicitFocusOrder(3);
        resetOrder_.onClick=[this]{
            commit("Motif Variation Order",[reset=resetOrder_.getToggleState()](auto& root,auto index){dm::setStyleVariationReset(root,index,reset);});
        };
        for(auto* c:std::initializer_list<juce::Component*>{&repeatLabel_,&infinite_,&loopGroup_,&resetLoop_})
            pages_[1].addAndMakeVisible(c);
        repeatLabel_.setFont(juce::FontOptions(11));
        setupNumber(repeats_,pages_[1],"Motif Repeats",1);
        infinite_.setExplicitFocusOrder(2);
        resetLoop_.setExplicitFocusOrder(11);
        listen(repeats_,[this](const auto& input,int delta){
            constexpr Tick maximum=UINT32_MAX-1;
            const auto value=static_cast<std::uint32_t>(std::clamp(integer(input,0,maximum)+delta,Tick{0},maximum));
            if(value==settings_.repeats)return;
            editSettings("Motif Repeats",[value](auto& settings){settings.repeats=value;});
        });
        infinite_.onClick=[this]{
            const auto repeats=infinite_.getToggleState()?UINT32_MAX:finiteRepeats_;
            editSettings("Motif Infinite Loop",[repeats](auto& settings){settings.repeats=repeats;});
        };
        resetLoop_.onClick=[this]{editSettings("Reset Motif Loop",[](auto& settings){settings.loopStart=settings.loopEnd=0;});};
        const char* timeNames[]{"Start at","Start:","End:"};
        const char* titles[]{"Motif Start","Motif Loop Start","Motif Loop End"};
        for(std::size_t row=0;row<times_.size();++row){
            auto& page=pages_[row==0?0:1];
            timeLabels_[row].setText(timeNames[row],juce::dontSendNotification);
            timeLabels_[row].setFont(juce::FontOptions(11));
            page.addAndMakeVisible(timeLabels_[row]);
            for(std::size_t column=0;column<units.size();++column){
                if(row<2){
                    headings_[row][column].setText(units[column],juce::dontSendNotification);
                    headings_[row][column].setFont(juce::FontOptions(11));
                    page.addAndMakeVisible(headings_[row][column]);
                }
                auto& field=times_[row][column];
                const int focusOrder=(row==0?4:row==1?3:7)+static_cast<int>(column);
                setupNumber(field,page,juce::String(titles[row])+" "+units[column],focusOrder);
                field.editor.submitOnFocusLoss=false;
                field.editor.setTooltip(TRANS("Press Return to apply the position. Escape restores the saved position."));
                field.editor.submit=[this,row,column](int delta){
                    if(updating_||!times_[row][column].editor.isEnabled())return;
                    if(!delta&&std::none_of(times_[row].begin(),times_[row].end(),[](const auto& number){
                        return number.editor.getText()!=number.saved;
                    }))return;
                    try{changeTime(row,column,delta);}
                    catch(const std::exception& e){restoreTime(row);if(failure)failure(e.what());}
                };
                field.editor.cancel=[this,row]{restoreTime(row);};
            }
        }
        for(auto* c:std::initializer_list<juce::Component*>{&boundaryName_,&boundaryGroup_,&markerFallback_,
                &marker_,&inherit_,&boundary_,&align_,&cut_,&timing_})
            pages_[2].addAndMakeVisible(c);
        boundaryName_.setFont(juce::FontOptions(11));
        boundaryName_.setBorderSize({0,1,0,1});
        boundaryName_.setColour(juce::Label::outlineColourId,juce::Colour(0xffa0a0a0));
        markerFallback_.setFont(juce::FontOptions(11));
        marker_.setExplicitFocusOrder(1);
        inherit_.setExplicitFocusOrder(2);
        boundary_.setExplicitFocusOrder(3);
        align_.setExplicitFocusOrder(4);
        cut_.setExplicitFocusOrder(5);
        timing_.setExplicitFocusOrder(6);
        boundary_.setTitle(TRANS("Motif Performance Boundary"));
        boundary_.addItemList({"Immediate","Grid","Beat","Barline","End of Segment","Align to Beat","Align to Barline","Align to Segment"},1);
        boundary_.onChange=[this]{
            const auto id=boundary_.getSelectedId();
            if(!id||updating_)return;
            const auto mode=boundaries.at(static_cast<std::size_t>(id-1));
            changeFlags("Motif Performance Boundary",boundaryMask|(mode&dm::triggerAlign?0:dm::validStartMask),mode);
        };
        marker_.onClick=[this]{changeFlags("Motif Play Marker",dm::triggerMarker,marker_.getToggleState()?dm::triggerMarker:0);};
        inherit_.onClick=[this]{changeFlags("Motif Default Boundary",dm::triggerDefault,inherit_.getToggleState()?dm::triggerDefault:0);};
        align_.onChange=[this](int index){
            changeFlags("Motif Align Options",dm::validStartMask,alignOptions.at(static_cast<std::size_t>(index)));
        };
        cut_.onChange=[this](int index){
            changeFlags("Motif Cut Off",dm::segmentInvalidationMask,cutOffFlags.at(static_cast<std::size_t>(index)));
        };
        timing_.onChange=[this](int index){
            changeFlags("Motif Timing",dm::triggerAfterPrepare,index==0?0:dm::triggerAfterPrepare);
        };
        for(auto* group:{&cut_,&timing_})group->onFocus=[this](juce::Rectangle<int> bounds){
            if(revealBoundaryGroup)revealBoundaryGroup(getLocalArea(&pages_[2],bounds).translated(getX(),getY()));
        };
    }
    void resetRepeatMemory(){finiteRepeats_=0;}
    juce::String name() const{return state_.name;}
    unsigned length() const noexcept{return state_.settings.measures;}
    void changeLength(unsigned measures){changeNameOrLength(state_.name,measures);}
    void focusLength(){if(length_.isShowing())length_.grabKeyboardFocus();}
    void focusLoopFirst(){
        if(repeats_.editor.isEnabled()){
            repeats_.editor.grabKeyboardFocus();
            repeats_.editor.selectAll();
        }else infinite_.grabKeyboardFocus();
    }
    void focusBoundaryFirst(){marker_.grabKeyboardFocus();}
    void show(const dm::StylePattern& pattern,int page,bool preserveText){
        const juce::ScopedValueSetter guard(updating_,true);
        state_=pattern;settings_=pattern.motif.value_or(dm::StyleMotifSettings{});
        lengthTicks_=dm::stylePatternLength(state_.settings.meter,state_.settings.measures);
        const auto& meter=state_.settings.meter;
        beatTicks_=music::clocksPerQuarter*4/meter.denominator;
        grids_=std::min<Tick>(meter.grids,beatTicks_);
        for(std::size_t i=0;i<pages_.size();++i)pages_[i].setVisible(static_cast<int>(i)==page);
        if(!preserveText||!name_.hasKeyboardFocus(false))name_.setText(pattern.name,juce::dontSendNotification);
        length_.setButtonText(juce::String(pattern.settings.measures));
        length_.setTitle("Motif Length in Measures: "+length_.getButtonText());
        resetOrder_.setToggleState(pattern.resetVariationOnPlay,juce::dontSendNotification);
        const bool infinite=settings_.repeats==UINT32_MAX,looping=settings_.repeats>0;
        if(!infinite)finiteRepeats_=settings_.repeats;
        infinite_.setToggleState(infinite,juce::dontSendNotification);
        repeats_.show(juce::String(finiteRepeats_),!infinite,preserveText);
        resetLoop_.setEnabled(looping);
        for(std::size_t row=0;row<times_.size();++row){
            const auto values=position(row);
            for(std::size_t column=0;column<units.size();++column)
                times_[row][column].show(juce::String(static_cast<juce::int64>(values[column])),row==0||looping,preserveText);
        }
        const auto flags=settings_.resolution;
        const bool inherit=(flags&dm::triggerDefault)!=0,aligned=(flags&dm::triggerAlign)!=0&&!inherit;
        boundaryName_.setText(pattern.name,juce::dontSendNotification);
        boundary_.setSelectedId(choice(boundaries,flags&boundaryMask),juce::dontSendNotification);
        boundary_.setTextWhenNothingSelected(TRANS("Stored boundary"));
        boundary_.setEnabled(!inherit);
        marker_.setToggleState((flags&dm::triggerMarker)!=0,juce::dontSendNotification);
        markerFallback_.setVisible(marker_.getToggleState());
        inherit_.setToggleState(inherit,juce::dontSendNotification);
        align_.showSelection(radioChoice(alignOptions,flags&dm::validStartMask),aligned);
        cut_.showSelection(radioChoice(cutOffFlags,flags&dm::segmentInvalidationMask),true);
        timing_.showSelection((flags&dm::triggerAfterPrepare)?1:0);
    }
    static int heightForPage(int page) {return page<2?138:160;}
    void resized() override {
        const auto width=getWidth();
        for(auto& page:pages_)page.setBounds(getLocalBounds());
        nameLabel_.setBounds(5,15,66,17);
        name_.setBounds(71,15,width-220,17);
        lengthLabel_.setBounds(width-142,15,43,17);
        length_.setBounds(width-98,15,33,17);
        measures_.setBounds(width-65,15,62,17);
        resetOrder_.setBounds(5,55,width-13,20);
        startGroup_.setBounds(9,85,width-16,53);
        timeLabels_[0].setBounds(47,117,49,16);
        for(std::size_t column=0;column<units.size();++column){
            const auto x=96+static_cast<int>(column)*60;
            headings_[0][column].setBounds(x-1,101,60,14);
            times_[0][column].place(x,117,44,16);
        }
        repeatLabel_.setBounds(26,12,49,16);
        repeats_.place(75,12,64,16);
        infinite_.setBounds(151,10,78,20);
        loopGroup_.setBounds(23,33,width-40,105);
        resetLoop_.setBounds((width-132)/2+3,117,132,19);
        for(std::size_t row=1;row<times_.size();++row){
            const int y=row==1?66:86;
            timeLabels_[row].setBounds(56,y,38,16);
            for(std::size_t column=0;column<units.size();++column){
                const auto x=95+static_cast<int>(column)*60;
                if(row==1)headings_[row][column].setBounds(x-3,y-17,60,15);
                times_[row][column].place(x,y,44,16);
            }
        }
        constexpr int right=203;
        const int rightWidth=width-right-7;
        boundaryName_.setBounds(6,2,width-12,14);
        boundaryGroup_.setBounds(6,15,191,96);
        marker_.setBounds(14,31,182,20);
        markerFallback_.setBounds(22,51,164,14);
        inherit_.setBounds(14,63,182,20);
        boundary_.setBounds(18,85,167,18);
        align_.setBounds(right,15,rightWidth,96);
        cut_.setBounds(5,108,right-9,cut_.heightForWidth(right-9));
        timing_.setBounds(right,110,rightWidth,timing_.heightForWidth(rightWidth));
    }
private:
    std::array<juce::Component,3> pages_;
    juce::Label nameLabel_{"",TRANS("Motif Name:")},lengthLabel_{"",TRANS("Length:")},measures_{"",TRANS("Measure(s)")},
        repeatLabel_{"","Repeats:"},boundaryName_,markerFallback_{"","If no markers, start:"};
    ProducerInsetTextEditor name_;
    ProducerDialogButton length_{"1"};
    PropertyNumberField repeats_;
    ProducerGroupFrame startGroup_{TRANS("Start Time")},loopGroup_{TRANS("Loop Points")},boundaryGroup_{TRANS("Performance Boundary")};
    ProducerCheckBox resetOrder_{TRANS("Reset Variation Order on Play")};
    ProducerCheckBox infinite_{TRANS("Infinite")};
    ProducerDialogButton resetLoop_{TRANS("Reset Loop to Entire Motif")};
    std::array<juce::Label,3> timeLabels_;
    std::array<std::array<juce::Label,4>,2> headings_;
    std::array<std::array<PropertyNumberField,4>,3> times_;
    ProducerCheckBox marker_{TRANS("Start at next marker")},inherit_{TRANS("Use Segment's Default")};
    ProducerClassicComboBox boundary_;
    BoundaryRadioGroup align_{"Align Options",true,{"at any Time","on any Grid","on any Beat","on any Barline"},alignExplanation};
    BoundaryRadioGroup cut_{"Cut Off",false,{"Don't Cut Off","Don't Cut Off Secondary Segs","Cut Off (Regenerate 2ndary Segs)"}};
    BoundaryRadioGroup timing_{"Timing",true,{"Quick Response","After Prepare Time"}};
    dm::StylePattern state_;
    dm::StyleMotifSettings settings_;
    Tick beatTicks_=768,grids_=4,lengthTicks_=3072;
    std::uint32_t finiteRepeats_=0;
    bool updating_=false;
    static void setupNumber(PropertyNumberField& field,juce::Component& page,const juce::String& title,int focusOrder){
        field.setup(page,title,true,true);
        field.disabledBackground=juce::Colour(0xffeeeeee);
        field.editor.setExplicitFocusOrder(focusOrder);
        field.editor.setFont(juce::FontOptions(11));
        field.editor.setIndents(3,1);
        field.editor.insetFrame=true;
    }
    static int choice(const auto& values,std::uint32_t value){
        const auto found=std::find(values.begin(),values.end(),value);
        return found==values.end()?0:static_cast<int>(found-values.begin())+1;
    }
    static std::optional<int> radioChoice(const auto& values,std::uint32_t value){
        const int index=choice(values,value);
        return index?std::optional(index-1):std::nullopt;
    }
    static Tick number(const juce::String& input,Tick low,Tick high,int delta){
        const auto value=integer(input,low,high)+delta;
        if(value<low||value>high)throw std::runtime_error("Value is outside the allowed range");
        return value;
    }
    void listen(PropertyNumberField& field,auto action){
        field.editor.submit=[this,&field,action](int delta){
            if(updating_||!field.editor.isShowing()||!field.editor.isEnabled())return;
            const auto input=field.editor.getText();
            if(delta||input!=field.saved){
                try{action(input,delta);}
                catch(const std::exception& e){field.editor.setText(field.saved,juce::dontSendNotification);if(failure)failure(e.what());}
            }
        };
        field.editor.cancel=[&field]{field.editor.setText(field.saved,juce::dontSendNotification);};
    }
public:
    std::function<void(const std::string&)> failure;
private:
    void changeNameOrLength(const std::string& name,unsigned measures){
        auto header=state_.settings;header.measures=measures;
        commit("Motif Properties",[name,header](auto& root,auto index){dm::changeStylePattern(root,index,name,header);});
    }
    std::array<Tick,4> position(std::size_t row) const {
        const auto time=row==0?settings_.start:row==1?settings_.loopStart:settings_.loopEnd?settings_.loopEnd:lengthTicks_;
        const auto beatsPerBar=state_.settings.meter.beats;
        const auto beat=time/beatTicks_,inBeat=time%beatTicks_;
        const auto grid=((inBeat+1)*grids_-1)/beatTicks_;
        return {beat/beatsPerBar+1,beat%beatsPerBar+1,grid+1,inBeat-grid*beatTicks_/grids_};
    }
    void restoreTime(std::size_t row){
        for(auto& field:times_[row])field.editor.setText(field.saved,juce::dontSendNotification);
    }
    void changeTime(std::size_t row,std::size_t column,int delta){
        std::array<Tick,4> p{};
        for(std::size_t i=0;i<p.size();++i)
            p[i]=number(times_[row][i].editor.getText(),i==3?0:1,UINT16_MAX+1,i==column?delta:0);
        const auto beatsPerBar=state_.settings.meter.beats;
        const auto first=(p[2]-1)*beatTicks_/grids_;
        if(p[1]>beatsPerBar||p[2]>grids_||p[3]>=p[2]*beatTicks_/grids_-first)
            throw std::runtime_error("Enter a position within the Motif's time signature and grid");
        const auto time=((p[0]-1)*beatsPerBar+p[1]-1)*beatTicks_+first+p[3];
        if(row==2&&time==0)throw std::runtime_error("The Motif loop end must follow its start");
        editSettings(row==0?"Motif Start":"Motif Loop Points",[this,row,time](auto& settings){
            if(row==0)settings.start=time;
            else if(row==1)settings.loopStart=time;
            else settings.loopEnd=time==lengthTicks_?0:time;
        });
    }
    void editSettings(const std::string& label,auto edit){
        auto settings=settings_;edit(settings);
        commit(label,[settings](auto& root,auto index){dm::changeStyleMotifSettings(root,index,settings);});
    }
    void changeFlags(const std::string& label,std::uint32_t mask,std::uint32_t value){
        editSettings(label,[mask,value](auto& settings){settings.resolution=(settings.resolution&~mask)|value;});
    }
};
class ProducerProperties::GuidDialog final : public AppOwnedAlertWindow {
public:
    GuidDialog(ProducerProperties& owner,const std::optional<producer::formats::Guid>& current)
        : AppOwnedAlertWindow("Edit GUID","",NoIcon,&owner) {
        setLookAndFeel(&owner.getLookAndFeel());
        const auto value=current?guidText(*current):juce::String("No GUID");
        addTextEditor("guid",value,"GUID");
        auto* text=getTextEditor("guid");
        text->setReadOnly(true);
        text->setFont(juce::FontOptions(12));
        text->setCaretPosition(0);
        text->setTitle("GUID");
        text->setDescription(value);
        addButton("Create New GUID",2);
        addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
        addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        getButton("OK")->setEnabled(false);
        getButton("Create New GUID")->onClick=[this,text]{
            candidate=dm::newGuid();
            const auto value=guidText(*candidate);
            text->setText(value,juce::dontSendNotification);
            text->setCaretPosition(0);
            text->setDescription(value);
            getButton("OK")->setEnabled(true);
        };
    }
    std::optional<producer::formats::Guid> candidate;
};
class ProducerProperties::ChordRow final:public juce::Component {
    static constexpr juce::uint32 selectedKeyRed=0xffff0000;
public:
    explicit ChordRow(unsigned level)
        :chord("Chord Level "+juce::String(level+1),4,juce::Colour(selectedKeyRed)),
         scale("Scale Level "+juce::String(level+1),1,juce::Colour(selectedKeyRed)) {
        for(auto* c:std::initializer_list<juce::Component*>{&label,&chord,&scale})addAndMakeVisible(c);
        label.setText(juce::String(level+1),juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::FontOptions(11));
    }
    juce::Label label;
    HarmonyKeyboard chord,scale;
    void resized() override {
        auto area=getLocalBounds();
        label.setBounds(area.removeFromLeft(19));
        area.removeFromLeft(10);
        area.removeFromRight(8);
        scale.setBounds(area.removeFromRight(getWidth()*17/100));
        area.removeFromRight(11);
        chord.setBounds(area);
    }
};
class ProducerProperties::ChordInversionPanel final:public juce::Component {
    class Row final:public juce::Component {
    public:
        explicit Row(unsigned level) {
            const auto number=juce::String(level+1);
            const auto title="Chord Level "+number;
            label.setText(number,juce::dontSendNotification);
            label.setFont(juce::FontOptions(11));
            label.setBorderSize({0,0,0,0});
            original.setTitle(title+" root position");
            inverted.setTitle(title+" inversion");
            next.setTitle("Next inversion, Level "+number);
            next.setTooltip(next.getTitle());
            legal.setTitle("Legal? Level "+number);
            legal.useEnabledColoursWhenDisabled=true;
            play.setTitle("Play inversion, Level "+number);
            play.setTooltip(play.getTitle());
            for(auto* child:std::initializer_list<juce::Component*>{&label,&original,&next,&inverted,&legal,&play})
                addAndMakeVisible(child);
            next.paintLabel=[this](juce::Graphics& g,juce::Rectangle<int> area) {
                const auto centre = area.getCentre();
                desktop::drawControlIcon(g, "next-inversion", centre.x - 6, centre.y - 8,
                                         next.isEnabled() ? juce::Colours::black : juce::Colours::grey);
            };
            play.paintLabel=[this](juce::Graphics& g,juce::Rectangle<int> area) {
                const auto centre = area.getCentre();
                desktop::drawControlIcon(g, "play-audition", centre.x - 3, centre.y - 4,
                                         play.isEnabled() ? juce::Colour(0xff078600) : juce::Colours::grey);
            };
            next.onClick=[this] {
                if(choices.size()<2)return;
                current=(current+1)%choices.size();
                showCurrent();
            };
        }
        void configure(const music::SubChord* sub,bool useFlats,bool reset,bool canPlay) {
            choices=sub?music::chordInversions(*sub):std::vector<music::ChordInversion>{};
            points=sub?sub->inversions:0;
            flats=useFlats;
            if(reset||current>=choices.size())current=0;
            std::uint64_t visibleTones=0;
            for(const auto& choice:choices)visibleTones|=choice.tones;
            first=visibleTones?InversionKeyboard::firstWhiteKey(static_cast<unsigned>(std::countr_zero(visibleTones))):0;
            const auto highest=visibleTones?static_cast<unsigned>(std::bit_width(visibleTones)-1):0;
            last=std::max(InversionKeyboard::lastWhiteKey(first+23),InversionKeyboard::firstWhiteKey(highest));
            original.show(choices.empty()?0:choices.front().tones,first,last,flats);
            next.setEnabled(choices.size()>1);
            play.setEnabled(canPlay&&!choices.empty());
            showCurrent();
        }
        void showCurrent() {
            const auto choice=selected();
            inverted.show(choice.tones,first,last,flats);
            legal.setEnabled(choice.points!=0);
            legal.setToggleState(!choices.empty()&&choice.isLegal(points),juce::dontSendNotification);
        }
        music::ChordInversion selected() const {
            return choices.empty()?music::ChordInversion{}:choices[current];
        }
        void resized() override {
            label.setBounds(8,0,12,12);
            original.setBounds(22,0,125,getHeight());
            next.setBounds(166,3,15,15);
            inverted.setBounds(187,0,125,getHeight());
            legal.setBounds(318,2,20,18);
            play.setBounds(345,3,15,15);
        }
        juce::Label label;
        InversionKeyboard original,inverted;
        ProducerDialogButton next{""},play{""};
        ProducerCheckBox legal;
        std::uint32_t points=0;
    private:
        std::vector<music::ChordInversion> choices;
        std::size_t current=0;
        unsigned first=0,last=23;
        bool flats=false;
    };
public:
    ChordInversionPanel() {
        for(auto* label:{&root_,&name_,&nextLabel_,&candidateLabel_,&legalLabel_}) {
            label->setFont(juce::FontOptions(11));
            label->setBorderSize({0,1,0,0});
            addAndMakeVisible(label);
        }
        for(auto* label:{&root_,&name_}) {
            label->setColour(juce::Label::outlineColourId,juce::Colour(0xff777777));
            label->setColour(juce::Label::backgroundColourId,juce::Colour(0xffeeeeee));
        }
        root_.setTitle(TRANS("Chord Root"));
        name_.setTitle(TRANS("Chord Name"));
        for(unsigned level=0;level<rows_.size();++level) {
            auto& row=rows_[level];
            addAndMakeVisible(row);
            row.legal.onClick=[this,level] {
                const auto& target=rows_[level];
                const auto choice=target.selected();
                if(choice.points&&changed)changed(level,choice.withLegal(target.points,target.legal.getToggleState()));
            };
            row.play.onClick=[this,level] {if(audition)audition(rows_[level].selected().tones);};
        }
    }
    void bind(const producer::project::Document& doc,std::size_t track,const dm::ChordEvent& chord,
              const juce::String& root,bool flats,bool canPlay) {
        const auto address=std::tuple{&doc,track,chord.time};
        const bool reset=!isVisible()||address_!=address;
        address_=address;
        root_.setText(root,juce::dontSendNotification);
        name_.setText(juce::String::fromUTF8(chord.name.c_str()),juce::dontSendNotification);
        for(unsigned level=0;level<rows_.size();++level) {
            const auto sub=music::subChordForLevel(chord.harmony,level);
            rows_[level].configure(sub?&chord.harmony.subChords[*sub]:nullptr,flats,reset,canPlay);
        }
    }
    void resized() override {
        root_.setBounds(8,10,27,16);
        name_.setBounds(40,10,130,16);
        nextLabel_.setBounds(173,10,32,16);
        candidateLabel_.setBounds(204,10,106,16);
        legalLabel_.setBounds(318,10,42,16);
        for(unsigned level=0;level<rows_.size();++level)
            rows_[level].setBounds(0,30+static_cast<int>(3-level)*27,getWidth(),26);
    }
    std::function<void(unsigned,std::uint32_t)> changed;
    std::function<void(std::uint64_t)> audition;
private:
    std::array<Row,4> rows_{Row{0},Row{1},Row{2},Row{3}};
    juce::Label root_,name_,nextLabel_{"","Next"},candidateLabel_{"","Select legal inversion"},legalLabel_{"","Legal?"};
    std::tuple<const producer::project::Document*,std::size_t,music::Tick> address_{};
};
class ProducerProperties::TrackPropertiesPanel final : public juce::Component {
public:
    TrackPropertiesPanel() {
        for(auto* frame:{&groupFrame_,&activityFrame_,&playbackFrame_,&controlFrame_,&composeFrame_,&transitionFrame_})
            addChildComponent(*frame);
        for(auto* label:{&singleGroupLabel_,&singleGroupHint_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({});
            addChildComponent(*label);
        }
        singleGroupHint_.setJustificationType(juce::Justification::topLeft);
        addChildComponent(singleGroup_);
        singleGroup_.setTitle(TRANS("Track Group"));
        for(int group=1;group<=32;++group)singleGroup_.addItem(juce::String(group),group);
        singleGroup_.onChange=[this]{
            const auto group=singleGroup_.getSelectedId();
            if(group>0&&signpost_&&singleGroup_.isShowing()&&changeGroups)
                changeGroups(std::uint32_t{1}<<(group-1));
        };
        addChildComponent(activity_);
        activity_.setTitle(TRANS("Activity Level"));
        activity_.popupStyle=ProducerListComboBox::PopupStyle::compact;
        activity_.addItemList({"High","Medium High","Medium Low","Low","Bypass Activity"},1);
        activity_.onChange=[this]{
            const auto choice=activity_.getSelectedId();
            if(choice>0&&signpost_&&activity_.isShowing()&&changeActivity)
                changeActivity(static_cast<dm::SignpostActivity>(choice-1));
        };
        for(unsigned i=0;i<groups_.size();++i) {
            auto& box=groups_[i];
            box.setButtonText(juce::String(i+1));
            box.setTitle("Track Group "+juce::String(i+1));
            box.setExplicitFocusOrder(static_cast<int>(i)+1);
            box.onClick=[this,i]{
                if(!groups_[i].isEnabled())return;
                const auto bit=std::uint32_t{1}<<i;
                const auto value=groups_[i].getToggleState()?groupMask_|bit:groupMask_&~bit;
                if(value&&changeGroups)changeGroups(value);
                else groups_[i].setToggleState((groupMask_&bit)!=0,juce::dontSendNotification);
            };
            addChildComponent(box);
        }
        for(unsigned i=0;i<flags_.size();++i) {
            auto& box=flags_[i];
            box.setExplicitFocusOrder(static_cast<int>(i)+1);
            box.onClick=[this,i]{
                if(i==4&&(segmentTrigger_||script_)){
                    if(changeDesignOnly)changeDesignOnly(flags_[i].getToggleState());
                    return;
                }
                const auto bit=flagBit(i);
                if(bit&&changeFlag)changeFlag(bit,flags_[i].getToggleState());
            };
            addChildComponent(box);
        }
        transition_.setEnabled(false);
        addChildComponent(transition_);
        for(auto& choice:transitionChoices_){
            choice.setEnabled(false);
            addChildComponent(choice);
        }
        for(auto* label:{&rootLabel_,&signatureLabel_,&units_}) {
            label->setFont(juce::FontOptions(11));
            label->setBorderSize({0,0,0,0});
            addChildComponent(*label);
        }
        rootLabel_.setJustificationType(juce::Justification::centredRight);
        signatureLabel_.setJustificationType(juce::Justification::centredRight);
        root_.setup(*this,"Key Root",true,true);
        signature_.setup(*this,"Key Signature",true,true);
        root_.editor.setInputRestrictions(2,"ABCDEFGabcdefg#bB");
        signature_.editor.setInputRestrictions(1,"01234567");
        for(auto* field:{&root_,&signature_}){
            field->editor.setFont(juce::FontOptions(10.5f));
            field->editor.setIndents(2,0);
            field->editor.insetFrame=true;
            field->editor.cancel=[field]{field->editor.setText(field->saved,false);};
        }
        root_.editor.setExplicitFocusOrder(1);
        signature_.editor.setExplicitFocusOrder(2);
        root_.editor.submit=[this](int delta){submitRoot(delta);};
        signature_.editor.submit=[this](int delta){
            const auto text=signature_.editor.getText();
            if(delta||text!=signature_.saved) {
                const auto value=delta?signature_.saved.getIntValue()+delta:text.getIntValue();
                if(text.isNotEmpty()||delta)setSignature(std::clamp(value,0,7));
                else updateKey(false);
            }
        };
        sharps_.setTitle(TRANS("Key Signature Sharps"));
        flatsChoice_.setTitle(TRANS("Key Signature Flats"));
        sharps_.setRadioGroupId(94);
        flatsChoice_.setRadioGroupId(94);
        sharps_.onClick=[this]{chooseSpelling(false);};
        flatsChoice_.onClick=[this]{chooseSpelling(true);};
        addChildComponent(sharps_);
        addChildComponent(flatsChoice_);
    }
    void show(int page,const producer::project::Document& document,const dm::TrackInfo& track,
              std::uint32_t flags,std::optional<music::ChordKey> key,bool preserve) {
        const auto target=std::pair{&document,track.index};
        if(target!=address_){address_=target;flats_=false;}
        if(key)key_=*key;
        chordMap_=track.classId==dm::chordMapTrackClass;
        signpost_=track.classId==dm::signpostTrackClass;
        segmentTrigger_=track.classId==dm::segmentTriggerClass;
        script_=track.classId==dm::scriptTrackClass;
        timingTrackClass_=hasTimingTrackFlags(track.classId)?track.classId:0;
        if(const bool parameter=track.classId==dm::paramTrackClass;parameter!=parameter_){
            parameter_=parameter;
            resized();
        }
        groupMask_=track.groups;
        const bool groupPage=page==5,flagsPage=page==trackFlagsPage,keyPage=page==chordKeyPage;
        const bool singleGroupPage=groupPage&&signpost_;
        groupFrame_.setVisible(groupPage);
        for(auto* control:std::initializer_list<juce::Component*>{&singleGroupLabel_,&singleGroupHint_,&singleGroup_})
            control->setVisible(singleGroupPage);
        if(!singleGroupPage)singleGroup_.dismissList();
        if(singleGroupPage){
            if(std::has_single_bit(groupMask_))
                singleGroup_.setSelectedId(1+static_cast<int>(std::countr_zero(groupMask_)),juce::dontSendNotification);
            else singleGroup_.setText(groupMask_?"Groups "+groups(groupMask_):juce::String("None"),juce::dontSendNotification);
        }
        for(unsigned i=0;i<groups_.size();++i) {
            groups_[i].setVisible(groupPage&&!signpost_);
            groups_[i].setEnabled(!script_);
            groups_[i].setToggleState((groupMask_&(std::uint32_t{1}<<i))!=0,juce::dontSendNotification);
        }
        const bool auditionPage=signpost_&&page==signpostAuditionPage;
        activityFrame_.setVisible(auditionPage);
        activity_.setVisible(auditionPage);
        if(auditionPage){
            const auto activity=dm::signpostActivity(document.root(),track.index);
            activity_.setEnabled(activity.has_value());
            if(activity)activity_.setSelectedId(1+static_cast<int>(*activity),juce::dontSendNotification);
            else activity_.setText("Unknown Activity",juce::dontSendNotification);
        }else activity_.dismissList();
        for(auto* component:std::initializer_list<juce::Component*>{&playbackFrame_,&controlFrame_,&composeFrame_,&transition_})
            component->setVisible(flagsPage);
        transitionFrame_.setVisible(flagsPage&&!parameter_);
        std::optional<std::uint32_t> producerFlags;
        if(flagsPage&&(segmentTrigger_||script_))try{producerFlags=dm::trackProducerFlags(document.root(),track.index);}
        catch(const std::exception&){}
        flags_[3].setTooltip(script_?"Clock-time Script Track delivery is currently unavailable.":"");
        flags_[4].setTooltip(segmentTrigger_||script_?"Play in Producer; omit this track from runtime files.":
            parameter_?"The Audition (Design) Only save field is unverified.":"");
        for(unsigned i=0;i<flags_.size();++i) {
            flags_[i].setVisible(flagsPage);
            const auto bit=flagBit(i);
            const bool designOnly=i==4&&(segmentTrigger_||script_);
            auto displayBit=bit;
            if(i==3&&script_)displayBit=dm::trackClockTime;
            if(i==0&&timingTrackClass_)displayBit=dm::trackPlayEnabled;
            flags_[i].setEnabled(designOnly?producerFlags.has_value():bit!=0);
            flags_[i].setToggleState(designOnly?(producerFlags.value_or(0)&dm::trackAuditionOnly)!=0:
                (flags&displayBit)!=0,juce::dontSendNotification);
        }
        transition_.setToggleState(!parameter_&&(flags&0x1c00u)!=0,juce::dontSendNotification);
        for(unsigned i=0;i<transitionChoices_.size();++i) {
            transitionChoices_[i].setVisible(flagsPage);
            transitionChoices_[i].setToggleState(!parameter_&&(flags&(0x400u<<i))!=0,juce::dontSendNotification);
        }
        for(auto* component:std::initializer_list<juce::Component*>{&rootLabel_,&root_.editor,&root_.up,&root_.down,
                &signatureLabel_,&signature_.editor,&signature_.up,&signature_.down,&sharps_,&flatsChoice_,&units_})
            component->setVisible(keyPage);
        if(keyPage)updateKey(preserve);
    }
    void focusKeyRoot() {
        if(root_.editor.isShowing()&&root_.editor.isEnabled()){
            root_.editor.grabKeyboardFocus();
            root_.editor.selectAll();
        }
    }
    void focusFirstFlag() {flags_[signpost_||segmentTrigger_||script_?0:1].grabKeyboardFocus();}
    void focusActivity() {if(activity_.isEnabled())activity_.grabKeyboardFocus();}
    void dismissMenus() {singleGroup_.dismissList();activity_.dismissList();}
    void resized() override {
        groupFrame_.setBounds(4,6,364,73);
        singleGroupLabel_.setBounds(12,22,68,18);
        singleGroup_.setBounds(83,23,51,17);
        singleGroupHint_.setBounds(12,44,345,28);
        activityFrame_.setBounds(10,10,146,44);
        activity_.setBounds(35,27,97,17);
        for(unsigned i=0;i<groups_.size();++i)
            groups_[i].setBounds(24+42*static_cast<int>(i%8),19+14*static_cast<int>(i/8),39,14);
        playbackFrame_.setBounds(2,1,136,85);
        composeFrame_.setBounds(2,88,136,50);
        controlFrame_.setBounds(parameter_?143:142,1,parameter_?226:225,85);
        transitionFrame_.setBounds(142,95,225,53);
        for(int i=0;i<5;++i) {
            flags_[static_cast<std::size_t>(i)].setBounds(4,14+14*i,133,14);
            flags_[static_cast<std::size_t>(i+5)].setBounds(144,14+14*i,224,14);
        }
        flags_[10].setBounds(4,101,133,14);
        flags_[11].setBounds(4,115,133,14);
        transition_.setBounds(144,88,221,14);
        for(int i=0;i<3;++i)
            transitionChoices_[static_cast<std::size_t>(i)].setBounds(146,(parameter_?101:102)+14*i,218,14);
        rootLabel_.setBounds(9,10,67,17);
        signatureLabel_.setBounds(5,32,71,17);
        placeKeyField(root_,11);
        placeKeyField(signature_,33);
        sharps_.setBounds(147,7,56,16);
        flatsChoice_.setBounds(147,23,56,16);
        units_.setBounds(126,32,35,17);
    }
    std::function<void(std::uint32_t)> changeGroups;
    std::function<void(std::uint32_t,bool)> changeFlag;
    std::function<void(bool)> changeDesignOnly;
    std::function<void(music::ChordKey)> changeKey;
    std::function<void(dm::SignpostActivity)> changeActivity;
private:
    void paint(juce::Graphics& g) override {
        if(!parameter_||!transition_.isVisible())return;
        const auto frame=juce::Rectangle<int>(controlFrame_.getX(),94,controlFrame_.getWidth()-4,54);
        const auto textWidth=juce::GlyphArrangement::getStringWidthInt(juce::Font(juce::FontOptions(11)),transition_.getButtonText());
        g.excludeClipRegion({transition_.getX()+3,frame.getY(),textWidth+18,1});
        g.setColour(juce::Colour(0xff9b9b9b));
        g.drawRect(frame);
    }
    std::uint32_t flagBit(std::size_t index) const noexcept {
        if(parameter_)return parameterFlagBits_[index];
        if(signpost_)return signpostFlagBits_[index];
        if(segmentTrigger_)return index==0?dm::trackPlayEnabled:index==3?dm::trackClockTime:0;
        if(script_)return index==0?dm::trackPlayEnabled:0;
        if(timingTrackClass_){
            if(index==0&&timingTrackClass_==dm::sequenceTrackClass)return dm::trackPlayEnabled;
            return index==3&&timingTrackClass_!=dm::meterTrackClass?dm::trackClockTime:0;
        }
        return chordMap_&&flagBits_[index]!=dm::trackControlEnabled?0:flagBits_[index];
    }
    static void placeKeyField(PropertyNumberField& field,int y) {
        field.editor.setBounds(82,y,22,16);
        field.up.setBounds(104,y,15,8);
        field.down.setBounds(104,y+8,15,8);
    }
    static std::uint32_t rotate(std::uint32_t pattern,int shift) {
        const auto distance=static_cast<unsigned>((shift%12+12)%12);
        const auto notes=pattern&0xfff;
        return ((notes<<distance)|(notes>>(12-distance)))&0xfff;
    }
    static std::uint32_t signatureMask(int count,bool flats) {
        constexpr std::array sharpOrder{5,0,7,2,9,4,11};
        constexpr std::array flatOrder{11,4,9,2,7,0,5};
        const auto& order=flats?flatOrder:sharpOrder;
        auto notes=music::majorScale;
        for(int i=0;i<count;++i) {
            const auto pitch=order[static_cast<std::size_t>(i)];
            notes=(notes&~(1u<<pitch))|(1u<<((pitch+(flats?11:1))%12));
        }
        return notes;
    }
    std::optional<int> keySignature(bool flats) const {
        const auto pitches=music::scalePitchClasses(key_);
        for(int count=0;count<=7;++count)
            if(pitches==signatureMask(count,flats))return count;
        return {};
    }
    static juce::String pitchName(unsigned pitch,bool flats) {
        return juce::MidiMessage::getMidiNoteName(static_cast<int>(pitch),!flats,false,0);
    }
    void updateKey(bool preserve) {
        auto current=keySignature(flats_);
        if(!current)if(const auto other=keySignature(!flats_)){flats_=!flats_;current=other;}
        const bool valid=key_.root<=23;
        root_.show(valid?pitchName(key_.root,flats_):juce::String("—"),valid,preserve);
        signature_.show(current?juce::String(*current):juce::String("—"),valid,preserve);
        sharps_.setToggleState(!flats_,juce::dontSendNotification);
        flatsChoice_.setToggleState(flats_,juce::dontSendNotification);
        units_.setText(flats_?"b's":"#'s",juce::dontSendNotification);
    }
    void submitRoot(int delta) {
        const auto input=root_.editor.getText();
        std::optional<unsigned> pitch;
        if(delta)pitch=static_cast<unsigned>((key_.root%12+12+delta)%12);
        else for(unsigned candidate=0;candidate<12;++candidate)
            if(input.equalsIgnoreCase(pitchName(candidate,false))||input.equalsIgnoreCase(pitchName(candidate,true))) {
                pitch=candidate;break;
            }
        if(pitch&&key_.root<=23) {
            const auto root=key_.root/12*12+*pitch;
            const int shift=static_cast<int>(key_.root)-static_cast<int>(root);
            const auto scale=rotate(key_.scale,shift)|(rotate(key_.scale>>12,shift)<<12);
            if(changeKey)changeKey({static_cast<std::uint8_t>(root),scale});
        }else updateKey(false);
    }
    void setSignature(int value) {
        const auto relative=rotate(signatureMask(value,flats_),-static_cast<int>(key_.root));
        const auto low=(key_.scale&0xfff)||!(key_.scale>>12)?relative:0;
        const auto high=key_.scale>>12?relative<<12:0;
        if(changeKey)changeKey({key_.root,low|high});
    }
    void chooseSpelling(bool flats) {
        const auto signature=keySignature(flats_);
        flats_=flats;
        if(signature)setSignature(*signature);
        else updateKey(false);
    }
    static constexpr std::array flagBits_{0u,dm::trackControlEnabled,dm::trackNotificationEnabled,0u,0u,
                                          0u,0u,0u,0u,0x20000u,0u,0u};
    static constexpr std::array signpostFlagBits_{dm::trackPlayEnabled,0u,dm::trackNotificationEnabled,0u,0u,
        0u,0u,0u,0x10000u,0x20000u,dm::signpostRecomposeOnPlay,dm::signpostRecomposeOnLoop};
    static constexpr std::array<std::uint32_t,12> parameterFlagBits_{dm::trackPlayEnabled,0u,0u,dm::trackClockTime};
    std::array<ProducerCheckBox,32> groups_;
    std::array<ProducerCheckBox,12> flags_{
        ProducerCheckBox{"Enable Play"},ProducerCheckBox{"Enable Control"},ProducerCheckBox{"Send Notifications"},
        ProducerCheckBox{"Use Clocktime"},ProducerCheckBox{"Audition (Design) Only"},
        ProducerCheckBox{"Override Primary"},ProducerCheckBox{"Override All"},ProducerCheckBox{"Fallback"},
        ProducerCheckBox{"Controlling Segment: Override Primary"},ProducerCheckBox{"Controlling Segment: Override Notification"},
        ProducerCheckBox{"Recompose on Play"},ProducerCheckBox{"Recompose on Loop"}};
    ProducerGroupFrame groupFrame_{TRANS("Track Group Assignment")},playbackFrame_{TRANS("Playback")},controlFrame_{TRANS("Control")},
        composeFrame_{TRANS("Compose")},transitionFrame_{""},activityFrame_{TRANS("Activity Level")};
    juce::Label singleGroupLabel_{"",TRANS("Track Group:")},
        singleGroupHint_{"","(Signpost Tracks can belong to only a single Track Group at any given\ntime.)"};
    ProducerListComboBox singleGroup_{11,8};
    ProducerListComboBox activity_{11,5};
    ProducerCheckBox transition_{TRANS("Transition: Use settings from")};
    std::array<ProducerRadioButton,3> transitionChoices_{ProducerRadioButton{"Start of Source Segment"},
        ProducerRadioButton{"Current in Source Segment"},ProducerRadioButton{"Start of Destination Segment"}};
    juce::Label rootLabel_{"","Key Root"},signatureLabel_{"","Key Signature"},units_;
    PropertyNumberField root_,signature_;
    ProducerRadioButton sharps_{"#'s"},flatsChoice_{"b's"};
    std::pair<const producer::project::Document*,std::size_t> address_{};
    music::ChordKey key_;
    std::uint32_t groupMask_=0;
    bool chordMap_=false;
    std::uint32_t timingTrackClass_=0;
    bool signpost_=false;
    bool segmentTrigger_=false;
    bool script_=false;
    bool parameter_=false;
    bool flats_=false;
};
class ProducerProperties::FilePanel final : public ProducerPropertyPages {
public:
    FilePanel() {
        addPropertyPage(TRANS("Design"), design_);
        addPropertyPage(TRANS("Runtime"), runtime_);
    }
    ~FilePanel() override { clearTabs(); }
    void update(const juce::File& design,const juce::String& runtimePath,const juce::File& runtime,bool reset){
        if(reset||designFile_!=design)setCurrentTabIndex(0);
        designFile_=design;
        design_.update(design.getFullPathName(),design);
        runtime_.update(runtimePath,runtime);
    }
private:
    producer::desktop::FilePropertyDetails design_,runtime_;
    juce::File designFile_;
};

namespace {
class DlsSliderLook final : public juce::LookAndFeel_V2 {
    void drawLinearSlider(juce::Graphics& output,int x,int y,int width,int height,float value,float,float,
                          juce::Slider::SliderStyle,juce::Slider& slider) override{
        const auto centre=y+height/2;
        const juce::Rectangle<int> track{x, y, width, height};
        const auto thumb=juce::Rectangle<int>(juce::roundToInt(value)-3,centre-7,6,15);
        desktop::paintClassicControl(output, track.getUnion(thumb), "DLS property sliders", [&](juce::Graphics& g) {
            drawProducerHorizontalSlider(g, track, thumb, slider.isEnabled());
        });
    }
};
}
class ProducerProperties::DlsRegionPanel final : public juce::Component {
public:
    DlsRegionPanel(){
        for(auto* c:std::initializer_list<juce::Component*>{&linkFrame,&overrideFrame,&phase,&master,&multichannel,
            &channel,&attenuation,&tuning,&root,&attenuationSlider,&tuningSlider,&attenuationValue,&tuningValue,
            &db,&semitones,&playbackFrame,&playbackOverride,&truncation,&compression,&loop,&forward,&loopAndRelease,
            &playbackCaption,&sampleLengthCaption,&sampleLength,&startCaption,&lengthCaption})
            addAndMakeVisible(c);
        for(auto* frame:{&linkFrame,&overrideFrame,&playbackFrame})frame->setInterceptsMouseClicks(false,false);
        setupPlaybackNumber(loopStart,"Loop Start",false);
        setupPlaybackNumber(loopLength,"Loop Length",true);
        playbackOverride.onClick=[this]{
            if(togglePlayback)togglePlayback(playbackOverride.getToggleState());
        };
        truncation.onClick=[this]{setPlaybackOption(dm::dlsNoTruncation,!truncation.getToggleState());};
        compression.onClick=[this]{setPlaybackOption(dm::dlsNoCompression,!compression.getToggleState());};
        loop.onClick=[this]{
            auto value=playback;
            if(!loop.getToggleState())value.start=value.length=value.type=0;
            else if(wavePlayback.length){
                value.start=wavePlayback.start;value.length=wavePlayback.length;value.type=wavePlayback.type;
            }else value.length=static_cast<std::uint32_t>(frames);
            if(editPlayback)editPlayback(true,value);
        };
        for(auto* choice:{&forward,&loopAndRelease}){
            choice->setRadioGroupId(1,juce::dontSendNotification);
            const auto type=choice==&forward?0u:1u;
            choice->onClick=[this,choice,type]{if(choice->getToggleState())setLoopType(type);};
            choice->moveSelection=[this,choice,type](int){
                auto& next=type==0?loopAndRelease:forward;
                if(choice->isEnabled()){setLoopType(1-type);next.grabKeyboardFocus();}
            };
        }
        for(auto* label:{&playbackCaption,&sampleLengthCaption,&sampleLength,&startCaption,&lengthCaption})
            label->setFont(juce::FontOptions(11));
        sampleLength.setTitle(TRANS("Sample Length"));
        sampleLength.setColour(juce::Label::backgroundColourId,juce::Colour(0xffdedede));
        sampleLength.setColour(juce::Label::outlineColourId,juce::Colour(0xffa0a0a0));
        phaseGroup.setup(*this,"Phase Group ID",true,true);
        phaseGroup.editor.insetFrame=true;
        phaseGroup.editor.submitOnFocusLoss=false;
        phaseGroup.editor.submit=[this](int delta){
            changeLink([&](auto& link){
                const auto value=integer(phaseGroup.editor.getText(),1,65535);
                link.phaseGroup=static_cast<std::uint16_t>(std::clamp<Tick>(value+delta,1,65535));
            });
        };
        phaseGroup.editor.cancel=[this]{if(refresh)refresh();};
        rootValue.setup(*this,"Root Note",true,true);
        rootValue.editor.setInputRestrictions(4,"");
        rootValue.editor.insetFrame=true;
        rootValue.editor.submitOnFocusLoss=false;
        rootValue.editor.submit=[this](int delta){
            changeSample([&](auto& sample){
                const auto text=rootValue.editor.getText().trim();
                int note=0;
                while(note<128&&!text.equalsIgnoreCase(dlsNote(note)))++note;
                if(note==128)note=static_cast<int>(integer(text,0,127));
                sample.unityNote=static_cast<std::uint16_t>(std::clamp(note+delta,0,127));
            });
        };
        rootValue.editor.cancel=[this]{if(refresh)refresh();};
        channel.setTitle(TRANS("Wave Channel"));
        channel.addItem(TRANS("Left (or Mono)"),1);
        channel.addItem(TRANS("Right"),2);
        channel.onChange=[this]{
            if(channel.getSelectedId()==1||channel.getSelectedId()==2)
                changeLink([&](auto& link){link.channel=static_cast<std::uint32_t>(channel.getSelectedId());});
        };
        phase.onClick=[this]{
            changeLink([&](auto& link){
                link.phaseGroup=phase.getToggleState()?1:0;
                if(!link.phaseGroup)link.options=static_cast<std::uint16_t>(link.options&~dm::dlsPhaseMaster);
            });
        };
        master.onClick=[this]{setLinkFlag(dm::dlsPhaseMaster,master.getToggleState());};
        multichannel.onClick=[this]{setLinkFlag(dm::dlsMultichannel,multichannel.getToggleState());};
        bindOverride(attenuation,armedAttenuation,&dm::Region::attenuation);
        bindOverride(tuning,armedTuning,&dm::Region::fineTune);
        bindOverride(root,armedRoot,&dm::Region::unityNote);
        setupDecimal(attenuationValue,"Attenuation (dB)",-24,96,[this](double n){
            changeSample([&](auto& sample){sample.attenuation=static_cast<std::int32_t>(std::lround(n*655360));});
        });
        setupDecimal(tuningValue,"Fine Tune (semitones)",-120,120,[this](double n){
            changeSample([&](auto& sample){sample.fineTune=static_cast<std::int16_t>(std::lround(n*100));});
        });
        attenuationSlider.setTitle(TRANS("Attenuation"));
        attenuationSlider.setRange(-24,96,0.01);
        tuningSlider.setTitle(TRANS("Fine Tune"));
        tuningSlider.setRange(-120,120,0.01);
        for(auto* slider:{&attenuationSlider,&tuningSlider}){
            slider->setSliderStyle(juce::Slider::LinearHorizontal);
            slider->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
            slider->setChangeNotificationOnlyOnRelease(true);
            slider->setLookAndFeel(&sliderLook);
        }
        attenuationSlider.onValueChange=[this]{commitDecimal(attenuationValue,attenuationSlider.getValue());};
        tuningSlider.onValueChange=[this]{commitDecimal(tuningValue,tuningSlider.getValue());};
        db.setFont(juce::FontOptions(11));semitones.setFont(juce::FontOptions(11));
    }
    ~DlsRegionPanel() override{
        attenuationSlider.setLookAndFeel(nullptr);
        tuningSlider.setLookAndFeel(nullptr);
    }
    static juce::String dlsNote(int note){return juce::MidiMessage::getMidiNoteName(note,true,true,5);}
    std::function<void(const std::function<void(dm::DlsWaveLink&)>&)> editLink;
    std::function<void(const std::function<void(dm::Region&)>&)> editSample;
    std::function<void(bool)> togglePlayback;
    std::function<void(bool,dm::DlsSamplePlayback)> editPlayback;
    std::function<void()> refresh;
    void resetPendingOverrides(){armedAttenuation=armedTuning=armedRoot=false;}
    void update(const dm::DlsWaveLink& link,const dm::Region& sample,const dm::Region& wave,
                bool hasOverride,dm::DlsSamplePlayback regionPlayback,dm::DlsSamplePlayback defaultsPlayback,
                bool playbackEnabled,std::size_t frameCount,bool samplePage,bool preserve){
        defaults=wave;
        frames=frameCount;
        wavePlayback=defaultsPlayback;
        playback=regionPlayback;
        const juce::ScopedValueSetter guard(updating,true);
        for(auto* c:std::initializer_list<juce::Component*>{&playbackFrame,&playbackOverride,&truncation,&compression,
            &loop,&forward,&loopAndRelease,&playbackCaption,&sampleLengthCaption,&sampleLength,
            &startCaption,&lengthCaption,&loopStart.editor,&loopStart.up,&loopStart.down,
            &loopLength.editor,&loopLength.up,&loopLength.down})
            c->setVisible(samplePage);
        for(auto* c:std::initializer_list<juce::Component*>{&linkFrame,&overrideFrame,&phase,&phaseGroup.editor,
            &phaseGroup.up,&phaseGroup.down,&master,&multichannel,&channel,&attenuation,&tuning,&root,
            &attenuationSlider,&tuningSlider,&attenuationValue,&tuningValue,&rootValue.editor,&rootValue.up,
            &rootValue.down,&db,&semitones})
            c->setVisible(!samplePage);
        if(samplePage){
            showPlayback(playbackEnabled,preserve);
            return;
        }
        const auto set=[&](auto& check,bool on){check.setToggleState(on,juce::dontSendNotification);};
        set(phase,link.phaseGroup!=0);
        set(master,(link.options&dm::dlsPhaseMaster)!=0);
        set(multichannel,(link.options&dm::dlsMultichannel)!=0);
        master.setEnabled(link.phaseGroup!=0);
        phaseGroup.show(juce::String(std::max<int>(1,link.phaseGroup)),link.phaseGroup!=0,preserve);
        channel.setEnabled(multichannel.getToggleState());
        if(link.channel<=2)channel.setSelectedId(link.channel==2?2:1,juce::dontSendNotification);
        else channel.setText("Mask "+juce::String::toHexString(static_cast<juce::int64>(link.channel)),juce::dontSendNotification);
        set(attenuation,armedAttenuation||(hasOverride&&sample.attenuation!=wave.attenuation));
        set(tuning,armedTuning||(hasOverride&&sample.fineTune!=wave.fineTune));
        set(root,armedRoot||(hasOverride&&sample.unityNote!=wave.unityNote));
        showDecimal(attenuationValue,juce::String(sample.attenuation/655360.0,1),attenuation.getToggleState(),preserve);
        showDecimal(tuningValue,juce::String(sample.fineTune/100.0,2),tuning.getToggleState(),preserve);
        attenuationSlider.setEnabled(attenuation.getToggleState());
        tuningSlider.setEnabled(tuning.getToggleState());
        attenuationSlider.setValue(sample.attenuation/655360.0,juce::dontSendNotification);
        tuningSlider.setValue(sample.fineTune/100.0,juce::dontSendNotification);
        rootValue.show(dlsNote(sample.unityNote),root.getToggleState(),preserve);
    }
    void resized() override{
        const auto w=getWidth();
        linkFrame.setBounds(0,0,w,51);
        phase.setBounds(58,9,109,18);phaseGroup.place(167,10,49,17);
        master.setBounds(232,9,68,18);multichannel.setBounds(58,28,105,18);
        channel.setBounds(167,28,128,18);
        overrideFrame.setBounds(0,54,w,86);
        attenuation.setBounds(15,69,90,19);tuning.setBounds(15,93,90,19);root.setBounds(15,117,94,19);
        attenuationSlider.setBounds(104,70,w-222,18);tuningSlider.setBounds(104,94,w-222,18);
        attenuationValue.setBounds(w-111,70,54,18);tuningValue.setBounds(w-111,94,54,18);
        db.setBounds(w-56,70,54,18);semitones.setBounds(w-56,94,54,18);
        rootValue.place(114,118,56,17);
        playbackOverride.setBounds(40,4,176,19);
        playbackFrame.setBounds(10,24,w-20,114);
        truncation.setBounds(17,34,210,17);compression.setBounds(17,52,210,17);
        playbackCaption.setBounds(16,73,68,18);sampleLengthCaption.setBounds(98,73,87,18);
        sampleLength.setBounds(187,74,68,16);
        loop.setBounds(17,94,69,17);
        forward.setBounds(99,94,89,17);loopAndRelease.setBounds(191,94,137,17);
        startCaption.setBounds(96,116,42,18);loopStart.place(137,116,65,18);
        lengthCaption.setBounds(217,116,44,18);loopLength.place(263,116,68,18);
    }
private:
    void showPlayback(bool enabled,bool preserve){
        playbackOverride.setToggleState(enabled,juce::dontSendNotification);
        truncation.setToggleState(!(playback.options&dm::dlsNoTruncation),juce::dontSendNotification);
        compression.setToggleState(!(playback.options&dm::dlsNoCompression),juce::dontSendNotification);
        const bool looping=playback.length>0;
        loop.setToggleState(looping,juce::dontSendNotification);
        forward.setToggleState(playback.type==0,juce::dontSendNotification);
        loopAndRelease.setToggleState(playback.type==1,juce::dontSendNotification);
        sampleLength.setText(juce::String(frames),juce::dontSendNotification);
        truncation.setEnabled(enabled);compression.setEnabled(enabled);
        loop.setEnabled(enabled&&frames>0);
        const bool editLoop=enabled&&looping;
        forward.setEnabled(editLoop);loopAndRelease.setEnabled(editLoop);
        startCaption.setEnabled(editLoop);lengthCaption.setEnabled(editLoop);
        loopStart.show(juce::String(playback.start),editLoop,preserve);
        loopLength.show(juce::String(playback.length),editLoop,preserve);
    }
    void setupPlaybackNumber(PropertyNumberField& field,const char* title,bool length){
        field.setup(*this,title,true,true);
        field.editor.insetFrame=true;
        field.editor.submitOnFocusLoss=false;
        field.editor.cancel=[this]{if(refresh)refresh();};
        field.editor.submit=[this,&field,length](int delta){
            if(!editPlayback||!field.editor.isEnabled())return;
            try{
                auto value=playback;
                const auto low=length?1:0;
                const auto high=static_cast<Tick>(frames)-(length?value.start:value.length);
                const auto entered=integer(field.editor.getText(),low,high);
                const auto number=static_cast<std::uint32_t>(std::clamp<Tick>(entered+delta,low,high));
                if(length)value.length=number;
                else value.start=number;
                editPlayback(true,value);
            }catch(const std::exception&){if(refresh)refresh();}
        };
    }
    void setLoopType(unsigned type){
        auto value=playback;value.type=type;
        if(editPlayback)editPlayback(true,value);
    }
    void setPlaybackOption(std::uint32_t flag,bool set){
        auto value=playback;
        value.options=(value.options&~flag)|(set?flag:0);
        if(editPlayback)editPlayback(true,value);
    }
    static void showDecimal(ProducerInsetTextEditor& editor,const juce::String& text,bool enabled,bool preserve){
        editor.setReadOnly(!enabled);
        editor.setWantsKeyboardFocus(enabled);
        editor.setColour(juce::TextEditor::backgroundColourId,juce::Colour(enabled?0xffffffff:0xffdedede));
        const auto ink=juce::Colour(enabled?0xff000000:0xff646464);
        editor.setColour(juce::TextEditor::textColourId,ink);
        if(!preserve||!editor.hasKeyboardFocus(false))editor.setText(text,juce::dontSendNotification);
        editor.applyColourToAllText(ink,true);
    }
    void changeLink(const std::function<void(dm::DlsWaveLink&)>& edit){if(!updating&&editLink)editLink(edit);}
    void changeSample(const std::function<void(dm::Region&)>& edit){if(!updating&&editSample)editSample(edit);}
    void setLinkFlag(std::uint16_t flag,bool on){
        changeLink([&](auto& link){
            link.options=static_cast<std::uint16_t>((link.options&~flag)|(on?flag:0));
            if(flag==dm::dlsMultichannel&&on&&link.channel==0)link.channel=1;
        });
    }
    template<class Value>
    void bindOverride(ProducerCheckBox& check,bool& armed,Value dm::Region::* member){
        check.onClick=[this,&check,&armed,member]{
            armed=check.getToggleState();
            if(armed){if(refresh)refresh();}
            else changeSample([&](auto& sample){sample.*member=defaults.*member;});
        };
    }
    void setupDecimal(ProducerInsetTextEditor& editor,const char* name,double low,double high,std::function<void(double)> commit){
        editor.setTitle(name);editor.setFont(juce::FontOptions(11));editor.setSelectAllWhenFocused(true);
        editor.onReturnKey=[this,&editor,low,high,commit=std::move(commit)]{
            if(editor.isReadOnly())return;
            try{commit(decimal(editor.getText(),low,high));}
            catch(const std::exception&){if(refresh)refresh();}
        };
        editor.onEscapeKey=[this]{if(refresh)refresh();};
    }
    static void commitDecimal(ProducerInsetTextEditor& field,double value){
        field.setText(juce::String(value,2),juce::dontSendNotification);
        if(field.onReturnKey)field.onReturnKey();
    }
    bool updating=false,armedAttenuation=false,armedTuning=false,armedRoot=false;
    dm::Region defaults;
    std::size_t frames=0;
    dm::DlsSamplePlayback playback,wavePlayback;
    ProducerGroupFrame linkFrame{""},overrideFrame{TRANS("Override Wave Settings")};
    ProducerGroupFrame playbackFrame{""};
    ProducerCheckBox phase{TRANS("Phase Group ID")},master{TRANS("Master")},multichannel{TRANS("Multichannel")},
        attenuation{TRANS("Attenuation")},tuning{TRANS("Fine Tune")},root{TRANS("Root Note")};
    PropertyNumberField phaseGroup,rootValue;
    PropertyNumberField loopStart,loopLength;
    ProducerCheckBox playbackOverride{TRANS("Override Wave Settings")},truncation{TRANS("Allow Sample Truncation")},
        compression{TRANS("Allow Sample Compression")},loop{TRANS("Loop")};
    ProducerRadioButton forward{TRANS("Forward")},loopAndRelease{TRANS("Loop and Release")};
    ProducerClassicComboBox channel;
    DlsSliderLook sliderLook;
    juce::Slider attenuationSlider,tuningSlider;
    ProducerInsetTextEditor attenuationValue,tuningValue;
    juce::Label db{{},"dB"},semitones{{},"S/Tones"},playbackCaption{{},TRANS("Play Back:")},
        sampleLengthCaption{{},TRANS("Sample Length:")},sampleLength,startCaption{{},TRANS("Start:")},lengthCaption{{},TRANS("Length:")};
};

class ProducerProperties::DlsWavePanel final : public juce::Component {
public:
    DlsWavePanel(){
        for(auto* item:std::initializer_list<juce::Component*>{&attenuationLabel,&tuningLabel,&attenuationSlider,
            &tuningSlider,&db,&semitones,&rootLabel,&sampleLength,&loop,&forward,&release,&startLabel,&endLabel,&lengthLabel})
            addAndMakeVisible(item);
        setupLevel(attenuation,attenuationSlider,"Attenuation (dB)",-24,96,0.1,655360,&dm::Region::attenuation);
        setupLevel(tuning,tuningSlider,"Fine Tune (semitones)",-120,120,0.01,100,&dm::Region::fineTune);
        root.setup(*this,"Root Note",true,true);
        root.editor.setInputRestrictions(4,"");
        start.setup(*this,"Loop Start",true,true);
        end.setup(*this,"Loop End",true,true);
        length.setup(*this,"Loop Length",true,true);
        for(auto* field:{&root,&start,&end,&length}){
            field->editor.insetFrame=true;
            field->editor.submitOnFocusLoss=false;
            field->editor.cancel=[this]{if(refresh)refresh();};
        }
        addChildComponent(selectionLabel);
        selectionLabel.setFont(juce::FontOptions(12));
        selectionLabel.setText(TRANS("Selection"),juce::dontSendNotification);
        selectionStart.setup(*this,"Selection Start",true,true);
        selectionEnd.setup(*this,"Selection End",true,true);
        selectionLength.setup(*this,"Selection Length",true,true);
        for(auto* field:{&selectionStart,&selectionEnd,&selectionLength}){
            field->editor.insetFrame=true;
            field->editor.submitOnFocusLoss=false;
            field->editor.cancel=[this]{if(refresh)refresh();};
        }
        selectionStart.editor.submit=[this](int delta){
            submitSelection([&](auto range){
                if(waveEditor->selectionLengthLocked()){
                    const auto first=std::size_t(readPosition(selectionStart,0,frames-range.length,delta));
                    return std::pair{first,first+range.length-1};
                }
                const auto first=readPosition(selectionStart,0,frames-1,delta);
                return std::pair{std::size_t(first),std::max<std::size_t>(first,range.end)};
            });
        };
        selectionEnd.editor.submit=[this](int delta){
            submitSelection([&](auto range){
                if(waveEditor->selectionLengthLocked()){
                    const auto last=std::size_t(readPosition(selectionEnd,range.length-1,frames-1,delta));
                    return std::pair{last+1-range.length,last};
                }
                const auto last=readPosition(selectionEnd,0,frames-1,delta);
                return std::pair{std::min<std::size_t>(range.start,last),std::size_t(last)};
            });
        };
        selectionLength.editor.submit=[this](int delta){
            submitSelection([&](auto range){
                const auto count=readPosition(selectionLength,1,frames-range.start,delta);
                return std::pair{range.start,range.start+count-1};
            });
        };
        root.editor.submit=[this](int delta){
            submit([&](auto& value){
                auto note=0;
                while(note<128&&!root.editor.getText().trim().equalsIgnoreCase(DlsRegionPanel::dlsNote(note)))++note;
                if(note==128)note=static_cast<int>(integer(root.editor.getText(),0,127));
                value.unityNote=static_cast<std::uint16_t>(std::clamp(note+delta,0,127));
            });
        };
        start.editor.submit=[this](int delta){
            if(!delta&&start.editor.getText()==start.saved)return;
            submit([&](auto& value){
                const auto last=value.loopStart+value.loopLength-1;
                const bool locked=!waveEditor||waveEditor->loopLengthLocked();
                value.loopStart=readPosition(start,0,locked?frames-value.loopLength:last,delta);
                if(!locked)value.loopLength=last-value.loopStart+1;
            });
        };
        end.editor.submit=[this](int delta){
            if(!delta&&end.editor.getText()==end.saved)return;
            submit([&](auto& value){
                const bool locked=waveEditor&&waveEditor->loopLengthLocked();
                const auto last=readPosition(end,locked?value.loopLength-1:value.loopStart,frames-1,delta);
                if(locked)value.loopStart=last+1-value.loopLength;
                else value.loopLength=last-value.loopStart+1;
            });
        };
        length.editor.submit=[this](int delta){submit([&](auto& value){
            value.loopLength=readPosition(length,1,frames-value.loopStart,delta);
        });};
        loop.onClick=[this]{submit([this](auto& value){
            value.loopStart=0;
            value.loopLength=loop.getToggleState()?static_cast<std::uint32_t>(frames):0;
        });};
        forward.setRadioGroupId(1,juce::dontSendNotification);
        release.setRadioGroupId(1,juce::dontSendNotification);
        forward.onClick=[this]{submit([](auto& value){value.loopType=0;});};
        release.onClick=[this]{submit([](auto& value){value.loopType=1;});};
        forward.moveSelection=[this](int){release.triggerClick();release.grabKeyboardFocus();};
        release.moveSelection=[this](int){forward.triggerClick();forward.grabKeyboardFocus();};
        addChildComponent(lockLength);
        lockLength.setTitle(TRANS("Lock Loop Length"));
        lockLength.onClick=[this]{
            if(!waveEditor)return;
            waveEditor->setLoopLengthLocked(lockLength.getToggleState());
            showLoopRange(sample,false,true,true);
        };
        addChildComponent(lockSelectionLength);
        lockSelectionLength.setTitle(TRANS("Lock Selection Length"));
        lockSelectionLength.onClick=[this]{
            if(!waveEditor)return;
            waveEditor->setSelectionLengthLocked(lockSelectionLength.getToggleState());
            updateSelection(true,waveEditor.getComponent(),false);
        };
        addChildComponent(allowTruncation);
        addChildComponent(allowCompression);
        allowTruncation.onClick=[this]{setSampleOption(dm::dlsNoTruncation,allowTruncation.getToggleState());};
        allowCompression.onClick=[this]{setSampleOption(dm::dlsNoCompression,allowCompression.getToggleState());};
        for(auto* label:{&attenuationLabel,&tuningLabel,&db,&semitones,&rootLabel,&sampleLength,&startLabel,&endLabel,&lengthLabel})
            label->setFont(juce::FontOptions(12));
    }
    std::function<void(const dm::Region&)> edit;
    std::function<void(const dm::Region&,std::uint32_t)> editOptions;
    std::function<void()> refresh;
    std::function<void(std::size_t,std::size_t)> editSelection;
    void setWaveEditor(WaveEditor* editor){
        if(waveEditor==editor)return;
        waveEditor=editor;
        start.editor.submitOnFocusLoss=editor!=nullptr;
        end.editor.submitOnFocusLoss=editor!=nullptr;
        resized();
    }
    void updateSelection(bool standalone,WaveEditor* editor,bool preserve){
        selectionLabel.setVisible(standalone);
        lockSelectionLength.setVisible(standalone);
        for(auto* field:{&selectionStart,&selectionEnd,&selectionLength}){
            field->editor.setVisible(standalone);
            field->up.setVisible(standalone);
            field->down.setVisible(standalone);
        }
        if(!standalone)return;
        selection=editor?editor->selectionRange():WaveEditor::Selection{0,0,frames?std::size_t(1):std::size_t(0)};
        const bool enabled=editor&&frames>0;
        const bool locked=editor&&editor->selectionLengthLocked();
        lockSelectionLength.setEnabled(enabled);
        lockSelectionLength.setToggleState(locked,juce::dontSendNotification);
        const auto number=[](std::size_t position){return juce::String(static_cast<juce::int64>(position));};
        selectionStart.show(number(selection.start),enabled,preserve);
        selectionEnd.show(number(selection.end),enabled,preserve);
        selectionLength.show(number(selection.length),enabled&&!locked,preserve);
        placeSelectionFields();
    }
    void updateOptions(bool standalone,std::uint32_t options){
        sampleOptions=options;
        attenuationSlider.setLookAndFeel(standalone?&sliderLook:nullptr);
        tuningSlider.setLookAndFeel(standalone?&sliderLook:nullptr);
        allowTruncation.setVisible(standalone);
        allowCompression.setVisible(standalone);
        allowTruncation.setEnabled(waveEditor!=nullptr);
        allowCompression.setEnabled(waveEditor!=nullptr);
        allowTruncation.setToggleState(!(options&dm::dlsNoTruncation),juce::dontSendNotification);
        allowCompression.setToggleState(!(options&dm::dlsNoCompression),juce::dontSendNotification);
    }
    void update(dm::Region value,std::size_t count,bool preserve,bool showFullRange=false,bool editable=true){
        sample=value;
        frames=count;
        const bool looping=sample.loopLength>0;
        attenuation.show(juce::String(sample.attenuation/655360.0,1),editable,preserve);
        tuning.show(juce::String(sample.fineTune/100.0,2),editable,preserve);
        attenuationSlider.setValue(sample.attenuation/655360.0,juce::dontSendNotification);
        tuningSlider.setValue(sample.fineTune/100.0,juce::dontSendNotification);
        root.show(DlsRegionPanel::dlsNote(sample.unityNote),editable,preserve);
        sampleLength.setText("Sample Length: "+juce::String(static_cast<juce::int64>(frames)),juce::dontSendNotification);
        loop.setToggleState(looping,juce::dontSendNotification);
        loop.setEnabled(editable&&frames>0);
        attenuationSlider.setEnabled(editable);
        tuningSlider.setEnabled(editable);
        forward.setToggleState(sample.loopType==0,juce::dontSendNotification);
        release.setToggleState(sample.loopType==1,juce::dontSendNotification);
        forward.setEnabled(editable&&looping);release.setEnabled(editable&&looping);
        showLoopRange(sample,preserve,showFullRange,editable);
    }
    void showLoopRange(const dm::Region& displayed,bool preserve,bool showFullRange,bool editable){
        const bool looping=displayed.loopLength>0;
        const bool locked=waveEditor&&waveEditor->loopLengthLocked();
        lockLength.setVisible(waveEditor!=nullptr);
        lockLength.setEnabled(editable&&looping);
        lockLength.setToggleState(locked,juce::dontSendNotification);
        start.show(juce::String(displayed.loopStart),editable&&looping,preserve);
        end.show(juce::String(looping?displayed.loopStart+displayed.loopLength-1:
            static_cast<juce::int64>(showFullRange&&frames?frames-1:0)),editable&&looping,preserve);
        length.show(juce::String(looping?displayed.loopLength:static_cast<juce::int64>(showFullRange?frames:0)),
            editable&&looping&&!locked,preserve);
    }
    void resized() override{
        attenuationLabel.setBounds(12,8,80,17);attenuationSlider.setBounds(88,8,164,17);
        attenuation.place(260,8,62,17);db.setBounds(326,8,42,17);
        tuningLabel.setBounds(12,28,80,17);tuningSlider.setBounds(88,28,164,17);
        tuning.place(260,28,62,17);semitones.setBounds(326,28,45,17);
        rootLabel.setBounds(12,51,68,18);root.place(82,51,68,18);
        sampleLength.setBounds(192,51,155,18);
        loop.setBounds(12,73,66,18);forward.setBounds(82,73,92,18);release.setBounds(180,73,136,18);
        const auto columns=rangeColumns();
        startLabel.setBounds(columns[0],94,82,16);endLabel.setBounds(columns[1],94,82,16);lengthLabel.setBounds(columns[2],94,82,16);
        const int width=waveEditor?78:84;
        start.place(columns[0],111,width,19);end.place(columns[1],111,width,19);length.place(columns[2],111,width,19);
        lockLength.setBounds(columns[2]+84,111,52,19);
        placeSelectionFields();
        allowTruncation.setBounds(12,151,174,18);
        allowCompression.setBounds(198,151,170,18);
    }
private:
    dm::Region sample;
    std::uint32_t sampleOptions=0;
    std::size_t frames=0;
    PropertyNumberField attenuation,tuning;
    DlsSliderLook sliderLook;
    juce::Slider attenuationSlider,tuningSlider;
    juce::Label attenuationLabel{{},TRANS("Attenuation")},tuningLabel{{},TRANS("Fine Tune")},db{{},"dB"},semitones{{},"S/Tones"};
    PropertyNumberField root,start,end,length;
    PropertyNumberField selectionStart,selectionEnd,selectionLength;
    juce::Label selectionLabel;
    WaveEditor::Selection selection{};
    juce::Component::SafePointer<WaveEditor> waveEditor;
    juce::Label rootLabel{{},TRANS("Root Note")},sampleLength,startLabel{{},TRANS("Start")},endLabel{{},TRANS("End")},lengthLabel{{},TRANS("Length")};
    ProducerCheckBox loop{TRANS("Loop")};
    ProducerCheckBox lockLength{TRANS("Lock")};
    ProducerCheckBox lockSelectionLength{TRANS("Lock")};
    ProducerCheckBox allowTruncation{TRANS("Allow Sample Truncation")},allowCompression{TRANS("Allow Sample Compression")};
    ProducerRadioButton forward{TRANS("Forward")},release{TRANS("Loop and Release")};
    void setSampleOption(std::uint32_t flag,bool allowed){
        if(editOptions)editOptions(sample,allowed?sampleOptions&~flag:sampleOptions|flag);
    }
    std::array<int,3> rangeColumns() const{
        return waveEditor?std::array{78,163,248}:std::array{82,183,284};
    }
    void placeSelectionFields(){
        const auto columns=rangeColumns();
        selectionLabel.setBounds(12,131,68,17);
        selectionStart.place(columns[0],131,78,17);selectionEnd.place(columns[1],131,78,17);selectionLength.place(columns[2],131,78,17);
        lockSelectionLength.setBounds(columns[2]+84,131,52,17);
    }
    void submitSelection(const std::function<std::pair<std::size_t,std::size_t>(WaveEditor::Selection)>& positions){
        if(!editSelection||!waveEditor||!frames)return;
        try{
            const auto [first,last]=positions(selection);
            editSelection(first,last);
        }catch(const std::exception&){if(refresh)refresh();}
    }
    template<class Value>
    void setupLevel(PropertyNumberField& field,juce::Slider& slider,const char* title,double low,double high,
                    double step,double scale,Value dm::Region::*member){
        field.setup(*this,title,true,true);
        field.editor.setInputRestrictions(9,"-0123456789.");
        field.editor.insetFrame=true;
        field.editor.submitOnFocusLoss=false;
        field.editor.cancel=[this]{if(refresh)refresh();};
        field.editor.submit=[this,&field,low,high,step,scale,member](int delta){
            submit([&](auto& value){
                const auto level=std::clamp(decimal(field.editor.getText(),low,high)+delta*step,low,high);
                value.*member=static_cast<Value>(std::llround(level*scale));
            });
        };
        slider.setTitle(title);
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        slider.setRange(low,high,step);
        slider.setChangeNotificationOnlyOnRelease(true);
        slider.onValueChange=[this,&slider,scale,member]{
            submit([&](auto& value){value.*member=static_cast<Value>(std::llround(slider.getValue()*scale));});
        };
    }
    static std::uint32_t readPosition(const PropertyNumberField& field,Tick low,Tick high,int delta){
        return static_cast<std::uint32_t>(std::clamp(integer(field.editor.getText(),low,high)+delta,low,high));
    }
    void submit(const std::function<void(dm::Region&)>& change){
        try{
            auto value=sample;
            change(value);
            if(edit)edit(value);
        }catch(const std::exception&){if(refresh)refresh();}
    }
};

class ProducerProperties::DlsWaveInfoPanel final : public juce::Component {
public:
    DlsWaveInfoPanel(){
        for(std::size_t i=0;i<editors.size();++i){
            addAndMakeVisible(labels[i]);
            addAndMakeVisible(editors[i]);
            labels[i].setText(names[i]+(i==3?"":":"),juce::dontSendNotification);
            labels[i].setFont(juce::FontOptions(12));
            auto& field=editors[i];
            field.setTitle(names[i]);
            field.setFont(juce::FontOptions(12));
            field.setMultiLine(i==3,i==3);
            field.setScrollbarsShown(i==3);
            field.onReturnKey=[this,i]{apply(i);};
            field.onFocusLost=[this,i]{if(isShowing())apply(i);};
            field.onEscapeKey=[this,i]{editors[i].setText(values[i],false);};
        }
        for(auto* label:{&rateLabel,&bitsLabel,&lengthLabel}){
            label->setFont(juce::FontOptions(12));
            addAndMakeVisible(*label);
        }
        for(auto* field:{&rate,&bits,&length}){
            addAndMakeVisible(*field);
            field->setReadOnly(true);
            field->setWantsKeyboardFocus(false);
            field->setFont(juce::FontOptions(12));
            field->setColour(juce::TextEditor::backgroundColourId,segmentPageColour);
        }
        rate.setTitle(TRANS("Sample Rate"));
        bits.setTitle(TRANS("Sample Size"));
        length.setTitle(TRANS("Length"));
        addAndMakeVisible(guid);
    }
    std::function<void(dm::DlsWaveInfoField,const std::string&)> edit;
    ProducerDialogButton guid{TRANS("Edit GUID")};
    void update(const producer::formats::Chunk& wave,const dm::PcmInfo& pcm,bool preserve){
        for(std::size_t i=0;i<editors.size();++i){
            values[i]=juce::String::fromUTF8(dm::dlsWaveInfo(wave,static_cast<dm::DlsWaveInfoField>(i)).c_str());
            if(!preserve||!editors[i].hasKeyboardFocus(false))
                editors[i].setText(values[i],false);
        }
        rate.setText(juce::String(pcm.sampleRate),false);
        bits.setText(juce::String(pcm.bits),false);
        length.setText(juce::String(static_cast<juce::int64>(pcm.frames)),false);
    }
    void resized() override{
        labels[0].setBounds(10,9,58,20);editors[0].setBounds(69,9,120,20);
        labels[1].setBounds(10,37,58,20);editors[1].setBounds(69,37,120,20);
        labels[2].setBounds(199,9,63,20);editors[2].setBounds(261,9,getWidth()-272,20);
        labels[3].setBounds(199,32,120,17);editors[3].setBounds(199,50,getWidth()-210,70);
        rateLabel.setBounds(10,65,58,20);rate.setBounds(69,65,120,20);
        bitsLabel.setBounds(10,93,58,20);bits.setBounds(69,93,120,20);
        lengthLabel.setBounds(10,121,58,20);length.setBounds(69,121,120,20);
        guid.setBounds(getWidth()-100,127,88,22);
    }
private:
    const std::array<juce::String,4> names{"Subject","Author","Copyright","Information"};
    std::array<juce::Label,4> labels;
    std::array<ProducerInsetTextEditor,4> editors;
    std::array<juce::String,4> values;
    juce::Label rateLabel{{},TRANS("Sample Rate:")},bitsLabel{{},TRANS("Sample Size:")},lengthLabel{{},TRANS("Length:")};
    ProducerInsetTextEditor rate,bits,length;
    void apply(std::size_t index){
        const auto value=editors[index].getText();
        if(value==values[index]||!edit)return;
        values[index]=value;
        edit(static_cast<dm::DlsWaveInfoField>(index),value.toStdString());
    }
};

class ProducerProperties::DlsWaveCompressionPanel final : public juce::Component {
public:
    DlsWaveCompressionPanel(){
        for(auto* item:std::initializer_list<juce::Component*>{&compressionFrame,&streamingFrame,&compressed,
            &typeLabel,&attributesLabel,&sizeLabel,&ratioLabel,&startLabel,&aheadLabel,&startUnits,&aheadUnits,
            &streaming,&noPreroll,&type,&attributes,&size,&ratio,&aheadFrames})
            addAndMakeVisible(item);
        type.addItem("CCITT A-Law",1);
        attributes.addItem(TRANS("No valid compression"),1);
        type.setSelectedId(1,juce::dontSendNotification);
        attributes.setSelectedId(1,juce::dontSendNotification);
        type.setTitle(TRANS("Type"));
        attributes.setTitle(TRANS("Attributes"));
        for(auto* control:std::initializer_list<juce::Component*>{&compressed,&type,&attributes,&startLabel,
            &startUnits,&streaming,&noPreroll,&aheadLabel,&aheadUnits,&aheadFrames})
            control->setEnabled(false);
        compressed.setTooltip(TRANS("No authoring codec available for this Wave."));
        start.setup(*this,"Decompressed Start",true,true);
        ahead.setup(*this,"Read Ahead (ms)",true,true);
        start.editor.insetFrame=true;
        ahead.editor.insetFrame=true;
        ahead.editor.setInputRestrictions(15,"0123456789");
        ahead.editor.cancel=[this]{ahead.show(ahead.saved,ahead.editor.isEnabled(),false);};
        ahead.editor.submit=[this](int delta){
            if(!canStream||!settings.enabled||(!delta&&ahead.editor.getText()==ahead.saved))return;
            try{
                constexpr auto maximum=INT64_MAX/10000;
                auto next=settings;
                const auto milliseconds=std::clamp(integer(ahead.editor.getText(),0,maximum)+delta,Tick{0},maximum);
                next.readAhead=milliseconds*10000;
                if(edit)edit(next);
            }catch(const std::exception&){ahead.editor.cancel();}
        };
        streaming.onClick=[this]{
            auto next=settings;
            next.enabled=streaming.getToggleState();
            if(edit)edit(next);
        };
        noPreroll.onClick=[this]{
            auto next=settings;
            next.noPreroll=noPreroll.getToggleState();
            if(edit)edit(next);
        };
        for(auto* label:{&typeLabel,&attributesLabel,&sizeLabel,&ratioLabel,&startLabel,&aheadLabel,&startUnits,&aheadUnits,&size,&ratio,&aheadFrames})
            label->setFont(juce::FontOptions(11.5f));
        for(auto* value:{&size,&ratio,&aheadFrames}){
            value->setColour(juce::Label::backgroundColourId,juce::Colour(0xffe5e5e5));
            value->setColour(juce::Label::outlineColourId,juce::Colour(0xffa0a0a0));
        }
        size.setTitle(TRANS("File Size"));
        ratio.setTitle(TRANS("Compression Ratio"));
        aheadFrames.setTitle(TRANS("Read Ahead samples"));
    }
    std::function<void(const dm::WaveStreaming&)> edit;
    void update(const dm::PcmInfo& pcm,const dm::WaveStreaming& options,bool standalone,bool editable,bool preserve){
        settings=options;
        canStream=editable;
        const bool canChangeBuffer=canStream&&options.enabled;
        const auto typeName=standalone?juce::String("No codec available"):juce::String("CCITT A-Law");
        type.changeItemText(1,typeName);
        type.setText(typeName,juce::dontSendNotification);
        streaming.setTooltip(standalone?"Load the Wave in chunks for playback.":"DLS pool Wave streaming is unavailable.");
        streaming.setEnabled(canStream);
        for(auto* control:std::initializer_list<juce::Component*>{&noPreroll,&aheadLabel,&aheadUnits,&aheadFrames})
            control->setEnabled(canChangeBuffer);
        size.setText(juce::String(static_cast<juce::int64>(pcm.frames*pcm.blockAlign))+" bytes",juce::dontSendNotification);
        ratio.setText("1:1.000000",juce::dontSendNotification);
        start.show("0",false,false);
        streaming.setToggleState(options.enabled,juce::dontSendNotification);
        noPreroll.setToggleState(options.noPreroll,juce::dontSendNotification);
        const auto milliseconds=options.readAhead/10000;
        ahead.show(juce::String(milliseconds),canChangeBuffer,preserve);
        // The observed DLS panel uses whole kHz. Standalone Waves use the playback rate.
        const auto frames=standalone?std::ceil(static_cast<long double>(options.readAhead)*pcm.sampleRate/10000000)
            :static_cast<long double>(milliseconds)*(pcm.sampleRate/1000);
        const auto shown=frames>=static_cast<long double>(INT64_MAX)?INT64_MAX:static_cast<juce::int64>(frames);
        aheadFrames.setText(juce::String(shown)+" samples",juce::dontSendNotification);
    }
    void resized() override{
        const auto w=getWidth();
        compressionFrame.setBounds(8,4,w-16,94);
        compressed.setBounds(15,11,115,18);
        typeLabel.setBounds(141,11,45,18);type.setBounds(188,11,w-207,18);
        attributesLabel.setBounds(128,33,60,18);attributes.setBounds(188,33,w-207,18);
        sizeLabel.setBounds(15,55,54,18);size.setBounds(70,55,94,18);
        ratioLabel.setBounds(180,55,100,18);ratio.setBounds(281,55,w-300,18);
        startLabel.setBounds(15,76,120,18);start.place(136,76,84,18);startUnits.setBounds(228,76,60,18);
        streamingFrame.setBounds(8,103,w-16,49);
        streaming.setBounds(15,109,85,18);noPreroll.setBounds(102,109,132,18);
        aheadLabel.setBounds(15,129,68,18);ahead.place(85,129,70,18);aheadUnits.setBounds(161,129,30,18);
        aheadFrames.setBounds(194,129,w-213,18);
    }
private:
    dm::WaveStreaming settings;
    bool canStream=false;
    ProducerGroupFrame compressionFrame{""},streamingFrame{""};
    ProducerCheckBox compressed{TRANS("Compressed")},streaming{TRANS("Streaming")},noPreroll{TRANS("Don't pre-roll")};
    ProducerClassicComboBox type,attributes;
    PropertyNumberField start,ahead;
    juce::Label typeLabel{{},TRANS("Type:")},attributesLabel{{},TRANS("Attributes:")},sizeLabel{{},TRANS("File Size")},
        ratioLabel{{},TRANS("Compression Ratio")},startLabel{{},TRANS("Decompressed Start:")},aheadLabel{{},TRANS("Read Ahead:")},
        startUnits{{},TRANS("samples")},aheadUnits{{},"ms"},size,ratio,aheadFrames;
};

namespace {
juce::String inversionPitchName(int pitch) {
    return juce::MidiMessage::getMidiNoteName(pitch,true,false,0)+" "+juce::String(pitch/12);
}
std::optional<int> parseInversionPitch(const juce::String& input) {
    const auto text=input.removeCharacters(" \t");
    for(int pitch=0;pitch<128;++pitch){
        const auto octave=juce::String(pitch/12);
        if(text.equalsIgnoreCase(juce::MidiMessage::getMidiNoteName(pitch,true,false,0)+octave)||
           text.equalsIgnoreCase(juce::MidiMessage::getMidiNoteName(pitch,false,false,0)+octave))return pitch;
    }
    return {};
}
}
class ProducerProperties::PatternTrackPanel final : public juce::Component {
public:
    enum class VariationField { lock, play };
    struct PartState {
        juce::String name;
        dm::StyleMeter meter;
        unsigned measures;
        std::uint32_t channel;
        juce::String channelName;
        bool renameChannel;
        std::uint8_t lock,play;
        std::uint8_t defaultMode,chordLevel;
        std::bitset<256> usedLocks;
        dm::StyleInversionSettings inversion;
        dm::PatternExtraBars extraBars;
    };

    PatternTrackPanel(){
        for(auto* component:std::initializer_list<juce::Component*>{&groupFrame_,&groupLabel_,&group_,&groupHint_,
                &playbackFrame_,&controlFrame_,&composeFrame_,&transitionFrame_,&transition_,&summary_,&details_,
                &nameLabel_,&name_,&lengthLabel_,&length_,&measures_,&meterLabel_,&meter_,&resetOrder_,
                &partNameLabel_,&partName_,&channelLabel_,&channelName_,&partTiming_,&partLength_,
                &variationFrame_,&lockLabel_,&lock_,&playLabel_,&play_,&defaultModeFrame_,&defaultMode_,&chordLevel_,
                &noteColourFrame_,&unselectedColour_,&selectedColour_,&inversionFrame_,&automaticInversion_,
                &lowLabel_,&highLabel_})
            addChildComponent(*component);
        for(auto* label:{&groupLabel_,&groupHint_,&summary_,&nameLabel_,&lengthLabel_,&measures_,&meterLabel_,
                         &partNameLabel_,&channelLabel_,&partTiming_,&lockLabel_,&playLabel_,&lowLabel_,&highLabel_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({});
        }
        groupHint_.setJustificationType(juce::Justification::topLeft);
        group_.setTitle(TRANS("Track Group"));
        for(int i=1;i<=32;++i)group_.addItem(juce::String(i),i);
        group_.onChange=[this]{
            const auto id=group_.getSelectedId();
            if(id>0&&changeGroup)changeGroup(std::uint32_t{1}<<(id-1));
        };
        for(std::size_t i=0;i<checks_.size();++i){
            auto& check=checks_[i];
            check.setExplicitFocusOrder(static_cast<int>(i)+1);
            check.onClick=[this,i]{if(changeFlag)changeFlag(flags_[i],checks_[i].getToggleState());};
            addChildComponent(check);
        }
        checks_[4].setEnabled(false);
        checks_[4].setTooltip(TRANS("The design-only track field has not been identified in the original files."));
        checks_[10].setEnabled(false);
        checks_[11].setEnabled(false);
        transition_.setEnabled(false);
        for(auto& radio:transitionChoices_){
            radio.setEnabled(false);
            addChildComponent(radio);
        }
        details_.onClick=[this]{if(openPart)openPart();};
        partLength_.onClick=[this]{if(openPartLength)openPartLength();};
        name_.setTitle(TRANS("Pattern Name"));
        name_.setExplicitFocusOrder(1);
        name_.onReturnKey=[this]{commitName();};
        name_.onFocusLost=[this]{
            const auto caret=name_.getCaretPosition();
            name_.setHighlightedRegion({caret,caret});
            commitName();
        };
        name_.onEscapeKey=[this]{name_.setText(savedName_,false);};
        length_.setExplicitFocusOrder(2);
        meter_.setExplicitFocusOrder(3);
        resetOrder_.setExplicitFocusOrder(4);
        length_.onClick=[this]{if(openLayout)openLayout(true);};
        meter_.onClick=[this]{if(openLayout)openLayout(false);};
        resetOrder_.onClick=[this]{if(changeReset)changeReset(resetOrder_.getToggleState());};
        meter_.paintLabel=[this](auto& g,auto bounds){
            const int divider=bounds.getX()+42;
            g.drawText(meter_.getButtonText(),bounds.withWidth(39).reduced(5,0),juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xffa0a0a0));
            g.fillRect(divider,bounds.getY()+3,1,bounds.getHeight()-6);
            drawProducerBeatDivision(g,bounds.withLeft(divider+5),static_cast<int>(patternMeter_.grids),
                                     static_cast<int>(patternMeter_.denominator),
                                     meter_.isEnabled() ? juce::Colours::black : juce::Colours::grey);
        };
        partChannel_.setup(*this,"PChannel",true,true);
        partChannel_.editor.insetFrame=true;
        partName_.setTitle(TRANS("Part Name"));
        channelName_.setTitle(TRANS("PChannel Name"));
        for(auto* field:std::initializer_list<juce::TextEditor*>{&name_,&partName_,&partChannel_.editor,&channelName_}){
            field->setFont(juce::FontOptions(11.0f));
            field->setIndents(3,1);
            field->setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0066b8));
            field->setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
            field->setSelectAllWhenFocused(true);
        }
        partName_.setExplicitFocusOrder(1);
        partChannel_.editor.setExplicitFocusOrder(2);
        channelName_.setExplicitFocusOrder(3);
        automaticInversion_.setExplicitFocusOrder(4);
        automaticInversion_.onClick=[this]{
            if(!partState_||!changeInversion)return;
            auto value=partState_->inversion;
            value.automatic=automaticInversion_.getToggleState();
            changeInversion(value);
        };
        for(bool upper:{false,true}){
            auto& field=upper?inversionHigh_:inversionLow_;
            field.setup(*this,upper?"High inversion boundary":"Low inversion boundary",true,true);
            field.editor.setInputRestrictions(7,"ABCDEFGabcdefbB#0123456789 ");
            field.editor.setFont(juce::FontOptions(11.0f));
            field.editor.setIndents(3,1);
            field.editor.insetFrame=true;
            field.editor.setExplicitFocusOrder(upper?6:5);
            field.editor.cancel=[&field]{field.editor.setText(field.saved,false);};
            field.editor.submit=[this,upper](int delta){submitInversionBoundary(upper,delta);};
        }
        lock_.setTitle(TRANS("Variation Lock ID"));
        lock_.setExplicitFocusOrder(7);
        lock_.onChange=[this]{applyVariationChoice(lock_,VariationField::lock);};
        play_.setTitle(TRANS("Variation Play Order"));
        play_.setExplicitFocusOrder(8);
        for(const auto& [mode,label]:playChoices_)play_.addItem(TRANS(label),static_cast<int>(mode)+1);
        play_.onChange=[this]{applyVariationChoice(play_,VariationField::play);};
        defaultMode_.setTitle(TRANS("Default Play Mode"));
        defaultMode_.setExplicitFocusOrder(11);
        for(const auto& [mode,label]:defaultModeChoices_)defaultMode_.addItem(TRANS(label),static_cast<int>(mode)+1);
        defaultMode_.onChange=[this]{
            const auto id=defaultMode_.getSelectedId();
            if(partState_&&defaultMode_.isShowing()&&id>0&&id!=partState_->defaultMode+1&&changeDefaultMode)
                changeDefaultMode(static_cast<std::uint8_t>(id-1));
        };
        chordLevel_.setTitle(TRANS("Chord Level"));
        chordLevel_.setExplicitFocusOrder(12);
        for(int level=4;level>0;--level)chordLevel_.addItem("Chord Level "+juce::String(level),level);
        chordLevel_.onChange=[this]{
            const auto id=chordLevel_.getSelectedId();
            if(!partState_||!chordLevel_.isShowing()||id<=0)return;
            const auto value=static_cast<std::uint8_t>(id-1);
            if(partState_->defaultMode<=2){
                if(value!=partState_->defaultMode&&changeDefaultMode)changeDefaultMode(value);
            }else if(value!=partState_->chordLevel&&changeChordLevel)changeChordLevel(value);
        };
        unselectedColour_.setExplicitFocusOrder(9);
        selectedColour_.setExplicitFocusOrder(10);
        unselectedColour_.onClick=[this]{if(openNoteColour)openNoteColour(dm::StyleNoteColour::unselected);};
        selectedColour_.onClick=[this]{if(openNoteColour)openNoteColour(dm::StyleNoteColour::selected);};
        details_.setExplicitFocusOrder(13);
        partName_.onReturnKey=[this]{
            if(partName_.isShowing()&&partState_&&partName_.getText()!=partState_->name&&changePartName)
                changePartName(partName_.getText());
        };
        partName_.onFocusLost=[this]{
            const auto caret=partName_.getCaretPosition();
            partName_.setHighlightedRegion({caret,caret});
            partName_.onReturnKey();
        };
        partName_.onEscapeKey=[this]{if(partState_)partName_.setText(partState_->name,false);};
        partChannel_.editor.submit=[this](int delta){
            if(partChannel_.editor.isShowing()&&partChannel_.editor.isEnabled()&&partState_
               &&(delta||partChannel_.editor.getText()!=partChannel_.saved)&&changePartChannel)
                changePartChannel(partChannel_.editor.getText(),delta);
        };
        partChannel_.editor.cancel=[this]{partChannel_.editor.setText(partChannel_.saved,false);};
        channelName_.onFocusLost=channelName_.onReturnKey=[this]{
            if(channelName_.isShowing()&&partState_&&partState_->renameChannel&&
               channelName_.getText()!=partState_->channelName&&changeChannelName)
                changeChannelName(partState_->channel,channelName_.getText());
        };
        channelName_.onEscapeKey=[this]{if(partState_)channelName_.setText(partState_->channelName,false);};
    }
    std::function<void(std::uint32_t)> changeGroup;
    std::function<void(std::uint32_t,bool)> changeFlag;
    std::function<void()> openPart,openPartLength;
    std::function<void(bool)> openLayout,changeReset;
    std::function<void(const juce::String&)> changeName,changePartName;
    std::function<void(const juce::String&,int)> changePartChannel;
    std::function<void(std::uint32_t,const juce::String&)> changeChannelName;
    std::function<void(VariationField,std::uint8_t)> changeVariation;
    std::function<void(std::uint8_t)> changeDefaultMode,changeChordLevel;
    std::function<void(dm::StyleNoteColour)> openNoteColour;
    std::function<void(dm::StyleInversionSettings)> changeInversion;

    void restoreNoteColourFocus(dm::StyleNoteColour target){
        auto& button=target==dm::StyleNoteColour::selected?selectedColour_:unselectedColour_;
        if(button.isShowing())button.grabKeyboardFocus();
    }

    void dismissPartMenus(){
        lock_.dismissList();
        play_.dismissList();
        defaultMode_.dismissList();
        chordLevel_.dismissList();
    }

    int show(int page,std::uint32_t group,std::uint32_t flags,const juce::String& detail,
             const std::optional<dm::StylePattern>& pattern,std::optional<PartState> part,bool preserveFocusedText){
        const bool groupPage=page==5,flagsPage=page==trackFlagsPage,patternPage=page==patternTrackPatternPage;
        const bool partPage=page==patternTrackPartPage;
        for(auto* component:std::initializer_list<juce::Component*>{&groupFrame_,&groupLabel_,&group_,&groupHint_})
            component->setVisible(groupPage);
        for(auto* component:std::initializer_list<juce::Component*>{&playbackFrame_,&controlFrame_,&composeFrame_,
                &transitionFrame_,&transition_})component->setVisible(flagsPage);
        if(groupPage){
            if(std::has_single_bit(group)){
                group_.setSelectedId(1+static_cast<int>(std::countr_zero(group)),juce::dontSendNotification);
            }else group_.setText(group?"Groups "+groups(group):juce::String("None"),juce::dontSendNotification);
        }
        for(std::size_t i=0;i<checks_.size();++i){
            auto& check=checks_[i];
            check.setVisible(flagsPage);
            check.setToggleState((flags&flags_[i])!=0,juce::dontSendNotification);
        }
        constexpr std::array transitionFlags{0x400u,0x800u,0x1000u};
        transition_.setToggleState((flags&0x1c00)!=0,juce::dontSendNotification);
        for(std::size_t i=0;i<transitionChoices_.size();++i){
            auto& radio=transitionChoices_[i];
            radio.setVisible(flagsPage);
            radio.setToggleState((flags&transitionFlags[i])!=0,juce::dontSendNotification);
        }
        summary_.setText(detail,juce::dontSendNotification);
        summary_.setVisible((partPage&&!part)||(patternPage&&!pattern));
        details_.setVisible(partPage&&part.has_value());
        for(auto* component:std::initializer_list<juce::Component*>{&nameLabel_,&name_,&lengthLabel_,&length_,
                &measures_,&meterLabel_,&meter_,&resetOrder_})
            component->setVisible(patternPage&&pattern.has_value());
        if(patternPage&&pattern){
            savedName_=juce::String(pattern->name);
            if(!preserveFocusedText||!name_.hasKeyboardFocus(false))name_.setText(savedName_,false);
            length_.setButtonText(juce::String(pattern->settings.measures));
            length_.setTitle(TRANS("Pattern Length: %s measures").replaceFirstOccurrenceOf("%s",length_.getButtonText()));
            patternMeter_=pattern->settings.meter;
            const auto meterText=juce::String(patternMeter_.beats)+"/"+juce::String(patternMeter_.denominator);
            meter_.setButtonText(meterText);
            meter_.setTitle(TRANS("Pattern Time Signature and Grid: %s, %s grids per beat")
                .replaceFirstOccurrenceOf("%s",meterText)
                .replaceFirstOccurrenceOf("%s",juce::String(patternMeter_.grids)));
            meter_.repaint();
            resetOrder_.setToggleState(pattern->resetVariationOnPlay,juce::dontSendNotification);
        }
        const bool lockChoicesChanged=!partState_||!part||partState_->usedLocks!=part->usedLocks;
        partState_=std::move(part);
        if(!partState_)dismissPartMenus();
        for(auto* component:std::initializer_list<juce::Component*>{&partNameLabel_,&partName_,&channelLabel_,
                &partChannel_.editor,&partChannel_.up,&partChannel_.down,&channelName_,&partTiming_,&partLength_,
                &variationFrame_,&lockLabel_,&lock_,&playLabel_,&play_,&defaultModeFrame_,&defaultMode_,&chordLevel_,
                &noteColourFrame_,&unselectedColour_,&selectedColour_,&inversionFrame_,&automaticInversion_,
                &lowLabel_,&highLabel_,&inversionLow_.editor,&inversionLow_.up,&inversionLow_.down,
                &inversionHigh_.editor,&inversionHigh_.up,&inversionHigh_.down})
            component->setVisible(partPage&&partState_.has_value());
        if(partPage&&partState_){
            const auto& state=*partState_;
            const bool numeric=state.channel<0xfffffffcu;
            if(!preserveFocusedText||!partName_.hasKeyboardFocus(false))partName_.setText(state.name,false);
            partChannel_.show(numeric?juce::String(static_cast<juce::int64>(state.channel)+1):juce::String("Broadcast"),
                              numeric,preserveFocusedText);
            if(!preserveFocusedText||!channelName_.hasKeyboardFocus(false))channelName_.setText(state.channelName,false);
            channelName_.setReadOnly(!state.renameChannel);
            automaticInversion_.setToggleState(state.inversion.automatic,juce::dontSendNotification);
            inversionLow_.show(inversionPitchName(state.inversion.range.low),!state.inversion.automatic,preserveFocusedText);
            inversionHigh_.show(inversionPitchName(state.inversion.range.high),!state.inversion.automatic,preserveFocusedText);
            const auto signature=juce::String(state.meter.beats)+"/"+juce::String(state.meter.denominator);
            partTiming_.setText(TRANS("Time Sig:  %s").replaceFirstOccurrenceOf("%s",signature),juce::dontSendNotification);
            const auto length=TRANS("Length: %s Bar(s)").replaceFirstOccurrenceOf("%s",juce::String(state.measures));
            partLength_.setButtonText(length);
            partLength_.setTitle(length);
            partLength_.setTooltip(TRANS("Pickup %s, Extension %s Bars")
                .replaceFirstOccurrenceOf("%s",juce::String(state.extraBars.pickup?1:0))
                .replaceFirstOccurrenceOf("%s",juce::String(state.extraBars.extension)));
            if(lockChoicesChanged){
                lock_.clear(juce::dontSendNotification);
                lock_.addItem(TRANS("None"),1);
                bool offeredNewLock=false;
                for(std::size_t id=1;id<state.usedLocks.size();++id){
                    if(state.usedLocks[id])lock_.addItem(juce::String(static_cast<unsigned>(id)),static_cast<int>(id)+1);
                    else if(!offeredNewLock){
                        lock_.addItem(juce::String(static_cast<unsigned>(id))+"-create",static_cast<int>(id)+1);
                        offeredNewLock=true;
                    }
                }
            }
            lock_.setSelectedId(static_cast<int>(state.lock)+1,juce::dontSendNotification);
            if(state.play<playChoices_.size())play_.setSelectedId(static_cast<int>(state.play)+1,juce::dontSendNotification);
            else play_.setText("Unknown ("+juce::String(static_cast<unsigned>(state.play))+")",juce::dontSendNotification);
            const bool fixed=state.defaultMode<=2;
            const auto modeId=fixed?1:static_cast<int>(state.defaultMode)+1;
            if(defaultMode_.indexOfItemId(modeId)>=0)defaultMode_.setSelectedId(modeId,juce::dontSendNotification);
            else defaultMode_.setText("Unknown ("+juce::String(modeId-1)+")",juce::dontSendNotification);
            if(fixed!=fixedReferenceList_){
                chordLevel_.clear(juce::dontSendNotification);
                chordLevel_.setTitle(fixed?"Fixed reference":"Chord Level");
                if(fixed){
                    chordLevel_.addItem(TRANS("Absolute"),1);
                    chordLevel_.addItem(TRANS("to Key"),2);
                    chordLevel_.addItem(TRANS("to Chord Root"),3);
                }else for(int level=4;level>0;--level)chordLevel_.addItem("Chord Level "+juce::String(level),level);
                fixedReferenceList_=fixed;
            }
            const auto choice=static_cast<int>(fixed?state.defaultMode:state.chordLevel)+1;
            if(choice<=4)chordLevel_.setSelectedId(choice,juce::dontSendNotification);
            else chordLevel_.setText("Chord Level "+juce::String(choice),juce::dontSendNotification);
        }
        return flagsPage?149:patternPage?116:partPage?138:82;
    }
    void focusFirst(){
        if(group_.isShowing())group_.grabKeyboardFocus();
        else if(checks_[0].isShowing())checks_[0].grabKeyboardFocus();
        else if(name_.isShowing()){
            name_.grabKeyboardFocus();
            name_.selectAll();
        }else if(partName_.isShowing()){
            partName_.grabKeyboardFocus();
            partName_.selectAll();
        }
    }
    void restoreLayoutFocus(bool length){
        auto& button=length?length_:meter_;
        if(!button.isShowing())return;
        if(auto* window=dynamic_cast<juce::TopLevelWindow*>(getTopLevelComponent()))window->toFront(true);
        button.grabKeyboardFocus();
    }
    void resized() override {
        groupFrame_.setBounds(8,5,getWidth()-16,73);
        groupLabel_.setBounds(17,21,78,17);
        group_.setBounds(98,21,50,17);
        groupHint_.setBounds(17,44,245,28);
        playbackFrame_.setBounds(6,0,137,83);
        composeFrame_.setBounds(6,86,137,50);
        const auto rightWidth=getWidth()-151;
        controlFrame_.setBounds(147,0,rightWidth,83);
        transitionFrame_.setBounds(147,86,rightWidth,63);
        for(int i=0;i<5;++i){
            checks_[static_cast<std::size_t>(i)].setBounds(7,12+i*14,135,14);
            checks_[static_cast<std::size_t>(i+5)].setBounds(148,12+i*14,rightWidth-1,14);
        }
        checks_[10].setBounds(7,100,135,14);
        checks_[11].setBounds(7,114,135,14);
        transition_.setBounds(147,87,rightWidth,14);
        for(int i=0;i<3;++i)
            transitionChoices_[static_cast<std::size_t>(i)].setBounds(148,101+i*14,rightWidth-2,14);
        summary_.setBounds(16,13,getWidth()-32,23);
        partNameLabel_.setBounds(8,6,35,17);
        partName_.setBounds(43,6,111,17);
        channelLabel_.setBounds(162,6,51,17);
        partChannel_.editor.setBounds(213,6,36,17);
        partChannel_.up.setBounds(249,6,15,8);
        partChannel_.down.setBounds(249,14,15,9);
        channelName_.setBounds(269,6,getWidth()-276,17);
        inversionFrame_.setBounds(6,29,222,51);
        automaticInversion_.setBounds(10,40,214,17);
        lowLabel_.setBounds(11,59,28,17);
        inversionLow_.place(39,59,69,17);
        highLabel_.setBounds(115,59,33,17);
        inversionHigh_.place(148,59,71,17);
        variationFrame_.setBounds(232,29,getWidth()-234,51);
        lockLabel_.setBounds(238,41,45,17);
        lock_.setBounds(282,41,getWidth()-289,17);
        playLabel_.setBounds(238,59,28,17);
        play_.setBounds(263,59,getWidth()-270,17);
        defaultModeFrame_.setBounds(242,85,getWidth()-244,53);
        defaultMode_.setBounds(248,102,getWidth()-255,17);
        chordLevel_.setBounds(248,120,getWidth()-255,17);
        partTiming_.setBounds(8,85,124,17);
        partLength_.setBounds(8,102,124,17);
        details_.setBounds(8,119,118,18);
        noteColourFrame_.setBounds(134,85,101,53);
        unselectedColour_.setBounds(142,102,85,17);
        selectedColour_.setBounds(142,120,85,17);
        nameLabel_.setBounds(8,9,72,17);
        name_.setBounds(80,10,getWidth()-87,17);
        lengthLabel_.setBounds(8,39,43,17);
        length_.setBounds(51,39,34,17);
        measures_.setBounds(89,39,64,17);
        meterLabel_.setBounds(8,67,128,18);
        meter_.setBounds(137,67,75,19);
        resetOrder_.setBounds(8,95,getWidth()-16,20);
    }
private:
    void submitInversionBoundary(bool upper,int delta){
        auto& field=upper?inversionHigh_:inversionLow_;
        if(!field.editor.isShowing()||!field.editor.isEnabled()||!partState_||!changeInversion)return;
        const auto text=field.editor.getText();
        if(!delta&&text==field.saved)return;
        if(const auto pitch=parseInversionPitch(text)){
            auto value=partState_->inversion;
            if(upper){
                value.range.high=static_cast<std::uint8_t>(std::clamp(*pitch+delta,12,127));
                value.range.low=std::min(value.range.low,static_cast<std::uint8_t>(value.range.high-12));
            }else{
                value.range.low=static_cast<std::uint8_t>(std::clamp(*pitch+delta,0,115));
                value.range.high=std::max(value.range.high,static_cast<std::uint8_t>(value.range.low+12));
            }
            if(value!=partState_->inversion)changeInversion(value);
        }
        if(field.editor.getText()!=field.saved)field.editor.setText(field.saved,false);
    }
    void applyVariationChoice(const juce::ComboBox& choice,VariationField field){
        if(!partState_||!choice.isShowing()||!changeVariation)return;
        const auto id=choice.getSelectedId();
        if(!id)return;
        const auto value=static_cast<std::uint8_t>(id-1);
        if(value!=(field==VariationField::lock?partState_->lock:partState_->play))
            changeVariation(field,value);
    }
    void commitName(){
        if(name_.isVisible()&&name_.getText()!=savedName_&&changeName)changeName(name_.getText());
    }
    static constexpr std::array flags_{dm::trackPlayEnabled,dm::trackControlEnabled,dm::trackNotificationEnabled,
        0x40u,0u,0x02u,0x01u,0x04u,0x10000u,0x20000u,0x80u,0x100u};
    ProducerGroupFrame groupFrame_{TRANS("Track Group Assignment")},playbackFrame_{TRANS("Playback")},controlFrame_{TRANS("Control")},
        composeFrame_{TRANS("Compose")},transitionFrame_{""};
    juce::Label groupLabel_{"",TRANS("Track Group:")},groupHint_{"",TRANS("(Pattern Tracks can belong to only a\nsingle Track Group at any given time.)")},summary_;
    ProducerClassicComboBox group_{14};
    std::array<ProducerCheckBox,12> checks_{
        ProducerCheckBox{"Enable Play"},ProducerCheckBox{"Enable Control"},ProducerCheckBox{"Send Notifications"},
        ProducerCheckBox{"Use Clocktime"},ProducerCheckBox{"Audition (Design) Only"},
        ProducerCheckBox{"Override Primary"},ProducerCheckBox{"Override All"},ProducerCheckBox{"Fallback"},
        ProducerCheckBox{"Controlling Segment: Override Primary"},ProducerCheckBox{"Controlling Segment: Override Notification"},
        ProducerCheckBox{"Recompose on Play"},ProducerCheckBox{"Recompose on Loop"}};
    ProducerCheckBox transition_{TRANS("Transition: Use settings from")};
    std::array<ProducerRadioButton,3> transitionChoices_{ProducerRadioButton{"Start of Source Segment"},
        ProducerRadioButton{"Current in Source Segment"},ProducerRadioButton{"Start of Destination Segment"}};
    ProducerDialogButton details_{TRANS("Part Settings...")};
    juce::Label nameLabel_{"",TRANS("Pattern Name:")},lengthLabel_{"",TRANS("Length:")},measures_{"",TRANS("Measure(s)")},
        meterLabel_{"","Time Signature and Grid:"};
    juce::Label partNameLabel_{"",TRANS("Name:")},channelLabel_{"","PChannel:"},partTiming_;
    ProducerDialogButton partLength_{TRANS("Length")};
    ProducerGroupFrame inversionFrame_{TRANS("Inversion Boundaries")};
    ProducerCheckBox automaticInversion_{TRANS("Set automatically based on existing notes")};
    juce::Label lowLabel_{"",TRANS("Low:")},highLabel_{"",TRANS("High:")};
    PropertyNumberField inversionLow_,inversionHigh_;
    ProducerGroupFrame variationFrame_{TRANS("Variations")};
    juce::Label lockLabel_{"",TRANS("Lock ID:")},playLabel_{"",TRANS("Play:")};
    ProducerListComboBox lock_{11,10},play_{11,5};
    ProducerGroupFrame defaultModeFrame_{TRANS("Default Play Mode")};
    ProducerGroupFrame noteColourFrame_{TRANS("Note Color")};
    ProducerDialogButton unselectedColour_{TRANS("Unselected...")},selectedColour_{TRANS("Selected...")};
    ProducerListComboBox defaultMode_{11,7},chordLevel_{11,4};
    bool fixedReferenceList_=false;
    static constexpr std::array<std::pair<std::uint8_t,const char*>,7> defaultModeChoices_{{
        {dm::stylePlayChordScale,"Chord/Scale"},{10,"Chord"},{6,"Scale"},
        {5,"Pedal Point"},{9,"Pedal Point Chord"},{13,"Pedal Point Always"},{dm::stylePlayFixed,"Fixed"}}};
    static constexpr std::array<std::pair<music::VariationMode,const char*>,5> playChoices_{{
        {music::VariationMode::random,"in random order"},
        {music::VariationMode::sequential,"in order from first"},
        {music::VariationMode::randomStart,"in order from random"},
        {music::VariationMode::noRepeat,"with no repeats"},
        {music::VariationMode::randomRow,"by shuffling"}}};
    ProducerInsetTextEditor name_;
    ProducerInsetTextEditor partName_,channelName_;
    PropertyNumberField partChannel_;
    std::optional<PartState> partState_;
    ProducerDialogButton length_{"16"},meter_{"4/4"};
    ProducerCheckBox resetOrder_{TRANS("Reset Variation Order on Play")};
    juce::String savedName_;
    dm::StyleMeter patternMeter_;
};

class ProducerProperties::StyleSeedDialog final : public juce::DialogWindow {
public:
    StyleSeedDialog(ProducerProperties& owner,std::uint32_t seed)
        : DialogWindow("Edit Variation Seed",segmentPageColour,true,false) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        for(auto* component:std::initializer_list<juce::Component*>{&group_,&seed_,&ok_,&cancel_})
            body_.addAndMakeVisible(component);
        group_.setBounds(13,9,190,59);
        seed_.setBounds(38,33,113,17);
        ok_.setBounds(227,9,88,21);
        cancel_.setBounds(227,48,88,21);
        seed_.setTitle(TRANS("Variation Seed"));
        seed_.setFont(juce::FontOptions(11));
        seed_.setIndents(3,1);
        seed_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        seed_.setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0066b8));
        seed_.setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
        seed_.setExplicitFocusOrder(1);
        ok_.setExplicitFocusOrder(2);
        cancel_.setExplicitFocusOrder(3);
        seed_.setInputRestrictions(10);
        seed_.setText(juce::String(seed),false);
        seed_.setSelectAllWhenFocused(true);
        seed_.onReturnKey=[this]{accept();};
        seed_.onEscapeKey=[this]{closeButtonPressed();};
        ok_.isDefault=[this]{return !cancel_.hasKeyboardFocus(false);};
        cancel_.isDefault=[this]{return cancel_.hasKeyboardFocus(false);};
        ok_.onClick=[this]{accept();};
        cancel_.onClick=[this]{closeButtonPressed();};
        setContentNonOwned(&body_,false);
        auto* parent=dynamic_cast<juce::TopLevelWindow*>(owner.getTopLevelComponent());
        auto* frame=parent?parent->getAssociatedComponent():nullptr;
        centreAroundComponent(frame?frame:&owner,328,80);
        desktop::addAppOwnedWindowToDesktop(*this, "Style seed");
    }
    ~StyleSeedDialog() override {
        clearContentComponent();
        setLookAndFeel(nullptr);
    }
    void focusSeed() {
        seed_.grabKeyboardFocus();
        seed_.selectAll();
    }
    std::optional<std::uint32_t> value() const {
        const auto text=seed_.getText().trimStart().toStdString();
        const bool negative=!text.empty()&&text.front()=='-';
        const bool signedText=negative||(!text.empty()&&text.front()=='+');
        const auto begin=text.data()+signedText;
        std::uint32_t number=0;
        const auto result=std::from_chars(begin,text.data()+text.size(),number);
        if(result.ec!=std::errc{}||!number)return {};
        // A paste follows the original unsigned decimal conversion, including a sign and a suffix.
        return negative?0u-number:number;
    }
private:
    class SeedEditor final : public ProducerInsetTextEditor {
        bool keyPressed(const juce::KeyPress& key) override {
            const bool paste=key==juce::KeyPress('v',juce::ModifierKeys::commandModifier,0)||
                key==juce::KeyPress(juce::KeyPress::insertKey,juce::ModifierKeys::shiftModifier,0);
            const juce::ScopedValueSetter<bool> input(pasting_,paste);
            return ProducerInsetTextEditor::keyPressed(key);
        }
        void performPopupMenuAction(int item) override {
            const juce::ScopedValueSetter<bool> input(pasting_,item==juce::StandardApplicationCommandIDs::paste);
            ProducerInsetTextEditor::performPopupMenuAction(item);
        }
        void insertTextAtCaret(const juce::String& text) override {
            if(pasting_||text.isEmpty())ProducerInsetTextEditor::insertTextAtCaret(text);
            else if(const auto digits=text.retainCharacters("0123456789");digits.isNotEmpty())
                ProducerInsetTextEditor::insertTextAtCaret(digits);
        }
        bool pasting_=false;
    };
    void accept(){
        if(value()){exitModalState(1);return;}
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Edit Variation Seed",
            "Please enter a number greater than 0.","OK",this,juce::ModalCallbackFunction::create(
                [safe=juce::Component::SafePointer<StyleSeedDialog>(this)](int){
                    if(safe) safe->seed_.grabKeyboardFocus();
                }));
    }
    void closeButtonPressed() override {exitModalState(0);}
    juce::Component body_;
    ProducerGroupFrame group_{TRANS("Variation Seed")};
    SeedEditor seed_;
    ProducerDialogButton ok_{"OK"},cancel_{TRANS("Cancel")};
};

class ProducerProperties::ParameterCurvePanel final : public juce::Component {
public:
    static constexpr std::size_t end=4,duration=8,startValue=12,endValue=13;
    static constexpr std::size_t gridColumn=2,millisecondColumn=3;
    static constexpr int height=167;

    ParameterCurvePanel() {
        for(std::size_t column=0;column<columns_.size();++column)
            addLabel(columns_[column],columnNames_[column]);
        for(std::size_t row=0;row<times_.size();++row)
            addLabel(times_[row],timeNames_[row]);
        addLabel(fromLabel_,"Start Value:");
        addLabel(toLabel_,"End Value:");
        addLabel(typeLabel_,"Type:");
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            const auto title=i<startValue?juce::String(timeNames_[i/4])+" "+columnNames_[i%4]:
                juce::String(i==startValue?"Start Value":"End Value");
            field.setup(*this,title,true,true);
            field.editor.setFont(juce::FontOptions(11));
            field.editor.setIndents(2,0);
            field.editor.insetFrame=true;
            field.editor.setInputRestrictions(12,i<startValue?"0123456789-":"0123456789.-");
            field.editor.submit=[this,i](int delta){
                const auto& input=fields_[i];
                const auto text=input.editor.getText();
                if(commit&&(delta||text!=input.saved))commit(i,text,delta);
            };
            field.editor.cancel=[this]{if(cancel)cancel();};
        }
        type_.setTitle(TRANS("Type"));
        type_.focusedValueBackground=juce::Colour(0xff0078d7);
        type_.popupSelectionBackground=type_.focusedValueBackground;
        type_.addItem(TRANS("Sine"),static_cast<int>(music::ParameterShape::sine));
        type_.addItem(TRANS("Logarithmic"),static_cast<int>(music::ParameterShape::inverseSquare));
        type_.addItem(TRANS("Exponential"),static_cast<int>(music::ParameterShape::square));
        type_.addItem(TRANS("Instant"),static_cast<int>(music::ParameterShape::jump));
        type_.addItem(TRANS("Linear"),static_cast<int>(music::ParameterShape::linear));
        type_.onChange=[this]{if(change&&type_.getSelectedId()>0)change("param.shape",type_.getSelectedId());};
        current_.onClick=[this]{if(change)change("param.flags",current_.getToggleState()?1:0);};
        neutral_.onClick=[this]{if(change)change("param.flags",neutral_.getToggleState()?2:0);};
        flipVertical_.onClick=[this]{if(flip)flip(false);};
        flipHorizontal_.onClick=[this]{if(flip)flip(true);};
        for(auto* item:std::initializer_list<juce::Component*>{&type_,&flipVertical_,&flipHorizontal_,&current_,&neutral_})
            addAndMakeVisible(*item);
    }
    std::function<void(std::size_t,const juce::String&,int)> commit;
    std::function<void(const char*,int)> change;
    std::function<void(bool)> flip;
    std::function<void()> cancel;

    static std::array<Tick,4> timeValues(const music::MeterMap& meter,const music::ParameterCurve& curve,std::size_t row) {
        if(row==duration)return NotePanel::durationValues(NotePanel::durationMeter(meter,curve.start),curve.end-curve.start);
        return NotePanel::timeValues(meter,row==end?curve.end:curve.start,true);
    }
    static Tick checkedMilliseconds(double milliseconds) {
        if(!std::isfinite(milliseconds)||milliseconds<double(INT64_MIN)||milliseconds>=double(INT64_MAX))
            throw std::runtime_error("Parameter curve clock time is out of range");
        return static_cast<Tick>(milliseconds);
    }
    static std::array<Tick,4> clockValues(const music::TempoMap& tempo,const music::ParameterCurve& curve,std::size_t row,
        std::optional<Tick> displayedEnd={},bool referenceMilliseconds=false) {
        if(referenceMilliseconds){
            const auto elapsed=row==duration?curve.end-curve.start:row==end?curve.end:curve.start;
            return {elapsed/60000,elapsed/1000%60,row==duration?0:1,elapsed%1000};
        }
        const auto start=tempo.seconds(curve.start);
        const auto finish=tempo.seconds(curve.end);
        // The original displays whole milliseconds from the stored music time.
        auto milliseconds=1000.0*(row==duration?finish-start:row==end?finish:start);
        if(row==duration&&displayedEnd)milliseconds=static_cast<double>(*displayedEnd)-start*1000.0;
        const auto elapsed=row==end&&displayedEnd?*displayedEnd:checkedMilliseconds(milliseconds);
        return {elapsed/60000,elapsed/1000%60,row==duration?0:1,elapsed%1000};
    }
    bool usesClockTime() const {return clock_;}
    bool usesReferenceMilliseconds() const {return referenceMilliseconds_;}
    std::optional<Tick> displayedClockEnd(const std::shared_ptr<producer::project::Document>& document,
        const music::ParameterCurve* curve) const {
        if(clockEnd_&&clockEnd_->document.lock()==document&&
            clockEnd_->revision==document->revision()&&clockEnd_->curve==curve)
            return clockEnd_->milliseconds;
        return {};
    }
    void showClockEnd(const std::shared_ptr<producer::project::Document>& document,const music::ParameterCurve* curve,
        Tick milliseconds) {
        clockEnd_=ClockEndDisplay{document,document->revision(),curve,milliseconds};
    }
    void clearClockEnd(){clockEnd_.reset();}
    void update(const music::MeterMap& meter,const music::ParameterCurve* curve,
        std::span<const music::ParameterCurve> group,bool canFlipGroup,bool preserve,const music::TempoMap* clock,
        const std::shared_ptr<producer::project::Document>& document,bool referenceMilliseconds) {
        setClockColumns(clock!=nullptr);
        referenceMilliseconds_=referenceMilliseconds;
        const auto* reference=curve?curve:group.empty()?nullptr:&group.front();
        const bool editable=curve&&group.empty();
        const auto displayedEnd=clock&&editable?displayedClockEnd(document,curve):std::optional<Tick>{};
        if(!displayedEnd)clearClockEnd();
        const juce::String mixed("----------");
        for(std::size_t row=0;row<times_.size();++row){
            const auto readTime=[&](const auto& item){
                return clock?clockValues(*clock,item,row*4,displayedEnd,referenceMilliseconds_):timeValues(meter,item,row*4);
            };
            const auto values=reference?readTime(*reference):std::array<Tick,4>{};
            std::array<bool,4> common;
            common.fill(reference!=nullptr);
            if(!curve&&reference)for(const auto& item:group.subspan(1)){
                const auto other=readTime(item);
                for(std::size_t column=0;column<other.size();++column)
                    common[column]=common[column]&&values[column]==other[column];
            }
            for(std::size_t column=0;column<values.size();++column)
                fields_[row*4+column].show(common[column]?juce::String(static_cast<juce::int64>(values[column])):mixed,
                    editable&&(!clock||column!=gridColumn),preserve);
        }
        const auto common=[&](auto member){
            return reference&&(curve||std::ranges::all_of(group.subspan(1),[&](const auto& item){
                return item.*member==reference->*member;
            }));
        };
        fields_[startValue].show(common(&music::ParameterCurve::from)?juce::String(reference->from,3):mixed,editable,preserve);
        fields_[endValue].show(common(&music::ParameterCurve::to)?juce::String(reference->to,3):mixed,editable,preserve);
        if(common(&music::ParameterCurve::shape))type_.setSelectedId(static_cast<int>(reference->shape),juce::dontSendNotification);
        else type_.setText(mixed,juce::dontSendNotification);
        const bool commonFlags=common(&music::ParameterCurve::flags);
        const bool anyCurrent=!curve&&std::ranges::any_of(group,[](const auto& item){return item.flags==1;});
        const bool mixedCurrent=anyCurrent&&!commonFlags;
        current_.setMixed(mixedCurrent);
        current_.setToggleState((commonFlags&&reference->flags==1)||mixedCurrent,juce::dontSendNotification);
        neutral_.setToggleState(commonFlags&&reference->flags==2,juce::dontSendNotification);
        type_.setEnabled(editable);
        current_.setEnabled(editable||canFlipGroup);
        neutral_.setEnabled(editable);
        const bool fixed=editable&&!reference->flags&&music::knownParameterShape(reference->shape);
        flipVertical_.setEnabled(fixed||canFlipGroup);
        flipHorizontal_.setEnabled(fixed&&canReverseParameterTime(reference->shape));
    }
    void dismissList(){type_.dismissList();}
    void focusFirst(){fields_.front().editor.grabKeyboardFocus();}

private:
    struct ClockEndDisplay {
        std::weak_ptr<producer::project::Document> document;
        std::uint64_t revision;
        const music::ParameterCurve* curve;
        Tick milliseconds;
    };
    void setClockColumns(bool clock){
        if(clock_==clock)return;
        clock_=clock;
        const auto& names=clock?clockNames_:columnNames_;
        for(std::size_t column=0;column<names.size();++column){
            columns_[column].setText(names[column],juce::dontSendNotification);
            for(std::size_t row=0;row<timeNames_.size();++row){
                auto& field=fields_[row*4+column];
                const auto title=juce::String(timeNames_[row])+" "+names[column];
                field.editor.setTitle(title);
                field.up.setTitle("Increase "+title);
                field.down.setTitle("Decrease "+title);
            }
        }
    }
    void addLabel(juce::Label& label,const char* title){
        label.setText(TRANS(title),juce::dontSendNotification);
        label.setFont(juce::FontOptions(11));
        label.setBorderSize({});
        addAndMakeVisible(label);
    }
    void resized() override {
        constexpr std::array positions{101,164,229,293};
        for(std::size_t column=0;column<positions.size();++column){
            columns_[column].setBounds(positions[column],7,49,15);
            for(std::size_t row=0;row<times_.size();++row)
                fields_[row*4+column].place(positions[column],23+21*static_cast<int>(row),49,15);
        }
        for(std::size_t row=0;row<times_.size();++row)times_[row].setBounds(25,21+21*static_cast<int>(row),72,17);
        fromLabel_.setBounds(25,89,58,17);fields_[startValue].place(83,91,84,15);
        toLabel_.setBounds(25,110,58,17);fields_[endValue].place(83,112,84,15);
        typeLabel_.setBounds(205,89,33,17);type_.setBounds(238,89,114,19);
        flipVertical_.setBounds(200,110,74,18);
        flipHorizontal_.setBounds(284,110,78,18);
        current_.setBounds(18,131,160,16);
        neutral_.setBounds(18,149,160,16);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xffa0a0a0));
        g.drawRect(10,6,getWidth()-16,79);
    }

    static constexpr std::array columnNames_{"Bar","Beat","Grid","Tick"};
    static constexpr std::array clockNames_{"Min","Sec","Grid","Ms"};
    static constexpr std::array timeNames_{"Start Time","End Time","Duration"};
    std::array<juce::Label,4> columns_;
    std::array<juce::Label,3> times_;
    juce::Label fromLabel_,toLabel_,typeLabel_;
    std::array<PropertyNumberField,endValue+1> fields_;
    ProducerListComboBox type_{11,5};
    ProducerDialogButton flipVertical_{TRANS("Flip Vertical")},flipHorizontal_{TRANS("Flip Horizontal")};
    ProducerCheckBox current_{TRANS("Start From Current")},neutral_{TRANS("Neutral Value")};
    std::optional<ClockEndDisplay> clockEnd_;
    bool clock_=false,referenceMilliseconds_=false;
};

class ProducerProperties::ParameterObjectPanel final : public juce::Component {
public:
    ParameterObjectPanel() {
        for(auto* label:{&objectLabel_,&channelLabel_,&object_,&channel_}) {
            addAndMakeVisible(*label);
            label->setFont(juce::FontOptions(11));
            label->setBorderSize({});
            label->setInterceptsMouseClicks(false,false);
        }
        object_.setTitle(TRANS("Object"));
        channel_.setTitle("PChannels");
        object_.setBorderSize({0,2,0,2});
        channel_.setBorderSize({0,2,0,2});
    }

    void update(const juce::String& object,const juce::String& channel) {
        object_.setText(object,juce::dontSendNotification);
        channel_.setText(channel,juce::dontSendNotification);
    }

private:
    void resized() override {
        objectLabel_.setBounds(3,35,60,16);
        channelLabel_.setBounds(3,67,60,16);
        object_.setBounds(63,36,getWidth()-67,17);
        channel_.setBounds(63,68,getWidth()-67,17);
    }
    void paint(juce::Graphics& g) override {
        const auto bounds=getLocalBounds();
        g.setColour(juce::Colour(0xffa0a0a0));
        g.fillRect(bounds.withHeight(1));
        g.fillRect(bounds.withWidth(1));
        g.fillRect(bounds.withLeft(bounds.getRight()-1));
        drawProducerInsetTextFrame(g,object_.getBounds(),false);
        drawProducerInsetTextFrame(g,channel_.getBounds(),false);
    }

    juce::Label objectLabel_{"",TRANS("Object:")},channelLabel_{"","PChannels:"},object_,channel_;
};

class ProducerProperties::GroovePanel final : public juce::Component, private juce::ListBoxModel, private juce::KeyListener {
    static constexpr int customRow=4;
    static constexpr int noneRow=5;
    static constexpr juce::uint32 selectionBackground=0xff0078d7;
    static constexpr std::array names{"Intro","Fill","Break","End","Custom","None","End and Intro"};
    static constexpr std::array commands{2,1,3,4,-1,0,5};
    static constexpr std::array repeatNames{"Random (default)","Repeat Same","Sequential from First",
        "Sequential from Random","No Repeats","Shuffle"};
    struct Number {
        PropertyNumberEditor text;
        ProducerSpinButton up{true},down{false};
        juce::String saved;

        void setBounds(juce::Rectangle<int> bounds){
            auto arrows=bounds.removeFromRight(16);
            text.setBounds(bounds);
            up.setBounds(arrows.removeFromTop(8));
            down.setBounds(arrows);
        }
        void setValue(juce::String value,bool enabled,bool preserve){
            saved=std::move(value);
            if(!preserve||!text.hasKeyboardFocus(true)||!enabled)text.setText(saved,juce::dontSendNotification);
            text.setEnabled(enabled);up.setEnabled(enabled);down.setEnabled(enabled);
            text.setColour(juce::TextEditor::backgroundColourId,enabled?juce::Colours::white:segmentPageColour);
        }
    };
public:
    GroovePanel(){
        for(auto* component:std::initializer_list<juce::Component*>{&embellishment_,&level_,&repeatGroup_,&list_,
                &customLabel_,&rangeLabel_,&noGroove_,&repeatHint_,&repeat_})addAndMakeVisible(*component);
        list_.setTitle(TRANS("Embellishment"));
        list_.setRowHeight(11);
        list_.setOutlineThickness(2);
        list_.setColour(juce::ListBox::outlineColourId,juce::Colours::white);
        list_.setColour(juce::ListBox::backgroundColourId,juce::Colours::white);
        list_.getViewport()->setScrollBarsShown(false,false,true);
        list_.addKeyListener(this);
        for(auto* label:{&customLabel_,&rangeLabel_,&repeatHint_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({0,0,0,0});
        }
        customLabel_.setEnabled(false);
        noGroove_.setTitle(TRANS("No Groove Level"));
        noGroove_.onClick=[this]{commit("command.noGroove",noGroove_.getToggleState()?"1":"0");};
        repeat_.setTitle(TRANS("Repeat Pattern"));
        repeat_.popupStyle=ProducerListComboBox::PopupStyle::compact;
        repeat_.focusedValueBackground=juce::Colour(selectionBackground);
        for(const auto repeat:{0,1,2,3,5,4})repeat_.addItem(TRANS(repeatNames[repeat]),repeat+1);
        repeat_.onChange=[this]{
            const auto selected=repeat_.getSelectedId();
            if(selected>0)commit("command.repeat",juce::String(selected-1));
        };
        setupNumber(groove_,"Groove Level","command.groove",1,100);
        setupNumber(range_,"Groove Range","command.range",0,50);
        setupNumber(custom_,"Custom Embellishment",nullptr,0,0);
        custom_.setValue({},false,false);
    }
    ~GroovePanel() override {
        list_.removeKeyListener(this);
        list_.setModel(nullptr);
        for(auto* number:{&groove_,&range_})number->text.submit={};
    }

    static constexpr int height=137;
    std::function<void(const char*,const juce::String&)> change;
    void dismissList(){repeat_.dismissList();}
    void focusFirst(){list_.grabKeyboardFocus();}
    void update(const dm::CommandEvent& event,bool preserve){
        const juce::ScopedValueSetter lock(syncing_,true);
        const auto command=static_cast<int>(event.command);
        const auto* choice=std::ranges::find(commands,command);
        const bool unknown=choice==commands.end();
        const auto oldUnknown=unknownCommand_;
        unknownCommand_=unknown?std::optional(command):std::nullopt;
        if(oldUnknown!=unknownCommand_)list_.updateContent();
        selected_=unknown?static_cast<int>(names.size()):static_cast<int>(choice-commands.begin());
        list_.selectRow(selected_,selected_<=noneRow);
        if(selected_<=noneRow)list_.getViewport()->setViewPosition(0,0);
        groove_.setValue(juce::String(event.groove),event.groove!=0,preserve);
        range_.setValue(juce::String(event.range/2),event.groove!=0&&event.range<=100,preserve);
        noGroove_.setToggleState(!event.groove,juce::dontSendNotification);
        if(event.repeat<repeatNames.size())repeat_.setSelectedId(event.repeat+1,juce::dontSendNotification);
        else repeat_.setText("Preserved: "+juce::String(event.repeat),juce::dontSendNotification);
    }

private:
    void resized() override {
        embellishment_.setBounds(10,10,170,127);
        list_.setBounds(17,22,155,70);
        customLabel_.setBounds(16,112,114,18);
        custom_.setBounds({131,114,41,16});
        level_.setBounds(196,10,167,77);
        groove_.setBounds({209,33,41,16});
        rangeLabel_.setBounds(272,33,21,16);
        range_.setBounds({293,33,41,16});
        noGroove_.setBounds(205,57,75,18);
        repeatGroup_.setBounds(196,88,167,49);
        repeatHint_.setBounds(199,97,162,17);
        repeat_.setBounds(206,116,145,17);
    }
    int getNumRows() override {return static_cast<int>(names.size())+int(unknownCommand_.has_value());}
    juce::String getNameForRow(int row) override {
        if(row<0||row>=getNumRows())return {};
        if(row==static_cast<int>(names.size()))return "Preserved: "+juce::String(*unknownCommand_);
        if(commands[static_cast<std::size_t>(row)]==static_cast<int>(dm::StyleCommand::end))
            return juce::translate("Ending","End");
        return TRANS(names[static_cast<std::size_t>(row)]);
    }
    void paintListBoxItem(int row,juce::Graphics& g,int width,int height,bool selected) override {
        g.fillAll(selected?juce::Colour(selectionBackground):juce::Colours::white);
        g.setColour(selected?juce::Colours::white:row==customRow?juce::Colours::grey:juce::Colours::black);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText(getNameForRow(row),1,0,width-2,height,juce::Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override {
        if(syncing_||row==selected_)return;
        if(row<0||row>=static_cast<int>(commands.size())||row==customRow){
            list_.selectRow(selected_);
            return;
        }
        commit("command.type",juce::String(commands[static_cast<std::size_t>(row)]));
    }
    using juce::Component::keyPressed;
    bool keyPressed(const juce::KeyPress& key,juce::Component*) override {
        if(key.getModifiers().isAnyModifierKeyDown())return false;
        if(key.isKeyCode(juce::KeyPress::downKey)&&selected_==customRow-1){list_.selectRow(noneRow);return true;}
        if(key.isKeyCode(juce::KeyPress::upKey)&&selected_==noneRow){list_.selectRow(customRow-1);return true;}
        return false;
    }
    void setupNumber(Number& number,const char* title,const char* field,int low,int high){
        for(auto* component:std::initializer_list<juce::Component*>{&number.text,&number.up,&number.down})addAndMakeVisible(*component);
        number.text.setTitle(title);
        number.text.setFont(juce::FontOptions(11.0f));
        number.text.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        number.text.setIndents(3,0);
        number.text.insetFrame=true;
        number.text.setSelectAllWhenFocused(true);
        number.text.setInputRestrictions(3,"0123456789");
        number.up.setTitle("Increase "+juce::String(title));
        number.down.setTitle("Decrease "+juce::String(title));
        for(auto* button:{&number.up,&number.down}){
            button->setWantsKeyboardFocus(false);
            button->setMouseClickGrabsKeyboardFocus(false);
        }
        if(!field)return;
        number.text.submit=[this,&number,field,low,high](int delta){
            if(!number.text.isEnabled())return;
            const auto input=number.text.getText();
            if(delta)commit(field,juce::String(std::clamp(input.getIntValue()+delta,low,high)));
            else if(input!=number.saved)commit(field,input);
        };
        number.up.onClick=[&number]{number.text.submit(1);};
        number.down.onClick=[&number]{number.text.submit(-1);};
        number.text.cancel=[&number]{number.text.setText(number.saved,juce::dontSendNotification);};
    }
    void commit(const char* field,const juce::String& value){
        if(!syncing_&&isShowing()&&change)change(field,value);
    }
    ProducerGroupFrame embellishment_{TRANS("Embellishment")},level_{TRANS("Groove Level")},repeatGroup_{TRANS("Repeat Pattern")};
    std::optional<int> unknownCommand_;
    ProducerChoiceList list_{TRANS("Embellishment"),this};
    juce::Label customLabel_{"",TRANS("Custom Embellishment:")},rangeLabel_{"","+/-:"},
        repeatHint_{"",TRANS("(If multiple patterns at this groove)")};
    ProducerCheckBox noGroove_{TRANS("None")};
    ProducerListComboBox repeat_{11,6};
    Number groove_,range_,custom_;
    int selected_=noneRow;
    bool syncing_=false;
};

ProducerProperties::ProducerProperties() : tabs_(std::make_unique<Tabs>()),
    chordInversionPanel_(std::make_unique<ChordInversionPanel>()),trackPropertiesPanel_(std::make_unique<TrackPropertiesPanel>()),
    startPanel_(std::make_unique<StartPanel>()),
    notePanel_(std::make_unique<NotePanel>()),curvePanel_(std::make_unique<CurvePanel>()),
    switchPointPanel_(std::make_unique<SwitchPointPanel>()),groovePanel_(std::make_unique<GroovePanel>()),
    lyricPanel_(std::make_unique<LyricPanel>()),parameterObjectPanel_(std::make_unique<ParameterObjectPanel>()),
    parameterCurvePanel_(std::make_unique<ParameterCurvePanel>()),
    bandPanel_(std::make_unique<BandPanel>()),pchannelPanel_(std::make_unique<PChannelPanel>()),
    loopPanel_(std::make_unique<LoopPanel>()),motifPanel_(std::make_unique<MotifPanel>()),
    patternTrackPanel_(std::make_unique<PatternTrackPanel>()),filePanel_(std::make_unique<FilePanel>()),
    dlsRegionPanel_(std::make_unique<DlsRegionPanel>()),dlsWavePanel_(std::make_unique<DlsWavePanel>()),
    dlsWaveInfoPanel_(std::make_unique<DlsWaveInfoPanel>()),
    dlsWaveCompressionPanel_(std::make_unique<DlsWaveCompressionPanel>()),
    cutOffGroup_(std::make_unique<BoundaryRadioGroup>("Cut Off", false, std::initializer_list<const char*>{
        "Don't Cut Off", "Don't Cut Off Secondary Segs", "Cut Off (Regenerate 2ndary Segs)"})),
    timingGroup_(std::make_unique<BoundaryRadioGroup>("Timing", true, std::initializer_list<const char*>{
        "Quick Response", "After Prepare Time"})), boundaryPanel_(std::make_unique<BoundarySettingsPanel>()) {
    addAndMakeVisible(*tabs_);addAndMakeVisible(viewport_);viewport_.setViewedComponent(&content_,false);viewport_.setScrollBarsShown(true,false);content_.addAndMakeVisible(notice_);notice_.setFont(juce::FontOptions(12));notice_.setJustificationType(juce::Justification::topLeft);
    addChildComponent(*filePanel_);
    addChildComponent(*dlsRegionPanel_);
    addChildComponent(*dlsWavePanel_);
    addChildComponent(*dlsWaveInfoPanel_);
    addChildComponent(*dlsWaveCompressionPanel_);
    content_.addChildComponent(*patternTrackPanel_);
    content_.addChildComponent(*groovePanel_);
    groovePanel_->change=[this](const auto* field,const auto& value){
        if(updating_||!showsGrooveLevelProperties())return;
        try{apply(field,value);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    content_.addChildComponent(*lyricPanel_);
    content_.addChildComponent(*parameterObjectPanel_);
    content_.addChildComponent(*parameterCurvePanel_);
    parameterCurvePanel_->commit=[this](std::size_t field,const auto& text,int delta){submitParameterCurveField(field,text,delta);};
    parameterCurvePanel_->cancel=[this]{parameterCurvePanel_->clearClockEnd();refresh();};
    parameterCurvePanel_->flip=[this](bool horizontal){flipParamCurve(horizontal);};
    parameterCurvePanel_->change=[this](const char* field,int value){
        if(updating_||!showsEchoParameterCurveProperties()||!parameterCurvePanel_->isShowing())return;
        try{
            if(std::string_view(field)=="param.flags"&&timeline_->canEditSelectedEchoParamCurveGroup())
                timeline_->setSelectedParamStartFromCurrent(value==1);
            else apply(field,juce::String(value));
        }
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    lyricPanel_->change=[this](const auto* field,const auto& value){
        if(updating_||!lyricPanel_->isShowing())return;
        try{apply(field,value);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    lyricPanel_->commitTime=[this](std::size_t field,const juce::String& text,int delta){submitLyricTime(field,text,delta);};
    patternTrackPanel_->changeGroup=[this](auto groups){
        if(updating_||!showsPatternTrackProperties())return;
        const auto track=patternTrackPart_->first;
        try{editDocument("Pattern Track Group Assignment",[&](auto& root){dm::setTrackGroups(root,track,groups);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    patternTrackPanel_->changeFlag=[this](auto flag,bool enabled){
        if(updating_||!showsPatternTrackProperties()||!flag)return;
        const auto track=patternTrackPart_->first;
        try{editDocument("Pattern Track Flags",[&](auto& root){dm::setTrackFlag(root,track,flag,enabled);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    patternTrackPanel_->openPart=[this]{
        if(showsPatternTrackProperties()&&timeline_->openPatternTrack)
            timeline_->openPatternTrack(patternTrackPart_->first,patternTrackPart_->second,PatternEditorPage::part);
    };
    patternTrackPanel_->changeName=[this](const auto& name){
        editPatternTrack(patternTrackPatternPage,"Pattern Track Name",[&](auto& payload){
            const auto style=dm::inspectStyle(payload);
            dm::changeStylePattern(payload,0,name.toStdString(),style.patterns.at(0).settings);
        });
    };
    patternTrackPanel_->changeReset=[this](bool reset){
        editPatternTrack(patternTrackPatternPage,"Pattern Track Reset Variation Order",[reset](auto& payload){
            dm::setStyleVariationReset(payload,0,reset);
        });
    };
    patternTrackPanel_->openLayout=[this](bool length){showPatternTrackLayoutDialog(length);};
    patternTrackPanel_->openPartLength=[this]{showPatternPartLengthDialog();};
    patternTrackPanel_->changePartName=[this](const auto& name){
        editPatternTrack(patternTrackPartPage,"Pattern Track Part Name",[&](auto& payload){
            dm::renameEmbeddedPatternPartRef(payload,patternTrackPart_->second,name.toStdString());
        });
    };
    patternTrackPanel_->changePartChannel=[this](const auto& input,int step){
        editPatternTrack(patternTrackPartPage,"Pattern Track Part PChannel",[&](auto& payload){
            const auto reference=patternTrackPart_->second;
            const auto style=dm::inspectStyle(payload);
            auto part=style.patterns.at(0).parts.at(reference);
            const auto previous=part.pchannel.value_or(part.logicalPart);
            const auto maximum=std::max<Tick>(999,static_cast<Tick>(previous)+1);
            const auto value=std::clamp(integer(input,1,maximum)+step,Tick{1},maximum);
            const auto channel=static_cast<std::uint32_t>(value-1);
            if(channel!=previous){
                part.pchannel=channel;
                dm::changeStylePartRef(payload,0,reference,part);
            }
        });
    };
    patternTrackPanel_->changeChannelName=[this](auto channel,const auto& name){
        if(updating_||!showsPatternTrackProperties()||page_!=patternTrackPartPage||!timeline_->renamePChannel)return;
        try{timeline_->renamePChannel(channel,name);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    patternTrackPanel_->changeVariation=[this](auto field,std::uint8_t value){
        const bool lock=field==PatternTrackPanel::VariationField::lock;
        editPatternTrack(patternTrackPartPage,lock?"Pattern Track Variation Lock":"Pattern Track Variation Play Order",
            [&](auto& payload){
                const auto reference=patternTrackPart_->second;
                const auto style=dm::inspectStyle(payload);
                auto part=style.patterns.at(0).parts.at(reference);
                (lock?part.variationLock:part.variationMode)=value;
                dm::changeStylePartRef(payload,0,reference,part);
            });
    };
    patternTrackPanel_->changeDefaultMode=[this](std::uint8_t mode){
        editPatternTrack(patternTrackPartPage,"Pattern Track Default Play Mode",[&](auto& payload){
            dm::changeEmbeddedPatternPartPlayMode(payload,patternTrackPart_->second,mode,patternTrackHarmony());
        });
    };
    patternTrackPanel_->changeChordLevel=[this](std::uint8_t level){
        editPatternTrack(patternTrackPartPage,"Pattern Track Chord Level",[&](auto& payload){
            dm::changeEmbeddedPatternPartChordLevel(payload,patternTrackPart_->second,level,patternTrackHarmony());
        });
    };
    patternTrackPanel_->openNoteColour=[this](dm::StyleNoteColour target){showPatternNoteColourDialog(target);};
    patternTrackPanel_->changeInversion=[this](dm::StyleInversionSettings value){
        editPatternTrack(patternTrackPartPage,"Pattern Track Inversion Boundaries",[&](auto& payload){
            const auto reference=patternTrackPart_->second;
            const auto style=dm::inspectStyle(payload);
            const auto level=style.patterns.at(0).parts.at(reference).subChordLevel;
            const auto harmony=patternTrackHarmony();
            dm::editEmbeddedPatternPart(payload,reference,[&](auto& pattern,auto part){
                dm::setStylePartInversion(pattern,part,value,&harmony,level);
            });
        });
    };
    dlsWaveInfoPanel_->guid.onClick=[this]{showDlsWaveGuidDialog();};
    dlsWaveInfoPanel_->edit=[this](auto field,const auto& value){
        if(!document_||!showsWaveProperties())return;
        if(standaloneWave_){
            static constexpr std::array fields{"USBJ","UART","UCOP","UCMT"};
            try{editDocument("Wave Info",[&](auto& root){dm::setSegmentInfo(root,fields.at(static_cast<std::size_t>(field)),value);});}
            catch(const std::exception& e){if(failure)failure(e.what());}
            refresh();
            return;
        }
        try{
            editDocument("DLS Wave Info",[&](auto& root){dm::setDlsWaveInfo(root,dlsWave_,field,value);});
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    dlsWavePanel_->refresh=[this]{refresh();};
    dlsWavePanel_->editSelection=[this](auto first,auto last){
        if(waveEditor_)waveEditor_->editSelection(first,last);
        refresh();
    };
    dlsWavePanel_->edit=[this](const auto& sample){
        if(waveEditor_){waveEditor_->editSample(sample);refresh();return;}
        if(!dlsWaveEditor_||!document_)return;
        try{
            editDocument("DLS Wave Sample",[&](auto& root){dm::setDlsWaveSample(root,dlsWave_,sample);});
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    dlsWavePanel_->editOptions=[this](const auto& sample,auto options){
        if(standaloneWave_&&waveEditor_)waveEditor_->editSample(sample,options);
        refresh();
    };
    dlsWaveCompressionPanel_->edit=[this](const auto& settings){
        if(standaloneWave_&&waveEditor_)waveEditor_->setStreaming(settings);
        refresh();
    };
    dlsRegionPanel_->refresh=[this]{refresh();};
    dlsRegionPanel_->editLink=[this](const auto& edit){
        if(!dlsRegion_||!document_)return;
        try{
            const auto [instrument,index]=*dlsRegion_;
            editDocument("DLS Wave Link",[&](auto& root){
                auto link=dm::dlsWaveLink(dm::dlsRegionAt(root,instrument,index));
                edit(link);
                dm::setDlsWaveLink(root,instrument,index,link);
            });
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    dlsRegionPanel_->editSample=[this](const auto& edit){
        if(!dlsRegion_||!document_)return;
        try{
            const auto [instrument,index]=*dlsRegion_;
            editDocument("DLS Region Sample",[&](auto& root){
                const auto view=dm::inspectDls(root);
                const auto found=std::ranges::find_if(view.regions,[&](const auto& r){
                    return r.instrument==instrument&&r.index==index;
                });
                if(found==view.regions.end())throw std::runtime_error("DLS Region is no longer available");
                auto sample=*found;
                edit(sample);
                dm::changeDlsRegion(root,instrument,index,sample);
            });
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    dlsRegionPanel_->togglePlayback=[this](bool enabled){
        if(!dlsRegion_||!document_)return;
        try{
            const auto [instrument,index]=*dlsRegion_;
            editDocument("DLS Region Playback",[&](auto& root){
                dm::setDlsRegionPlaybackOverride(root,instrument,index,enabled);
            });
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    dlsRegionPanel_->editPlayback=[this](bool enabled,dm::DlsSamplePlayback playback){
        if(!dlsRegion_||!document_)return;
        try{
            const auto [instrument,index]=*dlsRegion_;
            editDocument("DLS Region Playback",[&](auto& root){
                dm::setDlsRegionPlayback(root,instrument,index,enabled,playback);
            });
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    const auto changeBoundary = [this](const char* field, std::uint32_t value) {
        if (updating_ || !document_) return;
        try { apply(field, juce::String(value)); }
        catch (const std::exception& e) { if (failure) failure(e.what()); }
        refresh();
    };
    cutOffGroup_->onChange = [changeBoundary](int index) {
        changeBoundary("boundary.invalidation", cutOffFlags[static_cast<std::size_t>(index)]);
    };
    timingGroup_->onChange = [changeBoundary](int index) {
        changeBoundary("boundary.prepare", static_cast<std::uint32_t>(index));
    };
    const auto revealBoundaryGroup = [this](juce::Rectangle<int> bounds) {
        revealViewportBounds(bounds);
    };
    for (auto* group : {cutOffGroup_.get(), timingGroup_.get()}) {
        content_.addChildComponent(*group);
        group->onFocus = revealBoundaryGroup;
    }
    content_.addChildComponent(*boundaryPanel_);
    boundaryPanel_->onChange = changeBoundary;
    boundaryPanel_->onFocus = revealBoundaryGroup;
    motifPanel_->revealBoundaryGroup=revealBoundaryGroup;
    content_.addChildComponent(*pchannelPanel_);
    content_.addChildComponent(*bandPanel_);
    bandPanel_->rename=[this](const auto& name){
        if(updating_||!bandAddress_||!bandPanel_->isVisible())return;
        try{apply("band.name",name);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    bandPanel_->commit=[this](std::size_t field,const juce::String& text,int delta){submitBandTime(field,text,delta);};
    content_.addChildComponent(chordMapLabel_);
    chordMapLabel_.setFont(juce::FontOptions(11));
    chordMapLabel_.setBorderSize({});
    content_.addChildComponent(chordMapSource_);
    chordMapSource_.setTitle(TRANS("Chordmap"));
    chordMapSource_.emptyPopupHeight=79;
    chordMapSource_.keepSelectionOnEscape=true;
    chordMapSource_.onChange=[this]{
        if(updating_||!timeline_)return;
        const auto index=chordMapSource_.getSelectedItemIndex();
        if(index<0||static_cast<std::size_t>(index)>=chordMapChoices_.size())return;
        const auto source=chordMapChoices_[static_cast<std::size_t>(index)].first;
        try{timeline_->editChordMapReference(source);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    for(auto* label:{&styleSourceLabel_,&styleMeasureLabel_}){
        content_.addChildComponent(*label);
        label->setFont(juce::FontOptions(11));
        label->setBorderSize({});
    }
    content_.addChildComponent(styleSource_);
    styleSource_.setTitle("Style");
    styleSource_.emptyPopupHeight=79;
    styleSource_.onChange=[this]{
        if(updating_||!timeline_||!assignStyleSource)return;
        const auto index=styleSource_.getSelectedItemIndex();
        if(index<0||static_cast<std::size_t>(index)>=styleChoices_.size())return;
        const auto source=styleChoices_[static_cast<std::size_t>(index)].first;
        try{
            assignStyleSource(*timeline_,source);
            refresh();
            if(styleSource_.isShowing())styleSource_.grabKeyboardFocus();
            styleMeasure_.setHighlightedRegion({});
        }catch(const std::exception& e){
            refresh();
            if(failure)failure(e.what());
        }
    };
    content_.addChildComponent(styleMeasure_);
    styleMeasure_.setFont(juce::FontOptions(11));
    styleMeasure_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
    styleMeasure_.setTitle(TRANS("Measure"));
    styleMeasure_.setIndents(3,1);
    styleMeasure_.setBounds(88,30,58,16);
    styleMeasure_.setSelectAllWhenFocused(true);
    const auto submitStyleMeasure=[this]{
        if(updating_||!timeline_||!styleMeasure_.isShowing()||!styleMeasure_.isEnabled())return;
        try{apply("style.time",styleMeasure_.getText());}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    styleMeasure_.onReturnKey=submitStyleMeasure;
    styleMeasure_.onFocusLost=submitStyleMeasure;
    styleMeasure_.onEscapeKey=[this]{refresh();};
    for(auto* spin:{&styleMeasureUp_,&styleMeasureDown_}){
        content_.addChildComponent(*spin);
        spin->setWantsKeyboardFocus(false);
        spin->setMouseClickGrabsKeyboardFocus(false);
    }
    styleMeasureUp_.setTitle(TRANS("Increase Style Measure"));
    styleMeasureDown_.setTitle(TRANS("Decrease Style Measure"));
    styleMeasureUp_.setBounds(130,30,16,8);
    styleMeasureDown_.setBounds(130,38,16,8);
    const auto stepStyleMeasure=[this](int step){
        if(updating_||!timeline_||!styleMeasure_.isShowing()||!styleMeasure_.isEnabled())return;
        const auto* ref=timeline_->selectedStyleRef();
        if(!ref)return;
        const auto& segment=document_->segment();
        const auto meter=dm::trackMeter(segment,ref->track);
        const auto next=meter.position(ref->time).measure+step;
        if(next<1||next>meter.position(segment.length-1).measure)return;
        try{timeline_->editStyleRefTime(meter.time({next,1,0}));}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    styleMeasureUp_.onClick=[stepStyleMeasure]{stepStyleMeasure(1);};
    styleMeasureDown_.onClick=[stepStyleMeasure]{stepStyleMeasure(-1);};
    content_.addChildComponent(signpostGroup_);
    content_.addChildComponent(signpostCadence_);
    signpostGroup_.setTitle(TRANS("Signpost Group"));
    signpostGroup_.popupStyle=ProducerListComboBox::PopupStyle::compact;
    for(unsigned i=0;i<15;++i){
        const auto group=std::uint32_t{1}<<((i+8)%15);
        if(group&dm::signpostGroupMask)
            signpostGroup_.addItem(dm::signpostGroups(group),static_cast<int>(group));
    }
    const auto changeSignpost=[this](const char* field,const juce::String& value){
        if(updating_||!timeline_||!timeline_->selectedSignpost())return;
        try{apply(field,value);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    signpostGroup_.onChange=[this,changeSignpost]{
        if(const auto group=signpostGroup_.getSelectedId())
            changeSignpost("signpost.group",juce::String::toHexString(group));
    };
    signpostCadence_.onClick=[this,changeSignpost]{
        if(updating_||!timeline_)return;
        const auto enabled=signpostCadence_.getToggleState();
        if(timeline_->selectedSignpost())
            changeSignpost("signpost.cadence",enabled?"1":"0");
        else
            timeline_->setComposedSignpostCadenceDisplay(enabled);
    };
    for(auto* component:std::initializer_list<juce::Component*>{&singleTrackGroup_,&singleTrackGroupLabel_,
            &singleTrackGroupChoice_,&singleTrackGroupHint_,&styleSeedGroup_,&styleSeedEnabled_,&generateStyleSeed_,&editStyleSeed_})
        content_.addChildComponent(component);
    for(auto* label:{&singleTrackGroupLabel_,&singleTrackGroupHint_}){
        label->setFont(juce::FontOptions(11));
        label->setBorderSize({});
    }
    singleTrackGroupChoice_.setTitle(TRANS("Track Group"));
    for(int group=1;group<=32;++group)singleTrackGroupChoice_.addItem(juce::String(group),group);
    singleTrackGroupChoice_.onChange=[this]{
        const auto group=singleTrackGroupChoice_.getSelectedId();
        if(updating_||!singleTrackGroupChoice_.isShowing()||!group)return;
        try{apply("groups",juce::String(group));}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    content_.addChildComponent(flipParamVertical_);content_.addChildComponent(flipParamHorizontal_);
    flipParamVertical_.onClick=[this]{flipParamCurve(false);};
    flipParamHorizontal_.onClick=[this]{flipParamCurve(true);};
    content_.addChildComponent(editTimedEvent_);
    editTimedEvent_.onClick=[this]{if(timeline_)timeline_->showTimedEventProperties();};
    content_.addChildComponent(containerFiles_);
    containerFiles_.onClick=[this]{if(document_&&containerFiles)containerFiles(document_);};
    styleSeedEnabled_.onClick=[this]{updateStyleSeed({});};
    for(auto* button:{&generateStyleSeed_,&editStyleSeed_}){
        button->paintLabel=[button](juce::Graphics& g,juce::Rectangle<int> area){
            if(!button->isEnabled()){
                g.setColour(juce::Colours::white);
                g.drawText(button->getButtonText(),area.translated(1,1),juce::Justification::centred);
                g.setColour(juce::Colour(0xffa0a0a0));
            }
            g.drawText(button->getButtonText(),area,juce::Justification::centred);
        };
    }
    generateStyleSeed_.onClick=[this]{
        auto value=static_cast<std::uint32_t>(juce::Random::getSystemRandom().nextInt());
        updateStyleSeed(value?value:1);
    };
    editStyleSeed_.onClick=[this]{showStyleSeedDialog();};
    pchannelPanel_->commit=[this](const char* field,const auto& value){
        if(updating_||!pchannelPanel_->isShowing())return;
        try{apply(field,value);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    pchannelPanel_->patch.onClick=[this]{showBandPatchMenu();};
    for(const auto* name:{"Segment","Loop","Info","Boundary","Track"})tabs_->addTab(name,juce::Colour(0xffd4d0c8),-1);
    tabs_->onChange=[this](int index, bool keepHeadingFocus){
        if(updating_||index<0||index>=static_cast<int>(pages_.size()))return;
        const bool wasSegmentLoop=showsSegmentLoopProperties();
        page_=pages_[static_cast<std::size_t>(index)];
        if(page_==0||page_==1||page_==4||page_==17)segmentPage_=page_;
        if(lastKind_==Timeline::Selection::curve)curvePage_=page_;
        if(signpostTrackTabs_)signpostTrackPage_=page_;
        refresh();
        if(wasSegmentLoop!=showsSegmentLoopProperties()&&tabLayoutChanged)
            tabLayoutChanged();
        viewport_.setViewPosition(0,0);
        if(!keepHeadingFocus&&page_==4&&rows_.front()->text.isShowing())rows_.front()->text.grabKeyboardFocus();
        else if(!keepHeadingFocus&&page_==1&&loopPanel_->isShowing())loopPanel_->focusFirst();
        else if(!keepHeadingFocus&&page_==motifPage+1&&motifPanel_->isShowing())motifPanel_->focusLoopFirst();
        else if(!keepHeadingFocus&&page_==motifPage+2&&motifPanel_->isShowing())motifPanel_->focusBoundaryFirst();
        else if(!keepHeadingFocus&&page_==17&&boundaryPanel_->isShowing()&&boundaryPanel_->focusFirst())return;
        else if(!keepHeadingFocus&&chordTrackTabs_&&page_==chordKeyPage)trackPropertiesPanel_->focusKeyRoot();
        else if(!keepHeadingFocus&&usesTrackPropertiesPanel()&&!showsParameterTrackProperties()&&page_==trackFlagsPage)
            trackPropertiesPanel_->focusFirstFlag();
        else if(!keepHeadingFocus&&showsParameterTrackProperties()&&page_==5&&singleTrackGroupChoice_.isShowing())
            singleTrackGroupChoice_.grabKeyboardFocus();
        else if(!keepHeadingFocus&&signpostTrackTabs_&&page_==signpostAuditionPage)trackPropertiesPanel_->focusActivity();
        else if(!keepHeadingFocus&&page_==styleSeedPage&&styleSeedEnabled_.isShowing()&&styleSeedEnabled_.isEnabled())
            styleSeedEnabled_.grabKeyboardFocus();
        else if(!keepHeadingFocus&&showsPatternTrackProperties())focusInitialProperty();
        else if(auto* tab=tabs_->getTabButton(index))tab->grabKeyboardFocus();
    };
    for(int i=0;i<24;++i){auto row=std::make_unique<Row>();content_.addAndMakeVisible(*row);row->commit=[this](const auto& field,const auto& text){
        if(updating_)return;try{apply(field,text);}catch(const std::exception& e){if(failure)failure(e.what());}refresh();};
        row->text.onEscapeKey=[this]{refresh();};rows_.push_back(std::move(row));}
    content_.addChildComponent(versionLabel_);
    content_.addChildComponent(scriptLanguageLabel_);
    content_.addChildComponent(scriptLanguage_);
    scriptLanguageLabel_.setFont(juce::FontOptions(12));
    scriptLanguage_.setTitle(TRANS("Language"));
    scriptLanguage_.addItem("AudioVBScript",1);
    scriptLanguage_.addItem("VBScript",2);
    scriptLanguage_.applySelectionWhileOpen=true;
    scriptLanguage_.embedPopupWhenFits=true;
    scriptLanguage_.onChange=[this]{
        if(updating_||!scriptLanguage_.isShowing()||!scriptLanguage_.getSelectedId())return;
        try{apply("script.language",scriptLanguage_.getText());}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    content_.addChildComponent(scriptLoadAll_);
    content_.addChildComponent(scriptDownloadAll_);
    const auto toggleScriptFlag=[this](const char* field,const juce::ToggleButton& button){
        if(updating_)return;
        try{apply(field,button.getToggleState()?"1":"0");}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    scriptLoadAll_.onClick=[this,toggleScriptFlag]{toggleScriptFlag("script.load",scriptLoadAll_);};
    scriptDownloadAll_.onClick=[this,toggleScriptFlag]{toggleScriptFlag("script.download",scriptDownloadAll_);};
    versionLabel_.setText(TRANS("Version"),juce::dontSendNotification);
    versionLabel_.setFont(juce::FontOptions(12));
    content_.addChildComponent(editGuid_);
    editGuid_.onClick=[this]{showGuidDialog();};
    content_.addChildComponent(*startPanel_);
    startPanel_->commit=[this](std::size_t column,const auto& text,int delta){submitStart(column,text,delta);};
    startPanel_->cancel=[this]{startError_.clear();refresh();};
    const auto editMeterSetting=[this](const char* label,const auto& operation){
        if(updating_||page_!=0||!segmentTimingEditable_||!document_||bandAddress_||document_->kind()!=dm::Kind::segment)return;
        startError_.clear();
        try{editDocument(label,operation);}
        catch(const std::exception& e){startError_=e.what();}
        refresh();
    };
    startPanel_->groupChanged=[editMeterSetting](const auto& text,int delta){
        editMeterSetting("Segment Time Signature Track Group",[&](auto& root){
            dm::setSegmentPropertyMeterGroup(root,static_cast<unsigned>(std::clamp<Tick>(integer(text,1,32)+delta,1,32)));
        });
    };
    startPanel_->extendChanged=[editMeterSetting](bool enabled){
        editMeterSetting("Extend Primary Time Signature",[&](auto& root){dm::setExtendPrimaryTimeSignature(root,enabled);});
    };
    startPanel_->audioPathChanged=[this](bool enabled){
        if(updating_||page_!=0||!document_||bandAddress_||document_->kind()!=dm::Kind::segment)return;
        startError_.clear();
        try{
            editDocument("Use Embedded AudioPath",[&](auto& root){dm::setEmbeddedAudioPathEnabled(root,enabled);});
        }catch(const std::exception& e){startError_=e.what();}
        refresh();
    };
    content_.addChildComponent(*notePanel_);
    notePanel_->commit=[this](std::size_t field,const auto& text,int delta){
        if(page_==patternNotePage)submitPatternNoteField(field,text,delta);
        else submitNoteField(field,text,delta);
    };
    notePanel_->cancel=[this]{refresh();};
    content_.addChildComponent(*curvePanel_);
    curvePanel_->commit=[this](std::size_t field,const auto& text,int delta,bool live){submitCurveField(field,text,delta,live);};
    curvePanel_->change=[this](const char* id,const auto& value){
        if(updating_)return;
        try{
            if(page_==patternNoteVariationsPage){
                if(auto selected=selectedPatternNote()){
                    selected->note.variations=static_cast<std::uint32_t>(integer(value,1,UINT32_MAX));
                    editSelectedPatternNote(selected->note);
                }
            }else apply(id,value);
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    curvePanel_->cancel=[this]{refresh();};
    content_.addChildComponent(*switchPointPanel_);
    switchPointPanel_->change=[this](const auto& points){
        if(timeline_&&!updating_)timeline_->editPatternSwitches(points);
    };
    content_.addChildComponent(*loopPanel_);
    loopPanel_->commit=[this](auto change){editLoop(change);};
    loopPanel_->cancel=[this]{loopError_.clear();refresh();};
    content_.addChildComponent(*motifPanel_);
    motifPanel_->requestLength=[this]{showMotifLengthDialog();};
    motifPanel_->commit=[this](const auto& label,const auto& edit){
        if(updating_||!motifIndex_)return;
        try{
            const auto index=*motifIndex_;
            editDocument(label,[&](auto& root){edit(root,index);});
        }catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    motifPanel_->failure=[this](const auto& message){if(failure)failure(message);};
    content_.addChildComponent(lengthLabel_);
    lengthLabel_.setText(TRANS("Length"),juce::dontSendNotification);
    lengthLabel_.setFont(juce::FontOptions(12));
    content_.addChildComponent(lengthButton_);
    lengthButton_.onClick=[this]{showLengthDialog();};
    for(auto* label:{&partNameLabel_,&partChannelLabel_,&pickupBars_,&extensionBars_}){
        label->setFont(juce::FontOptions(11.0f));
        label->setBorderSize({0,0,0,0});
        content_.addChildComponent(*label);
    }
    for(auto* field:{&partName_,&partChannel_}){
        field->setFont(juce::FontOptions(11.0f));
        field->setIndents(3,0);
        field->setReadOnly(true);
        field->setWantsKeyboardFocus(false);
        content_.addChildComponent(*field);
    }
    partName_.setTitle(TRANS("Name"));
    partChannel_.setTitle("PChannel");
    content_.addChildComponent(extraBarsGroup_);
    content_.addChildComponent(changeExtraBars_);
    changeExtraBars_.setTitle(TRANS("Change Extra Bars"));
    changeExtraBars_.onClick=[this]{showSequenceExtraBarsDialog();};
    content_.addChildComponent(meterLabel_);
    meterLabel_.setFont(juce::FontOptions(10.5f));
    content_.addChildComponent(changeMeter_);
    changeMeter_.setTitle(TRANS("Change Time Signature"));
    changeMeter_.setTooltip(TRANS("Change Time Signature"));
    changeMeter_.paintLabel=[this](juce::Graphics& g,juce::Rectangle<int> bounds){
        if(const auto ref=timeline_?timeline_->selectedMeter():std::nullopt){
            const auto& meter=ref->meter;
            g.drawText(juce::String(meter.beats)+"/"+juce::String(meter.denominator),
                bounds.withTrimmedLeft(5).withWidth(36),juce::Justification::centredLeft);
            drawProducerBeatDivision(g,bounds.withTrimmedLeft(46),meter.grids,meter.denominator,
                                     changeMeter_.isEnabled() ? juce::Colours::black : juce::Colours::grey);
        }else g.drawText(TRANS("None"),bounds.withTrimmedLeft(5),juce::Justification::centredLeft);
    };
    changeMeter_.onClick=[this]{showMeterDialog();};
    for(auto* c:std::initializer_list<juce::Component*>{&root_,&lowerRoot_,&raiseRoot_,&sharps_,&flatsChoice_,&trackScale_})
        content_.addChildComponent(*c);
    root_.setFont(juce::FontOptions(11));
    root_.setColour(juce::Label::backgroundColourId,juce::Colours::white);
    root_.setColour(juce::Label::outlineColourId,juce::Colour(0xff777777));
    root_.setBorderSize({0,3,0,0});
    auto signpostRoot=std::make_unique<PropertyNumberEditor>();
    signpostRoot->setFont(juce::FontOptions(11));
    signpostRoot->setReadOnly(true);
    signpostRoot->setCaretVisible(false);
    signpostRoot->setIndents(3,0);
    signpostRoot->setSelectAllWhenFocused(true);
    signpostRoot->setColour(juce::TextEditor::textColourId,juce::Colours::black);
    signpostRoot->setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0066b8));
    signpostRoot->setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
    signpostRoot->insetFrame=true;
    signpostRoot->submitOnFocusLoss=false;
    signpostRoot->submit=[this](int delta){if(delta)transposeChord(delta);};
    content_.addChildComponent(*signpostRoot);
    signpostRoot_=std::move(signpostRoot);
    lowerRoot_.setTitle(TRANS("Transpose Chord Down a Semitone"));lowerRoot_.onClick=[this]{transposeChord(-1);};
    raiseRoot_.setTitle(TRANS("Transpose Chord Up a Semitone"));raiseRoot_.onClick=[this]{transposeChord(1);};
    sharps_.setRadioGroupId(83);
    flatsChoice_.setRadioGroupId(83);
    sharps_.setToggleState(true,juce::dontSendNotification);
    sharps_.onClick=[this]{flats_=false;if(timeline_)timeline_->setChordFlats(false);refresh();};
    flatsChoice_.onClick=[this]{flats_=true;if(timeline_)timeline_->setChordFlats(true);refresh();};
    content_.addChildComponent(playSignpostChord_);
    playSignpostChord_.setTitle(TRANS("Play Signpost Chord"));
    playSignpostChord_.paintLabel=[](juce::Graphics& g,juce::Rectangle<int> area){
        const auto centre = area.getCentre();
        desktop::drawControlIcon(g, "play-audition", centre.x - 3, centre.y - 4, juce::Colour(0xff078600));
    };
    playSignpostChord_.onClick=[this]{
        if(!auditionChord)return;
        const auto chord=mapChordEvent();
        if(!chord)return;
        const auto sub=music::subChordForLevel(chord->harmony,chordLevel_);
        const auto tones=sub?music::chordTones(chord->harmony.subChords[*sub]).value_or(0):0;
        if(tones)try{auditionChord(*document_,1,0,tones,false);}
        catch(const std::exception& e){if(failure)failure(e.what());}
    };
    for(unsigned level=0;level<chordRows_.size();++level){
        auto row=std::make_unique<ChordRow>(level);
        row->chord.toggle=[this,level](unsigned note){toggleChordTone(level,note,false);};
        row->scale.toggle=[this,level](unsigned note){toggleChordTone(level,note,true);};
        content_.addChildComponent(*row);chordRows_[level]=std::move(row);
    }
    content_.addChildComponent(*chordInversionPanel_);
    content_.addChildComponent(*trackPropertiesPanel_);
    trackPropertiesPanel_->changeGroups=[this](std::uint32_t mask){
        if(updating_||!usesTrackPropertiesPanel())return;
        const auto track=propertyTrack();
        const auto* label=segmentTriggerTrackTabs_?"Segment Trigger Track Group Assignment":signpostTrackTabs_?"Signpost Track Group Assignment":
            chordTrackTabs_?"Chord Track Group Assignment":markerTrackTabs_?"Marker Track Group Assignment":"Chordmap Track Group Assignment";
        try{editDocument(label,[&](auto& root){dm::setTrackGroups(root,track,mask);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeFlag=[this](std::uint32_t flag,bool set){
        if(updating_||!usesTrackPropertiesPanel())return;
        const auto track=propertyTrack();
        const auto* label=showsParameterTrackProperties()?"Parameter Control Track Flags":signpostTrackTabs_?"Signpost Track Flags":
            chordTrackTabs_?"Chord Track Flags":segmentTriggerTrackTabs_?"Segment Trigger Track Flags":
            scriptTrackTabs_?"Script Track Flags":markerTrackTabs_?"Marker Track Flags":
            timingTrackTabs_?"Track Flags":"Enable Track Control";
        try{editDocument(label,[&](auto& root){dm::setTrackFlag(root,track,flag,set);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeDesignOnly=[this](bool set){
        if(updating_||!usesTrackPropertiesPanel()||(!segmentTriggerTrackTabs_&&!scriptTrackTabs_))return;
        const auto track=propertyTrack();
        try{editDocument("Audition (Design) Only",[&](auto& root){dm::setTrackDesignOnly(root,track,set);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeKey=[this](music::ChordKey key){
        if(updating_||!chordTrackTabs_)return;
        const auto track=propertyTrack();
        try{editDocument("Chord Track Key",[&](auto& root){dm::setChordKey(root,track,key);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    trackPropertiesPanel_->changeActivity=[this](dm::SignpostActivity activity){
        if(updating_||!signpostTrackTabs_)return;
        const auto track=propertyTrack();
        try{editDocument("Signpost Activity Level",[&](auto& root){dm::setSignpostActivity(root,track,activity);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    chordInversionPanel_->changed=[this](unsigned level,std::uint32_t mask) {
        if(updating_)return;
        const auto mapChord=mapChordEvent();
        const auto* chord=mapChord?&*mapChord:timeline_?timeline_->selectedChord():nullptr;
        if(!chord)return;
        const auto selected=music::subChordForLevel(chord->harmony,level);
        if(!selected)return;
        auto sub=chord->harmony.subChords[*selected];
        sub.inversions=mask;
        try{editChordLevel(level,*selected,sub);}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
    chordInversionPanel_->audition=[this](std::uint64_t tones) {
        if(!auditionChord||!document_||!tones)return;
        if(showsMapChord()){
            try{auditionChord(*document_,1,0,tones,true);}
            catch(const std::exception& e){if(failure)failure(e.what());}
            return;
        }
        if(!timeline_)return;
        const auto* chord=timeline_->selectedChord();
        const auto* track=timeline_->selectedChordTrack();
        if(!chord||!track)return;
        const auto& tracks=document_->segment().tracks;
        const auto info=std::ranges::find(tracks,track->index,&dm::TrackInfo::index);
        if(info==tracks.end())return;
        try{auditionChord(*document_,info->groups,chord->time,tones,true);}
        catch(const std::exception& e){if(failure)failure(e.what());}
    };
    trackScale_.toggle=[this](unsigned note){
        if(!timeline_)return;
        const auto* track=timeline_->selectedChordTrack();
        if(!track)return;
        const auto index=track->index;
        const auto key=music::toggleScaleTone(track->key,note);
        if(!key)return;
        try{editDocument("Toggle Key Scale Tone",[&](auto& root){dm::setChordKey(root,index,*key);});}
        catch(const std::exception& e){if(failure)failure(e.what());}
        refresh();
    };
}
ProducerProperties::~ProducerProperties(){
    styleSeedDialog_.reset();
    meterDialog_.reset();
    patternTrackLayoutDialog_.reset();
    extraBarsDialog_.reset();
    guidDialog_.reset();
    lengthDialog_.reset();
    motifLengthDialog_.reset();
    startPanel_->commit={};
    notePanel_->commit={};
    notePanel_->cancel={};
    curvePanel_->commit={};curvePanel_->change={};curvePanel_->cancel={};
    bandPanel_->commit={};bandPanel_->rename={};
    lyricPanel_->commitTime={};lyricPanel_->change={};
    loopPanel_->commit={};
    motifPanel_->commit={};
    viewport_.setViewedComponent(nullptr,false);
}
void ProducerProperties::bind(std::shared_ptr<producer::project::Document> doc,Timeline* view,PatternEditor* pattern,
                              std::optional<dm::ChordMapChordAddress> mapChord,bool embeddedContainer,bool segmentTimingEditable) {
    if(doc!=document_){scriptLanguage_.dismissList();tempoEntryText_.reset();}
    if(doc!=document_||view!=timeline_.getComponent()||pattern!=patternEditor_.getComponent())
        boundaryPanel_->dismissPopup();
    fileTitle_.clear();
    projectName_.clear();projectPath_.clear();
    const bool wasChild=bandAddress_.has_value()||motifIndex_.has_value()||dlsRegion_.has_value()||showsWaveProperties();
    dlsRegion_.reset();
    clearWaveBinding();
    bandAddress_.reset();
    motifIndex_.reset();
    if(view&&view->document!=doc)view=nullptr;
    const auto kind=view?view->selectionKind():Timeline::Selection::segment;
    const auto header=view?view->selectedTrackHeader():std::nullopt;
    const auto patternPart=view?view->selectedPatternPart():std::nullopt;
    const bool wasPattern=showsPatternTrackProperties();
    const bool patternNote=(view&&view->selectedPatternNote().has_value())||
        (pattern&&pattern->selectedPatternNote().has_value());
    const bool patternTrack=patternPart.has_value()&&!patternNote;
    const bool patternCurve=view&&view->hasPatternCCFocus();
    const bool styleReference=kind==Timeline::Selection::styleRef&&view->selectedStyleRef();
    const bool grooveEvent=kind==Timeline::Selection::command&&view->selectedCommand();
    const bool markerEvent=kind==Timeline::Selection::marker&&(view->selectedMarker()||view->multipleMarkersSelected());
    const bool markerTrack=kind==Timeline::Selection::marker&&header.has_value();
    const bool lyricEvent=kind==Timeline::Selection::lyric&&view->selectedLyric();
    const bool chordEvent=kind==Timeline::Selection::chord&&view->selectedChord();
    const bool chordTrack=kind==Timeline::Selection::chord&&!chordEvent&&view->selectedChordTrack();
    const bool chordMapHeader=kind==Timeline::Selection::chordMapHeader;
    const bool signpostSelected=kind==Timeline::Selection::signpost&&view->selectedSignpostTrack();
    const bool signpostGroup=view&&!header&&(signpostSelected||view->signpostPropertiesFlags().has_value());
    const bool signpostTrack=signpostSelected&&header.has_value();
    const auto parameterCurveName=kind==Timeline::Selection::parameter?view->selectedEchoParameterName():juce::String{};
    const bool echoParameterCurve=parameterCurveName.isNotEmpty();
    const bool parameterTrack=kind==Timeline::Selection::parameter&&!echoParameterCurve&&!view->displayedParameterCurve();
    const bool segmentTriggerTrack=kind==Timeline::Selection::segmentRef&&header.has_value();
    const bool scriptTrack=kind==Timeline::Selection::scriptCall&&(header||view->showsScriptTrackAfterPaste());
    const bool sequenceAfterTriggerDrag=view&&view->sequenceSelectedByTriggerDrag();
    std::uint32_t headerClass=0;
    if(kind==Timeline::Selection::trackHeader&&header&&doc){
        const auto& tracks=doc->segment().tracks;
        if(const auto selected=std::ranges::find(tracks,*header,&dm::TrackInfo::index);selected!=tracks.end())
            headerClass=selected->classId;
    }
    const bool timingTrack=hasTimingTrackFlags(headerClass);
    const bool sequenceTrack=headerClass==dm::sequenceTrackClass;
    const bool context=doc!=document_||embeddedContainer!=embeddedContainer_||kind!=lastKind_||bool(view)!=bool(timeline_)||
        pattern!=patternEditor_.getComponent()||wasChild||
        sequenceTrack!=sequenceTrackTabs_||timingTrack!=timingTrackTabs_||patternTrack!=wasPattern||patternCurve!=patternCurveTabs_||
        patternNote!=patternNoteTabs_||styleReference!=styleReferenceTab_||grooveEvent!=grooveEventTab_||
        markerEvent!=markerEventTab_||markerTrack!=markerTrackTabs_||lyricEvent!=lyricEventTab_||chordEvent!=chordEventTabs_||
        chordTrack!=chordTrackTabs_||signpostGroup!=signpostGroupTab_||signpostTrack!=signpostTrackTabs_||
        parameterTrack!=parameterTrackTabs_||segmentTriggerTrack!=segmentTriggerTrackTabs_||scriptTrack!=scriptTrackTabs_||
        sequenceAfterTriggerDrag!=(pages_.size()==1&&pages_.front()==2)||
        echoParameterCurve!=parameterCurveName_.isNotEmpty()||mapChord!=mapChord_;
    sequenceTrackTabs_=sequenceTrack;
    timingTrackTabs_=timingTrack;
    patternCurveTabs_=patternCurve;
    patternNoteTabs_=patternNote;
    styleReferenceTab_=styleReference;
    if(chordEvent!=chordEventTabs_||chordTrack!=chordTrackTabs_||grooveEvent!=grooveEventTab_||
        markerEvent!=markerEventTab_||lyricEvent!=lyricEventTab_)viewport_.setViewPosition(0,0);
    chordEventTabs_=chordEvent;
    grooveEventTab_=grooveEvent;
    markerEventTab_=markerEvent;
    markerTrackTabs_=markerTrack;
    lyricEventTab_=lyricEvent;
    chordTrackTabs_=chordTrack;
    signpostGroupTab_=signpostGroup;
    signpostTrackTabs_=signpostTrack;
    parameterTrackTabs_=parameterTrack;
    segmentTriggerTrackTabs_=segmentTriggerTrack;
    scriptTrackTabs_=scriptTrack;
    parameterCurveName_=parameterCurveName;
    if(chordEvent) {
        flats_=view->chordFlats();
        sharps_.setToggleState(!flats_,juce::dontSendNotification);
        flatsChoice_.setToggleState(flats_,juce::dontSendNotification);
    }else if(mapChord&&context){
        flats_=false;chordLevel_=0;
        sharps_.setToggleState(true,juce::dontSendNotification);
        viewport_.setViewPosition(0,0);
    }
    if(patternPart!=patternTrackPart_||doc!=document_){
        patternTrackPanel_->dismissPartMenus();
        if(patternPart!=patternTrackPart_)viewport_.setViewPosition(0,0);
    }
    patternTrackPart_=patternPart;
    document_=std::move(doc);timeline_=view;patternEditor_=pattern;lastKind_=kind;mapChord_=mapChord;
    embeddedContainer_=embeddedContainer;
    segmentTimingEditable_=segmentTimingEditable;
    lengthLabel_.setEnabled(segmentTimingEditable_);
    lengthButton_.setEnabled(segmentTimingEditable_);
    startPanel_->setStartEditable(segmentTimingEditable_);
    if(context){
        chordMapSource_.dismissList();
        styleSource_.dismissList();
        groovePanel_->dismissList();
        singleTrackGroupChoice_.dismissList();
        parameterCurvePanel_->dismissList();
        signpostGroup_.dismissList();
        trackPropertiesPanel_->dismissMenus();
        if(chordMapHeader||kind==Timeline::Selection::chordMapRef||signpostGroup||signpostTrack||
            kind==Timeline::Selection::parameter||segmentTriggerTrack||scriptTrack||sequenceAfterTriggerDrag)viewport_.setViewPosition(0,0);
        startError_.clear();
        loopError_.clear();
        std::erase_if(finiteLoopRepeats_,[](const auto& entry){return entry.first.expired();});
        updating_=true;tabs_->clearTabs();
        tabs_->setSegmentStyle(mapChord||patternNote||parameterTrack||segmentTriggerTrack||scriptTrack||sequenceAfterTriggerDrag||echoParameterCurve||(document_&&document_->kind()==dm::Kind::segment&&!embeddedContainer_
            &&(patternTrack||sequenceTrack||grooveEvent||markerEvent||markerTrack||lyricEvent||(kind==Timeline::Selection::segment&&!view)||kind==Timeline::Selection::note||kind==Timeline::Selection::curve||
                kind==Timeline::Selection::tempo||kind==Timeline::Selection::meter||kind==Timeline::Selection::chord||
                kind==Timeline::Selection::patternSwitch||kind==Timeline::Selection::styleRef||
                kind==Timeline::Selection::chordMapRef||chordMapHeader||signpostGroup||signpostTrack)));
        if(tabs_->usesSegmentStyle())tabs_->setTitle(mapChord?TRANS("%s tabs").replaceFirstOccurrenceOf("%s",windowTitle()):TRANS(
            kind==Timeline::Selection::styleRef?(styleReference?"Style Properties tabs":"Style Track Properties tabs"):
            grooveEvent?"Groove Level Properties tabs":
            markerEvent?"Marker/Enter Switch Point Properties tabs":
            markerTrack?"Marker Track Properties tabs":
            lyricEvent?"Lyric Properties tabs":
            signpostGroup?"Signpost Group Properties tabs":
            signpostTrack?"Signpost Track Properties tabs":
            parameterTrack?"Parameter Control Track Properties tabs":
            segmentTriggerTrack?"Segment Trigger Track Properties tabs":
            scriptTrack?"Script Track Properties tabs":
            kind==Timeline::Selection::note||sequenceAfterTriggerDrag?"Sequence Properties tabs":
            echoParameterCurve?"Parameter Curve Properties tabs":
            chordMapHeader?"Chordmap Track Properties tabs":
            kind==Timeline::Selection::chordMapRef?"Chordmap Properties tabs":
            chordTrack?"Chord Track Properties tabs":kind==Timeline::Selection::chord?"Chord Properties tabs":
            kind==Timeline::Selection::tempo?"Tempo Properties tabs":
            kind==Timeline::Selection::meter?"Time Signature Properties tabs":
            kind==Timeline::Selection::curve?"Curve Properties tabs":
            kind==Timeline::Selection::patternSwitch?"Var Switch Point Properties tabs":
            patternNote?"Pattern Note Properties tabs":
            patternTrack?"Pattern Track Properties tabs":sequenceTrack?"Sequence Track Properties tabs":"Segment Properties tabs"));
        if(embeddedContainer_||(document_&&document_->kind()==dm::Kind::container))pages_={containerPage,objectInfoPage};
        else if(document_&&document_->kind()==dm::Kind::toolGraph)pages_={toolGraphPage,objectInfoPage};
        else if(document_&&document_->kind()==dm::Kind::script)pages_={scriptPage,objectInfoPage};
        else if(patternNote)pages_={patternNotePage,patternNoteVariationsPage};
        else if(mapChord)pages_={7,chordInversionPage};
        else if(signpostGroup)pages_={8};
        else if(kind==Timeline::Selection::segment){
            pages_={0,1,4,17};
            if(view)pages_.push_back(5);
        }
        else if(patternTrack)pages_={5,trackFlagsPage,patternTrackPatternPage,patternTrackPartPage};
        else if(sequenceTrack)pages_={5,trackFlagsPage,sequencePartPage};
        else if(timingTrack)pages_={5,trackFlagsPage,0,1,4,17};
        else if(markerTrack)pages_={5,trackFlagsPage};
        else if(sequenceAfterTriggerDrag)pages_={2};
        else if(kind==Timeline::Selection::trackHeader||kind==Timeline::Selection::band)pages_={5,0,1,4,17};
        else if(kind==Timeline::Selection::chord){
            pages_=chordTrack?std::vector<int>{5,trackFlagsPage,chordKeyPage}
                :std::vector<int>{7,chordInversionPage};
            chordLevel_=0;
        }
        else if(kind==Timeline::Selection::signpost)pages_={5,trackFlagsPage,signpostAuditionPage};
        else if(kind==Timeline::Selection::command)
            pages_=grooveEvent?std::vector<int>{groovePage}:std::vector<int>{groovePage,5,0,1,4};
        else if(kind==Timeline::Selection::marker)
            pages_=markerEvent?std::vector<int>{10}:std::vector<int>{10,5,0,1,4};
        else if(kind==Timeline::Selection::lyric)
            pages_=lyricEvent?std::vector<int>{lyricPage}:std::vector<int>{lyricPage,5,0,1,4};
        else if(kind==Timeline::Selection::mute)pages_={12,5,0,1,4};
        else if(kind==Timeline::Selection::parameter)pages_=parameterTrack?
            std::vector<int>{5,trackFlagsPage,paramObjectPage}:echoParameterCurve?
            std::vector<int>{13}:std::vector<int>{13,paramObjectPage,5,trackFlagsPage};
        else if(kind==Timeline::Selection::segmentRef)pages_=segmentTriggerTrack?
            std::vector<int>{5,trackFlagsPage}:std::vector<int>{14,5,trackFlagsPage};
        else if(kind==Timeline::Selection::styleRef){
            pages_=styleReference?std::vector<int>{15}:std::vector<int>{5,trackFlagsPage,styleSeedPage};
        }
        else if(kind==Timeline::Selection::chordMapRef)pages_={chordMapPage};
        else if(chordMapHeader)pages_={5,trackFlagsPage};
        else if(kind==Timeline::Selection::scriptCall)pages_=scriptTrack?
            std::vector<int>{5,trackFlagsPage}:std::vector<int>{16,5,trackFlagsPage};
        else if(kind==Timeline::Selection::patternSwitch)pages_={patternSwitchPage};
        else if(kind==Timeline::Selection::curve){
            pages_={3,18};
            if(patternCurve)pages_.push_back(patternCurveVariationsPage);
        }
        else if(kind==Timeline::Selection::tempo||kind==Timeline::Selection::meter)pages_={3};
        else pages_={kind==Timeline::Selection::note?2:kind==Timeline::Selection::wave?6:3,0,1,4,5};
        const char* names[]{"Segment","Loop","Sequence","Event","Info","Track","Wave","Chord/Scale","SignPost","Groove","Marker","Lyric","Mute","Curve(s)","Trigger","Style","Script Routine","Boundary","Reset"};
        for(const auto page:pages_){
            juce::String name=page==patternSwitchPage?"Marker(s)":page==patternCurveVariationsPage?"Variations":
                page==patternNotePage?"Note(s)":page==patternNoteVariationsPage?"Variations/Flags":
                page==styleSeedPage?"Seed Variations":page==chordMapPage?"Chordmap":
                page==signpostAuditionPage?"Audition Settings":
                page==trackFlagsPage?"Flags":page==paramObjectPage?"Object":page==chordInversionPage?"Chord Inversion":
                page==chordKeyPage?"Key":
                page==patternTrackPatternPage?"Pattern":page==sequencePartPage||page==patternTrackPartPage?"Part":
                page==containerPage?"Container":page==toolGraphPage?"Graph":page==scriptPage?"Script":page==objectInfoPage?"Info":names[page];
            if(page==5&&(patternTrack||sequenceTrack||markerTrack||chordTrack||kind==Timeline::Selection::styleRef||chordMapHeader||signpostTrack||
                kind==Timeline::Selection::parameter||kind==Timeline::Selection::segmentRef||kind==Timeline::Selection::scriptCall))
                name="Track Group Assignment";
            if(page==3)name=kind==Timeline::Selection::tempo?"Tempo":kind==Timeline::Selection::meter?"Time Signature":"Curve(s)";
            if(page==8&&signpostGroup)name="Signpost Group";
            if(page==10&&markerEvent)name="Marker/Enter Switch Point";
            tabs_->addTab(name,juce::Colour(0xffd4d0c8),-1);
        }
        const auto rememberedPage=signpostTrack?signpostTrackPage_:
            kind==Timeline::Selection::segment?segmentPage_:kind==Timeline::Selection::curve?curvePage_:-1;
        const auto selected=std::find(pages_.begin(),pages_.end(),rememberedPage);
        const auto index=selected!=pages_.end()?static_cast<int>(selected-pages_.begin()):0;
        page_=pages_[static_cast<std::size_t>(index)];
        tabs_->setCurrentTabIndex(index,juce::dontSendNotification);updating_=false;
    }
    refresh();
}
void ProducerProperties::bindBand(std::shared_ptr<producer::project::Document> doc,dm::BandAddress address,std::size_t instrument){
    dlsRegion_.reset();
    clearWaveBinding();
    const bool eventPage=address.segmentEvent()&&instrument==SIZE_MAX;
    bool pchannel=false;
    if(doc&&!eventPage)try{
        pchannel=instrument<dm::inspectBand(dm::bandAt(doc->root(),address)).instruments.size();
    }catch(const std::exception&){}
    if(eventPage&&(page_!=bandEventPage||!tabs_->usesSegmentStyle())){
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setSegmentStyle(true);
        tabs_->setTitle(TRANS("Band Properties tabs"));
        tabs_->addTab("Band",juce::Colour(0xffd4d0c8),-1);
        pages_={bandEventPage};
        page_=bandEventPage;
        tabs_->setCurrentTabIndex(0,juce::dontSendNotification);
    }else if(pchannel&&(page_!=pchannelPage&&page_!=bandDetailsPage)){
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setSegmentStyle(true);
        tabs_->setTitle(TRANS("PChannel Properties tabs"));
        tabs_->addTab("PChannel",juce::Colour(0xffd4d0c8),-1);
        tabs_->addTab("Details",juce::Colour(0xffd4d0c8),-1);
        pages_={pchannelPage,bandDetailsPage};
        page_=pchannelPage;
        tabs_->setCurrentTabIndex(0,juce::dontSendNotification);
    }else if(!eventPage&&!pchannel){
        if(page_==pchannelPage||page_==bandDetailsPage)page_=0;
        tabs_->setSegmentStyle(false);
    }
    fileTitle_.clear();
    const bool sameTarget=doc==document_&&address==bandAddress_&&instrument==bandInstrument_;
    if(!sameTarget)viewport_.setViewPosition(0,0);
    projectName_.clear();projectPath_.clear();document_=std::move(doc);timeline_=nullptr;patternEditor_=nullptr;
    motifIndex_.reset();bandAddress_=address;bandInstrument_=instrument;refresh(sameTarget);
}
void ProducerProperties::bindMotif(std::shared_ptr<producer::project::Document> doc,std::size_t index) {
    dlsRegion_.reset();
    clearWaveBinding();
    fileTitle_.clear();
    projectName_.clear();projectPath_.clear();timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();
    if(doc!=document_||index!=motifIndex_){
        motifPanel_->resetRepeatMemory();
        viewport_.setViewPosition(0,0);
    }
    document_=std::move(doc);
    if(!motifIndex_){
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setMotifStyle();
        for(const auto* name:{"Motif","Loop","Boundary"})tabs_->addTab(name,juce::Colour(0xffd4d0c8),-1);
        pages_={motifPage,motifPage+1,motifPage+2};
        page_=motifPage;
        tabs_->setCurrentTabIndex(0,juce::dontSendNotification);
    }
    motifIndex_=index;
    refresh();
}
void ProducerProperties::bindProject(const juce::String& name,const juce::String& path) {
    dlsRegion_.reset();
    clearWaveBinding();
    tabs_->setSegmentStyle(false);
    fileTitle_.clear();
    projectName_=name;projectPath_=path;document_.reset();timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();refresh();
}
void ProducerProperties::bindFile(const juce::String& title,const juce::File& design,
                                         const juce::String& runtimePath,const juce::File& runtime) {
    dlsRegion_.reset();
    clearWaveBinding();
    tabs_->setSegmentStyle(false);
    projectName_.clear();projectPath_.clear();document_.reset();timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();
    filePanel_->update(design,runtimePath,runtime,fileTitle_!=title);
    fileTitle_=title;
    refresh();
}
void ProducerProperties::bindDlsRegion(std::shared_ptr<producer::project::Document> doc,std::size_t instrument,std::size_t region){
    const auto address=std::pair{instrument,region};
    const bool same=doc==document_&&dlsRegion_==address;
    if(!same){
        boundaryPanel_->dismissPopup();
        dlsRegionPanel_->resetPendingOverrides();
        const juce::ScopedValueSetter guard(updating_,true);
        tabs_->clearTabs();
        tabs_->setSegmentStyle(true);
        tabs_->setTitle(TRANS("Region Properties tabs"));
        tabs_->addTab("Region",juce::Colour(0xffd4d0c8),-1);
        tabs_->addTab("Sample/Playback",juce::Colour(0xffd4d0c8),-1);
        pages_={dlsRegionPage,dlsSamplePage};
        page_=dlsRegionPage;
        tabs_->setCurrentTabIndex(0,juce::dontSendNotification);
    }
    fileTitle_.clear();projectName_.clear();projectPath_.clear();
    document_=std::move(doc);timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();
    dlsRegion_=address;
    refresh(same);
}
void ProducerProperties::clearWaveBinding(){
    dlsWaveEditor_=nullptr;
    waveEditor_=nullptr;
    standaloneWave_=false;
}
void ProducerProperties::setupWaveTabs(){
    boundaryPanel_->dismissPopup();
    const juce::ScopedValueSetter guard(updating_,true);
    tabs_->clearTabs();
    tabs_->setSegmentStyle(true);
    tabs_->setTitle(TRANS("Wave Properties tabs"));
    tabs_->addTab("Wave",juce::Colour(0xffd4d0c8),-1);
    tabs_->addTab("Info",juce::Colour(0xffd4d0c8),-1);
    tabs_->addTab("Compression/Streaming",juce::Colour(0xffd4d0c8),-1);
    pages_={dlsWavePage,dlsWaveInfoPage,dlsWaveCompressionPage};
    page_=dlsWavePage;
    tabs_->setCurrentTabIndex(0,juce::dontSendNotification);
}
void ProducerProperties::bindDlsWave(DlsEditor& editor,std::size_t wave){
    const bool same=dlsWaveEditor_.getComponent()==&editor&&wave==dlsWave_;
    if(!same)setupWaveTabs();
    clearWaveBinding();
    fileTitle_.clear();projectName_.clear();projectPath_.clear();
    document_=editor.document;
    timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();dlsRegion_.reset();
    dlsWaveEditor_=&editor;
    dlsWave_=wave;
    refresh(same);
}
void ProducerProperties::bindWave(std::shared_ptr<producer::project::Document> doc,WaveEditor* editor){
    const bool same=standaloneWave_&&document_==doc;
    if(!same)setupWaveTabs();
    clearWaveBinding();
    fileTitle_.clear();projectName_.clear();projectPath_.clear();
    document_=std::move(doc);
    timeline_=nullptr;patternEditor_=nullptr;bandAddress_.reset();motifIndex_.reset();dlsRegion_.reset();
    standaloneWave_=true;
    waveEditor_=editor;
    refresh(same);
}
bool ProducerProperties::showsWaveProperties() const noexcept{return standaloneWave_||dlsWaveEditor_!=nullptr;}
void ProducerProperties::refreshWaveSelection(){
    if(standaloneWave_&&waveEditor_&&page_==dlsWavePage)
        dlsWavePanel_->updateSelection(true,waveEditor_.getComponent(),false);
}
void ProducerProperties::previewWaveLoop(WaveEditor& editor,const dm::Region& range){
    if(standaloneWave_&&waveEditor_.getComponent()==&editor&&page_==dlsWavePage)
        dlsWavePanel_->showLoopRange(range,false,true,true);
}
bool ProducerProperties::showsDlsRegionProperties() const noexcept{return dlsRegion_.has_value();}
bool ProducerProperties::showsPChannelProperties() const noexcept {
    return bandAddress_.has_value()&&(page_==pchannelPage||page_==bandDetailsPage);
}
bool ProducerProperties::showsPatternTrackProperties() const noexcept {
    return timeline_&&patternTrackPart_.has_value()&&!patternNoteTabs_;
}
bool ProducerProperties::showsSegmentLoopProperties() const noexcept {
    return page_==1&&document_&&document_->kind()==dm::Kind::segment;
}
bool ProducerProperties::showsPatternNoteProperties() const noexcept {
    return patternNoteTabs_&&(timeline_||patternEditor_);
}
bool ProducerProperties::showsChordProperties() const {
    return showsMapChord()||(timeline_&&(chordTrackTabs_||chordEventTabs_||
        lastKind_==Timeline::Selection::chordMapRef||lastKind_==Timeline::Selection::chordMapHeader));
}
bool ProducerProperties::showsMapChord() const {
    return document_&&document_->kind()==dm::Kind::chordMap&&mapChord_.has_value();
}
std::optional<dm::ChordMapChord> ProducerProperties::mapChordValue() const {
    if(!showsMapChord())return {};
    auto map=dm::inspectChordMap(document_->root());
    if(mapChord_->owner==dm::ChordMapChordOwner::node){
        const auto node=std::ranges::find(map.nodes,mapChord_->index,&dm::ChordMapNode::id);
        return node==map.nodes.end()?std::nullopt:std::optional(std::move(node->chord));
    }
    if(mapChord_->owner!=dm::ChordMapChordOwner::signpost)return {};
    if(mapChord_->index>=map.signposts.size())return {};
    auto& signpost=map.signposts[mapChord_->index];
    if(!mapChord_->cadence)return std::move(signpost.chord);
    const auto cadence=*mapChord_->cadence;
    if(cadence>=signpost.cadences.size())return {};
    return std::move(signpost.cadences[cadence]);
}
std::optional<dm::ChordEvent> ProducerProperties::mapChordEvent() const {
    const auto source=mapChordValue();
    if(!source)return {};
    dm::ChordEvent result;
    result.name=source->name;
    result.harmony.subChords.clear();
    for(const auto& sub:source->subChords)result.harmony.subChords.push_back(sub.harmony);
    return result;
}
bool ProducerProperties::usesTrackPropertiesPanel() const noexcept {
    return timeline_&&(chordTrackTabs_||signpostTrackTabs_||segmentTriggerTrackTabs_||scriptTrackTabs_||markerTrackTabs_||
        lastKind_==Timeline::Selection::chordMapHeader||
        ((timingTrackTabs_||showsParameterTrackProperties())&&page_==trackFlagsPage));
}
void ProducerProperties::focusInitialProperty(){
    if(embeddedContainer_&&containerFiles_.isShowing())containerFiles_.grabKeyboardFocus();
    else if(timeline_&&page_==3&&lastKind_==Timeline::Selection::tempo&&rows_.front()->text.isEnabled())
        rows_.front()->text.grabKeyboardFocus();
    else if(showsPatternTrackProperties())patternTrackPanel_->focusFirst();
    else if(showsParameterTrackProperties()&&singleTrackGroupChoice_.isShowing())singleTrackGroupChoice_.grabKeyboardFocus();
    else if(showsEchoParameterCurveProperties()&&parameterCurvePanel_->isShowing())parameterCurvePanel_->focusFirst();
    else if(showsGrooveLevelProperties()){
        viewport_.setViewPosition(0,0);
        groovePanel_->focusFirst();
    }
    else if((timeline_&&page_==2&&lastKind_==Timeline::Selection::note)||showsLyricProperties()||showsMarkerProperties()){
        viewport_.setViewPosition(0,0);
        if(auto* tab=tabs_->getTabButton(tabs_->getCurrentTabIndex()))tab->grabKeyboardFocus();
    }
    else if(showsStyleTrackProperties()||showsSegmentTriggerTrackProperties()||showsScriptTrackProperties())
        if(auto* tab=tabs_->getTabButton(tabs_->getCurrentTabIndex()))tab->grabKeyboardFocus();
}
void ProducerProperties::showPChannelPage() {
    if(showsPChannelProperties()&&page_!=pchannelPage){
        page_=pchannelPage;
        tabs_->setCurrentTabIndex(0,juce::dontSendNotification);
        viewport_.setViewPosition(0,0);
        refresh();
    }
}
juce::String ProducerProperties::windowTitle() const {
    if(fileTitle_.isNotEmpty())return fileTitle_;
    if(projectName_.isNotEmpty())return TRANS("%s Project Properties").replaceFirstOccurrenceOf("%s",projectName_);
    if(!document_)return TRANS("Properties");
    if(embeddedContainer_)
        if(const auto* content=dm::embeddedContainer(document_->root()))
            return TRANS("%s Container Properties").replaceFirstOccurrenceOf("%s",juce::String(dm::documentName(*content)));
    if(showsMapChord())return mapChord_->owner==dm::ChordMapChordOwner::node?TRANS("Chord Properties"):TRANS(signpostChordPropertiesTitle);
    if(timeline_&&signpostGroupTab_)return TRANS("Signpost Group Properties");
    if(standaloneWave_)return TRANS("Wave: %s Properties").replaceFirstOccurrenceOf("%s",juce::String(document_->name()));
    if(dlsWaveEditor_)return TRANS("Wave: %s Properties").replaceFirstOccurrenceOf("%s",
        juce::String(document_->name())+" - "+juce::String(dm::sampleName(dm::dlsWaveAt(document_->root(),dlsWave_))));
    if(dlsRegion_)try{
        const auto [instrument,index]=*dlsRegion_;
        const auto view=dm::inspectDls(document_->root());
        const auto found=std::ranges::find_if(view.regions,[&](const auto& r){return r.instrument==instrument&&r.index==index;});
        if(found!=view.regions.end())
            return TRANS("Region: %s Properties").replaceFirstOccurrenceOf("%s",
                juce::String(document_->name())+" - "+juce::String(view.instruments.at(instrument).name)
                +" - "+DlsRegionPanel::dlsNote(found->keyLow)+" to "+DlsRegionPanel::dlsNote(found->keyHigh)
                +" -> "+juce::String(view.waves.at(found->wave).name));
        return TRANS("Region Properties");
    }catch(const std::exception&){return TRANS("Region Properties");}
    if(motifIndex_)return TRANS("Motif: %s Properties").replaceFirstOccurrenceOf("%s",juce::String(document_->name())+" - "+motifPanel_->name());
    if(showsPatternNoteProperties())return patternEditor_?patternEditor_->notePropertiesTitle():TRANS("Pattern Note Properties");
    if(showsPatternTrackProperties())return TRANS("Pattern Track Properties");
    if(bandAddress_&&bandAddress_->segmentEvent()&&bandInstrument_==SIZE_MAX)return TRANS("Band Properties");
    if(bandAddress_)try{
        const auto band=dm::inspectBand(dm::bandAt(document_->root(),*bandAddress_));
        return TRANS(bandInstrument_<band.instruments.size()?"%s: PChannel(s) Properties":"%s Band Properties")
            .replaceFirstOccurrenceOf("%s",juce::String(band.name));
    }catch(const std::exception&){return TRANS("%s Band Properties").replaceFirstOccurrenceOf("%s",juce::String(document_->name()));}
    if(timeline_)switch(lastKind_){
        case Timeline::Selection::band:
        case Timeline::Selection::trackHeader:
            if(const auto header=timeline_->selectedTrackHeader()){
                for(const auto& track:document_->segment().tracks)if(track.index==*header)
                    return TRANS("%s Track Properties").replaceFirstOccurrenceOf("%s",
                        track.classId==dm::meterTrackClass?TRANS("TimeSig"):
                        TRANS(juce::String(track.name)));
            }
            break;
        case Timeline::Selection::meter:return TRANS("Time Signature Properties");
        case Timeline::Selection::tempo:return TRANS("Tempo Properties");
        case Timeline::Selection::note:return TRANS("Sequence Properties");
        case Timeline::Selection::chord:return timeline_->selectedChord()?TRANS("Chord Properties"):TRANS("Chord Track Properties");
        case Timeline::Selection::styleRef:return styleReferenceTab_?TRANS("Style Properties"):TRANS("Style Track Properties");
        case Timeline::Selection::chordMapRef:return TRANS("Chordmap Properties");
        case Timeline::Selection::chordMapHeader:return TRANS("Chordmap Track Properties");
        case Timeline::Selection::patternSwitch:return TRANS("Var Switch Point Properties");
        case Timeline::Selection::signpost:return TRANS("Signpost Track Properties");
        case Timeline::Selection::command:
            return timeline_->selectedCommand()?TRANS("Groove Level Properties"):TRANS("Groove Track Properties");
        case Timeline::Selection::marker:
            return timeline_->selectedMarker()||timeline_->multipleMarkersSelected()?
                TRANS("Marker/Enter Switch Point Properties"):TRANS("Marker Track Properties");
        case Timeline::Selection::lyric:
            return timeline_->selectedLyric()?TRANS("Lyric Properties"):TRANS("Lyric Track Properties");
        case Timeline::Selection::parameter:
            if(showsEchoParameterCurveProperties())return TRANS("%s Properties").replaceFirstOccurrenceOf("%s",parameterCurveName_);
            return showsParameterTrackProperties()?TRANS("Parameter Control Track Properties"):TRANS("Parameter Curve Properties");
        case Timeline::Selection::segmentRef:
            return timeline_->selectedSegmentRef()||timeline_->hasEmptySegmentTriggerProperties()
                ?TRANS("Segment/Motif Trigger Properties"):TRANS("Segment Trigger Track Properties");
        case Timeline::Selection::scriptCall:
            return !scriptTrackTabs_&&timeline_->selectedScriptCall()?TRANS("Script Routine Properties"):TRANS("Script Track Properties");
        case Timeline::Selection::curve:
            if(timeline_->hasPatternCCFocus()&&timeline_->focusedController()==music::Controller{4,1,0})
                return TRANS("1 Mod Wheel Curve Properties");
            if(const auto curve=timeline_->selectedCurve())return TRANS("%s Curve Properties").replaceFirstOccurrenceOf("%s",Timeline::controllerName(curve->curve.controller));
            if(const auto controller=timeline_->focusedController())return TRANS("%s Curve Properties").replaceFirstOccurrenceOf("%s",Timeline::controllerName(*controller));
            return TRANS("Curve Properties");
        default:break;
    }
    return TRANS("%s Properties").replaceFirstOccurrenceOf("%s",
        juce::String(document_->name())+" "+TRANS(juce::String(dm::kindName(document_->kind()))));
}
void ProducerProperties::revealViewportBounds(juce::Rectangle<int> bounds) {
    const auto area=viewport_.getViewArea();
    if(bounds.getY()<area.getY())
        viewport_.setViewPosition(area.getX(),bounds.getY());
    else if(bounds.getBottom()>area.getBottom())
        viewport_.setViewPosition(area.getX(),bounds.getBottom()-area.getHeight());
}
void ProducerProperties::resized(){
    filePanel_->setBounds(getLocalBounds());
    refresh(true);
    if(boundaryPanel_->isShowing()){
        const auto* focused=juce::Component::getCurrentlyFocusedComponent();
        if(focused&&(boundaryPanel_->isParentOf(focused)||cutOffGroup_->isParentOf(focused)||
                     timingGroup_->isParentOf(focused)))
            revealViewportBounds(content_.getLocalArea(focused,focused->getLocalBounds()));
    }
}
void ProducerProperties::paint(juce::Graphics& g) {
    if (tabs_->isVisible()) drawProducerPropertyPage(g, *tabs_, getHeight() - 4);
    else if (page_==2&&notePanel_->isVisible()) g.fillAll(segmentPageColour);
}
std::size_t ProducerProperties::propertyTrack() const {
    if(!timeline_)return SIZE_MAX;
    if(const auto header=timeline_->selectedTrackHeader())return *header;
    if(const auto* chord=timeline_->selectedChordTrack())return chord->index;
    if(const auto* sign=timeline_->selectedSignpostTrack())return sign->index;
    if(const auto* command=timeline_->selectedCommandTrack())return command->index;
    if(const auto* marker=timeline_->selectedMarkerTrack())return marker->index;
    if(const auto* lyric=timeline_->selectedLyricTrack())return lyric->index;
    if(const auto* mute=timeline_->selectedMuteTrack())return mute->index;
    if(const auto* parameter=timeline_->selectedParamTrack())return parameter->index;
    if(const auto* reference=timeline_->selectedSegmentRefTrack())return reference->index;
    if(const auto* script=timeline_->selectedScriptTrack())return script->index;
    if(const auto track=timeline_->selectedStyleTrack())return *track;
    if(const auto ref=timeline_->selectedTempo())return ref->track;
    if(const auto ref=timeline_->selectedMeter())return ref->track;
    if(const auto track=timeline_->selectedTimingTrack())return *track;
    if(const auto part=timeline_->selectedWavePart())return part->track;
    return timeline_->activeTrack();
}
void ProducerProperties::refresh(bool preserveFocusedText) {
    const bool patternTrack=showsPatternTrackProperties();
    patternTrackPanel_->setVisible(patternTrack);
    const auto* groove=showsGrooveLevelProperties()?timeline_->selectedCommand():nullptr;
    const auto* lyric=showsLyricProperties()?timeline_->selectedLyric():nullptr;
    if(!groove)groovePanel_->dismissList();
    groovePanel_->setVisible(groove!=nullptr);
    lyricPanel_->setVisible(lyric!=nullptr);
    const bool showingFile=fileTitle_.isNotEmpty();
    const bool script=document_&&document_->kind()==dm::Kind::script;
    const auto* embeddedContainer=document_&&embeddedContainer_?dm::embeddedContainer(document_->root()):nullptr;
    const bool showScriptLanguage=script&&!embeddedContainer&&page_!=objectInfoPage&&!showingFile;
    if(!showScriptLanguage)scriptLanguage_.dismissList();
    scriptLanguageLabel_.setVisible(showScriptLanguage);
    scriptLanguage_.setVisible(showScriptLanguage);
    filePanel_->setVisible(showingFile);
    viewport_.setVisible(!showingFile&&!dlsRegion_&&!showsWaveProperties());
    const bool waveBound=document_&&(standaloneWave_||(dlsWaveEditor_&&dlsWaveEditor_->openedPoolWave()==dlsWave_));
    dlsWavePanel_->setVisible(waveBound&&page_==dlsWavePage);
    dlsWaveInfoPanel_->setVisible(waveBound&&page_==dlsWaveInfoPage);
    dlsWaveCompressionPanel_->setVisible(waveBound&&page_==dlsWaveCompressionPage);
    if(!dlsRegion_)dlsRegionPanel_->setVisible(false);
    if(showingFile){tabs_->setVisible(false);boundaryPanel_->dismissPopup();return;}
    if(showsWaveProperties()&&document_){
        tabs_->setVisible(true);
        tabs_->setBounds(7,4,std::max(0,getWidth()-14),23);
        const auto area=getLocalBounds().withTrimmedTop(29).withTrimmedBottom(4).reduced(10,1);
        if(waveBound){
            const auto& wave=standaloneWave_?document_->root():dm::dlsWaveAt(document_->root(),dlsWave_);
            dm::PcmInfo pcm;
            try{pcm=dm::inspectPcm(wave);}
            catch(const std::exception&){
                dlsWavePanel_->setVisible(false);
                dlsWaveInfoPanel_->setVisible(false);
                dlsWaveCompressionPanel_->setVisible(false);
                return;
            }
            if(page_==dlsWaveInfoPage){
                dlsWaveInfoPanel_->setBounds(area);
                dlsWaveInfoPanel_->guid.setEnabled(!standaloneWave_);
                dlsWaveInfoPanel_->update(wave,pcm,preserveFocusedText);
            }else if(page_==dlsWaveCompressionPage){
                dlsWaveCompressionPanel_->setBounds(area);
                try{dlsWaveCompressionPanel_->update(pcm,dm::waveStreaming(wave),standaloneWave_,standaloneWave_&&waveEditor_,preserveFocusedText);}
                catch(const std::exception&){dlsWaveCompressionPanel_->update(pcm,{},standaloneWave_,false,false);}
            }else{
                dlsWavePanel_->setBounds(area);
                dlsWavePanel_->setWaveEditor(waveEditor_.getComponent());
                dlsWavePanel_->update(dm::waveParameters(wave),pcm.frames,preserveFocusedText,standaloneWave_,!standaloneWave_||waveEditor_!=nullptr);
                dlsWavePanel_->updateOptions(standaloneWave_,dm::dlsSamplePlayback(wave,pcm.frames).options);
                dlsWavePanel_->updateSelection(standaloneWave_,waveEditor_.getComponent(),preserveFocusedText);
            }
        }
        return;
    }
    if(dlsRegion_&&document_){
        tabs_->setVisible(true);
        tabs_->setBounds(7,4,std::max(0,getWidth()-14),23);
        dlsRegionPanel_->setBounds(getLocalBounds().withTrimmedTop(29).withTrimmedBottom(4).reduced(10,1));
        try{
            const auto [instrument,index]=*dlsRegion_;
            const auto view=dm::inspectDls(document_->root());
            const auto found=std::ranges::find_if(view.regions,[&](const auto& r){return r.instrument==instrument&&r.index==index;});
            if(found!=view.regions.end()){
                const auto& region=dm::dlsRegionAt(document_->root(),instrument,index);
                const auto& wave=dm::dlsWaveAt(document_->root(),found->wave);
                const auto frames=view.waves.at(found->wave).mono.size();
                const auto wavePlayback=dm::dlsSamplePlayback(wave,frames);
                const bool hasSample=region.find("wsmp")!=nullptr;
                const auto playback=hasSample?dm::dlsSamplePlayback(region,frames):wavePlayback;
                const auto state=dm::dlsPlaybackOverride(region).value_or(hasSample&&playback!=wavePlayback
                    ?dm::DlsPlaybackOverride::region:dm::DlsPlaybackOverride::inherited);
                dlsRegionPanel_->update(dm::dlsWaveLink(region),*found,dm::waveParameters(wave),hasSample,
                    state==dm::DlsPlaybackOverride::region?playback:wavePlayback,wavePlayback,
                    state!=dm::DlsPlaybackOverride::inherited,frames,page_==dlsSamplePage,preserveFocusedText);
                dlsRegionPanel_->setVisible(true);
                return;
            }
        }catch(const std::exception&){}
        dlsRegionPanel_->setVisible(false);
        return;
    }
    updating_=true;std::size_t count=0;
    int rowY=52;
    bool showChordKeys=false,showChordInversion=false,showTrackProperties=false,showTrackScale=false;
    bool showInfo=false,showSegment=false,showMeterChange=false,showLoop=false;
    bool showBoundaryRadios = false,showNotePanel=false,showCurvePanel=false;
    bool showSwitchPoint=false;
    bool showParameterObject=false,showParameterCurve=false;
    bool showChordMap=false,showStyleReference=false,showSignpostGroup=false;
    bool showSequencePart=false,showBandPanel=false,showPChannelPanel=false,showStyleSeed=false,showSingleTrackGroup=false;
    flipParamVertical_.setVisible(false);flipParamHorizontal_.setVisible(false);
    editTimedEvent_.setVisible(false);
    containerFiles_.setVisible(false);
    scriptLoadAll_.setVisible(false);scriptDownloadAll_.setVisible(false);
    const bool segment=document_&&document_->kind()==dm::Kind::segment;
    const bool bandEvent=segment&&bandAddress_&&bandAddress_->segmentEvent()&&bandInstrument_==SIZE_MAX;
    const bool container=document_&&document_->kind()==dm::Kind::container;
    const bool toolGraph=document_&&document_->kind()==dm::Kind::toolGraph;
    const bool mapChord=showsMapChord();
    const bool signpostChord=mapChord&&mapChord_->owner==dm::ChordMapChordOwner::signpost;
    tabs_->setVisible((segment&&(!bandAddress_||bandEvent))||showsPChannelProperties()||
        showsPatternNoteProperties()||motifIndex_.has_value()||container||toolGraph||script||mapChord);
    const bool hasTabs = tabs_->isVisible();
    tabs_->setBounds(7, 9, std::max(0, getWidth() - 14), 23);
    const bool arrowNavigation = hasTabs && tabs_->usesArrowNavigation();
    viewport_.setWantsKeyboardFocus(!arrowNavigation);
    const int bodyTop = hasTabs ? tabs_->getBottom() : 3;
    const int bodyInset = motifIndex_||patternTrack ? 7 : arrowNavigation ? 11 : hasTabs ? 8 : 3;
    const bool trackPropertiesPage=usesTrackPropertiesPanel();
    const bool compactEventPage=groove||lyric||showsMarkerProperties()||showsSequencePropertiesAfterTriggerDrag();
    const bool parameterTrackObject=showsParameterTrackProperties()&&page_==paramObjectPage;
    const bool parameterTrackFlags=showsParameterTrackProperties()&&page_==trackFlagsPage;
    const bool echoParameterCurve=showsEchoParameterCurveProperties();
    const int bodyBottom=motifIndex_||patternTrack||chordEventTabs_||trackPropertiesPage||mapChord||compactEventPage||
        parameterTrackObject||echoParameterCurve?2:
        arrowNavigation&&(page_==1||page_==patternSwitchPage)?4:bodyInset;
    viewport_.setScrollBarsShown(!trackPropertiesPage&&!compactEventPage&&!echoParameterCurve,false,
        (trackPropertiesPage&&!parameterTrackFlags)||compactEventPage||echoParameterCurve);
    const int viewportBottom = hasTabs ? std::max(bodyBottom, 5) : bodyBottom;
    viewport_.setBounds(bodyInset,bodyTop,std::max(0,getWidth()-2*bodyInset),std::max(1,getHeight()-bodyTop-viewportBottom));
    const auto width=std::max(80,viewport_.getWidth()-18);
    const auto add=[&](const std::string& id,const juce::String& title,const juce::String& value,Choices options=Choices{},bool enabled=true) {
        auto& row=*rows_.at(count++);row.configure(id,title,value,std::move(options),enabled,preserveFocusedText);
        const bool timing=row.timingField(),marker=row.markerField();
        const int inset=timing?35:marker?30:1;
        row.setBounds(inset,rowY,width-inset+1,timing||marker?16:46);
        row.setVisible(true);
        rowY+=timing?21:marker?22:50;
        if(id.starts_with("note.")&&timeline_&&timeline_->selectedCount()>1&&value.isEmpty())row.text.setTextToShowWhenEmpty("Multiple",juce::Colours::grey);
    };
    const auto editTimedEvent=[&](const char* title){
        editTimedEvent_.setButtonText(title);
        editTimedEvent_.setBounds(4,rowY,std::min(230,width-8),26);
        editTimedEvent_.setVisible(true);
        rowY+=33;
    };
    juce::String notice;
    const auto layoutDocumentInfo=[&]{
        showInfo=true;
        rowY=6;
        const auto info=[&](const char* key,const char* label,int height){
            add(std::string("info.")+key,label,juce::String::fromUTF8(dm::documentInfo(document_->root(),key).c_str()));
            rows_[count-1]->setBounds(1,rowY-50,width,height);
            rows_[count-1]->resized();
            rowY+=height+6-50;
        };
        info("USBJ","Subject",24);
        info("UART","Author",24);
        info("UCOP","Copyright",24);
        dm::DocumentVersion version{};
        bool valid=true;
        try{
            version=segment?dm::segmentVersion(document_->root()):
                dm::documentVersion(document_->root()).value_or(
                    toolGraph?dm::initialToolGraphVersion:dm::initialContainerVersion);
        }catch(const std::exception&){valid=false;}
        const auto versionY=rowY;
        const bool editableGuid=segment||toolGraph;
        const bool fitGuid=editableGuid&&width>=344;
        const auto cellWidth=std::clamp((width-76-(fitGuid?108:0))/4,36,48);
        versionLabel_.setBounds(1,versionY,74,24);
        for(std::size_t i=0;i<version.size();++i){
            auto& row=*rows_[count++];
            const auto number=juce::String(static_cast<int>(i)+1);
            row.configure("info.version"+number.toStdString(),"Version "+number,valid?juce::String(version[i]):juce::String{},
                {},valid,preserveFocusedText);
            row.setBounds(77+static_cast<int>(i)*cellWidth,versionY,cellWidth-4,24);
            row.resized();
            row.setVisible(true);
        }
        if(editableGuid)editGuid_.setBounds(fitGuid?width-101:77,fitGuid?versionY:versionY+30,102,24);
        rowY+=editableGuid&&!fitGuid?60:30;
        if(!editableGuid){
            const auto id=dm::objectIdentity(document_->root());
            add("object.id","GUID",id?guidText(*id):juce::String{}, {},false);
        }
        info("UCMT","Information",92);
        if(!editableGuid)add("object.file","File",document_->path().empty()?"Unsaved":document_->path().string(),{},false);
        if(!valid){
            notice="The stored Version fields are malformed.";
            rowY+=48;
        }
    };
    const auto displayChord=[&](const dm::ChordEvent& chord,std::size_t owner){
        const auto selected=music::subChordForLevel(chord.harmony,chordLevel_);
        const auto mask=std::uint32_t{1}<<chordLevel_;
        const auto& subs=chord.harmony.subChords;
        const auto used=std::count_if(subs.begin(),subs.end(),[&](const auto& sub){return (sub.levels&mask)!=0;});
        const auto sub=selected?subs[*selected]:music::SubChord{};
        if(used>1)notice="Multiple SubChords claim this Level.";
        const Choices levels{{"1","Level 1"},{"2","Level 2"},{"3","Level 3"},{"4","Level 4"}};
        const auto spelling=HarmonyKeyboard::pitchName(sub.root,flats_)
            .replaceCharacter(0x266f,'#').replaceCharacter(0x266d,'b');
        const auto rootText=selected&&sub.root<=23?juce::String(sub.root/12+1)+spelling:juce::String::fromUTF8("—");
        if(page_==chordInversionPage){
            rowY=137;
            showChordInversion=true;
            notice.clear();
            chordInversionPanel_->setBounds(0,0,viewport_.getWidth(),rowY);
            chordInversionPanel_->bind(*document_,owner,chord,rootText,flats_,bool(auditionChord));
            return;
        }
        rowY=5;
        auto& name=*rows_.at(count++);
        name.configure("chord.name","Chord Name",chord.name,{},true,preserveFocusedText);
        name.setBounds(88,rowY,132,19);
        name.setVisible(true);
        showChordKeys=true;
        if(signpostChord){
            if(signpostRoot_->getText()!=rootText){
                signpostRoot_->setTitle("Chord Root "+rootText);
                signpostRoot_->setText(rootText,false);
            }
            signpostRoot_->setBounds(24,rowY,27,19);
        }else{
            root_.setText(rootText,juce::dontSendNotification);
            root_.setTitle(TRANS("Chord Root"));
            root_.setBounds(24,rowY,27,19);
        }
        const auto canTranspose=[&](int semitones){
            auto harmony=chord.harmony;
            return mapChord?transposeMapSignpost(harmony,semitones):music::transposeHarmony(harmony,semitones);
        };
        lowerRoot_.setEnabled(canTranspose(-1));
        raiseRoot_.setEnabled(canTranspose(1));
        raiseRoot_.setBounds(51,rowY,15,9);lowerRoot_.setBounds(51,rowY+9,15,9);
        sharps_.setBounds(226,rowY,57,19);flatsChoice_.setBounds(287,rowY,53,19);
        rowY+=23;
        for(unsigned level=0;level<chordRows_.size();++level){
            const auto index=music::subChordForLevel(chord.harmony,level);
            const auto& value=index?subs[*index]:sub;
            auto& row=*chordRows_[level];
            row.label.setFont(juce::FontOptions(11,level==chordLevel_?juce::Font::bold:juce::Font::plain));
            row.chord.showChord(value,index.has_value(),flats_);
            row.scale.showScale({value.scaleRoot,value.scale},music::chordTones(value).value_or(0),index.has_value(),flats_);
            row.setBounds(3,rowY+static_cast<int>(3-level)*27,width-4,26);
        }
        if(mapChord){
            playSignpostChord_.setBounds(337,5,15,15);
            playSignpostChord_.setEnabled(bool(auditionChord)&&selected.has_value());
            rowY+=107;
            return;
        }
        rowY+=111;
        add("chord.time","Position (M:B:T)",position(dm::trackMeter(document_->segment(),owner),chord.time));
        add("chord.silent","Play Mode",chord.harmony.flags&music::silentChord?"1":"0",{{"0","Sound"},{"1","Silent"}});
        add("chord.level","SubChord Level",juce::String(chordLevel_+1),levels);
        add("chord.root","Chord Root (0–23)",juce::String(sub.root),{},used<=1);
        add("chord.tones","Chord Tones (hex)",juce::String::toHexString(sub.chord),{},used<=1);
        add("chord.scaleRoot","Scale Root (0–23)",juce::String(sub.scaleRoot),{},used<=1);
        add("chord.scale","Scale Tones (hex)",juce::String::toHexString(sub.scale),{},used<=1);
        add("chord.inversions","Inversion Points (hex)",juce::String::toHexString(sub.inversions),{},used<=1);
    };
    if(projectName_.isNotEmpty()){
        rowY=3;
        add("project.name","Name",projectName_,{},false);
        add("project.path","Project File",projectPath_.isEmpty()?juce::String("Unsaved"):projectPath_,{},false);
    }
    else if(!document_)notice="Select a document or an event.";
    else if(mapChord){
        if(const auto chord=mapChordEvent())displayChord(*chord,mapChord_->index);
    }
    else if(page_==patternNotePage||page_==patternNoteVariationsPage) {
        const auto selected=selectedPatternNote();
        if(page_==patternNotePage){
            showNotePanel=true;
            rowY=NotePanel::height;
            notePanel_->setBounds(0,0,width,rowY);
            std::vector<dm::NoteRef> notes;
            if(selected){
                const auto& note=selected->note;
                const auto grid=dm::styleGridTime(selected->meter,note.grid);
                notes.push_back({{grid+note.offset,note.duration,0,selected->pitch,note.velocity,grid,note.offset},0,0});
            }
            notePanel_->update(notes,selected?patternNoteMeter(selected->meter):music::MeterMap{},preserveFocusedText,false);
        }else{
            showCurvePanel=true;
            rowY=125;
            curvePanel_->setBounds(0,0,width,rowY);
            const auto pitch=selected?juce::String(NotePanel::pitchNames[selected->pitch%12])+" "+juce::String(selected->pitch/12):
                juce::String{};
            curvePanel_->updateVariations(selected?std::optional(selected->note.variations):std::nullopt,pitch);
        }
    }
    else if(trackPropertiesPage) {
        const auto* chord=chordTrackTabs_?timeline_->selectedChordTrack():nullptr;
        const auto& tracks=document_->segment().tracks;
        const auto index=chord?chord->index:propertyTrack();
        const auto track=std::ranges::find(tracks,index,&dm::TrackInfo::index);
        const auto classId=segmentTriggerTrackTabs_?dm::segmentTriggerClass:scriptTrackTabs_?dm::scriptTrackClass:
            parameterTrackFlags?dm::paramTrackClass:signpostTrackTabs_?dm::signpostTrackClass:
            chordTrackTabs_?dm::chordTrackClass:markerTrackTabs_?dm::markerTrackClass:dm::chordMapTrackClass;
        if(track!=tracks.end()&&(track->classId==classId||
            (timingTrackTabs_&&page_==trackFlagsPage&&hasTimingTrackFlags(track->classId))))try {
            const auto flags=dm::trackFlags(document_->root(),track->index);
            rowY=page_==trackFlagsPage?148:138;
            trackPropertiesPanel_->setBounds(0,0,viewport_.getWidth(),rowY);
            const auto key=chord?std::optional(chord->key):std::nullopt;
            trackPropertiesPanel_->show(page_,*document_,*track,flags,key,preserveFocusedText);
            showTrackProperties=true;
            if(page_==chordKeyPage&&chord){
                rowY+=5;
                add("chord.keyRoot","Key Root (0–23)",juce::String(chord->key.root));
                add("chord.keyScale","Key Scale (hex)",juce::String::toHexString(chord->key.scale));
                showTrackScale=true;
                trackScale_.showScale(chord->key,0,true,false);
                trackScale_.setBounds(4,rowY,width-8,44);rowY+=50;
            }
        }catch(const std::exception& e){notice=e.what();}
    }
    else if(patternTrack){
        const auto [trackIndex,reference]=*patternTrackPart_;
        const auto& tracks=document_->segment().tracks;
        const auto track=std::ranges::find(tracks,trackIndex,&dm::TrackInfo::index);
        juce::String detail;
        std::optional<dm::StylePattern> selectedPattern;
        std::optional<PatternTrackPanel::PartState> selectedPart;
        if(page_==patternTrackPatternPage||page_==patternTrackPartPage)try{
            const auto style=dm::inspectStyle(dm::patternTrackAt(document_->root(),trackIndex));
            const auto& pattern=style.patterns.at(0);
            if(page_==patternTrackPatternPage){
                selectedPattern=pattern;
            }else if(reference<pattern.parts.size()){
                const auto& ref=pattern.parts.at(reference);
                const auto& part=style.parts.at(ref.part);
                const auto channel=ref.pchannel.value_or(ref.logicalPart);
                const bool numeric=channel<0xfffffffcu;
                auto channelName=numeric&&timeline_->pchannelName?timeline_->pchannelName(channel):juce::String{};
                if(numeric&&channelName.isEmpty())channelName=juce::String(static_cast<juce::int64>(channel)+1);
                std::bitset<256> locks;
                for(const auto& other:pattern.parts)locks.set(other.variationLock);
                selectedPart=PatternTrackPanel::PartState{ref.name.value_or(part.name),part.meter,part.measures,
                    channel,std::move(channelName),numeric&&bool(timeline_->renamePChannel),ref.variationLock,
                    ref.variationMode,part.playMode,ref.subChordLevel,locks,part.inversion,part.extraBars};
            }else{
                detail=TRANS("Select a Pattern Part.");
            }
        }catch(const std::exception& e){detail=e.what();}
        std::uint32_t flags=0;
        try{flags=dm::trackFlags(document_->root(),trackIndex);}
        catch(const std::exception& e){notice=e.what();}
        rowY=patternTrackPanel_->show(page_,track!=tracks.end()?track->groups:0,flags,detail,
                                     selectedPattern,std::move(selectedPart),preserveFocusedText);
        const auto rail=rowY>viewport_.getHeight()?viewport_.getScrollBarThickness():0;
        patternTrackPanel_->setBounds(0,0,std::max(100,viewport_.getWidth()-rail),rowY);
    }
    else if(motifIndex_){
        const auto style=dm::inspectStyle(document_->root());
        const auto& motif=style.patterns.at(*motifIndex_);
        const auto page=page_-motifPage;
        rowY=MotifPanel::heightForPage(page);
        const auto panelWidth=viewport_.getWidth();
        motifPanel_->setBounds(0,0,panelWidth,rowY);
        motifPanel_->show(motif,page,preserveFocusedText);
    }
    else if(bandEvent){try{
        const auto& segmentView=document_->segment();
        const auto event=std::ranges::find(segmentView.bands,*bandAddress_,&dm::BandEvent::address);
        if(event==segmentView.bands.end())throw std::runtime_error("Band event is no longer available");
        rowY=BandPanel::height;
        bandPanel_->setBounds(1,0,viewport_.getWidth()-3,rowY);
        bandPanel_->update(*event,dm::trackMeter(segmentView,event->address.track),preserveFocusedText);
        showBandPanel=true;
    }catch(const std::exception& e){notice=e.what();}}
    else if(bandAddress_){try{
        const auto band=dm::inspectBand(dm::bandAt(document_->root(),*bandAddress_));
        rowY=3;
        if(bandInstrument_<band.instruments.size()&&page_==pchannelPage){
            rowY=PChannelPanel::height;
            pchannelPanel_->setBounds(0,0,std::max(PChannelPanel::width,viewport_.getWidth()),rowY);
            pchannelPanel_->update(band.instruments[bandInstrument_],preserveFocusedText);
            showPChannelPanel=true;
        }else if(bandInstrument_<band.instruments.size()){
            const auto& i=band.instruments[bandInstrument_];const Choices yesNo{{"0","No"},{"1","Yes"}};
            add("band.program","Program (1-128)",juce::String((i.patch&127)+1));
            add("band.msb","Bank MSB",juce::String((i.patch>>16)&127));add("band.lsb","Bank LSB",juce::String((i.patch>>8)&127));add("band.drums","Percussion",i.patch&0x80000000u?"1":"0",yesNo);
            add("band.keys","DLS Download Keys",music::keyRanges(i.keys));
            add("band.transpose","Transpose (semitones)",juce::String(i.transpose.value_or(0)));
            add("band.bankEnabled","Apply Bank",i.flags&2?"1":"0",yesNo);
        }
        if(!showPChannelPanel){
            add("band.name","Band Name",band.name);
            if(bandAddress_->segmentEvent()){const auto events=dm::inspectBands(document_->root());const auto e=std::find_if(events.begin(),events.end(),[&](const auto& value){return value.address==*bandAddress_;});if(e!=events.end()){add("band.logical","Logical Time (ticks)",juce::String(static_cast<juce::int64>(e->logical)));add("band.physical","Physical Time (ticks)",juce::String(static_cast<juce::int64>(e->physical)));}}
        }
    }catch(const std::exception& e){notice=e.what();}}
    else if(container||toolGraph||script||embeddedContainer){
        rowY=8;
        if(page_==objectInfoPage){
            if(container||toolGraph)layoutDocumentInfo();
            else{
                const auto id=dm::objectIdentity(embeddedContainer?*embeddedContainer:document_->root());
                add("object.id","GUID",id?guidText(*id):juce::String{}, {},false);
                add("object.file","File",document_->path().empty()?"Unsaved":document_->path().string(),{},false);
            }
        }else if(script&&!embeddedContainer){
            const auto settings=dm::inspectScript(document_->root());
            add("script.name","Name",document_->name());
            scriptLanguageLabel_.setBounds(1,rowY,width,20);
            scriptLanguage_.setBounds(1,rowY+20,width,22);
            scriptLanguage_.setText(settings.language,juce::dontSendNotification);
            rowY+=50;
            for(const auto& [button,flag]:{std::pair{&scriptLoadAll_,dm::scriptLoadAll},
                std::pair{&scriptDownloadAll_,dm::scriptDownloadAll}}){
                button->setBounds(4,rowY,width-8,26);
                button->setToggleState((settings.flags&flag)!=0,juce::dontSendNotification);
                button->setVisible(true);
                rowY+=29;
            }
        }else{
            add("object.name","Name",embeddedContainer?dm::documentName(*embeddedContainer):document_->name(),{},!embeddedContainer||segment);
            if(container||embeddedContainer){
                containerFiles_.setBounds(4,rowY,std::min(170,width-8),26);
                containerFiles_.setVisible(true);
                rowY+=32;
            }
        }
    }
    else if(!segment)notice=document_->kind()==dm::Kind::dls?"Use the DLS window to edit Instrument, Region, Sample / Loop, Envelope and PCM.":document_->kind()==dm::Kind::wave?"Use the Wave window for sample / loop, PCM selection, audition and export. Placement belongs to the Segment Wave Track.":document_->kind()==dm::Kind::style?"Use the Style and Pattern windows to edit tempo, meter, Patterns, Motifs and Parts.":document_->kind()==dm::Kind::chordMap?"Use the ChordMap window to edit the palette, graph connections and SignPosts.":"The document is retained. Its property pages are not available yet.";
    else {
        const auto& s=document_->segment();const music::MeterMap map(s.meters);
        if(page_==0) {
            showSegment=true;
            const auto length=dm::SegmentLengthModel(s).initial();
            const auto caption=length.milliseconds?desktop::segmentClockText(*length.milliseconds):
                juce::String(length.measures)+(length.measures==1?" Bar":" Bars");
            const int lengthWidth=std::min(106,width/3);
            lengthLabel_.setBounds(width-lengthWidth-48,6,48,24);
            lengthButton_.setBounds(width-lengthWidth,6,lengthWidth,24);
            lengthButton_.setButtonText(caption);
            lengthButton_.setTitle("Length "+caption);
            rowY=6;
            add("name","Name",juce::String::fromUTF8(document_->name().c_str()));
            rows_[count-1]->setBounds(1,6,width-lengthWidth-55,24);
            const auto panelHeight=StartPanel::heightFor(width);
            startPanel_->setBounds(1,36,width,panelHeight);
            startPanel_->update(displayedSegmentStart(s,dm::segmentPropertyMeter(s)),s.propertyMeterGroup,s.extendPrimaryTimeSignature,
                dm::embeddedAudioPath(document_->root())!=nullptr,dm::enabledEmbeddedAudioPath(document_->root())!=nullptr,
                preserveFocusedText);
            rowY=40+panelHeight;
            if(startError_.isNotEmpty()){notice=startError_;rowY+=38;}
            add("initialTempo","Initial Tempo",juce::String(music::TempoMap(s.tempos).bpmAt(0),2));
        } else if(page_==1) {
            showLoop=true;
            auto& finite=finiteLoopRepeats_[document_];
            const auto saveSerial=document_->saveSerial();
            if(finite.saveSerial!=saveSerial)finite={saveSerial,{}};
            if(s.repeats!=UINT32_MAX)finite.value=s.repeats;
            const int wide=viewport_.getWidth()-4;
            const bool hasError=loopError_.isNotEmpty();
            const int loopWidth=LoopPanel::heightFor(wide,hasError)+3<=viewport_.getHeight()?wide:width;
            rowY=LoopPanel::heightFor(loopWidth,hasError)+3;
            loopPanel_->setBounds(1,3,loopWidth,rowY-3);
            loopPanel_->update(*document_,finite.value,loopError_,preserveFocusedText);
        } else if(page_==2) {
            const auto selected=timeline_?timeline_->selectedNotes():std::vector<dm::NoteRef>{};
            const bool hasNotes=!selected.empty();
            const auto meter=hasNotes?dm::trackMeter(s,selected.front().track):music::MeterMap{};
            showNotePanel=true;
            notePanel_->setBounds(0,0,width,NotePanel::sequenceHeight);
            notePanel_->update(selected,meter,preserveFocusedText,true,showsSequencePropertiesAfterTriggerDrag());
            rowY=NotePanel::sequenceHeight+2;
            const auto mixed=[&](auto value)->juce::String {
                if(!hasNotes)return juce::String::fromUTF8("—");
                const auto first=value(selected.front().note);
                for(const auto& ref:selected)if(value(ref.note)!=first)return {};
                return first;
            };
            juce::StringArray ownership;
            std::array<Tick,4> first{};
            std::array<bool,4> same{true,true,true,true};
            if(hasNotes){
                first=NotePanel::timeValues(meter,selected.front().note.logicalTime,false);
                for(const auto& ref:selected){
                    const auto position=NotePanel::timeValues(meter,ref.note.logicalTime,false);
                    for(std::size_t i=0;i<same.size();++i)same[i]=same[i]&&position[i]==first[i];
                }
            }
            for(std::size_t i=0;i<same.size();++i)
                ownership.add(hasNotes&&same[i]?juce::String(static_cast<juce::int64>(first[i])):juce::String::fromUTF8("—"));
            add("note.logical","Logical Time (Bar:Beat:Grid:Tick)",ownership.joinIntoString(":"),{},hasNotes);
            add("note.duration","Duration (ticks)",
                mixed([](const auto& n){return juce::String(static_cast<juce::int64>(n.duration));}),{},hasNotes);
            add("note.offset","Offset (ticks)",
                mixed([](const auto& n){return juce::String(static_cast<juce::int64>(n.offset));}),{},hasNotes);
            add("note.channel","PChannel",
                mixed([](const auto& n){return juce::String(static_cast<juce::int64>(n.channel)+1);}),{},hasNotes);
        } else if(page_==3) {
            if(lastKind_==Timeline::Selection::tempo&&timeline_) {
                const auto ref=timeline_->selectedTempo();
                const auto p=ref?dm::trackMeter(s,ref->track).position(ref->tempo.time):music::MusicalPosition{};
                const bool showEntry=ref&&tempoEntryText_&&tempoEntryText_->document==document_.get()&&
                    tempoEntryText_->track==ref->track&&tempoEntryText_->index==ref->index&&tempoEntryText_->bpm==ref->tempo.bpm;
                if(!showEntry)tempoEntryText_.reset();
                rowY=8;
                add("tempo.bpm","Tempo",showEntry?tempoEntryText_->text:ref?juce::String(ref->tempo.bpm,2):"None",{},ref.has_value());
                add("tempo.measure","Measure",ref?juce::String(static_cast<juce::int64>(p.measure)):juce::String{}, {},ref.has_value());
                add("tempo.beat","Beat",ref?juce::String(p.beat):juce::String{}, {},ref.has_value());
                add("tempo.tick","Tick",ref?juce::String(static_cast<juce::int64>(p.tick)):juce::String{}, {},ref.has_value());
            } else if(lastKind_==Timeline::Selection::meter&&timeline_) {
                const auto ref=timeline_->selectedMeter();
                rowY=8;
                showMeterChange=true;
                meterLabel_.setBounds(35,rowY,95,18);
                changeMeter_.setBounds(131,rowY,74,18);
                changeMeter_.setEnabled(ref.has_value());
                changeMeter_.setDescription(ref?juce::String(ref->meter.beats)+"/"+juce::String(ref->meter.denominator)
                    +", "+juce::String(ref->meter.grids)+" grids per beat":"No time signature at selection");
                changeMeter_.repaint();
                rowY+=23;
                const auto p=ref?dm::trackMeter(s,ref->track).position(ref->meter.time):music::MusicalPosition{};
                add("meter.measure","Measure",ref?juce::String(static_cast<juce::int64>(p.measure)):juce::String{}, {},ref.has_value());
            } else if(timeline_&&timeline_->selectionKind()==Timeline::Selection::curve) {
                const auto ref=timeline_->selectedCurve();
                showCurvePanel=true;
                rowY=CurvePanel::heightFor(false);
                curvePanel_->setBounds(0,0,width,rowY);
                const auto selected=timeline_->selectedCurves();
                curvePanel_->update(selected,timeline_->curveMeter(),false,preserveFocusedText,patternCurveTabs_);
                if(ref&&selected.size()==1&&!patternCurveTabs_){
                    const auto& c=ref->curve;const bool enabled=ref->supported;
                    add("curve.fromCurrent","Start Value Source",c.flags&2?"1":"0",{{"0","Stored Value"},{"1","From Current"}},enabled);
                    add("curve.channel","PChannel",juce::String(static_cast<juce::int64>(c.channel)+1),{},enabled);
                    add("curve.type","Controller",juce::String(c.controller.type),{{"3","Pitch Bend"},{"4","Control Change"},{"5","Channel Aftertouch"},{"6","Poly Aftertouch"},{"7","RPN"},{"8","NRPN"}},enabled);
                    if(c.controller.type==4)add("curve.number","CC Number",juce::String(c.controller.data),{},enabled);
                    if(c.controller.type>=7)add("curve.parameter","Parameter (MSB:LSB)",juce::String(c.controller.parameter>>8)+":"+juce::String(c.controller.parameter&127),{},enabled);
                }
            } else notice="Select a Tempo, Time Sig or Controller event.";
        } else if(page_==18) {
            const auto selected=timeline_?timeline_->selectedCurves():std::vector<dm::CurveRef>{};
            showCurvePanel=true;
            rowY=CurvePanel::heightFor(true);
            curvePanel_->setBounds(0,0,width,rowY);
            curvePanel_->update(selected,timeline_?timeline_->curveMeter():music::MeterMap{},true,preserveFocusedText,patternCurveTabs_);
        } else if(page_==patternSwitchPage) {
            showSwitchPoint=true;
            rowY=132;
            switchPointPanel_->setBounds(0,0,width,rowY);
            switchPointPanel_->update(timeline_->selectedPatternSwitches());
        } else if(page_==patternCurveVariationsPage) {
            showCurvePanel=true;
            rowY=112;
            curvePanel_->setBounds(0,0,width,rowY);
            curvePanel_->updateVariations(timeline_->selectedPatternCurveVariations());
        } else if(page_==4) {
            layoutDocumentInfo();
        } else if(page_==17) {
            const auto boundary=s.resolution&(dm::segmentBoundaryMask|dm::triggerAlign);
            const bool aligned=(boundary&dm::triggerAlign)!=0;
            const bool editable=!(s.resolution&dm::unsupportedSegmentBoundaryMask)&&dm::validQueueTiming(s.resolution)&&
                std::popcount(boundary&dm::segmentBoundaryMask)<=1;
            showBoundaryRadios = tabs_->usesSegmentStyle();
            if (!editable) notice="This document has an advanced or conflicting boundary setting.";
            else if (showBoundaryRadios) rowY = 0;
            else notice="Used when a launch selects the saved boundary.";
            const auto cutOff = s.resolution & dm::segmentInvalidationMask;
            const auto cutOffChoice = std::find(cutOffFlags.begin(), cutOffFlags.end(), cutOff);
            if (showBoundaryRadios && cutOffChoice == cutOffFlags.end()) {
                notice = "This document has conflicting Cut Off flags.";
                rowY = 52;
            }
            const bool afterPrepare = (s.resolution & dm::triggerAfterPrepare) != 0;
            if (showBoundaryRadios) {
                boundaryPanel_->setBounds(1, rowY, width, BoundarySettingsPanel::height);
                boundaryPanel_->update(juce::String::fromUTF8(document_->name().c_str()), s.resolution, editable);
                rowY += BoundarySettingsPanel::height;
                const auto rightColumn = std::max(8, std::min(width / 2 + 22, width - 136));
                const int cutOffWidth = rightColumn - 7;
                const int timingWidth = width - rightColumn;
                const int cutOffHeight = cutOffGroup_->heightForWidth(cutOffWidth);
                const int timingHeight = timingGroup_->heightForWidth(timingWidth);
                cutOffGroup_->setBounds(1, rowY, cutOffWidth, cutOffHeight);
                timingGroup_->setBounds(rightColumn, rowY, timingWidth, timingHeight);
                cutOffGroup_->showSelection(cutOffChoice == cutOffFlags.end() ? std::nullopt
                    : std::optional(static_cast<int>(cutOffChoice - cutOffFlags.begin())));
                timingGroup_->showSelection(afterPrepare ? 1 : 0);
                rowY += std::max(cutOffHeight, timingHeight) + 4;
            } else {
                Choices modes;
                for (const auto& mode : boundaryModes) modes.emplace_back(juce::String(mode.flags), mode.name);
                add("boundary.mode","Boundary",juce::String(boundary|(s.resolution&dm::unsupportedSegmentBoundaryMask)),
                    std::move(modes),editable);
                add("boundary.marker","Start at Next Play Marker",s.resolution&dm::triggerMarker?"1":"0",
                    {{"0","Off"},{"1","On"}},editable&&!aligned&&!(boundary&dm::triggerQueue));
                if(aligned)
                    add("boundary.validStart","Valid Start",juce::String(s.resolution&dm::validStartMask),
                        {{"0","By Boundary"},{juce::String(dm::triggerValidTick),"Time"},{juce::String(dm::triggerValidGrid),"Grid"},
                         {juce::String(dm::triggerValidBeat),"Beat"},{juce::String(dm::triggerValidBar),"Barline"}},editable);
                add("boundary.prepare","Timing",afterPrepare?"1":"0",{{"0","Quick Response"},{"1","After Prepare Time"}});
                add("boundary.invalidation","Invalidation",juce::String(cutOff),
                    {{juce::String(dm::triggerNoInvalidate),"Don't Cut Off"},
                     {juce::String(dm::triggerInvalidatePrimary),"Don't Cut Off Secondary Segs"},
                     {"0","Cut Off (Regenerate Secondary Segs)"}},cutOffChoice != cutOffFlags.end());
            }
        } else if(page_==5) {
            const auto track=propertyTrack();
            const auto ref=std::find_if(s.tracks.begin(),s.tracks.end(),[&](const auto& t){return t.index==track;});
            if(ref==s.tracks.end())notice="Select a track or Part.";
            else if(showsStyleTrackProperties()||lastKind_==Timeline::Selection::parameter||
                    (sequenceTrackTabs_&&std::has_single_bit(ref->groups))){
                const bool parameter=lastKind_==Timeline::Selection::parameter;
                showSingleTrackGroup=true;
                singleTrackGroup_.setBounds(4,7,viewport_.getWidth()-4,72);
                singleTrackGroupLabel_.setBounds(12,22,70,17);
                singleTrackGroupChoice_.setBounds(parameter?94:83,23,51,17);
                singleTrackGroupChoice_.embedPopupWhenFits=parameter;
                singleTrackGroupChoice_.closeOnSelectionChange=sequenceTrackTabs_;
                if(std::has_single_bit(ref->groups))
                    singleTrackGroupChoice_.setSelectedId(1+std::countr_zero(ref->groups),juce::dontSendNotification);
                else singleTrackGroupChoice_.setText(ref->groups?groups(ref->groups):juce::String("None"),juce::dontSendNotification);
                singleTrackGroupHint_.setText(parameter?
                    "(Parameter Control Tracks can belong to only a\nsingle Track Group at any given time.)":
                    sequenceTrackTabs_?"(Only one Track Group can be assigned at a time.)":
                    "(Style Tracks can belong to only a single Track Group at any given time.)",juce::dontSendNotification);
                singleTrackGroupHint_.setBounds(12,parameter?46:43,viewport_.getWidth()-24,parameter?25:16);
                rowY=80;
            }else {
                notice=juce::String(ref->name)+" track";
                add("groups","Track Groups (1-32)",groups(ref->groups),{},ref->classId!=dm::scriptTrackClass);
            }
        } else if(page_==6) {
            const auto wave=timeline_?timeline_->selectedWave():std::nullopt;
            notice=wave?"Drag to move or resize. Double-click for source, loop and mix settings.":"Paste at the cursor in this Part, or double-click the lane to open it.";
            if(timeline_&&timeline_->selectedWaveCount()>1)
                notice=juce::String(timeline_->selectedWaveCount())+" Wave events selected. Drag to move them together.";
            if(wave){
                add("wave.time",wave->clockTime?"Start (100 ns)":"Start (ticks)",juce::String(wave->placement.time));
                add("wave.duration",wave->clockTime?"Duration (100 ns)":"Duration (ticks)",juce::String(wave->placement.duration));
                add("wave.offset","Source offset (100 ns)",juce::String(wave->placement.offset),{},false);
                add("wave.channel","PChannel",juce::String(static_cast<juce::int64>(wave->pchannel)+1),{},false);
            }
        } else if(page_==7||page_==chordInversionPage) {
            const auto* track=timeline_?timeline_->selectedChordTrack():nullptr;
            const auto* chord=timeline_?timeline_->selectedChord():nullptr;
            if(track&&chord)displayChord(*chord,track->index);
            else notice="Double-click a beat to insert a Chord. The Track tab holds the key and groups.";
        } else if(page_==8) {
            const auto flags=timeline_?timeline_->signpostPropertiesFlags():std::nullopt;
            showSignpostGroup=true;
            if(flags){
                const auto group=*flags&~dm::signpostCadence;
                signpostGroup_.setSelectedId(static_cast<int>(group),juce::dontSendNotification);
            }else{
                signpostGroup_.dismissList();
                signpostGroup_.setText("None",juce::dontSendNotification);
            }
            signpostGroup_.setEnabled(flags.has_value());
            signpostCadence_.setEnabled(flags.has_value());
            signpostCadence_.setToggleState(flags&&(*flags&dm::signpostCadence)!=0,juce::dontSendNotification);
            signpostGroup_.setBounds(50,32,70,18);
            signpostCadence_.setBounds(162,31,198,20);
        } else if(page_==groovePage) {
            const auto* track=timeline_?timeline_->selectedCommandTrack():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(!groove)notice=TRANS("Choose an empty measure in Grooves to insert a Command.");
            else {
                groovePanel_->setBounds(0,0,viewport_.getWidth(),GroovePanel::height);
                groovePanel_->update(*groove,preserveFocusedText);
                rowY=GroovePanel::height+8;
                add("command.time","Position (M:B:T)",position(dm::trackMeter(s,track->index),groove->time));
            }
        } else if(page_==10) {
            const auto* track=timeline_?timeline_->selectedMarkerTrack():nullptr;
            const auto* event=timeline_?timeline_->selectedMarker():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(timeline_&&timeline_->multipleMarkersSelected()){
                rowY=8;
                add("marker.kind","Type","Multiple Markers Selected",{},false);
                rowY=40;
                add("marker.measure","Measure","0",{},false);
                add("marker.beat","Beat","0",{},false);
                add("marker.grid","Grid","0",{},false);
                add("marker.tick","Tick","0",{},false);
            }
            else if(!event)notice="Double-click the Play Marker or Enter lane to place a Marker.";
            else {
                rowY=8;
                const auto pos=dm::trackMeter(s,track->index).gridPosition(event->time);
                add("marker.kind","Type",event->kind==dm::MarkerKind::play?"Marker":"Enter Switch Point",{},false);
                rowY=40;
                add("marker.measure","Measure",juce::String(static_cast<juce::int64>(pos.measure)));
                add("marker.beat","Beat",juce::String(pos.beat));
                add("marker.grid","Grid",juce::String(pos.grid));
                add("marker.tick","Tick",juce::String(static_cast<juce::int64>(pos.tick)));
            }
        } else if(page_==lyricPage) {
            const auto* track=timeline_?timeline_->selectedLyricTrack():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(!lyric)notice="Double-click the Lyric strip to add text.";
            else {
                rowY=lyricPanel_->update(*lyric,dm::trackMeter(s,track->index),preserveFocusedText);
                lyricPanel_->setBounds(0,0,viewport_.getWidth(),rowY);
            }
        } else if(page_==12) {
            const auto* track=timeline_?timeline_->selectedMuteTrack():nullptr;
            const auto* event=timeline_?timeline_->selectedMute():nullptr;
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(track){
                notice="Click to mute a beat. Option-click to select its event. Enter a PChannel, Mute, or Original as the destination.";
                add("mute.show","Show PChannel",juce::String(timeline_->selectedMuteChannel()+1));
                if(event){
                    add("mute.time","Position (M:B:T)",position(dm::trackMeter(s,track->index),event->time));
                    add("mute.channel","Source PChannel",juce::String(event->channel+1));
                    add("mute.target","Destination",event->target==music::mutedChannel?juce::String("Mute"):
                        event->target==event->channel?juce::String("Original"):juce::String(event->target+1));
                }
            }
        } else if(page_==13||page_==paramObjectPage) {
            const auto* track=timeline_?timeline_->selectedParamTrack():nullptr;
            const auto* object=timeline_?timeline_->selectedParamObject():nullptr;
            const auto* lane=timeline_?timeline_->selectedParamLane():nullptr;
            const auto* curve=timeline_?timeline_->displayedParameterCurve():nullptr;
            const auto group=timeline_?timeline_->selectedParamCurveGroup():std::vector<music::ParameterCurve>{};
            if(track&&!track->issue.empty())notice=juce::String(track->issue);
            else if(track){
                const bool velocity=object&&lane&&dm::velocityParameter(object->target,*lane);
                if(!object)notice="Right-click the strip and choose Add New Parameter.";
                else if(!velocity)notice="This target is saved. Playback supports the built-in Velocity Tool.";
                else if(!curve&&page_==13)notice="Right-click the strip and choose Draw Curve.";
                else if(curve&&!dm::velocityCurve(*curve))notice="The stored curve is outside the Velocity Tool's playback range.";
                if(echoParameterCurve&&timeline_->selectedEchoParameterName().isNotEmpty()){
                    try {
                        std::optional<music::TempoMap> clock;
                        if(dm::trackFlags(document_->root(),track->index)&dm::trackClockTime)clock.emplace(s.tempos);
                        parameterCurvePanel_->update(dm::trackMeter(s,track->index),curve,group,
                            timeline_->canEditSelectedEchoParamCurveGroup(),preserveFocusedText,
                            clock?&*clock:nullptr,document_,clock&&timeline_->isVertical()&&
                                object&&object->target.timeFormat==dm::paramTimeReference);
                        showParameterCurve=true;
                        notice.clear();
                        rowY=ParameterCurvePanel::height;
                        parameterCurvePanel_->setBounds(0,0,viewport_.getWidth(),rowY);
                    }catch(const std::exception& e){notice=e.what();}
                }else if(curve&&page_==13){
                    const auto meter=dm::trackMeter(s,track->index);
                    const bool musical=object->target.timeFormat==dm::paramTimeMusic;
                    add("param.start",musical?"Start Time (M:B:G:T)":"Start Time (100 ns)",
                        musical?gridPosition(meter,curve->start):juce::String(curve->start),{},musical);
                    add("param.end",musical?"End Time (M:B:G:T)":"End Time (100 ns)",
                        musical?gridPosition(meter,curve->end):juce::String(curve->end),{},musical);
                    add("param.duration",musical?"Duration (ticks)":"Duration (100 ns)",juce::String(curve->end-curve->start),{},musical);
                    add("param.from","Start Value",juce::String(curve->from,5));
                    add("param.to","End Value",juce::String(curve->to,5));
                    add("param.shape","Type",juce::String(static_cast<unsigned>(curve->shape)),
                        {{"1","Instant"},{"2","Linear"},{"4","Exponential"},{"8","Logarithmic"},{"16","Sine"}});
                    add("param.flags","Start Mode",juce::String(curve->flags),{{"0","Stored Value"},{"1","Start From Current"},{"2","Neutral Value"}});
                    flipParamVertical_.setBounds(4,rowY,113,24);flipParamHorizontal_.setBounds(121,rowY,113,24);rowY+=28;
                    flipParamVertical_.setVisible(velocity);flipParamHorizontal_.setVisible(velocity);
                    flipParamVertical_.setEnabled(dm::velocityCurve(*curve)&&!curve->flags);
                    flipParamHorizontal_.setEnabled(dm::velocityCurve(*curve)&&!curve->flags&&canReverseParameterTime(curve->shape));
                }
                if(object&&page_==paramObjectPage){
                    const auto& target=object->target;
                    const auto channel=target.channel==dm::paramAllChannels?juce::String("All"):juce::String(static_cast<juce::int64>(target.channel)+1);
                    juce::String effectName;
                    const bool trackDmo=parameterTrackObject&&target.stage==dm::paramBufferDmo;
                    const bool echo=target.objectClass==dm::echoEffectClass;
                    if(trackDmo&&echo)try{
                        if(const auto* embedded=dm::enabledEmbeddedAudioPath(document_->root())){
                            const auto path=dm::inspectAudioPath(*embedded);
                            if(const auto* effect=dm::parameterBufferEffect(path,target)){
                                effectName=juce::String(effect->name);
                                if(effectName.isEmpty()&&target.objectClass==dm::echoEffectClass)effectName="Echo";
                            }
                        }
                    }catch(const std::runtime_error&){}
                    const bool waves=target.objectClass==dm::wavesReverbClass;
                    if(trackDmo&&(echo||waves)){
                        showParameterObject=true;
                        notice.clear();
                        rowY=viewport_.getHeight();
                        parameterObjectPanel_->setBounds(10,16,viewport_.getWidth()-16,rowY-16);
                        parameterObjectPanel_->update(waves?juce::String("WavesReverb"):effectName,echo&&effectName.isNotEmpty()?channel:juce::String{});
                    }else{
                        const auto name=target.objectClass==dm::velocityToolClass?juce::String("Velocity Tool"):
                            "Class "+juce::String::toHexString(target.objectClass.data(),static_cast<int>(target.objectClass.size()),0);
                        add("param.target","Object",name,{},false);
                        add("param.channels","PChannels",channel,{},false);
                        add("param.address","Stage / Buffer / Object Index","0x"+juce::String::toHexString(target.stage)+" / "+juce::String(target.buffer)+" / "+juce::String(target.index),{},false);
                        add("param.clock","Time Format",target.timeFormat==dm::paramTimeMusic?"Music":target.timeFormat==dm::paramTimeReference?"Reference":"Unknown",{},false);
                    }
                }
                if(page_==paramObjectPage&&!showParameterObject)
                    add("param.add","Add Velocity Target (PChannel)",juce::String(static_cast<juce::int64>(timeline_->newNoteChannel())+1));
            }
        } else if(page_==14) {
            const auto* track=timeline_?timeline_->selectedSegmentRefTrack():nullptr;
            const auto* event=timeline_?timeline_->selectedSegmentRef():nullptr;
            if(track&&!track->issue.empty())notice=track->issue;
            else if(event&&!event->issue.empty())notice=event->issue;
            else if(!event)notice="Double-click to assign another Segment or a Style Motif.";
            else {
                const bool secondary=event->playFlags&dm::triggerSecondary,control=event->playFlags&dm::triggerControl;
                notice=control?"Control Secondary can set shared Tempo, Chord, Command, and Mute.":secondary?"Secondary plays alongside the current Primary.":"Primary replaces the playing Segment.";
                if((event->playFlags&~dm::supportedTriggerPlayFlags)||(event->itemFlags&~dm::triggerMotif)||(control&&!secondary)||
                    !dm::validQueueTiming(event->playFlags))notice="Unsupported launch flags are saved for later playback support.";
                else if(event->playFlags&dm::triggerQueue)notice=secondary?"Secondary Queue needs a preceding playback instance.":"Primary Queue waits for the preceding Primary to finish.";
                const auto meter=dm::trackMeter(s,track->index);
                editTimedEvent("Segment and Boundary...");
                add("ref.time","Start Time (Bar:Beat:Tick)",position(meter,event->time));
                add("ref.logical","Belongs To (M:B:T)",position(meter,event->logical));
                const auto name=event->reference?event->reference->name:std::string("Unassigned");
                add("ref.target","Target",juce::String::fromUTF8(name.c_str()),{},false);
                if(event->itemFlags&dm::triggerMotif)add("ref.motif","Motif",juce::String::fromUTF8(event->motif.c_str()),{},false);
                if(event->reference)add("ref.file","Filename",juce::String::fromUTF8(event->reference->filename.c_str()),{},false);
                add("ref.playFlags","Play Flags (hex)",juce::String::toHexString(event->playFlags));
                add("ref.itemFlags","Item Flags (hex)",juce::String::toHexString(event->itemFlags),{},false);
            }
        } else if(page_==16) {
            const auto* track=timeline_?timeline_->selectedScriptTrack():nullptr;
            const auto* event=timeline_?timeline_->selectedScriptCall():nullptr;
            if(track&&!track->issue.empty())notice=track->issue;
            else if(event&&!event->issue.empty())notice=event->issue;
            else if(!event)notice="Right-click the Script strip and choose Insert.";
            else {
                if(track->referenceTime)notice="This track uses reference time. Music-time tracks can call routines during playback.";
                const auto meter=dm::trackMeter(s,track->index);
                if(!track->referenceTime)editTimedEvent("Choose Script and Routine...");
                add("script.time",track->referenceTime?"Start Time (100 ns)":"Start Time (Measure:Beat:Tick)",
                    track->referenceTime?juce::String(event->time):position(meter,event->time),{},!track->referenceTime);
                add("script.logical",track->referenceTime?"Belongs To (100 ns)":"Belongs To (M:B:T)",
                    track->referenceTime?juce::String(event->logical):position(meter,event->logical),{},!track->referenceTime);
                const auto name=event->reference?(event->reference->name.empty()?event->reference->filename:event->reference->name):"<None>";
                add("script.source","Script",juce::String(name),{},false);
                add("script.routine","Routine",event->routine.empty()?juce::String("<None>"):juce::String(event->routine),{},false);
                add("script.timing","Timing",juce::String(event->timing),
                    {{"1","Quick response"},{"2","Before Time Stamp"},{"4","At Time Stamp"}},!track->referenceTime);
            }
        } else if(page_==chordMapPage) {
            if(const auto* ref=timeline_->selectedChordMapRef()){
                showChordMap=true;
                const auto& source=ref->source;
                auto choices=chordMapSources?chordMapSources(*document_):std::vector<ChordMapChoice>{};
                if(choices!=chordMapChoices_){
                    chordMapSource_.dismissList();
                    chordMapSource_.clear(juce::dontSendNotification);
                    chordMapChoices_=std::move(choices);
                    for(std::size_t i=0;i<chordMapChoices_.size();++i)
                        chordMapSource_.addItem(chordMapChoices_[i].second,static_cast<int>(i)+1);
                }
                int selected=0;
                for(std::size_t i=0;i<chordMapChoices_.size();++i){
                    const auto& candidate=chordMapChoices_[i].first;
                    if(source.identity?source.identity==candidate.identity:
                        source.assigned()&&source.filename==candidate.filename)selected=static_cast<int>(i)+1;
                }
                if(selected)chordMapSource_.setSelectedId(selected,juce::dontSendNotification);
                else chordMapSource_.setText(source.assigned()?juce::String(source.name.empty()?source.filename:source.name)
                    :juce::String{},juce::dontSendNotification);
                chordMapLabel_.setBounds(36,9,65,16);
                chordMapSource_.setBounds(106,8,222,18);
                rowY=44;
            }else notice="Insert a Chordmap reference in the first measure.";
        } else if(page_==sequencePartPage) {
            if(const auto part=selectedSequencePart()){
                showSequencePart=true;
                partName_.setText(juce::String(part->name),false);
                partName_.setCaretPosition(0);
                partChannel_.setText(juce::String(static_cast<juce::int64>(part->channel)+1),false);
                partNameLabel_.setBounds(12,20,50,16);
                partName_.setBounds(62,20,std::max(107,width-62),16);
                partChannelLabel_.setBounds(12,45,50,16);
                partChannel_.setBounds(62,45,52,16);
                extraBarsGroup_.setBounds(8,73,191,58);
                pickupBars_.setBounds(16,88,111,16);
                extensionBars_.setBounds(16,108,111,16);
                pickupBars_.setText(juce::String(part->pickupBars)+(part->pickupBars==1?" Pickup Bar":" Pickup Bars"),juce::dontSendNotification);
                extensionBars_.setText(juce::String(part->extensionBars)+(part->extensionBars==1?" Extension Bar":" Extension Bars"),juce::dontSendNotification);
                changeExtraBars_.setBounds(134,92,50,21);
                rowY=136;
            }
        } else if(page_==trackFlagsPage) {
            const auto track=propertyTrack();
            const bool style=lastKind_==Timeline::Selection::styleRef;
            const bool parameter=lastKind_==Timeline::Selection::parameter;
            const bool trigger=lastKind_==Timeline::Selection::segmentRef;
            const bool script=lastKind_==Timeline::Selection::scriptCall;
            const auto classId=style?dm::styleTrackClass:parameter?dm::paramTrackClass:trigger?dm::segmentTriggerClass:
                script?dm::scriptTrackClass:dm::sequenceTrackClass;
            if(std::any_of(s.tracks.begin(),s.tracks.end(),[&](const auto& t){return t.index==track&&t.classId==classId;})){
                const bool enabled=(dm::trackFlags(document_->root(),track)&dm::trackPlayEnabled)!=0;
                rowY=8;
                add("track.playEnabled","Enable Play",enabled?"1":"0",{{"0","No"},{"1","Yes"}});
            }
        } else if(page_==styleSeedPage) {
            if(const auto track=timeline_->selectedStyleTrack()){
                showStyleSeed=true;
                const auto seed=dm::styleTrackSeed(document_->root(),*track);
                styleSeedEnabled_.setToggleState(seed.enabled,juce::dontSendNotification);
                styleSeedGroup_.setBounds(10,11,232,74);
                styleSeedEnabled_.setBounds(16,30,83,18);
                generateStyleSeed_.setBounds(110,30,111,19);
                editStyleSeed_.setBounds(110,55,111,19);
                const bool generated=document_->root().find("LIST","sply")!=nullptr;
                styleSeedEnabled_.setEnabled(!generated);
                generateStyleSeed_.setEnabled(seed.enabled&&!generated);
                editStyleSeed_.setEnabled(seed.enabled&&!generated);
                rowY=styleSeedGroup_.getBottom()+1;
            }
        } else if(page_==15) {
            const auto* ref=timeline_?timeline_->selectedStyleRef():nullptr;
            if(ref){
                showStyleReference=true;
                auto choices=styleSources?styleSources(*document_):std::vector<StyleChoice>{};
                if(choices!=styleChoices_){
                    styleSource_.dismissList();
                    styleSource_.clear(juce::dontSendNotification);
                    styleChoices_=std::move(choices);
                    for(std::size_t i=0;i<styleChoices_.size();++i)
                        styleSource_.addItem(styleChoices_[i].second,static_cast<int>(i)+1);
                }
                const auto& source=ref->source;
                const auto chosen=std::find_if(styleChoices_.begin(),styleChoices_.end(),[&](const auto& choice){
                    return source.identity?source.identity==choice.first.identity:
                        source.assigned()&&source.filename==choice.first.filename;
                });
                if(chosen!=styleChoices_.end())
                    styleSource_.setSelectedId(static_cast<int>(chosen-styleChoices_.begin())+1,juce::dontSendNotification);
                else styleSource_.setText(source.assigned()?juce::String(source.name.empty()?source.filename:source.name)
                    :juce::String{},juce::dontSendNotification);
                const auto meter=dm::trackMeter(s,ref->track);
                styleMeasure_.setVisible(true);
                if(!preserveFocusedText||!styleMeasure_.hasKeyboardFocus(true))
                    styleMeasure_.setText(ref->time==meter.measureStart(ref->time)
                        ?juce::String(meter.position(ref->time).measure):position(meter,ref->time),false);
                const bool editable=s.length>0&&!document_->root().find("LIST","sply");
                const auto measure=meter.position(ref->time).measure;
                styleMeasure_.setEnabled(editable);
                styleMeasureUp_.setEnabled(editable&&measure<meter.position(s.length-1).measure);
                styleMeasureDown_.setEnabled(editable&&measure>1);
                styleSourceLabel_.setBounds(36,8,52,18);
                styleSource_.setBounds(88,8,222,18);
                styleMeasureLabel_.setBounds(36,30,52,18);
                rowY=62;
            }
        }
    }
    for(std::size_t i=count;i<rows_.size();++i)rows_[i]->setVisible(false);
    root_.setVisible(showChordKeys&&!signpostChord);
    signpostRoot_->setVisible(showChordKeys&&signpostChord);
    for(auto* c:std::initializer_list<juce::Component*>{&lowerRoot_,&raiseRoot_,&sharps_,&flatsChoice_})
        c->setVisible(showChordKeys);
    for(auto& row:chordRows_)row->setVisible(showChordKeys);
    playSignpostChord_.setVisible(mapChord&&showChordKeys);
    chordInversionPanel_->setVisible(showChordInversion);
    if(!showTrackProperties)trackPropertiesPanel_->dismissMenus();
    trackPropertiesPanel_->setVisible(showTrackProperties);
    trackScale_.setVisible(showTrackScale);
    versionLabel_.setVisible(showInfo);
    editGuid_.setVisible(showInfo&&(segment||toolGraph));
    startPanel_->setVisible(showSegment);
    notePanel_->setVisible(showNotePanel);
    curvePanel_->setVisible(showCurvePanel);
    parameterObjectPanel_->setVisible(showParameterObject);
    if(!showParameterCurve){
        parameterCurvePanel_->dismissList();
        parameterCurvePanel_->clearClockEnd();
    }
    parameterCurvePanel_->setVisible(showParameterCurve);
    switchPointPanel_->setVisible(showSwitchPoint);
    loopPanel_->setVisible(showLoop);
    boundaryPanel_->setVisible(showBoundaryRadios);
    cutOffGroup_->setVisible(showBoundaryRadios);
    timingGroup_->setVisible(showBoundaryRadios);
    motifPanel_->setVisible(motifIndex_.has_value());
    lengthLabel_.setVisible(showSegment);
    lengthButton_.setVisible(showSegment);
    for(auto* component:std::array<juce::Component*,8>{&partNameLabel_,&partName_,&partChannelLabel_,&partChannel_,
            &extraBarsGroup_,&pickupBars_,&extensionBars_,&changeExtraBars_})
        component->setVisible(showSequencePart);
    changeMeter_.setVisible(showMeterChange);
    meterLabel_.setVisible(showMeterChange);
    for(auto* control:std::initializer_list<juce::Component*>{&styleSeedGroup_,&styleSeedEnabled_,
            &generateStyleSeed_,&editStyleSeed_})
        control->setVisible(showStyleSeed);
    bandPanel_->setVisible(showBandPanel);
    pchannelPanel_->setVisible(showPChannelPanel);
    if(!showChordMap)chordMapSource_.dismissList();
    chordMapLabel_.setVisible(showChordMap);
    chordMapSource_.setVisible(showChordMap);
    if(!showStyleReference)styleSource_.dismissList();
    if(!showSingleTrackGroup)singleTrackGroupChoice_.dismissList();
    for(auto* control:std::initializer_list<juce::Component*>{&singleTrackGroup_,&singleTrackGroupLabel_,
            &singleTrackGroupChoice_,&singleTrackGroupHint_})
        control->setVisible(showSingleTrackGroup);
    styleSourceLabel_.setVisible(showStyleReference);
    styleSource_.setVisible(showStyleReference);
    styleMeasureLabel_.setVisible(showStyleReference);
    styleMeasure_.setVisible(showStyleReference);
    styleMeasureUp_.setVisible(showStyleReference);
    styleMeasureDown_.setVisible(showStyleReference);
    if(!showSignpostGroup)signpostGroup_.dismissList();
    signpostGroup_.setVisible(showSignpostGroup);
    signpostCadence_.setVisible(showSignpostGroup);
    notice_.setVisible(notice.isNotEmpty());
    notice_.setText(notice,juce::dontSendNotification);
    notice_.setBounds(5,showInfo?rowY-46:showSegment?rowY-88:2,std::max(80,viewport_.getWidth()-22),showSegment?36:46);
    const int contentWidth=patternTrack?patternTrackPanel_->getWidth():motifIndex_?motifPanel_->getWidth():
        showPChannelPanel?pchannelPanel_->getWidth():showLoop?loopPanel_->getRight():
        showChordInversion?chordInversionPanel_->getWidth():showTrackProperties?trackPropertiesPanel_->getWidth():
        showSingleTrackGroup?singleTrackGroup_.getRight():groove||lyric||showParameterObject||showParameterCurve?
            viewport_.getWidth():viewport_.getWidth()-16;
    content_.setSize(std::max(100,contentWidth),rowY);updating_=false;
}
void ProducerProperties::toggleChordTone(unsigned level,unsigned note,bool scale){
    const auto mapChord=mapChordEvent();
    const auto* chord=mapChord?&*mapChord:timeline_?timeline_->selectedChord():nullptr;
    if(!chord)return;
    const auto selected=music::subChordForLevel(chord->harmony,level);
    if(!selected)return;
    auto sub=chord->harmony.subChords[*selected];
    if(scale){
        const auto value=music::toggleScaleTone({sub.scaleRoot,sub.scale},note);
        if(!value)return;
        sub.scale=value->scale;
    }else{
        const auto value=music::toggleChordTone(sub,note);
        if(!value){refresh();if(failure)failure("A Chord needs a tone and must fit 24 semitones from its root.");return;}
        sub=*value;
    }
    chordLevel_=level;
    try{editChordLevel(level,*selected,sub);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::editChordLevel(unsigned level,std::size_t layer,const music::SubChord& sub){
    if(showsMapChord()){
        const auto address=*mapChord_;
        const auto chord=mapChordValue();
        if(!chord)return;
        auto value=chord->subChords.at(layer);
        value.harmony=sub;
        editDocument(address.owner==dm::ChordMapChordOwner::node?"Chord Properties":"Signpost Chord Properties",[&](auto& root){
            dm::setChordMapSubChord(root,address,layer,value);
        });
    }else if(timeline_)timeline_->editChordLevel(level,sub);
}
void ProducerProperties::transposeChord(int semitones){
    if(auto chord=mapChordEvent()){
        if(!transposeMapSignpost(chord->harmony,semitones))return;
        const auto address=*mapChord_;
        auto value=mapChordValue();
        if(!value)return;
        try{editDocument(address.owner==dm::ChordMapChordOwner::node?"Transpose Chord":"Transpose Signpost Chord",[&](auto& root){
            for(std::size_t layer=0;layer<value->subChords.size();++layer){
                auto& sub=value->subChords[layer];
                sub.harmony=chord->harmony.subChords[layer];
                dm::setChordMapSubChord(root,address,layer,sub);
            }
        });}catch(const std::exception& e){if(failure)failure(e.what());return;}
        refresh();
        if(signpostRoot_->isShowing()){
            signpostRoot_->grabKeyboardFocus();
            signpostRoot_->selectAll();
        }
        return;
    }
    if(!timeline_)return;
    const auto* chord=timeline_->selectedChord();
    if(!chord)return;
    auto value=*chord;
    if(!music::transposeHarmony(value.harmony,semitones,true))return;
    try{timeline_->editChord(std::move(value));}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::editDocument(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit){if(document_&&document_->apply(label,edit)&&changed)changed();}
void ProducerProperties::submitBandTime(std::size_t field,const juce::String& text,int delta) {
    if(updating_||!bandAddress_||!bandPanel_->isVisible())return;
    try{
        const auto address=*bandAddress_;
        const auto& segment=document_->segment();
        const auto event=std::ranges::find(segment.bands,address,&dm::BandEvent::address);
        if(event==segment.bands.end())throw std::runtime_error("Band event is no longer available");
        const auto map=dm::trackMeter(segment,address.track);
        const auto value=integer(text,field==2?INT32_MIN:1,INT32_MAX)+delta;
        const bool belongs=field>=3;
        auto position=belongs?map.position(event->logical):bandStartPosition(map,event->physical);
        if(field==0||field==3){
            if(value<1||value>INT32_MAX)throw std::runtime_error("Invalid Band bar");
            position.measure=value;
        }else if(field==1||field==4){
            if(value<1||value>255)throw std::runtime_error("Invalid Band beat");
            position.beat=static_cast<int>(value);
        }else position.tick=value;
        const auto time=belongs?map.time(position):map.time({position.measure,position.beat,0})+position.tick;
        const auto logical=belongs?time:event->logical;
        const auto physical=belongs?event->physical:time;
        if(logical!=event->logical||physical!=event->physical)
            editDocument("Band Properties",[&](auto& root){
                const auto band=dm::bandAt(root,address);
                dm::setBandEvent(root,address.track,address.event,logical,physical,band);
            });
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::submitLyricTime(std::size_t field,const juce::String& text,int delta) {
    if(updating_||!lyricPanel_->isShowing()||!timeline_)return;
    const auto* track=timeline_->selectedLyricTrack();
    const auto* event=timeline_->selectedLyric();
    if(!track||!event)return;
    try{
        const auto map=dm::trackMeter(document_->segment(),track->index);
        auto updated=*event;
        const bool belongs=field>=3;
        auto& time=belongs?updated.logical:updated.time;
        auto pos=map.position(time);
        const auto value=integer(text,field==2?0:1,INT32_MAX)+delta;
        if(value<(field==2?0:1)||value>INT32_MAX)
            throw std::runtime_error("Value is outside the allowed range");
        if(field==0||field==3)pos.measure=value;
        else if(field==1||field==4)pos.beat=static_cast<int>(value);
        else pos.tick=value;
        time=map.time(pos);
        if(time!=(belongs?event->logical:event->time))timeline_->editLyric(std::move(updated));
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::flipParamCurve(bool horizontal) {
    if(updating_)return;
    const bool echo=showsEchoParameterCurveProperties();
    if(echo&&!timeline_->selectedParamCurveGroup().empty()){
        if(!horizontal)try{timeline_->flipSelectedParamCurvesVertically();}
        catch(const std::exception& e){if(failure)failure(e.what());}
        return;
    }
    const auto* selected=timeline_?timeline_->parameterCurveForProperties():nullptr;
    if(!selected||selected->flags||!(echo?music::knownParameterShape(selected->shape):dm::velocityCurve(*selected)))return;
    auto curve=*selected;
    if(horizontal){
        if(!canReverseParameterTime(curve.shape))return;
        std::swap(curve.from,curve.to);
    }else{
        const float maximum=echo?dm::echoParameterMaximum:1.0f;
        curve.from=maximum-curve.from;curve.to=maximum-curve.to;
    }
    try{timeline_->editParamCurve(curve);}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::updateStyleSeed(std::optional<std::uint32_t> value) {
    const auto track=timeline_?timeline_->selectedStyleTrack():std::nullopt;
    if(!track||!document_||document_->root().find("LIST","sply"))return;
    try{
        const auto previous=dm::styleTrackSeed(document_->root(),*track);
        auto seed=previous;
        seed.enabled=styleSeedEnabled_.getToggleState();
        if(value)seed.value=*value;
        if((seed.enabled!=previous.enabled||seed.value!=previous.value)&&
            document_->apply("Style Track Seed",[&](auto& root){dm::setStyleTrackSeed(root,*track,seed);})){
            if(seed.enabled&&styleSeedApplied)styleSeedApplied(*document_,*track);
            if(changed)changed();
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::showStyleSeedDialog(){
    const auto track=timeline_?timeline_->selectedStyleTrack():std::nullopt;
    if(!track||!document_||!editStyleSeed_.isEnabled())return;
    const auto seed=dm::styleTrackSeed(document_->root(),*track);
    styleSeedDialog_=std::make_unique<StyleSeedDialog>(*this,seed.value);
    auto* window=styleSeedDialog_.get();
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ProducerProperties>(this),
            dialog=juce::Component::SafePointer<StyleSeedDialog>(window),owner=document_,track](int result){
            if(dialog)dialog->setVisible(false);
            if(!safe||!dialog||safe->document_!=owner||!safe->timeline_||
                safe->timeline_->selectedStyleTrack()!=track)return;
            if(result==1)
                if(const auto value=dialog->value())safe->updateStyleSeed(value);
            if(safe&&safe->editStyleSeed_.isShowing()&&safe->editStyleSeed_.isEnabled())
                safe->editStyleSeed_.grabKeyboardFocus();
        }),false);
    window->focusSeed();
}
void ProducerProperties::showLengthDialog() {
    if(!segmentTimingEditable_||!document_||document_->kind()!=dm::Kind::segment)return;
    const auto document=document_;
    lengthDialog_=desktop::segmentLengthDialog(*this,document->root(),
        [safe=juce::Component::SafePointer<ProducerProperties>(this),document](const auto& choice){
            if(!safe||!safe->segmentTimingEditable_||safe->document_!=document)return;
            if(choice)try{
                if(document->apply("Segment Length",[&](auto& root){dm::setSegmentLength(root,*choice);})&&safe->changed)
                    safe->changed();
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            if(safe->lengthButton_.isShowing())safe->lengthButton_.grabKeyboardFocus();
        });
}
void ProducerProperties::showMotifLengthDialog() {
    if(!document_||!motifIndex_)return;
    motifLengthDialog_=std::make_unique<AppOwnedAlertWindow>("Motif Length",juce::String{},
                                                         juce::MessageBoxIconType::NoIcon,this);
    auto* window=motifLengthDialog_.get();
    window->setLookAndFeel(&getLookAndFeel());
    window->addTextEditor("length",juce::String(motifPanel_->length()),"Measure(s)");
    auto* field=window->getTextEditor("length");
    field->setTitle(TRANS("Motif Length in Measures"));
    field->setInputRestrictions(3,"0123456789");
    window->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ProducerProperties>(this),
         dialog=juce::Component::SafePointer(window),owner=document_,index=*motifIndex_,revision=document_->revision()](int result){
            if(dialog)dialog->setVisible(false);
            if(!safe||!dialog||safe->document_!=owner||safe->motifIndex_!=index||owner->revision()!=revision)return;
            if(result==1)try{
                const auto length=integer(dialog->getTextEditorContents("length"),1,999);
                safe->motifPanel_->changeLength(static_cast<unsigned>(length));
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            safe->motifPanel_->focusLength();
        }),false);
    field->grabKeyboardFocus();
    field->selectAll();
}
void ProducerProperties::editPatternTrack(int page,const char* label,const std::function<void(producer::formats::Chunk&)>& edit){
    if(updating_||!showsPatternTrackProperties()||page_!=page)return;
    const auto track=patternTrackPart_->first;
    try{editDocument(label,[&](auto& root){edit(dm::patternTrackAt(root,track));});}
    catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
music::HarmonyTimeline ProducerProperties::patternTrackHarmony() const {
    const auto& segment=document_->segment();
    const auto track=std::ranges::find(segment.tracks,patternTrackPart_->first,&dm::TrackInfo::index);
    if(track==segment.tracks.end())throw std::runtime_error("The Pattern Track is no longer available");
    return dm::segmentHarmony(segment,0,track->groups);
}
void ProducerProperties::showPatternTrackLayoutDialog(bool length){
    if(!showsPatternTrackProperties()||page_!=patternTrackPatternPage)return;
    const auto selection=patternTrackPart_;
    const auto owner=document_;
    try{
        const auto style=dm::inspectStyle(dm::patternTrackAt(owner->root(),selection->first));
        const auto& pattern=style.patterns.at(0);
        const auto apply=[safe=juce::Component::SafePointer<ProducerProperties>(this),owner,selection,
                          revision=owner->revision(),length,settings=pattern.settings,name=pattern.name](auto value){
            if(!safe||safe->document_!=owner||safe->patternTrackPart_!=selection||
               safe->page_!=patternTrackPatternPage)return;
            if(value&&owner->revision()==revision){
                auto updated=settings;
                if constexpr(std::is_same_v<typename decltype(value)::value_type,unsigned>)updated.measures=*value;
                else updated.meter=*value;
                if(updated.measures!=settings.measures||updated.meter!=settings.meter)
                    safe->editPatternTrack(patternTrackPatternPage,length?"Pattern Track Length":"Pattern Track Time Signature and Grid",
                        [&](auto& payload){dm::changeStylePattern(payload,0,name,updated);});
            }
            safe->patternTrackPanel_->restoreLayoutFocus(length);
        };
        if(length)patternTrackLayoutDialog_=desktop::patternLengthDialog(*this,pattern.settings.measures,apply);
        else patternTrackLayoutDialog_=desktop::patternMeterDialog(*this,pattern.settings.meter,apply);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void ProducerProperties::showPatternPartLengthDialog(){
    if(!showsPatternTrackProperties()||page_!=patternTrackPartPage)return;
    const auto owner=document_;
    const auto selection=patternTrackPart_;
    try{
        const auto style=dm::inspectStyle(dm::patternTrackAt(owner->root(),selection->first));
        const auto& part=style.parts.at(style.patterns.at(0).parts.at(selection->second).part);
        extraBarsDialog_=desktop::patternPartLengthDialog(*this,owner->root(),part,
            [safe=juce::Component::SafePointer(this),owner,selection,revision=owner->revision(),
             oldMeasures=part.measures,oldBars=part.extraBars](auto choice){
                if(!choice||!safe||safe->document_!=owner||safe->patternTrackPart_!=selection||
                   safe->page_!=patternTrackPartPage||owner->revision()!=revision)return;
                const dm::PatternExtraBars bars{choice->extensionBars.value_or(oldBars.extension),
                    choice->displayPickupBar.value_or(oldBars.pickup)};
                if(choice->measures==oldMeasures&&bars==oldBars)return;
                safe->editPatternTrack(patternTrackPartPage,"Pattern Part Length",[&](auto& pattern){
                    dm::editEmbeddedPatternPart(pattern,selection->second,[&](auto& payload,auto index){
                        dm::setEmbeddedPatternPartLength(payload,index,choice->measures,bars);
                    });
                });
            });
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void ProducerProperties::showPatternNoteColourDialog(dm::StyleNoteColour target){
    if(!showsPatternTrackProperties()||page_!=patternTrackPartPage)return;
    const auto selection=patternTrackPart_;
    const auto display=timeline_->selectedPatternDisplay();
    const auto owner=document_;
    const bool selected=target==dm::StyleNoteColour::selected;
    try{
        const auto style=dm::inspectStyle(dm::patternTrackAt(owner->root(),selection->first));
        const auto& ref=style.patterns.at(0).parts.at(selection->second);
        const auto colours=ref.displays.empty()?ref.noteColours:ref.displays.at(display).noteColours;
        const auto current=selected?colours.selected:colours.unselected;
        patternTrackLayoutDialog_=desktop::noteColourDialog(*this,current,patternCustomNoteColours_,
            [safe=juce::Component::SafePointer(this),owner,selection,display,revision=owner->revision(),target,selected,current](auto value){
                if(!safe||safe->document_!=owner||safe->patternTrackPart_!=selection||safe->page_!=patternTrackPartPage||
                    !safe->timeline_||safe->timeline_->selectedPatternDisplay()!=display)return;
                if(value&&*value!=current&&owner->revision()==revision)
                    safe->editPatternTrack(patternTrackPartPage,selected?"Pattern Track Selected Note Color":"Pattern Track Unselected Note Color",
                        [&](auto& payload){dm::setStylePartNoteColour(payload,0,selection->second,target,*value,display);});
                safe->patternTrackPanel_->restoreNoteColourFocus(target);
            });
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
std::optional<dm::SequencePart> ProducerProperties::selectedSequencePart() const {
    if(!timeline_||!document_)return {};
    const auto track=timeline_->selectedTrackHeader();
    const auto channel=timeline_->activePartChannel();
    for(const auto& part:dm::inspectSequenceParts(document_->root(),document_->segment()))
        if(part.track==track&&part.channel==channel)return part;
    return {};
}
void ProducerProperties::showSequenceExtraBarsDialog(){
    const auto part=selectedSequencePart();
    if(!part)return;
    extraBarsDialog_=desktop::sequenceExtraBarsDialog(*this,document_->root(),*part,
        [safe=juce::Component::SafePointer<ProducerProperties>(this),document=document_,part=*part](auto bars){
            if(!safe||safe->document_!=document)return;
            const auto current=safe->selectedSequencePart();
            if(!current||current->track!=part.track||current->channel!=part.channel)return;
            if(bars)try{
                safe->editDocument("Set Extra Bar Length",[&](auto& root){
                    dm::setSequenceExtraBars(root,part.track,part.channel,*bars);
                });
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            if(safe->changeExtraBars_.isShowing())safe->changeExtraBars_.grabKeyboardFocus();
        });
}
void ProducerProperties::showMeterDialog(){
    if(!timeline_)return;
    const auto selected=timeline_->selectedMeter();
    if(!selected)return;
    meterDialog_=desktop::timeSignatureDialog(*this,selected->meter,
        [safe=juce::Component::SafePointer<ProducerProperties>(this),owner=document_,selection=*selected](auto value){
            if(!safe||safe->document_!=owner||!safe->timeline_)return;
            const auto current=safe->timeline_->selectedMeter();
            if(!current||current->track!=selection.track||current->index!=selection.index||current->meter.time!=selection.meter.time)return;
            if(value){
                try{safe->timeline_->editMeter(*value);}
                catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            }
            if(safe->changeMeter_.isShowing()&&safe->changeMeter_.isEnabled()){
                if(auto* window=dynamic_cast<juce::TopLevelWindow*>(safe->getTopLevelComponent()))window->toFront(true);
                safe->changeMeter_.grabKeyboardFocus();
            }
        });
}
void ProducerProperties::submitStart(std::size_t column,const juce::String& text,int delta) {
    if(updating_||!segmentTimingEditable_||page_!=0||!document_||bandAddress_||document_->kind()!=dm::Kind::segment)return;
    startError_.clear();
    try{
        const auto& segment=document_->segment();
        if(segment.length<=0)throw std::runtime_error("Start must be within the Segment");
        const auto map=dm::segmentPropertyMeter(segment);
        const auto position=displayedSegmentStart(segment,map);
        const auto entered=integer(text,0,9999999999LL);
        auto start=segment.start;
        if(column==3&&delta&&entered==position.tick&&!segment.referenceLength&&start>=segment.length){
            // A Tick decrement applies to the retained Start after shortening.
            start+=std::clamp<Tick>(delta,-map.gridPosition(start).tick,0);
        }else{
            std::array<Tick,4> values{position.measure,position.beat,position.grid,position.tick};
            values[column]=entered+delta;
            start=clampGridPosition(map,values,dm::segmentStartLimit(segment,map));
            if(delta&&start==map.gridTime(position))start=segment.start;
        }
        if(start!=segment.start)editDocument("Segment Start",[&](auto& root){dm::setSegmentStart(root,start);});
    }catch(const std::exception& e){startError_=e.what();}
    refresh();
}
void ProducerProperties::submitNoteField(std::size_t field,const juce::String& text,int delta){
    if(updating_||page_!=2||!document_||!timeline_||lastKind_!=Timeline::Selection::note)return;
    const auto selection=timeline_->selected();
    if(!selection)return;
    const auto& note=selection->note;
    const auto numberText=[](Tick value){return juce::String(static_cast<juce::int64>(value));};
    const auto dash=juce::String::fromUTF8("—");
    const auto valueFor=[&](Tick current,Tick minimum,Tick maximum){
        const auto value=(delta&&text==dash?current:integer(text,minimum,maximum))+delta;
        if(value<minimum||value>maximum)throw std::runtime_error("Note field is out of range");
        return value;
    };
    const auto setPitch=[](music::Note& target,Tick value){
        if(value<0||value>127)throw std::runtime_error("MIDI note is out of range");
        target.pitch=static_cast<std::uint8_t>(value);
    };
    try{
        if(field==NotePanel::pitch){
            if(delta&&text==dash)
                timeline_->editSelected("Sequence Properties",[&](auto& n){setPitch(n,n.pitch+delta);});
            else if(text.isNotEmpty()&&text.containsOnly("0123456789"))
                apply("note.pitch",numberText(valueFor(note.pitch,0,127)));
            else{
                const auto name=text.toUpperCase().toStdString();
                const auto found=std::find(NotePanel::pitchNames.begin(),NotePanel::pitchNames.end(),name);
                if(found==NotePanel::pitchNames.end())throw std::runtime_error("Enter a note name or MIDI number");
                const auto step=found-NotePanel::pitchNames.begin();
                timeline_->editSelected("Sequence Properties",[&](auto& n){setPitch(n,n.pitch/12*12+step+delta);});
            }
        }else if(field==NotePanel::octave){
            const auto shift=12*(valueFor(note.pitch/12,0,10)-note.pitch/12);
            timeline_->editSelected("Sequence Properties",[&](auto& n){setPitch(n,n.pitch+shift);});
        }else if(field==NotePanel::velocity){
            const auto velocity=delta?valueFor(note.velocity,1,127):
                std::clamp<Tick>(integer(text,INT64_MIN,INT64_MAX),1,127);
            apply("note.velocity",numberText(velocity));
        }else if(field==NotePanel::belongsBar||field==NotePanel::belongsBeat){
            const auto map=dm::trackMeter(document_->segment(),selection->track);
            auto owner=map.position(note.logicalTime);
            if(field==NotePanel::belongsBar){
                owner.measure=valueFor(owner.measure,-100000000,100000000);
                owner.beat=std::min<int>(owner.beat,map.at(map.time({owner.measure,1,0})).beats);
            }else{
                const auto beats=map.at(map.time({owner.measure,1,0})).beats;
                owner.beat=static_cast<int>(valueFor(owner.beat,1,beats));
            }
            timeline_->setOwnership(map.time({owner.measure,owner.beat,0}));
        }else{
            const auto map=dm::trackMeter(document_->segment(),selection->track);
            const bool length=field>=NotePanel::duration;
            const bool isEnd=field>=NotePanel::end&&!length;
            const auto first=length?NotePanel::duration:isEnd?NotePanel::end:NotePanel::start;
            const auto column=field-first;
            const auto durationMap=length?NotePanel::durationMeter(map,note.time):music::MeterMap{};
            auto values=length?NotePanel::durationValues(durationMap,note.duration,true):
                NotePanel::timeValues(map,isEnd?note.time+note.duration:note.time,true,true);
            const Tick minimum=column==3?-3071:column==0&&!length?-100000000:length?0:1;
            const Tick maximum=column==0?100000000:column==1?255:3071;
            values[column]=valueFor(values[column],minimum,maximum);
            if(length)for(std::size_t i=0;i<3;++i)++values[i];
            const auto& basis=length?durationMap:map;
            const auto time=basis.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            apply(length?"note.duration":isEnd?"note.end":"note.time",numberText(time));
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
std::optional<PatternRoll::NoteSelection> ProducerProperties::selectedPatternNote() const {
    if(patternEditor_)return patternEditor_->selectedPatternNote();
    return timeline_?timeline_->selectedPatternNote():std::nullopt;
}
void ProducerProperties::editSelectedPatternNote(dm::StyleNote note,std::optional<std::uint8_t> pitch){
    if(patternEditor_)patternEditor_->editSelectedPatternNote(note,pitch);
    else if(timeline_)timeline_->editSelectedPatternNote(note,pitch);
}
void ProducerProperties::submitPatternNoteField(std::size_t field,const juce::String& text,int delta){
    if(updating_)return;
    const auto selected=selectedPatternNote();
    if(!selected)return;
    auto note=selected->note;
    std::optional<std::uint8_t> pitch;
    try{
        if(field==NotePanel::pitch||field==NotePanel::octave){
            Tick value=0;
            if(field==NotePanel::octave)value=(integer(text,0,10)+delta)*12+selected->pitch%12;
            else if(text.containsOnly("0123456789"))value=integer(text,0,127)+delta;
            else{
                const auto name=text.toUpperCase().toStdString();
                const auto step=std::ranges::find(NotePanel::pitchNames,name);
                if(step==NotePanel::pitchNames.end())throw std::runtime_error("Enter a note name or MIDI number");
                value=selected->pitch/12*12+(step-NotePanel::pitchNames.begin())+delta;
            }
            if(value<0||value>127)throw std::runtime_error("MIDI note is out of range");
            pitch=static_cast<std::uint8_t>(value);
        }else if(field==NotePanel::velocity){
            const auto velocity=integer(text,1,127)+delta;
            if(velocity<1||velocity>127)throw std::runtime_error("Velocity is out of range");
            note.velocity=static_cast<std::uint8_t>(velocity);
        }else{
            const auto start=dm::styleGridTime(selected->meter,note.grid)+note.offset;
            const auto map=patternNoteMeter(selected->meter);
            const auto row=field>=NotePanel::duration?NotePanel::duration:field>=NotePanel::end?NotePanel::end:NotePanel::start;
            const auto column=field-row;
            auto values=row==NotePanel::duration?NotePanel::durationValues(map,note.duration):
                NotePanel::timeValues(map,row==NotePanel::start?start:start+note.duration,row!=NotePanel::start);
            const auto minimum=column==0&&row!=NotePanel::duration?-100000000:column==3?-3071:row==NotePanel::duration?0:1;
            const auto maximum=column==0?100000000:column==1?255:3071;
            values[column]=integer(text,minimum,maximum)+delta;
            if(row==NotePanel::duration)for(std::size_t i=0;i<3;++i)++values[i];
            const auto time=map.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            if(row==NotePanel::start){
                auto grid=dm::nearestStyleGrid(selected->meter,time);
                if(selected->embedded){
                    const auto meter=selected->meter;
                    const auto last=static_cast<int>(std::min<music::Tick>(
                        music::Tick(selected->measures)*meter.beats*meter.grids-1,INT32_MAX));
                    grid=std::clamp(grid,0,last);
                }
                const auto offset=time-dm::styleGridTime(selected->meter,grid);
                if(offset<INT16_MIN||offset>INT16_MAX)throw std::runtime_error("Pattern note offset is out of range");
                note.grid=grid;note.offset=static_cast<std::int16_t>(offset);
            }else{
                const auto duration=row==NotePanel::end?time-start:time;
                if(duration<1||duration>INT32_MAX)throw std::runtime_error("Pattern note duration is out of range");
                note.duration=static_cast<std::int32_t>(duration);
            }
        }
        editSelectedPatternNote(note,pitch);
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::submitCurveField(std::size_t field,const juce::String& text,int delta,bool live) {
    if(updating_||!document_||!timeline_||(page_!=3&&page_!=18))return;
    const auto selected=timeline_->selectedCurve();
    if(!selected||!selected->supported)return;
    const auto& curve=selected->curve;
    const auto number=[](Tick value){return juce::String(static_cast<juce::int64>(value));};
    try{
        if(field>=CurvePanel::startValue){
            const auto low=music::controllerMinimum(curve.controller),high=music::controllerMaximum(curve.controller);
            const bool endpoint=field!=CurvePanel::resetValue&&!patternCurveTabs_;
            const auto min=endpoint&&curve.controller.type==3?-8191:low;
            const auto value=endpoint?std::clamp<Tick>(integer(text,INT64_MIN+1,INT64_MAX-1)+delta,min,high):
                integer(text,low,high)+delta;
            const char* ids[]{"curve.start","curve.end","curve.reset"};
            apply(ids[field-CurvePanel::startValue],number(value));
        }else{
            const auto map=timeline_->curveMeter();
            const auto row=field/4*4,column=field%4;
            const bool isDuration=row>=CurvePanel::duration;
            auto values=CurvePanel::values(map,curve,row);
            const Tick minimum=column==3?-3071:column==0&&!isDuration?-100000000:isDuration?0:1;
            const Tick maximum=column==0?100000000:column==1?255:3071;
            const auto value=integer(text,minimum,maximum)+delta;
            if(value<minimum||value>maximum)throw std::runtime_error("Curve time field is out of range");
            values[column]=value;
            if(isDuration)for(std::size_t i=0;i<3;++i)++values[i];
            const auto basis=isDuration?NotePanel::durationMeter(map,curve.time):map;
            const auto tick=basis.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            if(row==CurvePanel::end)apply("curve.duration",number(tick-curve.time));
            else{
                const char* id=row==CurvePanel::start?"curve.time":row==CurvePanel::duration?"curve.duration":"curve.resetDuration";
                apply(id,number(tick));
            }
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh(live);
}
void ProducerProperties::submitParameterCurveField(std::size_t field,const juce::String& text,int delta) {
    if(updating_||!showsEchoParameterCurveProperties()||!parameterCurvePanel_->isShowing())return;
    const auto* curve=timeline_->parameterCurveForProperties();
    const auto* track=timeline_->selectedParamTrack();
    if(!curve||!track)return;
    try{
        if(field>=ParameterCurvePanel::startValue){
            const auto limit=std::numeric_limits<float>::max();
            const auto value=decimal(text,-limit,limit)+delta*0.001;
            apply(field==ParameterCurvePanel::startValue?"param.from":"param.to",juce::String(value));
        }else{
            const auto& segment=document_->segment();
            const auto row=field/4*4,column=field%4;
            const bool duration=row==ParameterCurvePanel::duration;
            const auto* id=duration?"param.duration":row==ParameterCurvePanel::end?"param.end":"param.start";
            Tick tick;
            if(parameterCurvePanel_->usesClockTime()){
                if(column==ParameterCurvePanel::gridColumn)return;
                const music::TempoMap tempo(segment.tempos);
                const auto displayedEnd=parameterCurvePanel_->displayedClockEnd(document_,curve);
                const auto referenceMilliseconds=parameterCurvePanel_->usesReferenceMilliseconds();
                auto values=ParameterCurvePanel::clockValues(tempo,*curve,row,displayedEnd,referenceMilliseconds);
                const Tick maximum=column==0?INT64_MAX/60000-1:column==1?59:999;
                values[column]=integer(text,duration?0:-maximum,maximum)+delta;
                const double seconds=static_cast<double>(values[0])*60.0+static_cast<double>(values[1])+
                    static_cast<double>(values[3])/1000.0;
                if(referenceMilliseconds){
                    const auto milliseconds=ParameterCurvePanel::checkedMilliseconds(std::round(seconds*1000.0));
                    if(milliseconds<INT32_MIN||milliseconds>INT32_MAX)
                        throw std::runtime_error("Parameter curve clock time is out of range");
                    apply(id,juce::String(static_cast<juce::int64>(milliseconds)));
                    refresh();
                    return;
                }
                const auto destination=tempo.ticks(seconds+(duration?tempo.seconds(curve->start):0.0));
                if(destination<INT32_MIN||destination>INT32_MAX)
                    throw std::runtime_error("Parameter curve clock time is out of range");
                if(row==ParameterCurvePanel::end&&column==ParameterCurvePanel::millisecondColumn&&delta&&destination==curve->end){
                    parameterCurvePanel_->showClockEnd(document_,curve,
                        ParameterCurvePanel::checkedMilliseconds(std::round(seconds*1000.0)));
                    refresh();
                    return;
                }
                parameterCurvePanel_->clearClockEnd();
                tick=duration?destination-curve->start:destination;
            }else{
                const auto map=dm::trackMeter(segment,track->index);
                auto values=ParameterCurvePanel::timeValues(map,*curve,row);
                const Tick minimum=column==3?-3071:column==0&&!duration?-100000000:duration?0:1;
                const Tick maximum=column==0?100000000:column==1?255:3072;
                const auto number=integer(text,minimum,maximum)+delta;
                if(number<minimum||number>maximum)throw std::runtime_error("Parameter curve time field is out of range");
                values[column]=number;
                if(duration)for(std::size_t i=0;i<3;++i)++values[i];
                const auto basis=duration?NotePanel::durationMeter(map,curve->start):map;
                tick=basis.gridTime({values[0],static_cast<int>(values[1]),static_cast<int>(values[2]),0})+values[3];
            }
            apply(id,juce::String(static_cast<juce::int64>(tick)));
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
    refresh();
}
void ProducerProperties::discardLoopConfirmation(){loopPanel_->clearEarlierEnd();}
void ProducerProperties::editLoop(const std::function<void(dm::SegmentLoopSettings&,const dm::SegmentView&)>& change){
    if(updating_||page_!=1||!document_||bandAddress_||document_->kind()!=dm::Kind::segment)return;
    loopError_.clear();
    try{
        const auto& segment=document_->segment();
        auto loop=dm::segmentLoop(segment);
        change(loop,segment);
        if(!loop.repeats&&segment.repeats)loop.start=loop.end=0;
        editDocument("Segment Loop",[&](auto& root){dm::setSegmentLoop(root,loop);});
    }catch(const std::exception& e){loopError_=e.what();}
    refresh();
}
void ProducerProperties::showGuidDialog() {
    if(!document_||!changeGuid)return;
    if(document_->kind()!=dm::Kind::segment&&document_->kind()!=dm::Kind::toolGraph)return;
    auto document=document_;
    guidDialog_=std::make_unique<GuidDialog>(*this,dm::objectIdentity(document->root()));
    guidDialog_->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ProducerProperties>(this),document,
         dialog=juce::Component::SafePointer<GuidDialog>(guidDialog_.get())](int result){
            if(!safe||!dialog)return;
            dialog->setVisible(false);
            if(result!=1||!dialog->candidate)return;
            try{
                if(safe->changeGuid(*document,*dialog->candidate)&&safe->changed)safe->changed();
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        }),false);
}
void ProducerProperties::showDlsWaveGuidDialog(){
    if(!dlsWaveEditor_||!document_)return;
    const auto document=document_;
    const auto wave=dlsWave_;
    guidDialog_=std::make_unique<GuidDialog>(*this,dm::objectIdentity(dm::dlsWaveAt(document->root(),wave)));
    guidDialog_->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<ProducerProperties>(this),document,wave,
         dialog=juce::Component::SafePointer<GuidDialog>(guidDialog_.get())](int result){
            if(!safe||!dialog)return;
            dialog->setVisible(false);
            if(result!=1||!dialog->candidate)return;
            try{
                if(document->apply("DLS Wave GUID",[&](auto& root){dm::setDlsWaveGuid(root,wave,*dialog->candidate);})
                    &&safe->changed)safe->changed();
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        }),false);
}
void ProducerProperties::showBandPatchMenu(){
    if(!document_||!bandAddress_)return;
    try{
        const auto doc=document_;
        const auto address=*bandAddress_;
        const auto index=bandInstrument_;
        const auto i=dm::inspectBand(dm::bandAt(doc->root(),address)).instruments.at(index);
        if(!(i.flags&1u))return;
        const bool percussion=(i.patch&0x80000000u)!=0;
        std::vector<std::uint32_t> patches;
        auto menu=desktop::bandPatchMenu(percussion,patches);
        static ProducerMenuLook melodicLook{168,ProducerMenuLook::Scope::popupAndSubmenus};
        static ProducerMenuLook drumLook{160,ProducerMenuLook::Scope::popupAndSubmenus};
        menu.setLookAndFeel(percussion?&drumLook:&melodicLook);
        const auto options=juce::PopupMenu::Options().withTargetComponent(&pchannelPanel_->patch)
            .withMaximumNumColumns(1);
        menu.showMenuAsync(options,
            [safe=juce::Component::SafePointer<ProducerProperties>(this),doc,address,index,channel=i.pchannel,patches=std::move(patches)](int id){
                if(!safe||id<=0||safe->document_!=doc||safe->bandAddress_!=address||safe->bandInstrument_!=index)return;
                try {
                    const auto current=dm::inspectBand(dm::bandAt(doc->root(),address)).instruments.at(index);
                    if(current.pchannel!=channel||!(current.flags&1u))return;
                    if(id==desktop::bandOtherDls){if(safe->chooseBandDls)safe->chooseBandDls(doc,address,index);return;}
                    if(static_cast<std::size_t>(id)>patches.size())return;
                    const auto patch=patches[static_cast<std::size_t>(id-1)];
                    safe->editDocument("Choose Band Instrument",[&](auto& root){
                        auto& band=dm::bandAt(root,address);
                        auto value=current;
                        desktop::setStandardBandPatch(value,patch);
                        dm::changeBandInstrument(band,index,value);
                    });
                    safe->refresh();
                }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            });
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void ProducerProperties::apply(const std::string& id,const juce::String& text) {
    if(showsMapChord()&&id=="chord.name"){
        const auto address=*mapChord_;
        editDocument(address.owner==dm::ChordMapChordOwner::node?"Chord Name":"Signpost Chord Name",[&](auto& root){
            dm::setChordMapChordName(root,address,text.toStdString());
        });
        return;
    }
    if(document_&&document_->kind()==dm::Kind::script&&id.starts_with("script.")){
        editDocument("Script Properties",[&](auto& root){
            const auto settings=dm::inspectScript(root);
            dm::setScriptProperties(root,
                id=="script.name"?text.trim().toStdString():document_->name(),
                id=="script.language"?text.trim().toStdString():settings.language,
                id=="script.load"?text=="1":(settings.flags&dm::scriptLoadAll)!=0,
                id=="script.download"?text=="1":(settings.flags&dm::scriptDownloadAll)!=0);
        });
        return;
    }
    const bool segmentContainer=document_&&embeddedContainer_&&document_->kind()==dm::Kind::segment;
    if(document_&&id=="object.name"&&(segmentContainer||document_->kind()==dm::Kind::container||document_->kind()==dm::Kind::toolGraph)){
        const auto name=text.trim().toStdString();
        if(name.empty())throw std::runtime_error("Name must not be empty");
        editDocument(document_->kind()==dm::Kind::toolGraph?"ToolGraph Name":"Container Name",[&](auto& root){
            auto* object=segmentContainer?root.find("RIFF","DMCN"):&root;
            if(!object)throw std::runtime_error("The embedded Container has been removed");
            dm::setDocumentName(*object,name);
        });
        return;
    }
    if(document_&&bandAddress_&&id.starts_with("band.")){
        const auto address=*bandAddress_;
        editDocument("Band Properties",[&](auto& root){auto& band=dm::bandAt(root,address);
            if(id=="band.name"){if(text.trim().isEmpty())throw std::runtime_error("Band name must not be empty");dm::setDocumentName(band,text.toStdString());return;}
            if(id=="band.logical"||id=="band.physical"){const auto events=dm::inspectBands(root);const auto e=std::find_if(events.begin(),events.end(),[&](const auto& value){return value.address==address;});if(e==events.end())throw std::runtime_error("Band event is no longer available");const auto value=integer(text,id=="band.logical"?0:INT32_MIN,INT32_MAX);const auto copy=band;dm::setBandEvent(root,address.track,address.event,id=="band.logical"?value:e->logical,id=="band.physical"?value:e->physical,copy);return;}
            auto i=dm::inspectBand(band).instruments.at(bandInstrument_);
            if(id=="band.channel")i.pchannel=static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1);
            else if(id=="band.program"){i.patch=(i.patch&~127u)|static_cast<unsigned>(integer(text,1,128)-1);i.flags|=1;}
            else if(id=="band.msb"||id=="band.lsb"){const auto shift=id=="band.msb"?16:8;i.patch=(i.patch&~(127u<<shift))|(static_cast<unsigned>(integer(text,0,127))<<shift);i.flags|=2;}
            else if(id=="band.drums"){i.patch=(i.patch&0x7fffffffu)|(integer(text,0,1)?0x80000000u:0);i.flags|=1;}
            else if(id=="band.keys"){i.keys=music::parseKeyRanges(text.toStdString());i.flags|=0x10;}
            else if(id=="band.transpose"){i.transpose=static_cast<std::int16_t>(integer(text,-127,127));i.flags|=0x80;}
            else if(id=="band.transposeOctave"||id=="band.transposeInterval"){
                const auto shift=i.transpose.value_or(0);
                Tick total=shift;
                if(id=="band.transposeOctave"){
                    const auto octaves=integer(text,-10,10);
                    const auto interval=octaves==0?shift%12:std::abs(shift%12)*(octaves<0?-1:1);
                    total=12*octaves+interval;
                }else{
                    total=shift/12*12+(text.equalsIgnoreCase("None")?0:integer(text,-11,11));
                }
                i.transpose=static_cast<std::int16_t>(std::clamp<Tick>(total,-127,127));
                i.flags|=0x80;
            }
            else if(id=="band.pan"){i.pan=static_cast<std::uint8_t>(integer(text,0,127));i.flags|=0x20;}
            else if(id=="band.volume"){i.volume=static_cast<std::uint8_t>(integer(text,0,127));i.flags|=0x40;}
            else {const unsigned flag=id=="band.patchEnabled"?1:id=="band.bankEnabled"?2:id=="band.panEnabled"?0x20:id=="band.keysEnabled"?0x10:id=="band.transposeEnabled"?0x80:0x40;const auto enable=integer(text,0,1)!=0;if(flag==0x80&&enable&&!i.transpose)i.transpose=0;i.flags=enable?i.flags|flag:i.flags&~flag;}
            dm::changeBandInstrument(band,bandInstrument_,i);
        });return;
    }
    if(document_&&id.starts_with("info.")){
        const auto type=document_->kind();
        if(type!=dm::Kind::segment&&type!=dm::Kind::container&&type!=dm::Kind::toolGraph)return;
        if(id.starts_with("info.version")){
            auto version=type==dm::Kind::segment?dm::segmentVersion(document_->root()):
                dm::documentVersion(document_->root()).value_or(
                    type==dm::Kind::toolGraph?dm::initialToolGraphVersion:dm::initialContainerVersion);
            auto updated=version;
            updated.at(static_cast<std::size_t>(id.back()-'1'))=static_cast<std::uint16_t>(integer(text,0,UINT16_MAX));
            if(updated!=version)
                editDocument(dm::kindName(type)+" Version",[&](auto& root){dm::setDocumentVersion(root,updated);});
        }else editDocument(dm::kindName(type)+" Info",[&](auto& root){dm::setDocumentInfo(root,id.substr(5),text.toStdString());});
        return;
    }
    if(!document_||document_->kind()!=dm::Kind::segment)return;
    const auto& s=document_->segment();const music::MeterMap map(s.meters);
    if(id=="name"){if(document_->renameSegment(text.trim().toStdString())&&changed)changed();}
    else if(id=="initialTempo") {
        const auto bpm=decimal(text,1,1000);editDocument("Initial Tempo",[&](auto& r){
            std::size_t track=SIZE_MAX;std::uint32_t position=UINT32_MAX;for(const auto& t:s.tracks)if(t.classId==0xd2ac2885&&(track==SIZE_MAX||t.position<position)){track=t.index;position=t.position;}
            if(track==SIZE_MAX)track=dm::addTrack(r,dm::TrackType::tempo,UINT32_MAX);
            std::optional<std::size_t> index;for(const auto& e:s.tempoEvents)if(e.track==track&&e.tempo.time==0)index=e.index;dm::setTempoEvent(r,track,index,{0,bpm});});
    } else if(id.starts_with("boundary.")){
        if(id=="boundary.invalidation"){
            const auto mode=dm::segmentInvalidation(static_cast<std::uint32_t>(integer(text,0,dm::segmentInvalidationMask)));
            if(!mode)throw std::runtime_error("Conflicting Segment invalidation flags");
            editDocument("Segment Invalidation",[&](auto& root){dm::setSegmentInvalidation(root,*mode);});
            return;
        }
        auto flags=s.resolution&dm::segmentTimingMask;
        if(id=="boundary.mode"){
            const auto mode=static_cast<std::uint32_t>(integer(text,0,dm::segmentBoundaryMask|dm::triggerAlign));
            if(tabs_->usesSegmentStyle()&&(mode&dm::triggerAlign)&&!(flags&dm::triggerAlign))
                flags=(flags&~dm::validStartMask)|dm::triggerValidTick;
            flags=(flags&~(dm::segmentBoundaryMask|dm::triggerAlign))|mode;
            if(mode&(dm::triggerAlign|dm::triggerQueue))flags&=~dm::triggerMarker;
            if(!(mode&dm::triggerAlign))flags&=~dm::validStartMask;
        }
        else if(id=="boundary.validStart")
            flags=(flags&~dm::validStartMask)|static_cast<std::uint32_t>(integer(text,0,dm::validStartMask));
        else{
            const auto bit=id=="boundary.marker"?dm::triggerMarker:dm::triggerAfterPrepare;
            flags=(flags&~bit)|(integer(text,0,1)?bit:0);
        }
        editDocument("Segment Boundary",[&](auto& root){dm::setSegmentTiming(root,flags);});
    } else if(id=="groups"&&timeline_) {
        const auto track=propertyTrack();
        const auto mask=parseGroups(text);editDocument("Track Groups",[&](auto& r){dm::setTrackGroups(r,track,mask);});
    } else if(id=="track.playEnabled"&&timeline_) {
        const auto track=propertyTrack();
        const auto enabled=integer(text,0,1)!=0;
        editDocument("Enable Track Play",[&](auto& root){
            dm::setTrackFlag(root,track,dm::trackPlayEnabled,enabled);
        });
    } else if(id.starts_with("command.")&&timeline_) {
        const auto* track=timeline_->selectedCommandTrack();
        const auto* event=timeline_->selectedCommand();
        if(!track||!event)return;
        auto value=*event;
        if(id=="command.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="command.type")value.command=static_cast<dm::StyleCommand>(integer(text,0,255));
        else if(id=="command.groove")value.groove=static_cast<std::uint8_t>(integer(text,1,100));
        else if(id=="command.range"){
            const auto halfRange=integer(text,0,50);
            if(halfRange!=event->range/2)value.range=static_cast<std::uint8_t>(halfRange*2);
        }
        else if(id=="command.noGroove")value.groove=integer(text,0,1)?0:1;
        else if(id=="command.repeat")value.repeat=static_cast<std::uint8_t>(integer(text,0,255));
        timeline_->editCommand(value);
    } else if(id.starts_with("marker.")&&timeline_) {
        const auto* track=timeline_->selectedMarkerTrack();
        const auto* event=timeline_->selectedMarker();
        if(!track||!event)return;
        auto value=*event;
        const auto map=dm::trackMeter(s,track->index);
        auto pos=map.gridPosition(value.time);
        if(id=="marker.measure")pos.measure=integer(text,1,INT32_MAX);
        else if(id=="marker.beat")pos.beat=static_cast<int>(integer(text,1,255));
        else if(id=="marker.grid")pos.grid=static_cast<int>(integer(text,1,3072));
        else if(id=="marker.tick")pos.tick=integer(text,0,3071);
        value.time=map.gridTime(pos);
        timeline_->editMarker(value);
    } else if((id=="lyric.text"||id=="lyric.timing")&&timeline_) {
        const auto* event=timeline_->selectedLyric();
        if(!event)return;
        auto value=*event;
        if(id=="lyric.text"){
            if(value.text==text.toStdString())return;
            value.text=text.toStdString();
        }else{
            const auto timing=static_cast<std::uint32_t>(integer(text,0,UINT32_MAX));
            if(value.timing==timing)return;
            value.timing=timing;
        }
        timeline_->editLyric(std::move(value));
    } else if(id.starts_with("mute.")&&timeline_) {
        if(id=="mute.show"){
            timeline_->showMuteChannel(static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1));
            return;
        }
        const auto* track=timeline_->selectedMuteTrack();
        const auto* event=timeline_->selectedMute();
        if(!track||!event)return;
        auto value=*event;
        if(id=="mute.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="mute.channel"){
            value.channel=static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1);
            if(event->target==event->channel)value.target=value.channel;
        }else {
            const auto target=text.trim().toLowerCase();
            if(target=="mute")value.target=music::mutedChannel;
            else if(target=="original")value.target=value.channel;
            else value.target=static_cast<std::uint32_t>(integer(target,1,0xfffffffcu)-1);
        }
        timeline_->editMute(value);
    } else if(id.starts_with("ref.")&&timeline_) {
        const auto* track=timeline_->selectedSegmentRefTrack();const auto* event=timeline_->selectedSegmentRef();
        if(!track||!event)return;
        auto value=*event;
        if(id=="ref.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="ref.logical")value.logical=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="ref.playFlags")value.playFlags=pattern(text,UINT32_MAX);
        timeline_->editSegmentRef(value);
    } else if(id.starts_with("script.")&&timeline_) {
        const auto* track=timeline_->selectedScriptTrack();const auto* event=timeline_->selectedScriptCall();
        if(!track||!event)return;
        auto value=*event;
        if(id=="script.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="script.logical")value.logical=parsePosition(dm::trackMeter(s,track->index),text);
        else if(id=="script.timing")value.timing=static_cast<std::uint32_t>(integer(text,0,UINT32_MAX));
        timeline_->editScriptCall(value);
    } else if(id=="style.time"&&timeline_) {
        if(const auto* ref=timeline_->selectedStyleRef()){
            const auto meter=dm::trackMeter(s,ref->track);
            const auto time=text.containsChar(':')?parsePosition(meter,text):meter.time({integer(text,1,100000000),1,0});
            if(time!=ref->time)timeline_->editStyleRefTime(time);
        }
    } else if(id.starts_with("param.")&&timeline_) {
        if(id=="param.add"){
            timeline_->addParamTarget(static_cast<std::uint32_t>(integer(text,1,dm::paramAllChannels)-1));
            return;
        }
        const auto* track=timeline_->selectedParamTrack();
        const auto* curve=timeline_->parameterCurveForProperties();
        if(!track||!curve)return;
        auto value=*curve;
        if(id=="param.start"){
            const auto duration=value.end-value.start;
            value.start=parseGridPosition(dm::trackMeter(s,track->index),text);value.end=value.start+duration;
        }else if(id=="param.end")value.end=parseGridPosition(dm::trackMeter(s,track->index),text);
        else if(id=="param.duration")value.end=value.start+integer(text,0,INT32_MAX);
        else if(id=="param.from"||id=="param.to"){
            const auto limit=std::numeric_limits<float>::max();
            const auto number=static_cast<float>(decimal(text,-limit,limit));
            if(id=="param.from")value.from=number;else value.to=number;
        }else if(id=="param.shape")value.shape=static_cast<music::ParameterShape>(integer(text,0,UINT32_MAX));
        else if(id=="param.flags")value.flags=static_cast<std::uint32_t>(integer(text,0,UINT32_MAX));
        const auto cursor=showsEchoParameterCurveProperties()&&parameterCurvePanel_->usesReferenceMilliseconds()
            ?std::optional(music::TempoMap(s.tempos).ticks(value.start/1000.0)):std::nullopt;
        timeline_->editParamCurve(value,cursor);
    } else if(id.starts_with("signpost.")&&timeline_) {
        const auto* selected=timeline_->selectedSignpost();
        if(!selected)return;
        auto value=*selected;
        if(id=="signpost.group")value.chords=(value.chords&dm::signpostCadence)|pattern(text,dm::signpostGroupMask);
        else value.chords=(value.chords&~dm::signpostCadence)|(integer(text,0,1)?dm::signpostCadence:0);
        timeline_->editSignpost(value);
    } else if(id.starts_with("chord.")&&timeline_) {
        const auto* track=timeline_->selectedChordTrack();
        if(!track)return;
        if(id=="chord.keyRoot"||id=="chord.keyScale") {
            auto key=track->key;const auto index=track->index;
            if(id=="chord.keyRoot")key.root=static_cast<std::uint8_t>(integer(text,0,23));
            else key.scale=pattern(text,music::harmonyPatternMask);
            editDocument("Chord Track Key",[&](auto& root){dm::setChordKey(root,index,key);});
        } else if(const auto* chord=timeline_->selectedChord()) {
            if(id=="chord.level"){chordLevel_=static_cast<unsigned>(integer(text,1,4)-1);return;}
            if(id=="chord.name"||id=="chord.time"||id=="chord.silent") {
                auto value=*chord;
                if(id=="chord.name")value.name=text.toStdString();
                else if(id=="chord.time")value.time=parsePosition(dm::trackMeter(s,track->index),text);
                else if(integer(text,0,1))value.harmony.flags|=music::silentChord;
                else value.harmony.flags&=static_cast<std::uint8_t>(~music::silentChord);
                timeline_->editChord(std::move(value));
            } else {
                const auto selected=music::subChordForLevel(chord->harmony,chordLevel_);
                auto sub=selected?chord->harmony.subChords[*selected]:music::SubChord{};
                if(id=="chord.root")sub.root=static_cast<std::uint8_t>(integer(text,0,23));
                else if(id=="chord.scaleRoot")sub.scaleRoot=static_cast<std::uint8_t>(integer(text,0,23));
                else if(id=="chord.tones")sub.chord=pattern(text,music::harmonyPatternMask);
                else if(id=="chord.scale")sub.scale=pattern(text,music::harmonyPatternMask);
                else if(id=="chord.inversions")sub.inversions=pattern(text,UINT32_MAX);
                timeline_->editChordLevel(chordLevel_,sub);
            }
        }
    } else if((id=="wave.time"||id=="wave.duration")&&timeline_) {
        const auto wave=timeline_->selectedWave();if(!wave)return;
        const auto value=integer(text,id=="wave.time"?0:1,INT64_MAX);
        timeline_->editWaveTime(id=="wave.time"?value:wave->placement.time,id=="wave.duration"?value:wave->placement.duration);
    } else if(id.starts_with("note.")&&timeline_) {
        const auto selected=timeline_->selected();if(!selected)return;
        const auto meter=dm::trackMeter(s,selected->track);
        if(id=="note.logical")timeline_->setOwnership(parseGridPosition(meter,text));
        else if(id=="note.offset")timeline_->setOffset(static_cast<std::int16_t>(integer(text,INT16_MIN,INT16_MAX)));
        else if(id=="note.time"||id=="note.end"){
            const auto& note=selected->note;
            const auto delta=parseGridPosition(meter,text)-note.time-(id=="note.end"?note.duration:0);
            timeline_->editSelected("Sequence Properties",[&](auto& n){
                if(id=="note.end")n.duration+=delta;
                else n.time+=delta;
            });
        }
        else {
            const auto value=integer(text,id=="note.pitch"?0:1,id=="note.pitch"||id=="note.velocity"?127:id=="note.channel"?0xfffffffcu:INT32_MAX);
            timeline_->editSelected("Sequence Properties",[&](auto& n){if(id=="note.pitch")n.pitch=static_cast<std::uint8_t>(value);else if(id=="note.velocity")n.velocity=static_cast<std::uint8_t>(value);else if(id=="note.channel")n.channel=static_cast<std::uint32_t>(value-1);else if(id=="note.duration")n.duration=value;});
        }
    } else if(id.starts_with("tempo.")&&timeline_) {
        const auto selected=timeline_->selectedTempo();if(!selected)return;
        auto value=selected->tempo;
        if(id=="tempo.bpm"){
            double entered;
            try{entered=decimal(text,-std::numeric_limits<double>::max(),std::numeric_limits<double>::max());}
            catch(const std::runtime_error&){return;}
            value.bpm=std::clamp(entered,1.0,1000.0);
            timeline_->editTempo(value);
            if(const auto confirmed=timeline_->selectedTempo()){
                const auto written=text.trim();
                const auto extraPrecision=entered==value.bpm&&written.containsChar('.')&&written.fromLastOccurrenceOf(".",false,false).length()>2;
                tempoEntryText_=TempoEntryText{document_.get(),confirmed->track,confirmed->index,value.bpm,
                    extraPrecision?written:juce::String(value.bpm,2)};
            }
            return;
        }
        else {
            const auto meter=dm::trackMeter(s,selected->track);
            auto p=meter.position(value.time);
            if(id=="tempo.measure")p.measure=integer(text,1,100000000);
            else if(id=="tempo.beat")p.beat=static_cast<int>(integer(text,1,255));
            else if(id=="tempo.tick")p.tick=integer(text,0,3071);
            value.time=meter.time(p);
        }
        timeline_->editTempo(value);
    } else if(id.starts_with("meter.")&&timeline_) {
        if(id!="meter.measure")return;
        const auto selected=timeline_->selectedMeter();if(!selected)return;
        auto value=selected->meter;
        value.time=dm::trackMeter(s,selected->track).time({integer(text,1,100000000),1,0});
        timeline_->editMeter(value);
    } else if(id.starts_with("curve.")&&timeline_) {
        if(!patternCurveTabs_&&(id=="curve.flipHorizontal"||id=="curve.flipVertical")){
            timeline_->flipSelectedSequenceCurves(id=="curve.flipHorizontal");
            return;
        }
        const auto selected=timeline_->selectedCurve();if(!selected||!selected->supported)return;auto value=selected->curve;const auto& c=value.controller;
        if(id=="curve.variations"){
            timeline_->editPatternCurveVariations(static_cast<std::uint32_t>(integer(text,0,UINT32_MAX)));
            return;
        }
        if(id=="curve.time")value.time=parseGridPosition(timeline_->curveMeter(),text);
        else if(id=="curve.flipVertical"){
            const auto sum=music::controllerMinimum(c)+music::controllerMaximum(c);
            value.start=static_cast<std::int16_t>(sum-value.start);
            value.end=static_cast<std::int16_t>(sum-value.end);
        }
        else if(id=="curve.flipHorizontal"){
            if(value.shape==1)return;
            std::swap(value.start,value.end);
            if(value.shape==2||value.shape==3)value.shape=5-value.shape;
        }
        else if(id=="curve.duration")value.duration=integer(text,0,INT32_MAX);
        else if(id=="curve.channel")value.channel=static_cast<std::uint32_t>(integer(text,1,0xfffffffcu)-1);
        else if(id=="curve.type") {value.controller.type=static_cast<std::uint8_t>(integer(text,3,8));if(value.controller.type!=4)value.controller.data=0;if(value.controller.type<7)value.controller.parameter=0;const auto lo=music::controllerMinimum(c),hi=music::controllerMaximum(c);value.start=static_cast<std::int16_t>(std::clamp<int>(value.start,lo,hi));value.end=static_cast<std::int16_t>(std::clamp<int>(value.end,lo,hi));value.reset=static_cast<std::int16_t>(std::clamp<int>(value.reset,lo,hi));}
        else if(id=="curve.number")value.controller.data=static_cast<std::uint8_t>(integer(text,0,127));
        else if(id=="curve.start")value.start=static_cast<std::int16_t>(integer(text,music::controllerMinimum(c),music::controllerMaximum(c)));
        else if(id=="curve.end")value.end=static_cast<std::int16_t>(integer(text,music::controllerMinimum(c),music::controllerMaximum(c)));
        else if(id=="curve.reset")value.reset=static_cast<std::int16_t>(integer(text,music::controllerMinimum(c),music::controllerMaximum(c)));
        else if(id=="curve.shape")value.shape=static_cast<std::uint8_t>(integer(text,0,4));
        else if(id=="curve.resetEnabled"){
            const bool enabled=integer(text,0,1)!=0;
            if(enabled!=bool(value.flags&1)){
                value.flags=static_cast<std::uint8_t>((value.flags&~1u)|enabled);
                if(!patternCurveTabs_){
                    value.reset=0;
                    value.resetDuration=enabled?std::clamp<Tick>(document_->segment().length,0,INT32_MAX):0;
                }
            }
        }
        else if(id=="curve.fromCurrent")value.flags=static_cast<std::uint8_t>((value.flags&~2u)|(integer(text,0,1)<<1));
        else if(id=="curve.resetDuration")value.resetDuration=integer(text,0,INT32_MAX);
        else if(id=="curve.parameter"){const auto tokens=juce::StringArray::fromTokens(text,":","");if(tokens.size()!=2)throw std::runtime_error("Use MSB:LSB (0–127 each)");value.controller.parameter=static_cast<std::uint16_t>((integer(tokens[0],0,127)<<8)|integer(tokens[1],0,127));}
        timeline_->editCurve(value);
    }
}
