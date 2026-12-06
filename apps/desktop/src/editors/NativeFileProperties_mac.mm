#include "NativeFileProperties.h"
#include "../appearance/RetainedClassicCheckbox.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace {

using Region = desktop::sequence::Rect;
constexpr int designPage = 0, runtimePage = 1, cachePage = 2;

NSRect bounds(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }

}

@interface ProducerContainerPropertyRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerContainerPropertyRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeFileProperties::Impl {
    enum class TextStyle { label, cache, frameOnly };
    struct Label {
        NSView* view;
        int page;
        float x, y, width, height;
        const std::string* text;
        TextStyle style;
    };

    State state;
    const std::size_t tabCount;
    int page = designPage;
    std::function<void(bool)> changeKeep;
    std::function<bool(Key)> key;
    ProducerContainerPropertyRoot* root = [ProducerContainerPropertyRoot new];
    std::array<ProducerClassicDialogView*, 3> pages{};
    std::array<ProducerClassicExactButton*, 3> tabs{};
    std::array<Region, 3> tabFrames{};
    std::vector<Label> labels;
    ProducerClassicDialogCheckBox* keep = nil;
    std::optional<RetainedClassicCheckbox> retainedKeep;
    id keyboard = nil;
    Region bodyFrame{};
    std::array<std::unique_ptr<ClassicTextInput>, 2> readouts;
    sequence::View backdrop{[this](auto& p) { paint(p); }, {
        .failureVariable = "PRODUCER_TABBED_PROPERTY_PAGE_SURFACE_FAILURE",
        .surfaceName = "Tabbed Properties page background", .stackBelowSubviews = true}};
    sequence::View captions{[this](auto& p) { paintLabels(p); }, {
        .unavailableMessage = "Container reference properties unavailable",
        .failureVariable = "PRODUCER_CONTAINER_REFERENCE_LABELS_SURFACE_FAILURE",
        .surfaceName = "Container reference labels", .stackBelowSubviews = true}};
    sequence::View fileCaptions{[this](auto& p) { paintLabels(p); }, {
        .unavailableMessage = "File details unavailable",
        .failureVariable = "PRODUCER_FILE_DETAILS_SURFACE_FAILURE",
        .surfaceName = "File Details captions", .stackBelowSubviews = true}};

