#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace desktop {
void setProducerDefaultLook(bool enabled);
// Preserve the normal peer options and switch the app-owned client area when requested.
void addAppOwnedWindowToDesktop(juce::TopLevelWindow&, const char* surface);
void enableAppKitBackingForOwnedPeer(juce::Component&, const char* surface);
}

void drawProducerFocusDots(juce::Graphics&, juce::Rectangle<int>);
void drawProducerBevelEdges(juce::Graphics&, juce::Rectangle<int>, juce::Colour topLeft, juce::Colour bottomRight);
void drawProducerHorizontalSlider(juce::Graphics&, juce::Rectangle<int> track, juce::Rectangle<int> thumb, bool enabled);
void drawProducerPropertyPage(juce::Graphics&, const juce::TabbedButtonBar&, int bottom);
void drawProducerInsetTextFrame(juce::Graphics&, juce::Rectangle<int>, bool enabled);
void drawProducerBeatDivision(juce::Graphics&, juce::Rectangle<int>, int count, int denominator, juce::Colour ink);
void drawProducerRadioIndicator(juce::Graphics&, juce::Rectangle<float>, bool enabled, bool checked, bool pressed);
float producerJapaneseTextHeight(juce::StringRef text, float defaultHeight, float japaneseHeight);

class ProducerPropertyTabLook : public juce::LookAndFeel_V2 {
public:
    static juce::Colour pageColour() { return juce::Colour(0xfff0f0f0); }
    static juce::Colour windowColour() { return juce::Colour(0xffc7c7c7); }

protected:
    int getTabButtonBestWidth(juce::TabBarButton&, int depth) override;
    int captionInset = 6;

private:
    int getTabButtonOverlap(int) override { return 0; }
    int getTabButtonSpaceAroundImage() override { return 0; }
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, int width, int height) override;
    void drawTabButton(juce::TabBarButton&, juce::Graphics&, bool over, bool down) override;
};

class ProducerPropertyPages : public juce::TabbedComponent {
public:
    ProducerPropertyPages();
    ~ProducerPropertyPages() override;
    void addPropertyPage(const juce::String& caption, juce::Component& page);

protected:
    void resized() override;

private:
    void paint(juce::Graphics&) override;
    ProducerPropertyTabLook tabLook_;
};

class ProducerTableHeaderLook : public juce::LookAndFeel_V2 {
public:
    void drawTableHeaderBackground(juce::Graphics&, juce::TableHeaderComponent&) override;
    void drawTableHeaderColumn(juce::Graphics&, juce::TableHeaderComponent&, const juce::String&,
                               int, int, int, bool, bool, int) override;
};

class ProducerDialogButton final : public juce::TextButton {
public:
    explicit ProducerDialogButton(const juce::String& label);
    std::function<bool()> isDefault;
    std::function<void(juce::Graphics&, juce::Rectangle<int>)> paintLabel;
    bool useJapaneseTextSize = false;

private:
    void paintButton(juce::Graphics&, bool over, bool down) override;
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override;
    void focusLost(FocusChangeType) override;
};

class AppOwnedAlertWindow : public juce::AlertWindow {
public:
    using AlertWindow::AlertWindow;

private:
    void childrenChanged() override;
    void visibilityChanged() override;
};

class ProducerAlertWindow : public AppOwnedAlertWindow {
public:
    using AppOwnedAlertWindow::AppOwnedAlertWindow;

private:
    void paint(juce::Graphics&) override;
};

class ProducerZoomButton final : public juce::TextButton {
public:
    enum class Face { standard, scrollBar };

    explicit ProducerZoomButton(bool in, Face face = Face::standard) : in_(in), face_(face) {}

private:
    void paintButton(juce::Graphics&, bool over, bool down) override;
    const bool in_;
    const Face face_;
};

class ProducerInsetTextEditor : public juce::TextEditor {
public:
    ProducerInsetTextEditor();

private:
    void paintOverChildren(juce::Graphics&) override;
};

void useReskiaTextEditor(juce::TextEditor&, const char* paintDescription = "Text editor content");

class ProducerGroupFrame final : public juce::GroupComponent {
public:
    explicit ProducerGroupFrame(const juce::String& title) : GroupComponent({},title) {}

private:
    void paint(juce::Graphics&) override;
};

class ProducerClassicComboBox : public juce::ComboBox {
public:
    using ValuePainter = std::function<void(juce::Graphics&, juce::Rectangle<int>, const juce::String&, juce::Colour)>;
    explicit ProducerClassicComboBox(int popupRowHeight = 11);
    ~ProducerClassicComboBox() override;
    void showPopup() override;
    int popupRowHeight() const { return popupRowHeight_; }
    juce::Font getDisplayFont(juce::StringRef text) const;
    ValuePainter paintValue;
    juce::Colour focusedValueBackground{0xff0066b8};
    juce::Colour popupSelectionBackground{0xff0066b8};
    bool highlightValueWhilePopupOpen = true;
    bool useJapaneseTextSize = false;

protected:
    bool keyPressed(const juce::KeyPress&) override;

private:
    const int popupRowHeight_;
};

