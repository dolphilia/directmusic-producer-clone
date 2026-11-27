#include "ProducerLook.h"
#include "IconAssets.h"
#include <bit>

float producerJapaneseTextHeight(juce::StringRef text, float defaultHeight, float japaneseHeight) {
    for(auto characters=text.text;!characters.isEmpty();){
        const auto ch=characters.getAndAdvance();
        if((ch>=0x3040&&ch<=0x30ff)||(ch>=0x3400&&ch<=0x9fff)||(ch>=0xf900&&ch<=0xfaff)
            ||(ch>=0xff66&&ch<=0xff9f))return japaneseHeight;
    }
    return defaultHeight;
}

namespace {
juce::Font controlTextFont(juce::StringRef text,bool useJapaneseTextSize) {
    const bool japanese=useJapaneseTextSize||juce::LocalisedStrings::getCurrentMappings()!=nullptr;
    return juce::Font(juce::FontOptions(japanese?producerJapaneseTextHeight(text,11.0f,9.0f):11.0f));
}
}

void drawProducerBeatDivision(juce::Graphics& g, juce::Rectangle<int> area, int count, int denominator, juce::Colour ink) {
    const juce::Graphics::ScopedSaveState saved(g);
    const int x = area.getX() + 3, y = area.getCentreY();
    const auto number = juce::String(count);
    if (count < 1 || count > 9) {
        g.drawFittedText(number, area.reduced(2, 0), juce::Justification::centred, 1);
    } else if ((count & (count - 1)) || (denominator == 8 && count >= 3)) {
        desktop::drawControlIcon(g, "beat-tuplet", x, y, ink);
        g.setFont(juce::FontOptions(9.0f));
        g.drawText(number, x, y - 7, 16, 11, juce::Justification::centred);
    } else {
        const int unit = denominator * count;
        constexpr const char* flagged[]{"beat-quarter", "beat-eighth", "beat-sixteenth", "beat-thirty-second"};
        const int flags = std::clamp(std::bit_width(static_cast<unsigned>(unit)) - 3, 0, 3);
        const auto* name = unit < 2 ? "beat-whole" : unit < 4 ? "beat-half" : flagged[flags];
        desktop::drawControlIcon(g, name, x, y - 7, ink);
    }
}

void drawProducerFocusDots(juce::Graphics& g, juce::Rectangle<int> bounds) {
    for (int x = bounds.getX(); x < bounds.getRight(); x += 2) {
        g.fillRect(x, bounds.getY(), 1, 1);
        g.fillRect(x, bounds.getBottom() - 1, 1, 1);
    }
    for (int y = bounds.getY() + 2; y < bounds.getBottom() - 1; y += 2) {
        g.fillRect(bounds.getX(), y, 1, 1);
        g.fillRect(bounds.getRight() - 1, y, 1, 1);
    }
}

void drawProducerBevelEdges(juce::Graphics& g, juce::Rectangle<int> bounds,
                            juce::Colour topLeft, juce::Colour bottomRight) {
    g.setColour(topLeft);
    g.fillRect(bounds.withHeight(1));
    g.fillRect(bounds.withWidth(1));
    g.setColour(bottomRight);
    g.fillRect(bounds.withTop(bounds.getBottom() - 1));
    g.fillRect(bounds.withLeft(bounds.getRight() - 1).withTrimmedTop(1));
}

void drawProducerPropertyPage(juce::Graphics& g, const juce::TabbedButtonBar& tabs, int bottom) {
    const auto frame = tabs.getBounds().withTop(tabs.getBottom() - 1).withBottom(bottom);
    if (frame.isEmpty()) return;
    g.setColour(ProducerPropertyTabLook::pageColour());
    g.fillRect(frame);
    drawProducerBevelEdges(g, frame, juce::Colours::white, juce::Colour(0xffa0a0a0));
}

int ProducerPropertyTabLook::getTabButtonBestWidth(juce::TabBarButton& button, int) {
    const auto& caption = button.getButtonText();
    const juce::Font font(juce::FontOptions(producerJapaneseTextHeight(caption, 12.0f, 11.0f)));
    return std::max(42, juce::GlyphArrangement::getStringWidthInt(font, caption) + 2 * captionInset + 3);
}

void ProducerPropertyTabLook::drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics& g,
                                                           int width, int height) {
    g.setColour(juce::Colours::white);
    g.fillRect(0, height - 1, width, 1);
}

void ProducerPropertyTabLook::drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool, bool down) {
    const bool selected = button.isFrontTab();
    const auto bounds = button.getLocalBounds().withTrimmedTop(selected ? 0 : 2)
        .withTrimmedBottom(selected ? 0 : 1);
    const int y = bounds.getY(), right = bounds.getRight(), bottom = bounds.getBottom();
    g.setColour(down ? pageColour().darker(0.06f) : pageColour());
    g.fillRect(bounds.withTrimmedTop(1).reduced(1, 0));
    g.setColour(juce::Colours::white);
    g.fillRect(2, y, right - 4, 1);
    g.fillRect(0, y + 2, 1, bottom - y - 2);
    g.fillRect(1, y + 1, 1, 1);
    g.setColour(juce::Colour(0xffa0a0a0));
    g.fillRect(right - 2, y + 1, 1, bottom - y - 1);
    g.setColour(juce::Colour(0xff707070));
    g.fillRect(right - 1, y + 2, 1, bottom - y - 2);
    g.setColour(button.isEnabled() ? juce::Colours::black : juce::Colours::grey);
    g.setFont(juce::FontOptions(producerJapaneseTextHeight(button.getButtonText(), 12.0f, 11.0f)));
    g.drawText(button.getButtonText(), bounds.reduced(captionInset, 1), juce::Justification::centredLeft);

    if (button.hasKeyboardFocus(false)) drawProducerFocusDots(g, bounds.reduced(2, 2));
}

namespace {
constexpr int propertyPagesSideMargin = 5;
constexpr int propertyPagesVerticalMargin = 4;
}

ProducerPropertyPages::ProducerPropertyPages() : TabbedComponent(juce::TabbedButtonBar::TabsAtTop) {
    setTabBarDepth(23);
    getTabbedButtonBar().setLookAndFeel(&tabLook_);
}

ProducerPropertyPages::~ProducerPropertyPages() {
    getTabbedButtonBar().setLookAndFeel(nullptr);
}

void ProducerPropertyPages::addPropertyPage(const juce::String& caption, juce::Component& page) {
    addTab(caption, ProducerPropertyTabLook::pageColour(), &page, false);
}

void ProducerPropertyPages::resized() {
    auto area = getLocalBounds().reduced(propertyPagesSideMargin, propertyPagesVerticalMargin);
    getTabbedButtonBar().setBounds(area.removeFromTop(getTabBarDepth()));
    const auto content = area.reduced(1, 0).withTrimmedBottom(1);
    for (int i = 0; i < getNumTabs(); ++i)
        if (auto* page = getTabContentComponent(i))
            page->setBounds(content);
}

void ProducerPropertyPages::paint(juce::Graphics& g) {
    drawProducerPropertyPage(g, getTabbedButtonBar(), getHeight() - propertyPagesVerticalMargin);
}

namespace {
void paintButtonFace(juce::Graphics& g, juce::Rectangle<int> bounds, bool down,
                     bool highlighted = false, bool isDefault = false) {
    const auto face = bounds.reduced(1);
    g.setColour(juce::Colour(down ? 0xffdadada : highlighted ? 0xfff5f5f5 : 0xffededed));
    g.fillRect(bounds);
    g.setColour(juce::Colour(down ? 0xff777777 : 0xffffffff));
    g.fillRect(face.withHeight(1));
    g.fillRect(face.withWidth(1));
    g.setColour(juce::Colour(down ? 0xffffffff : 0xff707070));
    g.fillRect(face.withTop(face.getBottom() - 1));
    g.fillRect(face.withLeft(face.getRight() - 1));

    g.setColour(juce::Colour(isDefault ? 0xff202020 : 0xffa0a0a0));
    g.drawRect(bounds);
}
}

