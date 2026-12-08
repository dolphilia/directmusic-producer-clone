#include "HalionMixerWindow.h"
#include "AppKitModalWindow.h"
#include "NativeAppKitWindow.h"

#import <AppKit/AppKit.h>

#include <charconv>
#include <string_view>

@interface ProducerHalionMixerView : NSView
@end
@implementation ProducerHalionMixerView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (void)drawRect:(NSRect)dirtyRect {
    [NSColor.windowBackgroundColor setFill];
    NSRectFill(dirtyRect);
}
@end

@interface ProducerHalionMixerActions : NSObject <NSTextFieldDelegate> {
@public
    std::function<void(id)> action;
    std::function<void(NSTextField*)> beginEdit;
    std::function<void(NSTextField*)> changeEdit;
    std::function<void(NSTextField*, bool)> endEdit;
}
- (void)activate:(id)sender;
@end
@implementation ProducerHalionMixerActions
- (void)activate:(id)sender { if (action) action(sender); }
- (void)controlTextDidBeginEditing:(NSNotification*)message {
    if (beginEdit) beginEdit(message.object);
}
- (void)controlTextDidChange:(NSNotification*)message {
    if (changeEdit) changeEdit(message.object);
}
- (void)controlTextDidEndEditing:(NSNotification*)message {
    if (endEdit) endEdit(message.object, [message.userInfo[@"NSTextMovement"] integerValue] == NSCancelTextMovement);
}
@end

namespace desktop {
namespace {
constexpr int width = 760, height = 627, rowHeight = 27;

NSString* nativeString(std::string_view value) {
    auto* result = [[[NSString alloc] initWithBytes:value.data() length:value.size()
        encoding:NSUTF8StringEncoding] autorelease];
    return result ? result : @"";
}

std::optional<int> controllerValue(NSTextField* field) {
    const auto* trimmed = [field.stringValue
        stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet].UTF8String;
    if (!trimmed) return {};
    const std::string_view value(trimmed);
    int number = 0;
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
    if (error == std::errc{} && end == value.data() + value.size() && number >= 0 && number <= 127)
        return number;
    return {};
}
}

struct HalionMixerWindow::Impl {
    struct Controls {
        NSTextField* instrument;
        NSTextField* band;
        NSTextField* volume;
        NSTextField* pan;
        NSButton* mute;
        NSButton* solo;
    };
    void* owner;
    const bool japanese;
    Actions actions;
    NativeAppKitWindow window;
    ProducerHalionMixerView* root;
    ProducerHalionMixerActions* target = [ProducerHalionMixerActions new];
    NSTextField* context = nil;
    NSTextField* status = nil;
    NSPopUpButton* channel = nil;
    NSPopUpButton* part = nil;
    NSPopUpButton* cc = nil;
    NSTextField* ccValue = nil;
    NSButton* replace = nil;
    NSButton* setCC = nil;
    NSButton* editor = nil;
    NSButton* automation = nil;
    NSButton* outputs = nil;
    AppKitModalWindow outputSheet;
    NSTextField* editedField = nil;
    std::uint64_t editRevision = 0;
    bool editChanged = false;
    std::array<Controls, channelCount> controls{};
    State state;