class ProducerListComboBox : public ProducerClassicComboBox {
public:
    enum class PopupStyle { standard, compact };
    ProducerListComboBox(int rowHeight, int visibleRows, bool alignSelectedAtTop = false);
    ~ProducerListComboBox() override;
    void showPopup() override;
    void dismissList();
    bool fitPopupWidth = false;
    bool keepSelectionOnEscape = false;
    bool applySelectionWhileOpen = false;
    bool closeOnSelectionChange = false;
    bool embedPopupWhenFits = false;
    int emptyPopupHeight = 0;
    PopupStyle popupStyle = PopupStyle::standard;
    std::function<bool()> canChoose;
    std::function<void(int)> onChoose;

protected:
    void mouseDown(const juce::MouseEvent&) override;

private:
    class ChoiceList;
    std::unique_ptr<ChoiceList> choices_;
    const int rowHeight_, visibleRows_;
    const bool alignSelectedAtTop_;
};

class ProducerToolbarComboBox : public ProducerListComboBox {
public:
    static constexpr int height = 19;

    ProducerToolbarComboBox() : ProducerListComboBox(13, 6) { fitPopupWidth = true; }
};

class ProducerSpinButton final : public juce::Button {
public:
    explicit ProducerSpinButton(bool increase, bool activateWithSpace = false);

private:
    bool keyPressed(const juce::KeyPress&) override;
    void paintButton(juce::Graphics&, bool over, bool down) override;
    const bool increase_;
    const bool activateWithSpace_;
};

class ProducerDisclosureButton final : public juce::Button {
public:
    explicit ProducerDisclosureButton(const char* name = "Sequence Part") : Button(name) { setMouseClickGrabsKeyboardFocus(false); }

    static void paintFace(juce::Graphics&, juce::Rectangle<int> face, bool expanded, bool down = false);

private:
    void paintButton(juce::Graphics&, bool over, bool down) override;

    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::spaceKey) {
            triggerClick();
            return true;
        }
        return Button::keyPressed(key);
    }
};
class ProducerVariationButton final : public juce::TextButton {
public:
    bool pattern=false;
    std::function<void(juce::Point<int>)> showMenu;
    int clickCount() const noexcept {return clickCount_;}
    juce::Point<int> clickPosition() const noexcept {return clickPosition_;}
    bool soloClick() const noexcept {return clickCount()==2;}
    void setPatternContent(bool hasNotes,bool disabled){
        hasNotes_=hasNotes;
        playbackDisabled_=disabled;
        updateDescription();
    }
    void setPlaying(bool playing){
        if(playing_==playing)return;
        playing_=playing;
        updateDescription();
        repaint();
    }
private:
    void updateDescription(){
        if(!pattern){setDescription(playing_?"Playing":juce::String{});return;}
        juce::String description=hasNotes_?"Contains notes":"Empty variation";
        if(playbackDisabled_)description+=". Playback disabled";
        if(playing_)description+=". Playing";
        setDescription(description);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if(!showMenu||!e.mods.isPopupMenu())juce::TextButton::mouseDown(e);
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if(showMenu&&e.mods.isPopupMenu()){
            showMenu(e.getScreenPosition());
            return;
        }
        clickCount_=e.getNumberOfClicks();
        clickPosition_=e.getMouseDownPosition();
        juce::TextButton::mouseUp(e);
        clickCount_=0;
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(showMenu&&key==juce::KeyPress::spaceKey){
            triggerClick();
            return true;
        }
        if(showMenu&&key==juce::KeyPress(juce::KeyPress::F10Key,juce::ModifierKeys::shiftModifier,0)){
            showMenu(localPointToGlobal(getLocalBounds().getBottomLeft()));
            return true;
        }
        return juce::TextButton::keyPressed(key);
    }
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        getLookAndFeel().drawButtonBackground(g,*this,findColour(buttonColourId),over,down);
        if(getToggleState()&&isEnabled()){
            g.setColour(juce::Colour(pattern?0xffa8a8a8:0xffa9bed7));
            g.fillRect(getLocalBounds().reduced(2));
        }
        if(playbackDisabled_){
            g.setColour(juce::Colour(getToggleState()?0xff676767:0xff999999));
            const auto inside=getLocalBounds().reduced(2);
            for(int y=inside.getY();y<inside.getBottom();++y)
                for(int x=inside.getX()+(y&1);x<inside.getRight();x+=2)g.fillRect(x,y,1,1);
        }
        auto numberArea=getLocalBounds();
        if(pattern&&numberArea.getHeight()>=28){
            numberArea=numberArea.withHeight(numberArea.getHeight()/2);
            const auto detail=getLocalBounds().withTrimmedTop(numberArea.getHeight()).reduced(2);
            g.setColour(juce::Colour(0xffdedede));
            g.fillRect(detail);
            g.setColour(juce::Colour(0xff555555));
            g.drawHorizontalLine(numberArea.getBottom(),1,static_cast<float>(getWidth()-1));
            if(hasNotes_)
                for(int y=detail.getY();y<detail.getBottom();++y)
                    for(int x=detail.getX()+(y&1);x<detail.getRight();x+=2)g.fillRect(x,y,1,1);
        }
        const auto ink=playing_?juce::Colour(0xffb90000):findColour(getToggleState()?textColourOnId:textColourOffId);
        g.setColour(ink.withMultipliedAlpha(isEnabled()?1.0f:0.4f));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText(getButtonText(),numberArea.translated(down?1:0,down?1:0),
            juce::Justification::centred,false);
        if(hasKeyboardFocus(false))drawProducerFocusDots(g,getLocalBounds().reduced(2));
    }
    int clickCount_=0;
    juce::Point<int> clickPosition_;
    bool playing_=false,hasNotes_=false,playbackDisabled_=false;
};