ProducerDialogButton::ProducerDialogButton(const juce::String& label) : TextButton(label) {}

void ProducerDialogButton::paintButton(juce::Graphics& g, bool, bool down) {
    const auto bounds = getLocalBounds();
    paintButtonFace(g, bounds, down, false, isEnabled() && isDefault && isDefault());
    g.setColour(isEnabled() ? juce::Colours::black : juce::Colours::grey);
    g.setFont(controlTextFont(getButtonText(),useJapaneseTextSize));
    const auto labelBounds = bounds.translated(down ? 1 : 0, down ? 1 : 0);
    if (paintLabel) paintLabel(g, labelBounds);
    else g.drawText(getButtonText(), labelBounds, juce::Justification::centred);
    if (hasKeyboardFocus(false)) drawProducerFocusDots(g, bounds.reduced(4, 3));
}

bool ProducerDialogButton::keyPressed(const juce::KeyPress& key) {
    if (key == juce::KeyPress::spaceKey) {
        triggerClick();
        return true;
    }
    return TextButton::keyPressed(key);
}

void ProducerDialogButton::focusGained(FocusChangeType cause) {
    TextButton::focusGained(cause);
    if (auto* parent = getParentComponent()) parent->repaint();
}

void ProducerDialogButton::focusLost(FocusChangeType cause) {
    TextButton::focusLost(cause);
    if (auto* parent = getParentComponent()) parent->repaint();
}

void drawProducerInsetTextFrame(juce::Graphics& g, juce::Rectangle<int> bounds, bool enabled) {
    g.setColour(juce::Colour(enabled ? 0xff737373 : 0xffa5a5a5));
    g.fillRect(bounds.withHeight(1));
    g.fillRect(bounds.withWidth(1));
    g.setColour(juce::Colours::white);
    g.fillRect(bounds.withTop(bounds.getBottom() - 1));
}

void ProducerInsetTextEditor::paintOverChildren(juce::Graphics& g) {
    drawProducerInsetTextFrame(g, getLocalBounds(), isEnabled());
}

void ProducerTableHeaderLook::drawTableHeaderBackground(juce::Graphics& g, juce::TableHeaderComponent& header) {
    g.fillAll(juce::Colour(0xffeeeeee));
    g.setColour(juce::Colour(0xff777777));
    g.fillRect(header.getLocalBounds().removeFromBottom(1));
}

void ProducerTableHeaderLook::drawTableHeaderColumn(juce::Graphics& g, juce::TableHeaderComponent&,
                                                    const juce::String& name, int, int width, int height,
                                                    bool over, bool down, int) {
    if(over||down){
        g.setColour(juce::Colour(down?0xffd4d0c8:0xffe5e5e5));
        g.fillRect(0,0,width,height-1);
    }
    g.setColour(juce::Colours::black);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(name,3,0,std::max(0,width-5),height,juce::Justification::centredLeft,true);
}

namespace {
class ClassicComboLook final : public juce::LookAndFeel_V2 {
    static constexpr int itemHeight = 11;
    static constexpr int border = 1;
    static juce::Font font(const juce::Component* owner,juce::StringRef text) {
        if(const auto* classic=dynamic_cast<const ProducerClassicComboBox*>(owner))
            return classic->getDisplayFont(text);
        return controlTextFont(text,false);
    }

    juce::Font getComboBoxFont(juce::ComboBox& box) override { return font(&box,box.getText()); }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override {
        LookAndFeel_V2::positionComboBoxText(box, label);
        if (box.isTextEditable()) {
            label.setBounds(1, 1, std::max(0, box.getWidth() - 17), box.getHeight() - 2);
            label.setColour(juce::Label::textWhenEditingColourId, juce::Colours::black);
            label.setColour(juce::Label::backgroundWhenEditingColourId, juce::Colours::white);
        }
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool down,
                      int, int, int, int, juce::ComboBox& box) override {
        const juce::Rectangle<int> bounds(0, 0, width, height);
        const auto inner = bounds.reduced(1);
        const auto button = inner.withLeft(inner.getRight() - 15);
        const auto text = inner.withRight(button.getX()).reduced(1, 1);
        const bool enabled = box.isEnabled();
        const auto* classic = dynamic_cast<const ProducerClassicComboBox*>(&box);
        const bool popupOpen = box.isPopupActive();
        const bool focused = enabled && box.hasKeyboardFocus(false)
            && (!popupOpen || !classic || classic->highlightValueWhilePopupOpen);
        const bool pressed = down || popupOpen;
        const auto background=juce::ComboBox::backgroundColourId;
        g.fillAll(box.isColourSpecified(background)?box.findColour(background):
                  enabled?juce::Colours::white:juce::Colour(0xfff0f0f0));
        g.setColour(juce::Colour(0xff888888));
        g.drawRect(bounds);
        g.setColour(juce::Colour(pressed ? 0xffd5d5d5 : 0xffededed));
        g.fillRect(button);
        g.setColour(juce::Colour(pressed ? 0xff777777 : 0xffffffff));
        g.fillRect(button.withHeight(1));
        g.fillRect(button.withWidth(1));
        g.setColour(juce::Colour(pressed ? 0xffffffff : 0xff777777));
        g.fillRect(button.withLeft(button.getRight() - 1));
        g.fillRect(button.withTop(button.getBottom() - 1));

        if (focused) {
            g.setColour(classic ? classic->focusedValueBackground : juce::Colour(0xff0066b8));
            g.fillRect(text);
        }
        const auto textInk = !enabled ? juce::Colours::grey : focused ? juce::Colours::white : juce::Colours::black;
        g.setColour(textInk);
        g.setFont(font(&box,box.getText()));
        if(classic&&classic->paintValue)
            classic->paintValue(g,text,box.getText(),textInk);
        else
            g.drawFittedText(box.getText(), text.reduced(1, 0), juce::Justification::centredLeft, 1);
        if (focused && !box.isPopupActive()) drawProducerFocusDots(g, text);

        const auto arrow = juce::ComboBox::arrowColourId;
        const auto ink = box.isColourSpecified(arrow) ? box.findColour(arrow)
            : enabled ? juce::Colours::black : juce::Colours::grey;
        desktop::drawControlIcon(g, "combo-arrow", button.getCentreX() - 2, button.getCentreY() - 1, ink);
    }

    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox& box, juce::Label&) override {
        const auto* classic = dynamic_cast<const ProducerClassicComboBox*>(&box);
        const int rowHeight = classic ? classic->popupRowHeight() : itemHeight;
        auto options = juce::PopupMenu::Options().withTargetComponent(&box)
            .withInitiallySelectedItem(box.getSelectedId()).withMinimumWidth(box.getWidth())
            .withMaximumNumColumns(1).withStandardItemHeight(rowHeight);
        const auto target = box.getScreenBounds();
        const juce::Rectangle<int> drop(target.getX(), target.getBottom(),
            target.getWidth(), box.getNumItems() * rowHeight + 2 * border);
        auto* window = box.getTopLevelComponent();
        if (window->getScreenBounds().contains(drop)) options = options.withParentComponent(window);
        return options;
    }

    int getPopupMenuBorderSizeWithOptions(const juce::PopupMenu::Options&) override { return border; }

    void getIdealPopupMenuItemSizeWithOptions(const juce::String& text, bool, int, int& width, int& height,
                                              const juce::PopupMenu::Options& options) override {
        width = juce::GlyphArrangement::getStringWidthInt(font(options.getTargetComponent(),text), text) + 4;
        height = options.getStandardItemHeight() > 0 ? options.getStandardItemHeight() : itemHeight;
    }

