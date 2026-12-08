#include "HalionAutomationWindow.h"

#include "AppKitModalWindow.h"

#import <AppKit/AppKit.h>

#include <producer/music/midi.h>
#include <algorithm>
#include <array>
#include <string_view>

@interface ProducerHalionAutomationView : NSView
@end
@implementation ProducerHalionAutomationView
- (BOOL)isFlipped { return YES; }
@end

@interface ProducerHalionAutomationActions : NSObject <NSTableViewDataSource, NSTableViewDelegate, NSSearchFieldDelegate> {
@public
    std::function<void(id)> activate;
    std::function<NSInteger()> rows;
    std::function<NSView*(NSTableColumn*, NSInteger)> cell;
}
- (void)changed:(id)sender;
@end

@implementation ProducerHalionAutomationActions
- (void)changed:(id)sender { if (activate) activate(sender); }
- (void)controlTextDidChange:(NSNotification*)message { [self changed:message.object]; }
- (void)tableViewSelectionDidChange:(NSNotification*)message { [self changed:message.object]; }
- (NSInteger)numberOfRowsInTableView:(NSTableView*)table { return rows ? rows() : 0; }
- (NSView*)tableView:(NSTableView*)table viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    return cell ? cell(column, row) : nil;
}
@end

namespace desktop {
namespace {
namespace midi = producer::music;
constexpr int width = 720, height = 430;
constexpr NSControlStateValue on = NSControlStateValueOn;

NSString* text(std::string_view value) {
    auto* converted = [[[NSString alloc] initWithBytes:value.data() length:value.size()
        encoding:NSUTF8StringEncoding] autorelease];
    return converted ? converted : @"";
}

bool matches(std::string_view value, NSString* query) {
    return [text(value) rangeOfString:query options:NSCaseInsensitiveSearch | NSDiacriticInsensitiveSearch].location != NSNotFound;
}
}

struct HalionAutomationWindow::Impl {
    AppKitModalWindow window;
    ProducerHalionAutomationView* root = [ProducerHalionAutomationView new];
    ProducerHalionAutomationActions* actions = [ProducerHalionAutomationActions new];
    NSSearchField* search = nil;
    NSTableView* table = nil;
    NSPopUpButton* channel = nil;
    NSPopUpButton* controller = nil;
    NSButton* addLane = nil;
    NSButton* replace = nil;
    NSButton* applyButton = nil;
    NSButton* cancel = nil;
    NSButton* editText = nil;
    NSButton* parameterLane = nil;
    NSTextField* status = nil;
    std::vector<HalionAutomationParameter> parameters;
    std::vector<HalionAutomationInput> inputs;
    std::optional<SequencePart> part;
    std::vector<std::size_t> matchesQuery;
    Apply apply;
    AddParameterLane addParameterLane;

    Impl() {
        actions->activate = [this](id sender) {
            if (sender == search) filter();
            else if (sender == cancel) window.finish(0);
            else if (sender == editText) window.finish(2);
            else if (sender == applyButton) submit();
            else if (sender == parameterLane) submitParameterLane();
            else update(sender != replace && sender != addLane);
        };
        actions->rows = [this] { return static_cast<NSInteger>(matchesQuery.size()); };
        actions->cell = [this](auto* column, auto row) { return tableCell(column, row); };

        search = [[[NSSearchField alloc] initWithFrame:NSMakeRect(18, 16, 684, 26)] autorelease];
        search.placeholderString = @"Search parameter, unit, or slot";
        search.accessibilityLabel = @"Search HALion Parameters";
        search.delegate = actions;
        [root addSubview:search];

        auto* scroll = [[[NSScrollView alloc] initWithFrame:NSMakeRect(18, 52, 684, 224)] autorelease];
        scroll.hasVerticalScroller = YES;
        scroll.borderType = NSBezelBorder;
        table = [[[NSTableView alloc] initWithFrame:scroll.bounds] autorelease];
        table.accessibilityLabel = @"HALion parameters";
        table.usesAlternatingRowBackgroundColors = YES;
        table.allowsMultipleSelection = NO;
        table.dataSource = actions;
        table.delegate = actions;
        constexpr std::array columnWidths{336.0, 218.0, 112.0};
        NSArray<NSString*>* columnNames = @[@"Parameter", @"Unit / Slot", @"Value"];
        for (std::size_t index = 0; index < columnWidths.size(); ++index) {
            auto* column = [[[NSTableColumn alloc] initWithIdentifier:[NSString stringWithFormat:@"%zu", index]] autorelease];
            column.title = columnNames[index];
            column.width = columnWidths[index];
            [table addTableColumn:column];
        }
        scroll.documentView = table;
        [root addSubview:scroll];

        label(@"PChannel", NSMakeRect(18, 294, 66, 19));
        channel = popup(@"PChannel", NSMakeRect(87, 289, 76, 26));
        label(@"CC", NSMakeRect(181, 294, 28, 19));
        controller = popup(@"CC", NSMakeRect(213, 289, 76, 26));
        for (unsigned cc = midi::firstAssignableController; cc <= midi::lastAssignableController; ++cc) {
            [controller addItemWithTitle:[NSString stringWithFormat:@"%u", cc]];
            controller.lastItem.tag = cc;
        }
        addLane = button(@"Add CC lane to selected Sequence Part", NSMakeRect(310, 288, 392, 26), NSButtonTypeSwitch);
        replace = button(@"Use this CC and confirm the change", NSMakeRect(18, 323, 684, 23), NSButtonTypeSwitch);
        status = label(@"", NSMakeRect(18, 352, 684, 19));
        status.textColor = NSColor.secondaryLabelColor;
        status.lineBreakMode = NSLineBreakByTruncatingTail;

        editText = button(@"Edit Routes as Text…", NSMakeRect(18, 389, 166, 25));
        parameterLane = button(@"Add Parameter Lane", NSMakeRect(196, 389, 164, 25));
        cancel = button(@"Cancel", NSMakeRect(504, 389, 92, 25));
        cancel.keyEquivalent = @"\033";
        applyButton = button(@"Apply", NSMakeRect(610, 389, 92, 25));
        applyButton.keyEquivalent = @"\r";
    }