    Impl(void* parent, bool useJapanese, Actions callbacks)
        : owner(parent), japanese(useJapanese), actions(std::move(callbacks)),
          window({NativeAppKitWindow::centredContentBounds(parent, {width, height}), {width, height},
                  {width, height}, NativeAppKitWindow::Style::standard, true, false, true, std::nullopt},
              [this] { setShown(false); }, {}, {}),
          root([[[ProducerHalionMixerView alloc] initWithFrame:NSMakeRect(0, 0, width, height)] autorelease]) {
        window.setTitle(japanese ? "HALion ミキサー" : "HALion Mixer");
        [static_cast<NSView*>(window.contentView()) addSubview:root];
        target->action = [this](id sender) { activate(sender); };
        target->beginEdit = [this](NSTextField* field) {
            editedField = field;
            editRevision = state.revision;
            editChanged = false;
        };
        target->changeEdit = [this](NSTextField* field) {
            if (field == editedField) editChanged = true;
        };
        target->endEdit = [this](NSTextField* field, bool cancel) { finishBandEdit(field, cancel); };

        context = label(root, @"", NSMakeRect(16, 15, 730, 19));
        label(root, @"PCh", NSMakeRect(23, 46, 39, 19));
        label(root, title(@"Instrument", @"音色"), NSMakeRect(66, 46, 257, 19));
        label(root, title(@"Band", @"バンド"), NSMakeRect(334, 46, 146, 19));
        label(root, title(@"Vol", @"音量"), NSMakeRect(485, 46, 47, 19));
        label(root, title(@"Pan", @"パン"), NSMakeRect(541, 46, 47, 19));
        label(root, title(@"Mute", @"ミュート"), NSMakeRect(606, 46, 59, 19));
        label(root, title(@"Solo", @"ソロ"), NSMakeRect(676, 46, 52, 19));

        auto* scroll = [[[NSScrollView alloc] initWithFrame:NSMakeRect(16, 66, 728, 434)] autorelease];
        scroll.borderType = NSBezelBorder;
        scroll.hasVerticalScroller = YES;
        auto* rows = [[[ProducerHalionMixerView alloc]
            initWithFrame:NSMakeRect(0, 0, 724, rowHeight * channelCount)] autorelease];
        scroll.documentView = rows;
        [root addSubview:scroll];
        for (std::size_t index = 0; index < controls.size(); ++index) {
            const auto y = static_cast<CGFloat>(index * rowHeight);
            auto* number = [NSString stringWithFormat:@"%zu", index + 1];
            label(rows, number, NSMakeRect(8, y + 5, 34, 19));
            controls[index] = {
                label(rows, @"", NSMakeRect(50, y + 5, 260, 19)),
                label(rows, @"", NSMakeRect(318, y + 5, 145, 19)),
                field(rows, NSMakeRect(468, y + 3, 45, 22), title(@"Band Volume", @"バンド音量"), number),
                field(rows, NSMakeRect(524, y + 3, 45, 22), title(@"Band Pan", @"バンドのパン"), number),
                check(rows, NSMakeRect(596, y + 3, 20, 22), title(@"Mute", @"ミュート"), number),
                check(rows, NSMakeRect(666, y + 3, 20, 22), title(@"Solo", @"ソロ"), number)
            };
        }

        label(root, title(@"Sequence CC at cursor", @"カーソル位置のシーケンスCC"), NSMakeRect(16, 509, 290, 19));
        channel = popup(NSMakeRect(16, 533, 70, 25), @"PChannel");
        for (std::size_t index = 0; index < channelCount; ++index)
            [channel addItemWithTitle:[NSString stringWithFormat:@"%zu", index + 1]];
        part = popup(NSMakeRect(90, 533, 218, 25), title(@"Sequence Part", @"シーケンス パート"));
        cc = popup(NSMakeRect(312, 533, 134, 25), title(@"Controller", @"コントローラー"));
        const std::array controllers{
            std::pair{7, title(@"Volume (CC7)", @"音量 (CC7)")},
            std::pair{10, title(@"Pan (CC10)", @"パン (CC10)")},
            std::pair{11, title(@"Expression (CC11)", @"Expression (CC11)")},
            std::pair{91, @"AUX 1 (CC91)"}, std::pair{92, @"AUX 2 (CC92)"},
            std::pair{93, @"AUX 3 (CC93)"}, std::pair{94, @"AUX 4 (CC94)"}};
        for (const auto& [number, name] : controllers) {
            [cc addItemWithTitle:name];
            cc.lastItem.tag = number;
        }
        ccValue = field(root, NSMakeRect(454, 535, 48, 22), title(@"CC Value", @"CCの値"), nil);
        ccValue.placeholderString = @"0–127";
        replace = button(title(@"Replace point", @"既存の点を置換"), NSMakeRect(514, 533, 135, 25), NSButtonTypeSwitch);
        setCC = button(title(@"Set CC", @"CCを設定"), NSMakeRect(660, 531, 84, 30));
        status = label(root, @"", NSMakeRect(16, 564, 728, 19));
        status.textColor = NSColor.secondaryLabelColor;
        editor = button(title(@"Multi / Effects…", @"Multi・エフェクト…"), NSMakeRect(16, 591, 162, 28));
        automation = button(title(@"HALion Automation…", @"HALion オートメーション…"), NSMakeRect(183, 591, 200, 28));
        outputs = button(title(@"Audio Outputs…", @"オーディオ出力…"), NSMakeRect(388, 591, 159, 28));
    }