    void drawPopupMenuBackgroundWithOptions(juce::Graphics& g, int width, int height,
                                             const juce::PopupMenu::Options&) override {
        g.fillAll(juce::Colours::white);
        g.setColour(juce::Colour(0xff757575));
        g.drawRect(0, 0, width, height);
    }

    void drawPopupMenuItemWithOptions(juce::Graphics& g, const juce::Rectangle<int>& area,
                                       bool highlighted, const juce::PopupMenu::Item& item,
                                       const juce::PopupMenu::Options& options) override {
        if (highlighted) {
            const auto* classic = dynamic_cast<const ProducerClassicComboBox*>(options.getTargetComponent());
            g.setColour(classic ? classic->popupSelectionBackground : juce::Colour(0xff0066b8));
            g.fillRect(area);
        }
        g.setColour(item.isEnabled ? (highlighted ? juce::Colours::white : juce::Colours::black) : juce::Colours::grey);
        g.setFont(font(options.getTargetComponent(),item.text));
        g.drawText(item.text, area.withTrimmedLeft(1), juce::Justification::centredLeft);
    }
};
}

ProducerClassicComboBox::ProducerClassicComboBox(int popupRowHeight) : popupRowHeight_(popupRowHeight) {
    static ClassicComboLook look;
    setLookAndFeel(&look);
    setColour(textColourId, juce::Colours::transparentBlack);
}

ProducerClassicComboBox::~ProducerClassicComboBox() { setLookAndFeel(nullptr); }

juce::Font ProducerClassicComboBox::getDisplayFont(juce::StringRef text) const {
    return controlTextFont(text,useJapaneseTextSize);
}

void ProducerClassicComboBox::showPopup() {
    juce::ComboBox::showPopup();
    if (!highlightValueWhilePopupOpen) repaint();
}

bool ProducerClassicComboBox::keyPressed(const juce::KeyPress& key) {
    const auto mods = key.getModifiers();
    if (key == juce::KeyPress::spaceKey || key == juce::KeyPress::F4Key ||
        (key.isKeyCode(juce::KeyPress::downKey) && mods == juce::ModifierKeys::altModifier)) {
        if (!isPopupActive()) showPopup();
        return true;
    }
    return ComboBox::keyPressed(key);
}

namespace {
class CompactListScrollLook final : public juce::LookAndFeel_V2 {
public:
    static constexpr int width = 17;

private:
    int getScrollbarButtonSize(juce::ScrollBar&) override { return 19; }
    int getMinimumScrollbarThumbSize(juce::ScrollBar&) override { return 12; }

    void drawScrollbar(juce::Graphics& g, juce::ScrollBar& bar, int x, int y, int w, int h,
                       bool, int thumbStart, int thumbSize, bool over, bool down) override {
        g.setColour(juce::Colour(0xfff0f0f0));
        g.fillRect(x, y, w, h);
        const juce::Rectangle<int> thumb(x, thumbStart, w, thumbSize);
        const bool overThumb = over && thumb.contains(bar.getMouseXYRelative());
        g.setColour(juce::Colour(down ? 0xff505050 : overThumb ? 0xff707070 : 0xff868686));
        g.fillRect(thumb.withSizeKeepingCentre(overThumb || down ? 5 : 2, thumbSize));
    }

    void drawScrollbarButton(juce::Graphics& g, juce::ScrollBar&, int w, int h,
                             int direction, bool, bool over, bool down) override {
        g.fillAll(juce::Colour(down ? 0xffcccccc : over ? 0xffe0e0e0 : 0xfff0f0f0));
        if (over || down) {
            const auto x = w * 0.5f, y = h * 0.5f;
            desktop::drawControlIcon(g, direction == 2 ? "list-scroll-down" : "list-scroll-up", x - 4, y - 4);
        }
    }
};
}

class ProducerListComboBox::ChoiceList final : public juce::Component, private juce::ListBoxModel {
public:
    ChoiceList(ProducerListComboBox& selector, int rowHeight, int visibleRows, bool alignSelectedAtTop)
        : selector_(selector), compact_(selector.popupStyle == PopupStyle::compact) {
        const int items = selector.getNumItems();
        const int height = items == 0 ? selector.emptyPopupHeight : std::min(visibleRows, items) * rowHeight + 2;
        const auto anchor = selector.getScreenBounds();
        const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(anchor);
        const auto available = display ? display->userBounds.getSmallestIntegerContainer() : anchor.expanded(0, height);
        auto width = anchor.getWidth() + (compact_ ? 2 : 0);
        if (selector.fitPopupWidth) {
            for (int row = 0; row < selector.getNumItems(); ++row) {
                const auto text=selector.getItemText(row);
                width = std::max(width, juce::GlyphArrangement::getStringWidthInt(selector.getDisplayFont(text),text) + 24);
            }
        }
        if (compact_ || selector.fitPopupWidth) width = std::min(width, available.getWidth());
        const auto y = anchor.getBottom() + height <= available.getBottom() ? anchor.getBottom() : anchor.getY() - height;
        const auto x = compact_ || selector.fitPopupWidth
            ? std::clamp(anchor.getX(), available.getX(), available.getRight() - width) : anchor.getX();
        const juce::Rectangle<int> popupBounds(x, std::max(y, available.getY()), width, height);
        auto* window = selector.getTopLevelComponent();
        const bool embed = selector.embedPopupWhenFits && window->getScreenBounds().contains(popupBounds);
        setBounds(embed ? window->getLocalArea(nullptr, popupBounds) : popupBounds);
        setLookAndFeel(&selector.getParentComponent()->getLookAndFeel());
        setOpaque(true);
        list_.setName(selector.getTitle() + " choices");
        list_.setRowHeight(rowHeight);
        list_.setOutlineThickness(1);
        list_.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff757575));
        list_.setColour(juce::ListBox::backgroundColourId, juce::Colours::white);
        if (compact_) {
            static CompactListScrollLook scrollLook;
            list_.setTitle(list_.getName());
            list_.getViewport()->setScrollBarThickness(CompactListScrollLook::width);
            auto& scroll = list_.getViewport()->getVerticalScrollBar();
            scroll.setTitle(selector.getTitle() + " scroll position");
            scroll.setLookAndFeel(&scrollLook);
        }
        list_.updateContent();
        list_.selectRow(selector.getSelectedItemIndex());
        addAndMakeVisible(list_);
        list_.setBounds(getLocalBounds());
        if (const auto selected = list_.getSelectedRow(); selected >= 0) {
            if (alignSelectedAtTop) list_.getViewport()->setViewPosition(0, selected * rowHeight);
            else if (compact_) list_.scrollToEnsureRowIsOnscreen(selected);
        }
        if (embed) {
            setAlwaysOnTop(true);
            window->addAndMakeVisible(this);
        } else {
            addToDesktop(juce::ComponentPeer::windowIsTemporary);
        }
    }

    ~ChoiceList() override {
        if (compact_) list_.getViewport()->getVerticalScrollBar().setLookAndFeel(nullptr);
        list_.setModel(nullptr);
    }
    void focusList() { list_.grabKeyboardFocus(); }