    ~Impl() {
        window.close();
        [root release];
        [actions release];
    }

    NSButton* button(NSString* title, NSRect frame, NSButtonType type = NSButtonTypeMomentaryPushIn) {
        auto* control = [NSButton buttonWithTitle:title target:actions action:@selector(changed:)];
        control.buttonType = type;
        control.frame = frame;
        [root addSubview:control];
        return control;
    }

    NSTextField* label(NSString* title, NSRect frame) {
        auto* control = [NSTextField labelWithString:title];
        control.frame = frame;
        [root addSubview:control];
        return control;
    }

    NSPopUpButton* popup(NSString* label, NSRect frame) {
        auto* control = [[[NSPopUpButton alloc] initWithFrame:frame pullsDown:NO] autorelease];
        control.accessibilityLabel = label;
        control.target = actions;
        control.action = @selector(changed:);
        [root addSubview:control];
        return control;
    }

    const HalionAutomationParameter* selection() const {
        const auto row = table.selectedRow;
        return row >= 0 && static_cast<std::size_t>(row) < matchesQuery.size()
            ? &parameters[matchesQuery[static_cast<std::size_t>(row)]] : nullptr;
    }

    NSView* tableCell(NSTableColumn* column, NSInteger row) const {
        if (row < 0 || static_cast<std::size_t>(row) >= matchesQuery.size()) return nil;
        const auto& parameter = parameters[matchesQuery[static_cast<std::size_t>(row)]];
        const std::array<std::string_view, 3> values{parameter.name, parameter.unit, parameter.value};
        auto* cell = (NSTableCellView*)[table makeViewWithIdentifier:column.identifier owner:nil];
        if (!cell) {
            cell = [[[NSTableCellView alloc] initWithFrame:NSMakeRect(0, 0, column.width, 20)] autorelease];
            cell.identifier = column.identifier;
            auto* caption = [NSTextField labelWithString:@""];
            caption.frame = NSInsetRect(cell.bounds, 4, 1);
            caption.autoresizingMask = NSViewWidthSizable;
            caption.lineBreakMode = NSLineBreakByTruncatingTail;
            [cell addSubview:caption];
            cell.textField = caption;
        }
        cell.textField.stringValue = text(values[static_cast<std::size_t>(column.identifier.intValue)]);
        cell.toolTip = cell.textField.stringValue;
        return cell;
    }