class ProducerChoiceList final : public juce::ListBox {
public:
    ProducerChoiceList(const juce::String& name, juce::ListBoxModel* model);
    void useCompactScrollbar(const juce::String& title);

private:
    void paintOverChildren(juce::Graphics&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
};

class ProducerCheckBox final : public juce::ToggleButton {
public:
    explicit ProducerCheckBox(const juce::String& label = {});
    void setMixed(bool);
    bool useEnabledColoursWhenDisabled = false;
    bool useJapaneseTextSize = false;

private:
    bool mixed_ = false;
    void paintButton(juce::Graphics&, bool over, bool down) override;
    bool keyPressed(const juce::KeyPress&) override;
};

class ProducerRadioButton final : public juce::ToggleButton {
public:
    explicit ProducerRadioButton(const juce::String& label);
    std::function<void(int)> moveSelection;

private:
    bool keyPressed(const juce::KeyPress&) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    void paintButton(juce::Graphics&, bool over, bool down) override;
};

class ProducerToolbarButton : public juce::TextButton {
public:
    enum class Icon { none, newFile, openFile, insertFiles, save, saveAs, cascade, tileHorizontal, tileVertical,
                      properties, zoomIn, zoomOut, projectTree, addBookmark, deleteBookmark, deleteAllBookmarks,
                      fromStart, play, stop, stopAtBoundary, record, stopRecording, transition,
                      browse, waveCapture, midiCapture, allNotesOff,
                      metronome, playCursor, midiMonitor, midiPerformance,
                      addDlsConditions, deleteDlsConditions, editDlsConditions, settings };