private:
    int getNumRows() override { return selector_.getNumItems(); }
    void paintListBoxItem(int row, juce::Graphics& g, int width, int rowSize, bool selected) override {
        if (selected) g.fillAll(compact_ ? juce::Colour(0xff0078d7)
                                       : selector_.paintValue ? juce::Colour(0xff000e26)
                                                              : selector_.popupSelectionBackground);
        const bool enabled = enabledItem(row) != 0;
        const auto ink = enabled ? (selected ? juce::Colours::white : juce::Colours::black)
                                 : (selected ? juce::Colours::lightgrey : juce::Colours::dimgrey);
        g.setColour(ink);
        const auto text=selector_.getItemText(row);
        g.setFont(selector_.getDisplayFont(text));
        if(selector_.paintValue){
            const juce::Rectangle<int> area{2,0,width-4,rowSize};
            selector_.paintValue(g,area,text,ink);
            if(selected)drawProducerFocusDots(g,area.reduced(1));
        }else{
            const auto inset = compact_ ? 1 : 2;
            g.drawText(text, inset, 0, width - 2 * inset, rowSize, juce::Justification::centredLeft);
            if (selected && (compact_ || selector_.keepSelectionOnEscape)) {
                if (compact_) g.setColour(juce::Colour(0xffb9dcf8));
                const auto borderInset = compact_ ? 0 : 1;
                drawProducerFocusDots(g, {borderInset, 0, width - 2 * borderInset, rowSize});
            }
        }
    }
    juce::String getNameForRow(int row) override {
        const auto name = selector_.getItemText(row);
        return enabledItem(row) != 0 ? name : name + ", unavailable";
    }
    void selectedRowsChanged(int row) override {
        if (const auto choice = enabledItem(row)) {
            if (selector_.closeOnSelectionChange && isCurrentlyModal())
                exitModalState(choice);
            else if (selector_.applySelectionWhileOpen)
                selector_.setSelectedId(choice, juce::sendNotificationSync);
        }
    }
    void listBoxItemClicked(int row, const juce::MouseEvent&) override { returnKeyPressed(row); }
    void returnKeyPressed(int row) override {
        if(const auto choice=enabledItem(row))exitModalState(choice);
    }
    bool canModalEventBeSentToComponent(const juce::Component* target) override {
        return target == &selector_ || selector_.isParentOf(target);
    }
    void inputAttemptWhenModal() override { exitModalState(0); }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key != juce::KeyPress::escapeKey) return false;
        const auto row=list_.getSelectedRow();
        const bool changed=selector_.keepSelectionOnEscape&&row!=selector_.getSelectedItemIndex();
        exitModalState(changed?enabledItem(row):0);
        return true;
    }
    int enabledItem(int row) const {
        if(row<0||row>=selector_.getNumItems()||(selector_.canChoose&&!selector_.canChoose()))return 0;
        const auto id=selector_.getItemId(row);
        return selector_.isItemEnabled(id)?id:0;
    }

    ProducerListComboBox& selector_;
    const bool compact_;
    juce::ListBox list_{"", this};
};

ProducerListComboBox::ProducerListComboBox(int rowHeight, int visibleRows, bool alignSelectedAtTop)
    : rowHeight_(rowHeight), visibleRows_(visibleRows), alignSelectedAtTop_(alignSelectedAtTop) {}

ProducerListComboBox::~ProducerListComboBox() = default;

void ProducerListComboBox::mouseDown(const juce::MouseEvent& event) {
    if (!isEnabled() || !event.mods.isLeftButtonDown() || event.mods.isPopupMenu()) return;
    if (choices_ && choices_->isVisible()) {
        dismissList();
        return;
    }
    // Leaving ComboBox's own mouse press state untouched prevents a second popup on release.
    if (event.eventComponent == this || !isTextEditable())
        ComboBox::keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
}

void ProducerListComboBox::dismissList() {
    if (choices_ && choices_->isVisible()) {
        choices_->exitModalState(0);
        choices_->setVisible(false);
        hidePopup();
    }
}

void ProducerListComboBox::showPopup() {
    if (choices_ && choices_->isVisible()) return;
    if (!isShowing() || !isEnabled() || (getNumItems() == 0 && emptyPopupHeight <= 0)) {
        hidePopup();
        return;
    }
    choices_ = std::make_unique<ChoiceList>(*this, rowHeight_, visibleRows_, alignSelectedAtTop_);
    choices_->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe = juce::Component::SafePointer(this),
         popup = juce::Component::SafePointer(choices_.get())](int choice) {
            if (!safe || !popup || safe->choices_.get() != popup.getComponent()) return;
            const bool wasVisible = popup->isVisible();
            popup->setVisible(false);
            safe->hidePopup();
            if (wasVisible && safe->isShowing() && safe->isEnabled()) {
                safe->grabKeyboardFocus();
                if (choice != 0) {
                    if (auto onChoose = safe->onChoose) onChoose(choice);
                    else safe->setSelectedId(choice);
                }
            }
        }), false);
    choices_->focusList();
}

ProducerSpinButton::ProducerSpinButton(bool increase, bool activateWithSpace)
    : Button(increase ? "Increase" : "Decrease"), increase_(increase), activateWithSpace_(activateWithSpace) {}

bool ProducerSpinButton::keyPressed(const juce::KeyPress& key) {
    if (activateWithSpace_ && isEnabled() && key == juce::KeyPress::spaceKey) {
        triggerClick();
        return true;
    }
    return Button::keyPressed(key);
}

void ProducerSpinButton::paintButton(juce::Graphics& g, bool, bool down) {
    const auto bounds = getLocalBounds();
    g.fillAll(juce::Colour(down ? 0xffd5d5d5 : 0xffededed));
    g.setColour(juce::Colour(down ? 0xff808080 : 0xffffffff));
    g.fillRect(bounds.withHeight(1));
    g.fillRect(bounds.withWidth(1));
    g.setColour(juce::Colour(down ? 0xffffffff : 0xff777777));
    g.fillRect(bounds.withTop(bounds.getBottom() - 1));
    g.fillRect(bounds.withLeft(bounds.getRight() - 1));

    const int x = bounds.getCentreX();
    const int y = bounds.getCentreY() - 1;
    const auto ink = juce::Colour(isEnabled() ? 0xff202020 : 0xffa0a0a0);
    desktop::drawControlIcon(g, increase_ ? "spin-up" : "spin-down", x - 1, y, ink);
    if (activateWithSpace_ && hasKeyboardFocus(false)) {
        g.setColour(ink);
        g.drawRect(bounds.reduced(2));
    }
}

ProducerChoiceList::ProducerChoiceList(const juce::String& name, juce::ListBoxModel* model)
    : ListBox(name, model) {}

void ProducerChoiceList::useCompactScrollbar(const juce::String& title) {
    static CompactListScrollLook look;
    getViewport()->setScrollBarThickness(CompactListScrollLook::width);
    auto& scroll = getVerticalScrollBar();
    scroll.setTitle(title);
    scroll.setLookAndFeel(&look);
}

void ProducerDisclosureButton::paintFace(juce::Graphics& g, juce::Rectangle<int> face, bool expanded, bool down) {
    g.setColour(juce::Colour(down ? 0xffd9d9d9 : 0xffeeeeee));
    g.fillRect(face);
    g.setColour(juce::Colour(down ? 0xff787878 : 0xffffffff));
    g.fillRect(face.withHeight(1));
    g.fillRect(face.withWidth(1));
    g.setColour(juce::Colour(down ? 0xffffffff : 0xff777777));
    g.fillRect(face.withTop(face.getBottom()-1));
    g.fillRect(face.withLeft(face.getRight()-1));
    g.setColour(juce::Colour(down ? 0xffe0e0e0 : 0xffb3b3b3));
    const auto inner = face.reduced(1);
    g.fillRect(inner.withTop(inner.getBottom()-1));
    g.fillRect(inner.withLeft(inner.getRight()-1));
    const auto glyph = face.translated(down ? 1 : 0, down ? 1 : 0);
    if (expanded) {
        desktop::drawControlIcon(g, "collapse-track", glyph.getCentreX() - 3, glyph.getBottom() - 6);
    } else {
        const auto outline = glyph.withSizeKeepingCentre(11, 10);
        desktop::drawControlIcon(g, "expand-track", outline.getX(), outline.getY());
    }
}