    ~Impl() {
        outputSheet.close();
        target->action = {};
        target->beginEdit = {};
        target->changeEdit = {};
        target->endEdit = {};
        window.prepareToClose();
        [target release];
    }

    NSString* title(NSString* english, NSString* localized) const { return japanese ? localized : english; }

    NSTextField* label(NSView* parent, NSString* content, NSRect frame) {
        auto* item = [NSTextField labelWithString:content];
        item.frame = frame;
        item.lineBreakMode = NSLineBreakByTruncatingTail;
        [parent addSubview:item];
        return item;
    }

    void showOutputs(std::vector<PluginOutputRow> rows,SaveOutputs save) {
        if(outputSheet.active()||rows.empty())return;
        constexpr int panelWidth=646,panelHeight=392,line=28;
        auto* panel=[[[ProducerHalionMixerView alloc] initWithFrame:NSMakeRect(0,0,panelWidth,panelHeight)] autorelease];
        auto* scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(16,42,panelWidth-32,268)] autorelease];
        scroll.borderType=NSBezelBorder;
        scroll.hasVerticalScroller=YES;
        auto* list=[[[ProducerHalionMixerView alloc] initWithFrame:NSMakeRect(0,0,608,line*rows.size())] autorelease];
        list.autoresizingMask=NSViewWidthSizable;
        scroll.documentView=list;
        [panel addSubview:scroll];
        label(panel,title(@"HALion Bus",@"HALionバス"),NSMakeRect(25,17,198,19));
        label(panel,title(@"Display Name",@"表示名"),NSMakeRect(235,17,194,19));
        label(panel,title(@"Monitor",@"再生"),NSMakeRect(443,17,73,19));
        label(panel,title(@"WAV",@"WAV"),NSMakeRect(535,17,45,19));
        struct OutputControl { PluginOutputRoute route; NSTextField* alias; NSButton* monitor; NSButton* wave; };
        std::vector<OutputControl> controls;
        const auto option=[&](NSString* hint,NSRect bounds,bool checked){
            auto* item=[NSButton checkboxWithTitle:@"" target:nil action:nil];
            item.frame=bounds;
            item.accessibilityLabel=hint;
            item.state=checked?NSControlStateValueOn:NSControlStateValueOff;
            [list addSubview:item];
            return item;
        };
        for(auto& row:rows){
            const auto y=static_cast<CGFloat>(line*controls.size());
            auto* bus=nativeString(row.route.name);
            auto* caption=row.available?bus:[bus stringByAppendingString:title(@" (Unavailable)",@"（利用不可）")];
            label(list,caption,NSMakeRect(8,y+5,197,19)).toolTip=caption;
            auto* alias=[[[NSTextField alloc] initWithFrame:NSMakeRect(217,y+3,195,22)] autorelease];
            alias.stringValue=nativeString(row.route.label);
            alias.placeholderString=bus;
            alias.accessibilityLabel=[title(@"Display Name",@"表示名") stringByAppendingFormat:@", %@",caption];
            [list addSubview:alias];
            auto* monitor=option([title(@"Monitor",@"再生") stringByAppendingFormat:@", %@",caption],
                NSMakeRect(448,y+2,27,24),row.route.monitor);
            auto* wave=option([title(@"WAV",@"WAV") stringByAppendingFormat:@", %@",caption],
                NSMakeRect(539,y+2,27,24),row.route.exportWave);
            controls.push_back({std::move(row.route),alias,monitor,wave});
        }
        auto* notice=label(panel,title(@"Monitor feeds the mix. WAV adds a file when you choose split export.",
            @"「再生」はミックスへ、「WAV」は分割書き出しに追加します。"),NSMakeRect(16,318,614,19));
        notice.textColor=NSColor.secondaryLabelColor;
        auto* target=[[ProducerHalionMixerActions alloc] init];
        auto actions=std::shared_ptr<ProducerHalionMixerActions>(target,[](ProducerHalionMixerActions* p){[p release];});
        auto* apply=[NSButton buttonWithTitle:title(@"Apply",@"適用") target:target action:@selector(activate:)];
        apply.frame=NSMakeRect(544,350,86,27);
        apply.keyEquivalent=@"\r";
        [panel addSubview:apply];
        auto* cancel=[NSButton buttonWithTitle:title(@"Cancel",@"キャンセル") target:target action:@selector(activate:)];
        cancel.frame=NSMakeRect(437,350,99,27);
        cancel.keyEquivalent=@"\033";
        [panel addSubview:cancel];
        target->action=[this,apply,notice,controls=std::move(controls),save=std::move(save)](id sender){
            if(sender!=apply){outputSheet.finish(0);return;}
            std::vector<PluginOutputRoute> routes;
            for(const auto& control:controls){
                auto route=control.route;
                NSString* name=[control.alias.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
                route.label=name.UTF8String?: "";
                route.monitor=control.monitor.state==NSControlStateValueOn;
                route.exportWave=control.wave.state==NSControlStateValueOn;
                if(route.monitor||route.exportWave||!route.label.empty())routes.push_back(std::move(route));
            }
            const auto error=save(std::move(routes));
            if(error.empty())outputSheet.finish(1);
            else {notice.stringValue=nativeString(error);notice.toolTip=notice.stringValue;}
        };
        if(!outputSheet.show(root,japanese?"HALion オーディオ出力":"HALion Audio Outputs",panelWidth,panelHeight,
            [panel](void* parent){[static_cast<NSView*>(parent) addSubview:panel];return true;},
            [panel]{[panel removeFromSuperview];},[actions](int){},AppKitModalCaption::system))
            status.stringValue=title(@"Close the current dialog before opening Audio Outputs.",
                @"現在のダイアログを閉じてからオーディオ出力を開いてください。");
    }