    explicit ProducerToolbarButton(const juce::String& label, Icon icon = Icon::none);
    void setIcon(Icon icon);
    void setRetainIconColoursWhenDisabled(bool retain);

protected:
    virtual bool isPrimaryActionEnabled() const { return isEnabled(); }

private:
    void paintButton(juce::Graphics&, bool over, bool down) override;
    Icon icon_;
    bool retainIconColoursWhenDisabled_ = false;
};

class ProducerScrollBar final : public juce::ScrollBar {
public:
    explicit ProducerScrollBar(bool isVertical, int minimumThumbSize = 0, double pageFraction = 1.0);
    int minimumThumbSize() const noexcept { return minimumThumbSize_; }

private:
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void repeatPageClick();
    bool startPageClick(const juce::MouseEvent&);
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    const int minimumThumbSize_;
    const double pageFraction_;
    std::optional<juce::MouseEvent> pageClick_;
    juce::TimedCallback pageRepeat_{[this]{repeatPageClick();}};
};

class ProducerLook : public juce::LookAndFeel_V2 {
public:
    static constexpr int classicScrollbarThickness = 17;
    ProducerLook();
    std::unique_ptr<juce::AlertWindow> createAlertWindowForOptions(const juce::MessageBoxOptions&) override;
    std::unique_ptr<juce::LowLevelGraphicsContext> createGraphicsContext(
        const juce::Image&, juce::Point<int>, const juce::RectangleList<int>&) override;
    void useClassicScrollbar(juce::ScrollBar&);
    juce::Font getTextButtonFont(juce::TextButton&,int) override;
    juce::Font getLabelFont(juce::Label&) override;
    void drawLabel(juce::Graphics&, juce::Label&) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawTabButton(juce::TabBarButton&, juce::Graphics&, bool over, bool down) override;
    void fillTextEditorBackground(juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawTextEditorOutline(juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawProgressBar(juce::Graphics&, juce::ProgressBar&, int width, int height,
                         double progress, const juce::String& text) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                          float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawMenuBarBackground(juce::Graphics&,int,int,bool,juce::MenuBarComponent&) override;
    juce::Font getMenuBarFont(juce::MenuBarComponent&,int,const juce::String&) override;
    void preparePopupMenuWindow(juce::Component&) override;
    int getMenuBarItemWidth(juce::MenuBarComponent&,int,const juce::String&) override;
    void drawMenuBarItem(juce::Graphics&,int,int,int,const juce::String&,bool,bool,bool,juce::MenuBarComponent&) override;
    void getIdealPopupMenuItemSizeWithOptions(const juce::String&, bool, int, int&, int&,
                                             const juce::PopupMenu::Options&) override;
    void drawPopupMenuBackgroundWithOptions(juce::Graphics&, int, int,
                                             const juce::PopupMenu::Options&) override;
    void drawPopupMenuItemWithOptions(juce::Graphics&, const juce::Rectangle<int>&, bool,
                                      const juce::PopupMenu::Item&, const juce::PopupMenu::Options&) override;
    int getScrollbarButtonSize(juce::ScrollBar&) override;
    int getMinimumScrollbarThumbSize(juce::ScrollBar&) override;
    void drawScrollbarButton(juce::Graphics&,juce::ScrollBar&,int,int,int,bool,bool,bool) override;
    void drawScrollbar(juce::Graphics&,juce::ScrollBar&,int,int,int,int,bool,int,int,bool,bool) override;
    juce::Button* createDocumentWindowButton(int) override;
    juce::Button* createRestoreWindowButton();
    static std::unique_ptr<juce::Drawable> createWindowControlIcon(int type, bool restore = false, bool enabled = true);
    void positionDocumentWindowButtons(juce::DocumentWindow&,int,int,int,int,juce::Button*,juce::Button*,juce::Button*,bool) override;
    void drawDocumentWindowTitleBar(juce::DocumentWindow&,juce::Graphics&,int,int,int,int,const juce::Image*,bool) override;
    void drawResizableWindowBorder(juce::Graphics&, int, int, const juce::BorderSize<int>&,
                                   juce::ResizableWindow&) override;
};

class ProducerMenuLook : public juce::LookAndFeel_V2 {
public:
    enum class Scope { menuBar, popupAndSubmenus };
    enum class SubmenuArrow { triangle, chevron };
    enum class Density { standard, compact };
    explicit ProducerMenuLook(int width, Scope scope = Scope::menuBar, float textHeight = 13.0f,
                              SubmenuArrow submenuArrow = SubmenuArrow::triangle, int borderSize = 2,
                              Density density = Density::standard)
        : minimumMenuWidth(width), scope(scope), textHeight(textHeight), submenuArrow(submenuArrow),
          borderSize(borderSize), compact(density == Density::compact) {}
    int getPopupMenuBorderSize() override { return borderSize; }
    int getMenuWindowFlags() override;
    int getPopupMenuBorderSizeWithOptions(const juce::PopupMenu::Options&) override;
    juce::Component* getParentComponentForMenuOptions(const juce::PopupMenu::Options&) override;
    void preparePopupMenuWindow(juce::Component&) override;
    std::unique_ptr<juce::LowLevelGraphicsContext> createGraphicsContext(
        const juce::Image&, juce::Point<int>, const juce::RectangleList<int>&) override;
    void getIdealPopupMenuItemSizeWithOptions(const juce::String&, bool, int, int&, int&,
                                             const juce::PopupMenu::Options&) override;
    void drawPopupMenuBackgroundWithOptions(juce::Graphics&, int, int,
                                             const juce::PopupMenu::Options&) override;
    void drawResizableFrame(juce::Graphics&, int, int, const juce::BorderSize<int>&) override;
    void drawPopupMenuItemWithOptions(juce::Graphics&, const juce::Rectangle<int>&, bool,
                                      const juce::PopupMenu::Item&, const juce::PopupMenu::Options&) override;
    bool useJapaneseTextSize = false;

private:
    void drawClassicPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>&, bool,
                                  const juce::PopupMenu::Item&);
    bool usesProducerStyle(const juce::PopupMenu::Options&) const;
    juce::Font getItemFont(juce::StringRef text) const;
    const int minimumMenuWidth;
    const Scope scope;
    const float textHeight;
    const SubmenuArrow submenuArrow;
    const int borderSize;
    const bool compact;
};