void ProducerChoiceList::paintOverChildren(juce::Graphics& g) {
    const auto bounds = getLocalBounds();
    g.setColour(juce::Colour(0xff777777));
    g.fillRect(bounds.withHeight(1));
    g.fillRect(bounds.withWidth(1));
    g.setColour(juce::Colours::white);
    g.fillRect(bounds.withTop(bounds.getBottom() - 1));
    g.fillRect(bounds.withLeft(bounds.getRight() - 1));
    if (hasKeyboardFocus(true) && getLastRowSelected() >= 0) {
        const auto focus = getRowPosition(getLastRowSelected(), true)
            .getIntersection(bounds.reduced(1)).reduced(1);
        if (!focus.isEmpty()) drawProducerFocusDots(g, focus);
    }
}

ProducerCheckBox::ProducerCheckBox(const juce::String& label) : ToggleButton(label) {}

void ProducerCheckBox::setMixed(bool mixed) {
    if(mixed_==mixed)return;
    mixed_=mixed;
    setDescription(mixed?"Mixed":"");
    repaint();
}

void drawProducerRadioIndicator(juce::Graphics& g, juce::Rectangle<float> circle,
                                bool enabled, bool checked, bool pressed) {
    g.setColour(pressed || !enabled ? juce::Colour(0xfff0f0f0) : juce::Colours::white);
    g.fillEllipse(circle);
    g.setColour(juce::Colour(enabled ? 0xff707070 : 0xffa0a0a0));
    g.drawEllipse(circle.reduced(0.5f), 1.0f);
    if (checked)
        desktop::drawControlIcon(g, "radio-dot", circle.getX() + 3.5f, circle.getY() + 3.5f,
                                 enabled ? juce::Colours::black : juce::Colours::grey);
}

void ProducerGroupFrame::paint(juce::Graphics& g) {
    const juce::Font font{juce::FontOptions(11.0f)};
    const int width=juce::GlyphArrangement::getStringWidthInt(font,getText());
    const juce::Rectangle<int> caption(7,0,width+4,12);
    {
        const juce::Graphics::ScopedSaveState state(g);
        g.excludeClipRegion(caption);
        g.setColour(juce::Colour(0xff9b9b9b));
        g.drawRect(getLocalBounds().withTrimmedTop(6));
    }
    g.setFont(font);
    g.setColour(juce::Colours::black);
    g.drawText(getText(),caption,juce::Justification::centred);
}

void ProducerCheckBox::paintButton(juce::Graphics& g, bool, bool down) {
    const auto square=getLocalBounds().withWidth(20).withSizeKeepingCentre(12,12);
    const bool normalColours=isEnabled()||useEnabledColoursWhenDisabled;
    g.setColour(normalColours&&!down?juce::Colours::white:juce::Colour(0xffd4d0c8));
    g.fillRect(square);
    g.setColour(juce::Colour(isEnabled()?0xff666666:0xffa0a0a0));
    g.fillRect(square.getX(),square.getY(),square.getWidth(),1);
    g.fillRect(square.getX(),square.getY(),1,square.getHeight());
    g.setColour(juce::Colour(0xffb5b5b5));
    g.fillRect(square.getRight()-1,square.getY()+1,1,square.getHeight()-1);
    g.fillRect(square.getX()+1,square.getBottom()-1,square.getWidth()-1,1);
    if (getToggleState() || mixed_) {
        const auto ink = normalColours && !mixed_ ? juce::Colours::black : juce::Colour(0xff777777);
        desktop::drawControlIcon(g, "checkbox-check", square.getX(), square.getY(), ink);
    }
    g.setColour(normalColours ? juce::Colours::black : juce::Colour(0xff777777));
    auto focus=square.expanded(2);
    if(getButtonText().isNotEmpty()) {
        const auto font=controlTextFont(getButtonText(),useJapaneseTextSize);
        const auto label=getLocalBounds().withTrimmedLeft(19);
        g.setFont(font);
        g.setColour(normalColours?juce::Colours::black:juce::Colour(0xff777777));
        g.drawText(getButtonText(),label,juce::Justification::centredLeft);
        focus=label.withWidth(juce::GlyphArrangement::getStringWidthInt(font,getButtonText())).reduced(0,3);
    }
    if(hasKeyboardFocus(false))drawProducerFocusDots(g,focus);
}

bool ProducerCheckBox::keyPressed(const juce::KeyPress& key) {
    if(key.isKeyCode(juce::KeyPress::spaceKey)&&!key.getModifiers().isAnyModifierKeyDown()) {
        triggerClick();
        return true;
    }
    return ToggleButton::keyPressed(key);
}

ProducerRadioButton::ProducerRadioButton(const juce::String& label) : ToggleButton(label) {
    setTitle(label);
}

bool ProducerRadioButton::keyPressed(const juce::KeyPress& key) {
    if (key == juce::KeyPress::spaceKey) {
        triggerClick();
        return true;
    }
    if (moveSelection && (key == juce::KeyPress::leftKey || key == juce::KeyPress::upKey)) {
        moveSelection(-1);
        return true;
    }
    if (moveSelection && (key == juce::KeyPress::rightKey || key == juce::KeyPress::downKey)) {
        moveSelection(1);
        return true;
    }
    return ToggleButton::keyPressed(key);
}

std::unique_ptr<juce::AccessibilityHandler> ProducerRadioButton::createAccessibilityHandler() {
    class RadioAccessibility final : public juce::AccessibilityHandler {
    public:
        explicit RadioAccessibility(ProducerRadioButton& radio)
            : AccessibilityHandler(radio, juce::AccessibilityRole::radioButton,
                juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, [&radio] {
                    if (radio.isEnabled()) radio.triggerClick();
                })), radio_(radio) {}

        juce::AccessibleState getCurrentState() const override {
            auto state = AccessibilityHandler::getCurrentState().withCheckable();
            return radio_.getToggleState() ? state.withChecked() : state;
        }

    private:
        ProducerRadioButton& radio_;
    };
    return std::make_unique<RadioAccessibility>(*this);
}

void ProducerRadioButton::paintButton(juce::Graphics& g, bool, bool down) {
    drawProducerRadioIndicator(g, {2.0f, (getHeight() - 11.0f) / 2, 11.0f, 11.0f}, isEnabled(),
                               getToggleState(), down);
    const auto font=controlTextFont(getButtonText(),false);
    const auto text = getLocalBounds().withTrimmedLeft(16);
    g.setColour(isEnabled() ? juce::Colours::black : juce::Colours::grey);
    g.setFont(font);
    g.drawText(getButtonText(), text, juce::Justification::centredLeft);
    if (hasKeyboardFocus(false))
        drawProducerFocusDots(g, text.withWidth(std::min(text.getWidth(),
            juce::GlyphArrangement::getStringWidthInt(font, getButtonText()))));
}

namespace {
const char* windowControlName(int type, bool restore) {
    if (type == juce::DocumentWindow::closeButton) return "close";
    if (type == juce::DocumentWindow::minimiseButton) return "minimise";
    return restore ? "restore" : "maximise";
}

class TitleButton final : public juce::Button {
public:
    explicit TitleButton(int type, bool restore = false)
        : Button(type==juce::DocumentWindow::closeButton?"Close":
                 type==juce::DocumentWindow::minimiseButton?"Minimise":restore?"Restore":"Maximise"),
          type_(type),restore_(restore) {}
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        getLookAndFeel().drawButtonBackground(g,*this,juce::Colour(0xffd4d0c8),over,down);
        const auto ink=juce::Colours::black.withAlpha(isEnabled()?1.0f:0.4f);
        const auto r=getLocalBounds().reduced(4).toFloat().translated(down?1.0f:0.0f,down?1.0f:0.0f);
        desktop::drawControlIcon(g, "window-" + juce::String(windowControlName(type_,restore_)),
                                 r.getX() - 1, r.getY() - 1, ink);
    }
private:
    int type_;
    bool restore_;
};