    void filter() {
        const auto query = [search.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        const auto* previous = selection();
        NSInteger selected = -1;
        matchesQuery.clear();
        for (std::size_t index = 0; index < parameters.size(); ++index) {
            const auto& parameter = parameters[index];
            if (query.length && !matches(parameter.name, query) && !matches(parameter.unit, query)) continue;
            if (previous == &parameter) selected = static_cast<NSInteger>(matchesQuery.size());
            matchesQuery.push_back(index);
        }
        [table reloadData];
        if (selected >= 0 || matchesQuery.size() == 1)
            [table selectRowIndexes:[NSIndexSet indexSetWithIndex:static_cast<NSUInteger>(std::max<NSInteger>(0, selected))]
                byExtendingSelection:NO];
        else [table deselectAll:nil];
        update(true);
    }

    void update(bool resetConfirmation) {
        const auto selectedChannel = channel.selectedItem.tag;
        const auto selectedCC = controller.selectedItem.tag;
        const auto input = std::ranges::find_if(inputs, [&](const auto& item) {
            return item.channel == selectedChannel && item.controller == selectedCC;
        });
        addLane.enabled = part && part->channel == selectedChannel;
        if (resetConfirmation) replace.state = NSControlStateValueOff;
        const bool conflict = input != inputs.end();
        replace.hidden = !conflict;
        if (!selection()) status.stringValue = @"Select a published HALion parameter.";
        else if (conflict && !input->parameter.empty())
            status.stringValue = [NSString stringWithFormat:@"This CC is assigned to %@.%@", text(input->parameter),
                input->usedInProject ? @" Existing CC events will use the new target." : @""];
        else if (conflict) status.stringValue = @"This CC already has events in this Project.";
        else if (!addLane.enabled) status.stringValue = @"Select a matching Sequence Part before opening this window to add a lane.";
        else status.stringValue = @"The assignment applies to CC events on this PChannel.";
        status.toolTip = status.stringValue;
        applyButton.enabled = selection() && channel.selectedItem && (!conflict || replace.state == on);
        parameterLane.enabled = selection() && channel.selectedItem && bool(addParameterLane);
    }

    void submit() {
        const auto* parameter = selection();
        if (!parameter || !applyButton.enabled) return;
        const auto error = apply(*parameter, static_cast<std::uint32_t>(channel.selectedItem.tag),
            static_cast<std::uint8_t>(controller.selectedItem.tag), addLane.enabled && addLane.state == on);
        if (error.empty()) window.finish(1);
        else {
            status.stringValue = text(error);
            status.toolTip = status.stringValue;
        }
    }
    void submitParameterLane() {
        const auto* parameter=selection();
        if(!parameter||!parameterLane.enabled)return;
        const auto error=addParameterLane(*parameter,static_cast<std::uint32_t>(channel.selectedItem.tag));
        if(error.empty())window.finish(1);
        else{
            status.stringValue=text(error);
            status.toolTip=status.stringValue;
        }
    }
};

HalionAutomationWindow::HalionAutomationWindow() : impl_(std::make_unique<Impl>()) {}
HalionAutomationWindow::~HalionAutomationWindow() = default;
bool HalionAutomationWindow::active() const { return impl_->window.active(); }

bool HalionAutomationWindow::show(void* owner, std::vector<HalionAutomationParameter> parameters,
    std::vector<std::uint32_t> channels, std::vector<HalionAutomationInput> inputs,
    std::optional<SequencePart> part, Apply apply, AddParameterLane addParameterLane, std::function<void()> editText) {
    auto* view = impl_.get();
    if (view->window.active()) return false;
    [view->table deselectAll:nil];
    view->matchesQuery.clear();
    view->parameters = std::move(parameters);
    view->inputs = std::move(inputs);
    view->part = std::move(part);
    view->apply = std::move(apply);
    view->addParameterLane = std::move(addParameterLane);
    [view->channel removeAllItems];
    for (const auto channel : channels) {
        [view->channel addItemWithTitle:[NSString stringWithFormat:@"%u", channel + 1]];
        view->channel.lastItem.tag = channel;
    }
    if (view->part) {
        [view->channel selectItemWithTag:view->part->channel];
        view->addLane.title = text("Add CC lane to " + view->part->name);
        view->addLane.state = on;
    } else {
        view->addLane.title = @"Add CC lane to selected Sequence Part";
        view->addLane.state = NSControlStateValueOff;
    }
    [view->controller selectItemAtIndex:0];
    view->search.stringValue = @"";
    view->filter();
    return view->window.show(owner, "HALion Automation", width, height, [view](void* anchor) {
        auto* parent = static_cast<NSView*>(anchor);
        view->root.frame = parent.bounds;
        [parent addSubview:view->root];
        [parent.window makeFirstResponder:view->search];
        return true;
    }, [view] { [view->root removeFromSuperview]; }, [view, editText = std::move(editText)](int result) {
        view->apply = {};
        view->addParameterLane = {};
        if (result == 2 && editText) editText();
    }, AppKitModalCaption::system);
}

}