    NSTextField* field(NSView* parent, NSRect frame, NSString* caption, NSString* number) {
        auto* item = [[[NSTextField alloc] initWithFrame:frame] autorelease];
        item.alignment = NSTextAlignmentRight;
        item.accessibilityLabel = number ? [caption stringByAppendingFormat:@", PChannel %@", number] : caption;
        item.delegate = number ? target : nil;
        item.target = number ? nil : target;
        if (!number) item.action = @selector(activate:);
        [parent addSubview:item];
        return item;
    }

    NSButton* button(NSString* caption, NSRect frame, NSButtonType type = NSButtonTypeMomentaryPushIn) {
        auto* item = [NSButton buttonWithTitle:caption target:target action:@selector(activate:)];
        item.buttonType = type;
        item.frame = frame;
        [root addSubview:item];
        return item;
    }

    NSButton* check(NSView* parent, NSRect frame, NSString* caption, NSString* number) {
        auto* item = [NSButton checkboxWithTitle:@"" target:target action:@selector(activate:)];
        item.frame = frame;
        item.accessibilityLabel = [caption stringByAppendingFormat:@", PChannel %@", number];
        [parent addSubview:item];
        return item;
    }

    NSPopUpButton* popup(NSRect frame, NSString* caption) {
        auto* item = [[[NSPopUpButton alloc] initWithFrame:frame pullsDown:NO] autorelease];
        item.accessibilityLabel = caption;
        item.target = target;
        item.action = @selector(activate:);
        [root addSubview:item];
        return item;
    }

    void setShown(bool shown) {
        if(!shown)outputSheet.close();
        if (shown) window.attachToOwner(owner);
        window.setShown(shown);
        if (shown) window.activate(root);
        actions.visibilityChanged();
    }

    void showValue(NSTextField* field, std::optional<int> value, bool editable) {
        if (field == editedField) return;
        field.stringValue = value ? [NSString stringWithFormat:@"%d", *value] : @"";
        field.placeholderString = @"—";
        field.enabled = editable;
    }