void drawScrollBarFace(juce::Graphics& g,juce::Rectangle<int> bounds,bool over,bool down) {
    const auto top=juce::Colour(down?0xffd5d5d5:over?0xfffafafa:0xfff5f5f5);
    const auto bottom=juce::Colour(down?0xffe7e7e7:over?0xffededed:0xffe6e6e6);
    g.setGradientFill(juce::ColourGradient::vertical(top,static_cast<float>(bounds.getY()),
        bottom,static_cast<float>(bounds.getBottom())));
    g.fillRect(bounds);
    g.setColour(down?juce::Colour(0xff808080):juce::Colours::white);
    g.fillRect(bounds.withHeight(1));
    g.fillRect(bounds.withWidth(1));
    g.setColour(down?juce::Colours::white:juce::Colour(0xff777777));
    g.fillRect(bounds.withTop(bounds.getBottom()-1));
    g.fillRect(bounds.withLeft(bounds.getRight()-1));
}
}

ProducerToolbarButton::ProducerToolbarButton(const juce::String& label, Icon icon)
    : TextButton(label), icon_(icon) {}

void ProducerToolbarButton::setIcon(Icon icon) {
    if (icon_ == icon) return;
    icon_ = icon;
    repaint();
}

void ProducerToolbarButton::setRetainIconColoursWhenDisabled(bool retain) {
    if (retainIconColoursWhenDisabled_ == retain) return;
    retainIconColoursWhenDisabled_ = retain;
    repaint();
}

namespace {
const char* toolbarIconName(ProducerToolbarButton::Icon icon) {
    using Icon = ProducerToolbarButton::Icon;
    switch (icon) {
        case Icon::newFile: return "new-file";
        case Icon::openFile: return "open-file";
        case Icon::insertFiles: return "insert-files";
        case Icon::save: return "save";
        case Icon::saveAs: return "save-as";
        case Icon::cascade: return "cascade";
        case Icon::tileHorizontal: return "tile-horizontal";
        case Icon::tileVertical: return "tile-vertical";
        case Icon::properties: return "properties";
        case Icon::settings: return "settings";
        case Icon::zoomIn: return "zoom-in";
        case Icon::zoomOut: return "zoom-out";
        case Icon::projectTree: return "project-tree";
        case Icon::addBookmark: return "add-bookmark";
        case Icon::deleteBookmark: return "delete-bookmark";
        case Icon::deleteAllBookmarks: return "delete-all-bookmarks";
        case Icon::fromStart: return "from-start";
        case Icon::play: return "play";
        case Icon::stop: return "stop";
        case Icon::stopAtBoundary: return "stop-at-boundary";
        case Icon::record: return "record";
        case Icon::stopRecording: return "stop-recording";
        case Icon::transition: return "transition";
        case Icon::browse: return "browse";
        case Icon::waveCapture: return "wave-capture";
        case Icon::midiCapture: return "midi-capture";
        case Icon::allNotesOff: return "all-notes-off";
        case Icon::metronome: return "metronome";
        case Icon::playCursor: return "play-cursor";
        case Icon::midiMonitor: return "midi-monitor";
        case Icon::midiPerformance: return "midi-performance";
        case Icon::addDlsConditions: return "add-dls-conditions";
        case Icon::deleteDlsConditions: return "delete-dls-conditions";
        case Icon::editDlsConditions: return "edit-dls-conditions";
        case Icon::none: break;
    }
    jassertfalse;
    return "";
}
}

void ProducerToolbarButton::paintButton(juce::Graphics& g, bool over, bool down) {
    const bool enabled = isPrimaryActionEnabled();
    const bool pressed = enabled && down;
    const bool capture = icon_ == Icon::waveCapture || icon_ == Icon::midiCapture;
    const bool latched = getToggleState() && (capture || isToggleable());
    const bool inset = pressed || latched;
    const auto bounds = getLocalBounds();
    const int offset = inset ? 1 : 0;
    if (icon_ == Icon::none) {
        paintButtonFace(g, bounds, inset, enabled && over);
        g.setColour(enabled ? juce::Colours::black : juce::Colours::grey);
        g.setFont(juce::FontOptions(11.0f));
        g.drawFittedText(getButtonText(), bounds.reduced(2, 0).translated(offset, offset),
                         juce::Justification::centred, 1);
        if (hasKeyboardFocus(false)) drawProducerFocusDots(g, bounds.reduced(4, 3));
        return;
    }
    // Keep the icon button's face square within its existing toolbar slot.
    const auto side = std::min(bounds.getWidth(), bounds.getHeight());
    const auto face = bounds.withSizeKeepingCentre(side, side);
    if ((enabled && over) || inset)
        paintButtonFace(g, face, inset);
    if (hasKeyboardFocus(false)) {
        g.setColour(juce::Colour(0xff245887));
        g.drawRect(face.reduced(2));
    }

    auto state = desktop::IconState::normal;
    if (!enabled)
        state = retainIconColoursWhenDisabled_ ? desktop::IconState::disabledWithColour
                                               : desktop::IconState::disabled;
    desktop::drawIcon(g, desktop::IconGroup::toolbar, toolbarIconName(icon_),
                      (getWidth() - 16) / 2 + offset, (getHeight() - 16) / 2 + offset, state);
}

ProducerScrollBar::ProducerScrollBar(bool isVertical,int minimumThumbSize,double pageFraction)
    : ScrollBar(isVertical),minimumThumbSize_(minimumThumbSize),pageFraction_(pageFraction) {
    setWantsKeyboardFocus(true);
    setMouseClickGrabsKeyboardFocus(false);
}

bool ProducerScrollBar::startPageClick(const juce::MouseEvent& event) {
    const auto start=getCurrentRangeStart();
    ScrollBar::mouseDown(event);
    const auto moved=getCurrentRangeStart();
    if(moved==start)return false;

    // Keep JUCE's arrow and thumb hit testing. A page click leaves part of the previous
    // page visible. Replace the native page and its repeat before the async notification.
    ScrollBar::mouseUp(event);
    const auto step=pageFraction_*getCurrentRangeSize();
    setCurrentRangeStart(start+(moved<start?-step:step));
    return true;
}

void ProducerScrollBar::mouseDown(const juce::MouseEvent& event) {
    if(pageFraction_==1.0){ScrollBar::mouseDown(event);return;}
    if(startPageClick(event)){
        pageClick_.emplace(event);
        pageRepeat_.startTimer(400);
    }
}

void ProducerScrollBar::mouseDrag(const juce::MouseEvent& event) {
    if(pageClick_)pageClick_.emplace(event);
    else ScrollBar::mouseDrag(event);
}

void ProducerScrollBar::mouseUp(const juce::MouseEvent& event) {
    pageRepeat_.stopTimer();
    pageClick_.reset();
    ScrollBar::mouseUp(event);
}

void ProducerScrollBar::repeatPageClick() {
    if(!pageClick_||!isMouseButtonDown()){pageRepeat_.stopTimer();return;}
    if(!startPageClick(*pageClick_))ScrollBar::mouseUp(*pageClick_);
    if(pageRepeat_.getTimerInterval()!=40)pageRepeat_.startTimer(40);
}

bool ProducerScrollBar::keyPressed(const juce::KeyPress& key) {
    if(pageFraction_!=1.0&&isVisible()&&(key==juce::KeyPress::pageUpKey||key==juce::KeyPress::pageDownKey)){
        const auto step=pageFraction_*getCurrentRangeSize();
        return setCurrentRange(getCurrentRange()+(key==juce::KeyPress::pageUpKey?-step:step));
    }
    return ScrollBar::keyPressed(key);
}

void ProducerScrollBar::resized() {
    ScrollBar::resized();
    for(auto* child:getChildren()) {
        if(auto* button=dynamic_cast<juce::Button*>(child)) {
            if(isVertical())button->setTitle(button->getY()==0?"Scroll Up":"Scroll Down");
            else button->setTitle(button->getX()==0?"Scroll Left":"Scroll Right");
            button->setTriggeredOnMouseDown(true);
        }
    }
}