    Impl(State shared, int initialPage, std::function<void(bool)> update)
        : state(std::move(shared)), tabCount(state.tabs[cachePage].empty() ? 2 : 3), changeKeep(std::move(update)) {
        for (std::size_t i = 0; i < tabCount; ++i) {
            auto& view = pages[i];
            view = [ProducerClassicDialogView new];
            [root addSubview:view];
            [view release];
        }
        constexpr std::array englishWidths{50, 57, 45};
        constexpr std::array japaneseWidths{48, 48, 70};
        float x = 5;
        for (std::size_t i = 0; i < tabCount; ++i) {
            const auto width = classicDialogCaptionHeight(state.tabs[i], 12, 11) == 12 ? englishWidths[i] : japaneseWidths[i];
            tabFrames[i] = {x, 4, static_cast<float>(width), 23};
            tabs[i] = addButton([ProducerClassicExactButton new], root, tabFrames[i], state.tabs[i],
                [this, i] { selectPage(static_cast<int>(i)); });
            x += width;
        }
        if (pages[cachePage]) {
            keep = addButton([ProducerRetainedClassicCheckBox new], pages[cachePage], {}, state.keepLabel, [this] {
                if (page != cachePage || !root.window) return;
                const auto checked = retainedKeep && retainedKeep->available() ? retainedKeep->toggle() : std::optional{!state.keep};
                if (!checked) return;
                state.keep = *checked;
                keep.state = state.keep ? NSControlStateValueOn : NSControlStateValueOff;
                repaint();
                if (changeKeep) changeKeep(state.keep);
            });
            keep.state = state.keep ? NSControlStateValueOn : NSControlStateValueOff;
            addLabel(runtimePage, 8, 8, 0, 25, state.membership);
            addLabel(cachePage, 8, 36, 0, 25, state.cacheNote, TextStyle::cache);
        }
        if (const auto& file = state.files[designPage]) buildFileDetails(designPage, *file);
        else buildEmbeddedDetails();
        if (const auto& file = state.files[runtimePage]) buildFileDetails(runtimePage, *file);
        root->layout = [this] { layout(); };
        selectPage(initialPage);
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* addButton(Button* button, NSView* parent, Region frame, const std::string& text, std::function<void()> action) {
        button.frame = bounds(frame);
        button.title = [NSString stringWithUTF8String:text.c_str()];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(action);
        button->redraw = [this] { repaint(); };
        [parent addSubview:button];
        [button release];
        return button;
    }

    void addLabel(int tab, float x, float y, float width, float height, const std::string& text,
                  TextStyle style = TextStyle::label) {
        NSView* view = nil;
        if (style != TextStyle::frameOnly) {
            view = [ProducerClassicDialogView new];
            [view setAccessibilityElement:YES];
            [view setAccessibilityRole:NSAccessibilityStaticTextRole];
            [view setAccessibilityEnabled:YES];
            [view setAccessibilityValue:[NSString stringWithUTF8String:text.c_str()]];
            [pages[tab] addSubview:view];
            [view release];
        }
        labels.push_back({view, tab, x, y, width, height, &text, style});
    }

    void buildFileDetails(int tab, const FileDetails& file) {
        addLabel(tab, 6, 6, 56, 21, file.captions[0]);
        for (std::size_t i = 0; i < file.metadata.size(); ++i) {
            const auto y = 33 + 19 * static_cast<float>(i);
            addLabel(tab, 6, y, 56, 19, file.captions[i + 1]);
            addLabel(tab, 62, y, 0, 19, file.metadata[i]);
        }
        auto& readout = readouts[static_cast<std::size_t>(tab)];
        readout = std::make_unique<ClassicTextInput>(file.title, file.path, ClassicTextInput::Actions{},
            ClassicTextInput::Style{.size = 10.2f, .textInset = {3, 2}, .editingInset = {2, 4},
                .editable = false, .border = ClassicTextInput::Border::bevel, .showEndWhenClipped = true});
        readout->setTooltip(file.tooltip);
    }

    void buildEmbeddedDetails() {
        addLabel(designPage, 8, 8, 0, 25, state.name);
        auto* source = addClassicDialogLabel(pages[designPage], {}, state.source.c_str());
        source.toolTip = [NSString stringWithUTF8String:state.source.c_str()];
        labels.push_back({source, designPage, 8, 33, 0, 25, &state.source, TextStyle::label});
        addLabel(designPage, 8, 58, 125, 25, state.aliasLabel);
        addLabel(designPage, 133, 58, 0, 25, state.alias, TextStyle::frameOnly);
        readouts[designPage] = std::make_unique<ClassicTextInput>(state.aliasLabel, state.alias, ClassicTextInput::Actions{},
            ClassicTextInput::Style{.size = 12, .textInset = {4, 2}, .editingInset = {3, 3},
                .editable = false, .border = ClassicTextInput::Border::none});
    }

    Region area(const Label& label) const {
        const bool fileMetadata = label.page < static_cast<int>(state.files.size()) && state.files[label.page];
        const auto margin = fileMetadata ? 6 : 8;
        const auto w = label.width > 0 ? label.width : std::max(0.0f, bodyFrame.width - label.x - margin);
        return {label.x, label.y, w, label.height};
    }

    void selectPage(int index) {
        if (index < 0 || index >= static_cast<int>(tabCount)) return;
        page = index;
        for (std::size_t i = 0; i < tabCount; ++i) {
            const bool shown = static_cast<int>(i) == page;
            pages[i].hidden = !shown;
            tabs[i].state = shown ? NSControlStateValueOn : NSControlStateValueOff;
            [tabs[i] setAccessibilitySelected:shown];
        }
        layout();
    }

    void layout() {
        if (!root.window) return;
        const auto w = static_cast<float>(root.bounds.size.width);
        const auto h = static_cast<float>(root.bounds.size.height);
        bodyFrame = {6, 27, std::max(0.0f, w - 12), std::max(0.0f, h - 32)};
        for (auto* view : pages) view.frame = bounds(bodyFrame);
        for (const auto& label : labels)
            if (label.view) label.view.frame = bounds(area(label));
        if (keep) {
            const auto frame = Region{8, 8, std::max(0.0f, bodyFrame.width - 16), 28};
            keep.frame = bounds(frame);
            if (retainedKeep) retainedKeep->setBounds(frame);
            else retainedKeep.emplace(frame, state.keepLabel.c_str(), state.keep);
            retainedKeep->setVisible(page == cachePage);
        }
        std::vector<NSView*> order{tabs.begin(), tabs.begin() + static_cast<std::ptrdiff_t>(tabCount)};
        for (std::size_t i = 0; i < readouts.size(); ++i) {
            auto& readout = readouts[i];
            if (!readout) continue;
            if (static_cast<int>(i) == page) {
                const Region field = state.files[i] ? Region{62, 6, bodyFrame.width - 68, 21}
                    : Region{134, 59, bodyFrame.width - 143, 23};
                readout->attach(pages[i], field, {}, ClassicTextInput::Host::peer);
                order.push_back(static_cast<NSView*>(readout->accessibilityHandle()));
            } else readout->detach(false);
        }
        if (page == cachePage) order.push_back(keep);
        for (std::size_t i = 0; i < order.size(); ++i) order[i].nextKeyView = order[(i + 1) % order.size()];
        root.nextKeyView = tabs[page];
        backdrop.attach(root, {0, 0, w, h});
        const bool showsFile = page < static_cast<int>(state.files.size()) && state.files[static_cast<std::size_t>(page)];
        auto& surface = showsFile ? fileCaptions : captions;
        auto& hiddenSurface = showsFile ? captions : fileCaptions;
        hiddenSurface.detach();
        surface.attach(pages[page], {0, 0, bodyFrame.width, bodyFrame.height});
        repaint();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window) return false;
        const auto flags = event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagCommand);
        if ((event.keyCode == 123 || event.keyCode == 124) && flags == 0
            && std::ranges::find(tabs, root.window.firstResponder) != tabs.end()) {
            const auto count = static_cast<int>(tabCount);
            selectPage((page + (event.keyCode == 123 ? count - 1 : 1)) % count);
            [root.window makeFirstResponder:tabs[page]];
            return true;
        }
        const auto characters = event.charactersIgnoringModifiers;
        if (characters.length != 1 || !key) return false;
        const bool command = (flags & NSEventModifierFlagCommand) != 0;
        const auto character = [characters characterAtIndex:0];
        if (std::ranges::any_of(readouts, [](const auto& field) { return field && field->focused(); })
            && character != NSF1FunctionKey && character != NSF11FunctionKey) return false;
        if (!command && character != NSF1FunctionKey && character != NSF11FunctionKey && character != 0x1b) return false;
        return key({character, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), command});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return root;
    }

    void detach() {
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        for (const auto& readout : readouts) if (readout) readout->detach(false);
        captions.detach();
        fileCaptions.detach();
        backdrop.detach();
        [root removeFromSuperview];
    }

    void repaint() {
        backdrop.invalidate({0, 0, bodyFrame.width + 12, bodyFrame.height + 32});
        captions.invalidate({0, 0, bodyFrame.width, bodyFrame.height});
        fileCaptions.invalidate({0, 0, bodyFrame.width, bodyFrame.height});
    }

    void paint(sequence::Painter& painter) const {
        paintPropertyPage(painter, {5, 27, bodyFrame.width + 2, bodyFrame.height + 1});
        painter.fill({5, 26, bodyFrame.width + 2, 1}, 0xffffffff);
        const auto tab = [&](std::size_t i) {
            paintPropertyTab(painter, tabFrames[i], {state.tabs[i], classicDialogCaptionHeight(state.tabs[i], 12, propertyTabJapaneseHeight),
                6, static_cast<int>(i) == page, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        };
        for (std::size_t i = tabCount; i-- > 0;) if (static_cast<int>(i) != page) tab(i);
        tab(static_cast<std::size_t>(page));
    }

    void paintLabels(sequence::Painter& painter) const {
        for (const auto& label : labels) {
            if (label.page != page) continue;
            auto frame = area(label);
            if (label.style == TextStyle::frameOnly) {
                paintInsetTextFrame(painter, frame, true);
                continue;
            }
            frame.x += 2;
            frame.width = std::max(0.0f, frame.width - 4);
            const bool fileMetadata = label.page < static_cast<int>(state.files.size()) && state.files[label.page];
            const auto height = classicDialogCaptionHeight(*label.text, label.style == TextStyle::cache || fileMetadata ? 12 : 11, 11);
            painter.text(frame, *label.text, sequence::Font::caption, height, 0xff000000,
                sequence::TextAlignment::left, 0.7f, true);
        }
        if (page == cachePage) {
            const auto frame = Region{8, 8, bodyFrame.width - 16, 28};
            const auto height = classicDialogCaptionHeight(state.keepLabel, 12, 10);
            const bool focused = root.window.firstResponder == keep;
            if (!retainedKeep || !retainedKeep->paint(painter, height, true, keep->pressed, focused))
                paintPropertyCheck(painter, frame, state.keepLabel, height, true, state.keep, keep->pressed, focused);
        }
    }
};

NativeFileProperties::NativeFileProperties(State state, int selected, std::function<void(bool)> keep)
    : impl_(std::make_unique<Impl>(std::move(state), selected, std::move(keep))) {
    impl_->key = [this](auto event) { return commandKey && commandKey(event); };
}
NativeFileProperties::~NativeFileProperties() = default;
const std::string& NativeFileProperties::title() const { return impl_->state.title; }
bool NativeFileProperties::matches(const State& state) const { return impl_->state == state; }
int NativeFileProperties::selectedPage() const { return impl_->page; }
void NativeFileProperties::selectPage(int index) { impl_->selectPage(index); }
void* NativeFileProperties::attach(void* parent) { return impl_->attach(static_cast<NSView*>(parent)); }
void NativeFileProperties::detach() { impl_->detach(); }

}