    void fillParts() {
        const auto previous = part.selectedItem;
        const auto track = previous ? previous.tag : -1;
        [part removeAllItems];
        const auto index = static_cast<std::size_t>(channel.indexOfSelectedItem);
        if (index < channelCount) {
            for (const auto& item : state.rows[index].parts) {
                [part addItemWithTitle:nativeString(item.title)];
                part.lastItem.tag = static_cast<NSInteger>(item.track);
            }
        }
        const auto selected = [part indexOfItemWithTag:track];
        if (selected >= 0) [part selectItemAtIndex:selected];
        part.enabled = cc.enabled = ccValue.enabled = replace.enabled = setCC.enabled = part.numberOfItems > 0;
        replace.state = NSControlStateValueOff;
    }

    void update(State current) {
        state = std::move(current);
        context.stringValue = nativeString(state.position);
        for (std::size_t index = 0; index < controls.size(); ++index) {
            auto& c = controls[index];
            const auto& row = state.rows[index];
            c.instrument.stringValue = c.instrument.toolTip = nativeString(row.instrument);
            c.band.stringValue = c.band.toolTip = nativeString(row.band);
            c.mute.enabled = c.solo.enabled = row.routed;
            showValue(c.volume, row.volume, row.editable);
            showValue(c.pan, row.pan, row.editable);
        }
        editor.enabled = state.editor;
        automation.enabled = state.automation;
        outputs.enabled = state.outputs;
        fillParts();
    }

    void finishBandEdit(NSTextField* field, bool cancel) {
        const bool shouldCommit = !cancel && field == editedField && editChanged;
        editedField = nil;
        editChanged = false;
        for (std::uint32_t index = 0; index < controls.size(); ++index) {
            auto& c = controls[index];
            if (field != c.volume && field != c.pan) continue;
            const auto volume = field == c.volume;
            if (shouldCommit) {
                if (const auto number = controllerValue(field))
                    status.stringValue = nativeString(actions.setBandValue(editRevision, index, volume, *number));
                else status.stringValue = title(@"Enter a value from 0 to 127.", @"0〜127の値を入力してください。");
            }
            const auto& row = state.rows[index];
            showValue(field, volume ? row.volume : row.pan, row.editable);
            return;
        }
    }

    void activate(id sender) {
        if (sender == channel) fillParts();
        else if (sender == editor) actions.showEditor();
        else if (sender == automation) actions.showAutomation();
        else if (sender == outputs) actions.showOutputs();
        else if (sender == part || sender == cc) replace.state = NSControlStateValueOff;
        else if ((sender == setCC || sender == ccValue) && part.selectedItem) {
            if (const auto number = controllerValue(ccValue)) {
                status.stringValue = nativeString(actions.setController(state.revision,
                    static_cast<std::uint32_t>(channel.indexOfSelectedItem),
                    static_cast<std::size_t>(part.selectedItem.tag), static_cast<std::uint8_t>(cc.selectedItem.tag),
                    *number, replace.state == NSControlStateValueOn));
            } else status.stringValue = title(@"Enter a value from 0 to 127.", @"0〜127の値を入力してください。");
        } else {
            for (std::uint32_t index = 0; index < controls.size(); ++index) {
                const auto& c = controls[index];
                if (sender == c.mute || sender == c.solo) {
                    actions.toggleOutput(index, sender == c.solo);
                    return;
                }
            }
        }
    }
};

HalionMixerWindow::HalionMixerWindow(void* owner, bool japanese, Actions actions)
    : impl_(std::make_unique<Impl>(owner, japanese, std::move(actions))) {}
HalionMixerWindow::~HalionMixerWindow() = default;
void HalionMixerWindow::setShown(bool shown) { impl_->setShown(shown); }
bool HalionMixerWindow::shown() const { return impl_->window.isVisible(); }
void* HalionMixerWindow::contentView() const { return impl_->window.contentView(); }
void HalionMixerWindow::showOutputs(std::vector<PluginOutputRow> rows,SaveOutputs save) {
    impl_->showOutputs(std::move(rows),std::move(save));
}
void HalionMixerWindow::update(State state) { impl_->update(std::move(state)); }
void HalionMixerWindow::setOutput(std::uint32_t channel, bool muted, bool solo) {
    const auto& c = impl_->controls.at(channel);
    c.mute.state = muted ? NSControlStateValueOn : NSControlStateValueOff;
    c.solo.state = solo ? NSControlStateValueOn : NSControlStateValueOff;
}
}