ProducerLook::ProducerLook() {
    setColour(juce::ResizableWindow::backgroundColourId,juce::Colour(0xffc0c0c0));
    setColour(juce::TextButton::buttonColourId,juce::Colour(0xffd4d0c8));
    setColour(juce::TextButton::textColourOffId,juce::Colours::black);
    setColour(juce::Label::textColourId,juce::Colours::black);
    setColour(juce::TreeView::backgroundColourId,juce::Colours::white);
    setColour(juce::TreeView::selectedItemBackgroundColourId,juce::Colour(0xff000080));
    setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xfff0f0f0));
    setColour(juce::ComboBox::backgroundColourId,juce::Colours::white);
    setColour(juce::TextEditor::backgroundColourId,juce::Colours::white);
}
juce::Font ProducerLook::getTextButtonFont(juce::TextButton& button,int) {
    const auto height=juce::LocalisedStrings::getCurrentMappings()
        ?producerJapaneseTextHeight(button.getButtonText(),12.0f,9.0f):12.0f;
    return juce::Font(juce::FontOptions(height));
}

juce::Font ProducerLook::getLabelFont(juce::Label& label) {
    const auto font=LookAndFeel_V2::getLabelFont(label);
    if(!juce::LocalisedStrings::getCurrentMappings())return font;
    const auto height=font.getHeight();
    return font.withHeight(producerJapaneseTextHeight(label.getText(),height,std::min(height,11.0f)));
}
void ProducerLook::drawButtonBackground(juce::Graphics& g,juce::Button& button,const juce::Colour&,bool over,bool down) {
    paintButtonFace(g,button.getLocalBounds(),down||button.getToggleState(),button.isEnabled()&&over);
}
juce::Button* ProducerLook::createDocumentWindowButton(int type) {return new TitleButton(type);}
juce::Button* ProducerLook::createRestoreWindowButton() {
    return new TitleButton(juce::DocumentWindow::maximiseButton,true);
}
std::unique_ptr<juce::Drawable> ProducerLook::createWindowControlIcon(int type, bool restore, bool enabled) {
    juce::Image image(juce::Image::ARGB, 24, 24, true);
    juce::Graphics g(image);
    g.addTransform(juce::AffineTransform::scale(2.0f));
    const auto ink = enabled ? juce::Colours::black : juce::Colours::grey;
    desktop::drawControlIcon(g, "window-menu-" + juce::String(windowControlName(type,restore)), 1, 1, ink);
    auto icon = std::make_unique<juce::DrawableImage>();
    icon->setImage(image);
    return icon;
}
void ProducerLook::drawMenuBarBackground(juce::Graphics& g,int width,int height,bool,juce::MenuBarComponent&) {
    g.fillAll(juce::Colours::white);
    g.setColour(juce::Colour(0xffb0b0b0));
    g.drawHorizontalLine(height-1,0,static_cast<float>(width));
}
juce::Font ProducerLook::getMenuBarFont(juce::MenuBarComponent&,int,const juce::String&) {
    return juce::Font(juce::FontOptions(12.0f));
}
int ProducerLook::getMenuBarItemWidth(juce::MenuBarComponent& bar,int index,const juce::String& text) {
    return juce::GlyphArrangement::getStringWidthInt(getMenuBarFont(bar,index,text),text)+11;
}
void ProducerLook::drawMenuBarItem(juce::Graphics& g,int width,int height,int index,const juce::String& text,
                                  bool,bool open,bool overBar,juce::MenuBarComponent& bar) {
    LookAndFeel_V2::drawMenuBarItem(g,width,height,index,text,false,open,overBar,bar);
}

namespace {
const juce::Identifier classicScrollbarStyle{"classicScrollbarStyle"};

bool usesClassicScrollbar(const juce::ScrollBar& scrollBar) {
    return dynamic_cast<const ProducerScrollBar*>(&scrollBar) != nullptr
        || scrollBar.getProperties().contains(classicScrollbarStyle);
}
}

void ProducerLook::useClassicScrollbar(juce::ScrollBar& scrollBar) {
    scrollBar.getProperties().set(classicScrollbarStyle, true);
    scrollBar.setLookAndFeel(this);
}

int ProducerLook::getScrollbarButtonSize(juce::ScrollBar& scrollBar) {
    if(usesClassicScrollbar(scrollBar))
        return scrollBar.isVertical()?scrollBar.getWidth():scrollBar.getHeight();
    return LookAndFeel_V2::getScrollbarButtonSize(scrollBar);
}

int ProducerLook::getMinimumScrollbarThumbSize(juce::ScrollBar& scrollBar) {
    if(const auto* bar=dynamic_cast<ProducerScrollBar*>(&scrollBar);bar&&bar->minimumThumbSize()>0)
        return bar->minimumThumbSize();
    return LookAndFeel_V2::getMinimumScrollbarThumbSize(scrollBar);
}

void ProducerLook::drawScrollbarButton(juce::Graphics& g,juce::ScrollBar& scrollBar,int width,int height,
                                       int direction,bool vertical,bool over,bool down) {
    if(!usesClassicScrollbar(scrollBar)){
        LookAndFeel_V2::drawScrollbarButton(g,scrollBar,width,height,direction,vertical,over,down);
        return;
    }
    drawScrollBarFace(g,{0,0,width,height},over,down);
    const auto x=width*0.5f+(down?1.0f:0.0f),y=height*0.5f+(down?1.0f:0.0f);
    const auto* name = vertical ? (direction == 2 ? "scroll-down" : "scroll-up")
                                : (direction == 1 ? "scroll-right" : "scroll-left");
    desktop::drawControlIcon(g, name, x - 4, y - 4,
                             scrollBar.isEnabled() ? juce::Colours::black : juce::Colours::grey);
}

void ProducerLook::drawScrollbar(juce::Graphics& g,juce::ScrollBar& scrollBar,int x,int y,int width,int height,
                                 bool vertical,int thumbStart,int thumbSize,bool over,bool down) {
    if(!usesClassicScrollbar(scrollBar)){
        LookAndFeel_V2::drawScrollbar(g,scrollBar,x,y,width,height,vertical,thumbStart,thumbSize,over,down);
        return;
    }
    static const auto trackTile=[] {
        juce::Image tile(juce::Image::RGB,2,2,true);
        tile.setPixelAt(0,0,juce::Colour(0xfff0f0f0));
        tile.setPixelAt(1,1,juce::Colour(0xfff0f0f0));
        tile.setPixelAt(1,0,juce::Colours::white);
        tile.setPixelAt(0,1,juce::Colours::white);
        return tile;
    }();
    g.setTiledImageFill(trackTile,x,y,1.0f);
    g.fillRect(x,y,width,height);
    if(thumbSize<=0)return;

    const auto thumb=vertical?juce::Rectangle<int>(x,thumbStart,width,thumbSize)
                             :juce::Rectangle<int>(thumbStart,y,thumbSize,height);
    const bool overThumb=over&&thumb.contains(scrollBar.getMouseXYRelative());
    drawScrollBarFace(g,thumb,overThumb,down&&overThumb);
    if(scrollBar.hasKeyboardFocus(false)){
        g.setColour(juce::Colour(0xff245887));
        g.drawRect(thumb.reduced(3));
    }
}

namespace {
constexpr int menuRowHeight = 22;
constexpr int menuSeparatorHeight = 9;
constexpr int menuTextInset = 38;
constexpr int menuShortcutInset = 27;
constexpr juce::uint32 menuBorderColour = 0xffa0a0a0;

juce::MenuBarComponent* menuBarFor(const juce::PopupMenu::Options& options) {
    return dynamic_cast<juce::MenuBarComponent*>(options.getTopLevelTargetComponent());
}
}

