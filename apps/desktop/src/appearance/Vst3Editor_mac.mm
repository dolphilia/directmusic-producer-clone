#define JUCE_CORE_INCLUDE_NATIVE_HEADERS 1
#define JUCE_CORE_INCLUDE_OBJC_HELPERS 1
#define JUCE_VST3HEADERS_INCLUDE_HEADERS_ONLY 1

#include "Vst3Editor.h"

#include <juce_audio_processors_headless/juce_audio_processors_headless.h>

// The fixed headless host owns the connected component and controller. It also
// implements the VST3 state envelope used by existing Producer projects.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunneeded-internal-declaration"
#include <juce_audio_processors_headless/format_types/juce_VST3PluginFormatImpl.h>
#pragma clang diagnostic pop

#import <AppKit/AppKit.h>

#include <atomic>
#include <cmath>
#include <limits>
#include <utility>

namespace {
using namespace Steinberg;

NSSize contentSize(const ViewRect& bounds) {
    const auto width = static_cast<std::int64_t>(bounds.right) - bounds.left;
    const auto height = static_cast<std::int64_t>(bounds.bottom) - bounds.top;
    if (width <= 0 || height <= 0 || width > std::numeric_limits<int32>::max() ||
        height > std::numeric_limits<int32>::max()) return NSZeroSize;
    return NSMakeSize(static_cast<CGFloat>(width), static_cast<CGFloat>(height));
}

ViewRect logicalBounds(NSSize size) {
    return {0, 0, static_cast<int32>(std::lround(size.width)), static_cast<int32>(std::lround(size.height))};
}

class PlugFrame final : public IPlugFrame {
public:
    PlugFrame(NSWindow* window, IPlugView& plugView) : window_(window), view_(&plugView) {}

    tresult PLUGIN_API queryInterface(const TUID iid, void** result) override {
        return juce::testForMultiple(*this, iid, juce::UniqueBase<IPlugFrame>{},
            juce::SharedBase<FUnknown, IPlugFrame>{}).extract(result);
    }
    uint32 PLUGIN_API addRef() override { return ++references_; }
    uint32 PLUGIN_API release() override {
        const auto remaining = --references_;
        if (remaining == 0) delete this;
        return remaining;
    }

    tresult PLUGIN_API resizeView(IPlugView* view, ViewRect* requested) override {
        if (![NSThread isMainThread] || window_ == nil || requested == nullptr || view != view_)
            return kInvalidArgument;
        const auto size = contentSize(*requested);
        if (NSEqualSizes(size, NSZeroSize)) return kInvalidArgument;
        if (resizing_ || sendingSize_) {
            return NSEqualSizes(size, window_.contentView.bounds.size) ? kResultOk : kResultFalse;
        }
        const juce::ScopedValueSetter guard(resizing_, true);
        [window_ setContentSize:size];
        notifySize();
        return kResultOk;
    }

    void notifySize() {
        if (window_ == nil || sendingSize_) return;
        const juce::ScopedValueSetter guard(sendingSize_, true);
        auto bounds = logicalBounds(window_.contentView.bounds.size);
        view_->onSize(&bounds);
    }

    void windowResized() {
        if (!resizing_) notifySize();
    }

    NSSize constrain(NSSize requested) {
        if (window_ == nil || resizing_) return requested;
        const auto current = [window_ frameRectForContentRect:NSZeroRect].size;
        auto bounds = logicalBounds(NSMakeSize(std::max(1.0, requested.width - current.width),
                                               std::max(1.0, requested.height - current.height)));
        view_->checkSizeConstraint(&bounds);
        const auto size = contentSize(bounds);
        if (NSEqualSizes(size, NSZeroSize)) return window_.frame.size;
        return NSMakeSize(size.width + current.width, size.height + current.height);
    }

    void detach() { window_ = nil; view_ = nullptr; }

private:
    std::atomic<uint32> references_{1};
    NSWindow* window_;
    IPlugView* view_;
    bool resizing_ = false;
    bool sendingSize_ = false;
};
}

@interface ProducerVst3WindowDelegate : NSObject <NSWindowDelegate> {
@public
    PlugFrame* frame;
    IPlugView* view;
    std::function<void()> closeEditor;
}
@end

@implementation ProducerVst3WindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)window {
    (void)window;
    if (closeEditor) closeEditor();
    return NO;
}
- (NSSize)windowWillResize:(NSWindow*)window toSize:(NSSize)size {
    (void)window;
    return frame ? frame->constrain(size) : size;
}
- (void)windowDidResize:(NSNotification*)notification {
    (void)notification;
    if (frame) frame->windowResized();
}
- (void)windowDidBecomeKey:(NSNotification*)notification {
    (void)notification;
    if (view) view->onFocus(true);
}
- (void)windowDidResignKey:(NSNotification*)notification {
    (void)notification;
    if (view) view->onFocus(false);
}
@end