int ProducerMenuLook::getPopupMenuBorderSizeWithOptions(const juce::PopupMenu::Options& options) {
    if (scope == Scope::menuBar && menuBarFor(options) != nullptr) {
        // JUCE insets the parent bounds by the border size before positioning the popup.
        // Overlay the dropdown frame so its top edge can meet the menu bar.
        return options.getTargetComponent() != nullptr ? 0 : 1;
    }
    return getPopupMenuBorderSize();
}

juce::Component* ProducerMenuLook::getParentComponentForMenuOptions(const juce::PopupMenu::Options& options) {
    if (auto* bar = menuBarFor(options))
        return bar->getParentComponent();
    return LookAndFeel_V2::getParentComponentForMenuOptions(options);
}

bool ProducerMenuLook::usesProducerStyle(const juce::PopupMenu::Options& options) const {
    return scope == Scope::popupAndSubmenus || menuBarFor(options) != nullptr;
}

juce::Font ProducerMenuLook::getItemFont(juce::StringRef text) const {
    const bool japanese=useJapaneseTextSize||juce::LocalisedStrings::getCurrentMappings()!=nullptr;
    return juce::Font(juce::FontOptions(japanese?producerJapaneseTextHeight(text,textHeight,11.0f):textHeight));
}

void ProducerMenuLook::getIdealPopupMenuItemSizeWithOptions(const juce::String& text, bool separator,
                                                                int standardHeight, int& width, int& height,
                                                                const juce::PopupMenu::Options& options) {
    if (!usesProducerStyle(options)) {
        LookAndFeel_V2::getIdealPopupMenuItemSizeWithOptions(text, separator, standardHeight, width, height, options);
        return;
    }
    const auto minimumWidth = options.getTargetComponent() != nullptr
        ? minimumMenuWidth - 2 * getPopupMenuBorderSizeWithOptions(options) : 0;
    const auto font=getItemFont(text);
    const int insets = compact ? 35 : menuTextInset + menuShortcutInset + 18;
    width = std::max(minimumWidth, juce::GlyphArrangement::getStringWidthInt(font, text) + insets);
    height = separator ? menuSeparatorHeight : compact ? 17 : menuRowHeight;
}

void ProducerMenuLook::drawPopupMenuBackgroundWithOptions(juce::Graphics& g, int width, int height,
                                                                const juce::PopupMenu::Options& options) {
    if (!usesProducerStyle(options)) {
        LookAndFeel_V2::drawPopupMenuBackgroundWithOptions(g, width, height, options);
        return;
    }
    g.fillAll(juce::Colour(compact || scope == Scope::menuBar ? 0xffffffff : 0xfff9f9f9));
    if (scope == Scope::menuBar)
        return;
    g.setColour(juce::Colour(compact ? menuBorderColour : 0xffe4e4e4));
    g.drawRect(0, 0, width, height);
}

void ProducerMenuLook::drawResizableFrame(juce::Graphics& g, int width, int height,
                                         const juce::BorderSize<int>& border) {
    if (scope != Scope::menuBar) {
        LookAndFeel_V2::drawResizableFrame(g, width, height, border);
        return;
    }
    g.setColour(juce::Colour(menuBorderColour));
    g.drawRect(0, 0, width, height);
}

void ProducerMenuLook::drawPopupMenuItemWithOptions(juce::Graphics& g, const juce::Rectangle<int>& area,
                                                        bool highlighted, const juce::PopupMenu::Item& item,
                                                        const juce::PopupMenu::Options& options) {
    if (!usesProducerStyle(options)) {
        LookAndFeel_V2::drawPopupMenuItemWithOptions(g, area, highlighted, item, options);
        return;
    }

    if (item.isSeparator) {
        const auto inset = compact ? 3 : 6;
        g.setColour(juce::Colour(compact ? 0xffa0a0a0 : 0xffd7d7d7));
        g.drawHorizontalLine(area.getCentreY(), static_cast<float>(area.getX() + inset),
                             static_cast<float>(area.getRight() - inset));
        return;
    }

    if (highlighted && item.isEnabled) {
        g.setColour(juce::Colour(compact ? 0xff2d91e8 : 0xff0067b8));
        g.fillRect(area);
    }
    const auto ink = !item.isEnabled ? juce::Colour(0xff808080)
                                     : highlighted ? juce::Colours::white : juce::Colours::black;
    g.setColour(ink);
    const auto font=getItemFont(item.text);
    g.setFont(font);

    const auto centreY = static_cast<float>(area.getCentreY());
    if (item.isTicked) {
        const auto x = static_cast<float>(area.getX() + (compact ? 5 : 13));
        desktop::drawControlIcon(g, "menu-check", x - 1, centreY - 4, ink);
    } else if (item.image != nullptr) {
        const auto x = static_cast<float>(area.getX() + (compact ? 4 : 10));
        item.image->drawWithin(g, {x, centreY - 6.0f, 12.0f, 12.0f}, juce::RectanglePlacement::centred, 1.0f);
    }
    if (item.subMenu != nullptr && item.subMenu->getNumItems() > 0) {
        if (submenuArrow == SubmenuArrow::chevron)
            desktop::drawControlIcon(g, "submenu-chevron", area.getRight() - 21, centreY - 4.5f, ink);
        else
            desktop::drawControlIcon(g, "submenu-arrow", area.getRight() - (compact ? 9 : 13), centreY - 4, ink);
    }

    auto textBounds = area.withTrimmedLeft(compact ? 18 : menuTextInset)
                          .withTrimmedRight(compact ? 14 : menuShortcutInset);
    if (item.shortcutKeyDescription.isNotEmpty()) {
        const auto shortcut = item.shortcutKeyDescription.replace(juce::String::charToString(0x21e7), "Shift+");
        g.setFont(font.withHeight(textHeight - 1.0f));
        const auto shortcutWidth = juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), shortcut);
        g.drawText(shortcut, textBounds.removeFromRight(shortcutWidth + 2), juce::Justification::centredRight);
        g.setFont(font);
        textBounds.removeFromRight(10);
    }
    g.drawFittedText(item.text, textBounds, juce::Justification::centredLeft, 1);
}
void ProducerLook::positionDocumentWindowButtons(juce::DocumentWindow&,int x,int y,int w,int h,
        juce::Button* minimise,juce::Button* maximise,juce::Button* close,bool) {
    int right=x+w-4;
    for(auto* button:{close,maximise,minimise})if(button){button->setBounds(right-18,y+(h-16)/2,18,16);right-=20;}
}
void ProducerLook::drawDocumentWindowTitleBar(juce::DocumentWindow& window,juce::Graphics& g,int w,int h,int,int,const juce::Image*,bool) {
    const auto* owner=window.findParentComponentOfClass<juce::MultiDocumentPanel>();
    const bool active=owner?owner->getActiveDocument()==window.getContentComponent():window.isActiveWindow();
    g.setGradientFill(juce::ColourGradient(juce::Colour(active?0xff000080:0xff808080),0,0,
        juce::Colour(active?0xff1084d0:0xffb8b8b8),static_cast<float>(w),0,false));g.fillAll();
    g.setColour(juce::Colours::white);g.setFont(juce::FontOptions(12.0f,juce::Font::bold));
    g.drawText(window.getName(),5,0,std::max(0,w-70),h,juce::Justification::centredLeft,true);
}

void ProducerZoomButton::paintButton(juce::Graphics& g, bool over, bool down) {
    float pressedOffset = 0.0f;
    if (face_ == Face::scrollBar) {
        drawScrollBarFace(g, getLocalBounds(), over, down);
        if (down)
            pressedOffset = 1.0f;
    } else {
        getLookAndFeel().drawButtonBackground(g, *this, findColour(buttonColourId), over, down);
    }

    const auto x = getWidth() * 0.5f - 6 + pressedOffset;
    const auto y = getHeight() * 0.5f - 6 + pressedOffset;
    desktop::drawControlIcon(g, in_ ? "zoom-in" : "zoom-out", x, y,
                             isEnabled() ? juce::Colours::black : juce::Colours::grey);
}