namespace desktop {

bool loadVst3SlotProgram(juce::AudioPluginInstance& processor,unsigned midiChannel,std::span<const std::uint8_t> bytes) {
    using namespace Steinberg::Vst;
    auto* plugin=dynamic_cast<juce::VST3PluginInstanceHeadless*>(&processor);
    if(!plugin||midiChannel>=16||bytes.empty())return false;
    juce::VSTComSmartPtr<IUnitInfo> units;
    juce::VSTComSmartPtr<IProgramListData> programs;
    if(!units.loadFrom(plugin->getEditControllerPtr())||!programs.loadFrom(plugin->getIComponentPtr()))return false;
    UnitID selected{};
    if(units->getUnitByBus(kEvent,kInput,0,static_cast<Steinberg::int32>(midiChannel),selected)!=Steinberg::kResultOk)
        return false;
    juce::MemoryBlock data(bytes.data(),bytes.size());
    juce::VSTComSmartPtr stream{new Steinberg::MemoryStream(data.getData(),static_cast<Steinberg::TSize>(data.getSize())),
        juce::IncrementRef::no};
    PresetFile file(stream.get());
    ProgramListID list{};
    if(!file.readChunkList()||!file.getUnitProgramListID(list)||programs->programDataSupported(list)!=Steinberg::kResultOk)
        return false;
    const auto* entry=file.getEntry(kProgramData);
    if(!entry||entry->size<=4)return false;
    juce::VSTComSmartPtr program{new ReadOnlyBStream(stream.get(),entry->offset+4,entry->size-4),juce::IncrementRef::no};
    const auto previous=units->getSelectedUnit();
    if(units->selectUnit(selected)!=Steinberg::kResultOk)return false;
    const auto loaded=programs->setProgramData(list,0,program.get());
    units->selectUnit(previous);
    return loaded==Steinberg::kResultOk;
}

bool vst3ParameterUsesList(const juce::AudioProcessorParameter& parameter) noexcept {
    const auto* vst = dynamic_cast<const juce::VST3PluginInstanceHeadless::VST3Parameter*>(&parameter);
    return vst != nullptr && (vst->getParameterInfo().flags & Steinberg::Vst::ParameterInfo::kIsList) != 0;
}

struct Vst3Editor::Impl {
    juce::VSTComSmartPtr<IPlugView> view;
    juce::VSTComSmartPtr<PlugFrame> frame;
    NSWindow* window = nil;
    ProducerVst3WindowDelegate* delegate = nil;
    std::function<void()> closed;
    bool attached = false;

    void detach() {
        [window.parentWindow removeChildWindow:window];
        [window orderOut:nil];
        if (delegate) {
            delegate->view = nullptr;
            delegate->frame = nullptr;
        }
        if (frame != nullptr) frame->detach();
        if (std::exchange(attached, false)) view->removed();
        if (view != nullptr) view->setFrame(nullptr);
        window.contentView = nil;
        view = nullptr;
        frame = nullptr;
    }
};

Vst3Editor::Vst3Editor() : impl_(std::make_unique<Impl>()) {}

std::unique_ptr<Vst3Editor> Vst3Editor::open(juce::AudioPluginInstance& processor, void* ownerView,
                                          const std::string& title, std::function<void()> closed) {
    const auto* plugin = dynamic_cast<juce::VST3PluginInstanceHeadless*>(&processor);
    if (plugin == nullptr) return {};

    @autoreleasepool {
        juce::VSTComSmartPtr<IPlugView> view{plugin->tryCreatingView(), juce::IncrementRef::no};
        ViewRect bounds;
        if (view == nullptr || view->isPlatformTypeSupported(kPlatformTypeNSView) != kResultTrue ||
            view->getSize(&bounds) != kResultOk) return {};
        const auto size = contentSize(bounds);
        if (NSEqualSizes(size, NSZeroSize)) return {};

        auto editor = std::unique_ptr<Vst3Editor>(new Vst3Editor());
        auto& state = *editor->impl_;
        state.view = std::move(view);
        state.closed = std::move(closed);
        auto style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
        if (state.view->canResize() == kResultTrue) style |= NSWindowStyleMaskResizable;
        const auto content = NSMakeRect(0, 0, size.width, size.height);
        auto* window = [[NSWindow alloc] initWithContentRect:content styleMask:style
                                                    backing:NSBackingStoreBuffered defer:NO];
        state.window = window;
        window.releasedWhenClosed = NO;
        window.restorable = NO;
        window.tabbingMode = NSWindowTabbingModeDisallowed;
        window.excludedFromWindowsMenu = YES;
        window.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        window.title = [NSString stringWithUTF8String:title.c_str()];
        window.contentView = [[[NSView alloc] initWithFrame:content] autorelease];

        state.frame = juce::VSTComSmartPtr<PlugFrame>{new PlugFrame(window, *state.view.get()), juce::IncrementRef::no};
        state.view->setFrame(state.frame.get());
        if (state.view->attached(window.contentView, kPlatformTypeNSView) != kResultOk) return {};
        state.attached = true;

        auto* delegate = [ProducerVst3WindowDelegate new];
        state.delegate = delegate;
        delegate->frame = state.frame.get();
        delegate->view = state.view.get();
        delegate->closeEditor = [&state] {
            state.detach();
            if (state.closed) state.closed();
        };
        window.delegate = delegate;
        state.frame->notifySize();
        if (auto* parent = static_cast<NSView*>(ownerView).window) {
            const auto owner = parent.frame;
            const auto frame = window.frame;
            [window setFrameOrigin:NSMakePoint(NSMidX(owner) - NSWidth(frame) / 2,
                                               NSMidY(owner) - NSHeight(frame) / 2)];
            [parent addChildWindow:window ordered:NSWindowAbove];
        } else {
            [window center];
        }
        [window makeKeyAndOrderFront:nil];
        return editor;
    }
}

Vst3Editor::~Vst3Editor() {
    impl_->detach();
    auto* window = impl_->window;
    window.delegate = nil;
    [window close];
    [impl_->delegate release];
    [window release];
}

bool Vst3Editor::isVisible() const { return impl_->window.visible; }

bool Vst3Editor::raiseIfVisible() const {
    if (!isVisible()) return false;
    [impl_->window makeKeyAndOrderFront:nil];
    return true;
}

}
