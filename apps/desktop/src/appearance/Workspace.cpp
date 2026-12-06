#include "Workspace.h"
#include "AppKitControlButtons.h"
#include "AppKitDocumentHost.h"
#include "DirectEditorPresentation.h"
#include "NativeAppKitWindow.h"
#include "NativeMinimisedStrip.h"
#include "ProducerText.h"
#include "ClassicButtonPaint.h"
#include "../editors/ProjectTreeDrag.h"
#include "../sequence/SequenceRegion.h"
#include "../sequence/SequenceView.h"
#include "AppKitWorkspaceView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <string_view>
#include <utility>

namespace desktop {
namespace {
constexpr int stripItemWidth=NativeMinimisedStrip::itemWidth,stripRowHeight=NativeMinimisedStrip::rowHeight;
constexpr int stripScrollbarHeight=NativeMinimisedStrip::scrollbarHeight;
constexpr int windowShadowRadius = 10;
constexpr sequence::Point windowShadowOffset{0, 2};
constexpr std::uint32_t windowShadowInk = 0x66000000;
constexpr float minimumDocumentExtent = 128;
constexpr float maximumDocumentExtent = 32768;

using sequence::Rect;
using sequence::Point;

Rect fitInside(Rect bounds, Rect area) {
    bounds.width = std::min(bounds.width, area.width);
    bounds.height = std::min(bounds.height, area.height);
    bounds.x = std::clamp(bounds.x, area.x, area.right() - bounds.width);
    bounds.y = std::clamp(bounds.y, area.y, area.bottom() - bounds.height);
    return bounds;
}

juce::Range<float> fitDocumentAxis(juce::Range<float> requested, juce::Range<float> available,
                                 std::optional<float> fixedEnd, bool resizeEnd,
                                 float visibleAtStart, float visibleAtEnd) {
    auto length = std::clamp(requested.getLength(), minimumDocumentExtent, maximumDocumentExtent);
    auto position = fixedEnd ? *fixedEnd - length : requested.getStart();
    const auto firstAllowed = available.getStart() + std::min(0.0f, visibleAtStart - length);
    if (position < firstAllowed) {
        if (fixedEnd) {
            position = available.getStart();
            length = std::max(0.0f, *fixedEnd - position);
        } else {
            position = firstAllowed;
        }
    }
    const auto lastAllowed = available.getEnd() - std::min(visibleAtEnd, length);
    if (position > lastAllowed) {
        if (resizeEnd) {
            position = std::min(position, available.getEnd());
            length = available.getEnd() - position;
        } else {
            position = lastAllowed;
        }
    }
    return {position, position + length};
}

Rect fitDocumentBounds(Rect requested, Rect previous, Rect available, unsigned edges) {
    using Hit = AppKitDocumentFrameInput::Hit;
    const auto horizontal = fitDocumentAxis({requested.x, requested.right()}, {available.x, available.right()},
        edges & Hit::left ? std::optional{previous.right()} : std::nullopt, edges & Hit::right, 16, 16);
    const auto vertical = fitDocumentAxis({requested.y, requested.bottom()}, {available.y, available.bottom()},
        edges & Hit::top ? std::optional{previous.bottom()} : std::nullopt, edges & Hit::bottom, maximumDocumentExtent, 24);
    return {horizontal.getStart(), vertical.getStart(), horizontal.getLength(), vertical.getLength()};
}

using sequence::Region;
using sequence::subtract;

void include(Region& areas, Rect addition) {
    if (addition.empty()) return;
    Region exposed{addition};
    subtract(exposed, areas);
    areas.insert(areas.end(), exposed.begin(), exposed.end());
}

void include(Region& areas, const Region& additions) {
    for (const auto addition : additions) include(areas, addition);
}

}

class Workspace::Window final {
public:
    Window(Workspace& owner, Document& document, std::uint32_t colour)
        : workspace(owner), document_(&document), name_(document.editorWindowTitle()), backgroundColour(colour) {
        const auto size = document.preferredEditorSize();
        setContentSize(juce::roundToInt(size.x), juce::roundToInt(size.y));
    }

    Document* getDocument() const noexcept { return document_; }
    const juce::String& name() const noexcept { return name_; }
    std::uint32_t backdropColour() const noexcept { return backgroundColour; }
    Rect getBounds() const { return bounds_; }
    Point getPosition() const { return bounds_.origin(); }
    Rect getLocalBounds() const { return {0,0,bounds_.width,bounds_.height}; }
    Rect contentBounds() const {
        auto body = getLocalBounds().reduced(frameBorder());
        if (!filled) body.removeFromTop(titleHeight);
        return body;
    }
    bool isVisible() const { return visible_; }

    void setTopLeftPosition(float x, float y) { setBounds({x, y, bounds_.width, bounds_.height}); }

    void setBounds(Rect bounds) {
        if (bounds == bounds_) return;
        bounds_ = bounds;
        if (attached_) layout();
    }

    void setVisible(bool visible) {
        if (visible == visible_) return;
        visible_ = visible;
        if (!attached_) return;
        updateSurfaces();
        if (visible && workspace.isPresented()) bringToFront(true);
    }

    void attach(void* parent) {
        nativeHost = std::make_unique<AppKitDocumentHost>(name_.toStdString(), backdropColour());
        nativeHost->place(bounds_, false);
        nativeHost->attach(parent);
        resizeDocument();
        attached_ = true;
        setVisible(true);
    }

    void detach() {
        attached_ = false;
        frame_.detach();
        document_->setDirectEditorView(nullptr);
        nativeHost.reset();
    }

    void fillWorkspace(bool fill) {
        if (fill == filled) return;
        if (fill) floatingBounds = getBounds();
        filled = fill;
        bounds_ = fill ? workspace.getLocalBounds() : floatingBounds;
        if (attached_) layout();
    }

    void setManagedActive(bool active) {
        active_ = active;
        frame_.repaint();
    }

    void placeFrame() { frame_.place(); }

    void* nativeDocumentView() const { return nativeHost ? nativeHost->nativeView() : nullptr; }

    bool interactionBlocked() const {
        return NativeAppKitWindow::viewBlockedByModal(nativeDocumentView());
    }

    bool containsNativeResponder(void* responder) const {
        return nativeHost && nativeHost->containsResponder(responder);
    }

    ProjectTreeDropHit projectTreeDropAt(Point workspacePoint, const juce::var& description) {
        const auto inWindow = workspacePoint - getPosition();
        const auto bounds = contentBounds();
        if (!bounds.contains(inWindow)) return {};
        return document_->projectTreeDropAt(inWindow - bounds.origin(), description);
    }

    void bringToFront(bool takeFocus) {
        if (nativeHost) nativeHost->raise();
        if (!takeFocus || !isVisible()) return;
        workspace.documentActivated(*this);
        focusNativeContents();
    }

    bool castsWorkspaceShadow() const {
        return attached_ && !workspace.independentDocumentLayout_ && !filled;
    }

    unsigned frameHitAt(Point workspacePosition) const {
        const auto position = workspacePosition - getPosition();
        const auto bounds = getLocalBounds();
        if (filled || !bounds.contains(position)) return 0;

        using Hit = AppKitDocumentFrameInput::Hit;
        if (bounds.reduced(frameBorder()).contains(position)) {
            if (titleArea().contains(position) && std::ranges::none_of(captionControls(), [position](auto button) {
                    return button.contains(position);
                })) return Hit::caption;
            return 0;
        }

        const auto corner = [](float size) { return std::max({4.0f, std::trunc(size / 10), std::min(10.0f, std::trunc(size / 3))}); };
        unsigned edges = 0;
        if (position.x < corner(bounds.width)) edges |= Hit::left;
        else if (position.x >= bounds.width - corner(bounds.width)) edges |= Hit::right;
        if (position.y < corner(bounds.height)) edges |= Hit::top;
        else if (position.y >= bounds.height - corner(bounds.height)) edges |= Hit::bottom;
        return edges;
    }

    void activateCaption() {
        workspace.documentActivated(*this);
        focusNativeContents();
    }

    void moveFrom(Rect start, Point delta) {
        auto bounds = start.translated(delta);
        if (workspace.independentDocumentLayout_)
            bounds = fitInside(bounds, workspace.getLocalBounds());
        else
            bounds = fitDocumentBounds(bounds, bounds_, workspace.getLocalBounds(), 0);
        setBounds(bounds);
    }

    void resizeFrom(Rect start, Point delta, unsigned edges) {
        using Hit = AppKitDocumentFrameInput::Hit;
        const bool left = edges & Hit::left, right = edges & Hit::right;
        const bool top = edges & Hit::top, bottom = edges & Hit::bottom;
        const auto width = start.width + (left ? -delta.x : right ? delta.x : 0);
        const auto height = start.height + (top ? -delta.y : bottom ? delta.y : 0);
        const Rect target{start.x + (left ? delta.x : 0), start.y + (top ? delta.y : 0),
            std::max(0.0f, width), std::max(0.0f, height)};
        auto limits = workspace.getLocalBounds();
        if (workspace.independentDocumentLayout_ && workspace.windowLayoutAnchor_) {
            auto* anchor = workspace.windowLayoutAnchor_;
            const Rect centre{target.x + std::trunc((target.width - 1) / 2), target.y + std::trunc((target.height - 1) / 2), 1, 1};
            const auto screen = NativeAppKitWindow::viewBoundsOnScreen(anchor, centre.translated(workspace.getPosition()));
            const auto area = NativeAppKitWindow::visibleScreenBoundsAt(screen.origin());
            if (!screen.empty() && !area.empty()) {
                const auto origin = NativeAppKitWindow::viewPointFromScreen(anchor, {area.x, area.y});
                const auto local = Point{std::round(origin.x), std::round(origin.y)} - workspace.getPosition();
                limits = {local.x, local.y, std::round(area.width), std::round(area.height)};
            }
        }
        setBounds(fitDocumentBounds(target, bounds_, limits, edges));
    }

    void setName(const juce::String& name) {
        if (name_ == name) return;
        name_ = name;
        if (nativeHost) nativeHost->setTitle(name_.toStdString());
        frame_.repaint();
    }

    void repaintShadowedChrome(const Region& damage) {
        for (const auto area : damage) {
            const auto local = area.intersect(getBounds()).translated({-bounds_.x, -bounds_.y});
            if (local.empty()) continue;
            frame_.repaintArea(local);
        }
    }

    void focusNativeContents() {
        if (nativeHost && !document_->focusDirectEditor()) nativeHost->focusDirectEditor();
    }

private:
    void updateSurfaces() {
        if (nativeHost) {
            nativeHost->place(getBounds(), isVisible());
            document_->setDirectEditorView(nativeHost->placeDirectEditor(contentBounds(),
                [this](sequence::Point position, float x, float y, bool shift) {
                    return document_->scrollDirectEditor(position, x, y, shift);
                }));
            frame_.place();
        }
        workspace.updateBackground();
    }

    float frameBorder() const { return filled ? 1 : 4; }

    Rect titleArea() const {
        if (filled) return {};
        auto title = getLocalBounds().reduced(frameBorder());
        title.height = std::clamp(bounds_.height - 4, 0.0f, static_cast<float>(titleHeight));
        return title;
    }

    std::array<Rect, 3> captionControls() const {
        const auto title = titleArea();
        if (title.empty()) return {};
        std::array<Rect, 3> controls;
        auto right = title.right() - 4;
        for (auto& control : controls) {
            control = {right - 18, title.y + std::trunc((title.height - 16) / 2), 18, 16};
            right -= 20;
        }
        return controls;
    }

    void setContentSize(float width, float height) {
        const auto border = 2 * frameBorder();
        setBounds({bounds_.x, bounds_.y, width + border, height + border + (filled ? 0 : titleHeight)});
    }

    void resizeDocument() {
        const auto bounds = contentBounds();
        document_->resizeEditor(static_cast<int>(bounds.width), static_cast<int>(bounds.height));
    }

    void layout() {
        resizeDocument();
        updateSurfaces();
        frame_.repaintArea(getLocalBounds());
    }

    bool usesNativeBodyBackdrop() const {
        return workspace.documentBackdrops && !workspace.independentDocumentLayout_;
    }

    class Frame final {
    public:
        explicit Frame(Window& window) : window_(window),
            surface_([this](auto& painter) { paint(painter); }, sequence::ViewOptions{
                "", {}, false, "PRODUCER_CHILD_WINDOW_SURFACE_FAILURE", "Document window frame", std::nullopt, true}) {}

        void detach() {
            controls_.detach();
            surface_.detach();
        }

        void place() {
            const auto bounds = window_.getLocalBounds();
            auto* host = window_.nativeDocumentView();
            if (!host || !window_.isVisible() || bounds.empty()) {
                detach();
                return;
            }
            surface_.attach(host, bounds);
            placeControls(host, bounds);
        }

        void repaint() {
            place();
            repaintArea(window_.getLocalBounds());
        }

        void repaintArea(Rect area) {
            if (surface_.attached()) surface_.invalidate(area);
        }

    private:
        void placeControls(void* host, Rect frame) {
            const auto controls = window_.captionControls();
            std::array<AppKitControlButtons::Placement, 3> placement;
            for (std::size_t index = 0; index < placement.size(); ++index) {
                const auto bounds = controls[index];
                placement[index] = {bounds, bounds.intersect(frame), window_.active_};
            }
            controls_.attach(host, placement);
        }

        void paintCaptionControls(sequence::Painter& painter) const {
            const auto controls = window_.captionControls();
            for (std::size_t index = 0; index < controls.size(); ++index) {
                const auto bounds = controls[index];
                paintClassicWindowButton(painter, bounds, icons_[index],
                    {.enabled = window_.active_, .hovered = controls_.hovered(index), .pressed = controls_.pressed(index)});
                window_.workspace.paintChromeShadows(painter, window_, bounds);
            }
        }

        void activateControl(std::size_t index) {
            juce::MessageManager::callAsync([safe = WindowReference(&window_), index] {
                if (!safe || !safe->active_ || safe->filled) return;
                if (index == 0) safe->workspace.closeDocumentAsync(safe->document_, true, {});
                else if (index == 1) safe->workspace.maximise(*safe);
                else safe->workspace.minimise(*safe);
            });
        }

        void paint(sequence::Painter& painter) const {
            if (window_.filled) return;

            const auto bounds = window_.getLocalBounds();
            const auto border = window_.frameBorder();
            if (window_.usesNativeBodyBackdrop()) {
                Region frameBands{bounds};
                subtract(frameBands, window_.contentBounds());
                for (const auto area : frameBands) {
                    painter.fill(area, window_.backgroundColour);
                    window_.workspace.paintChromeShadows(painter, window_, area);
                }
            }
            const auto edge = [&](sequence::Rect area, std::uint32_t ink) {
                painter.fill(area, ink);
                painter.fill(area, 0x50000000);
                window_.workspace.paintChromeShadows(painter, window_, area);
            };
            if (bounds.width >= 2 && bounds.height >= 2) {
                edge({bounds.x, bounds.y, bounds.width, 1}, 0xffffffff);
                edge({bounds.x, bounds.y + 1, 1, bounds.height - 2}, 0xffffffff);
                edge({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xff777777);
                edge({bounds.right() - 1, bounds.y + 1, 1, bounds.height - 2}, 0xff777777);
            }
            const auto caption = window_.titleArea();
            const bool active = window_.active_;
            painter.horizontalGradient(caption, active ? 0xff000080 : 0xff808080, active ? 0xff1084d0 : 0xffb8b8b8);
            painter.text({caption.x + 5, caption.y, std::max(0.0f, caption.width - 70), caption.height},
                window_.name_.toStdString(), sequence::Font::captionBold, 12, 0xffffffff,
                sequence::TextAlignment::left, 1, true);
            window_.workspace.paintChromeShadows(painter, window_, caption);
            painter.outline(bounds.reduced(border).expanded(1), 0x19000000);
            paintCaptionControls(painter);
        }

        Window& window_;
        const std::array<std::string, 3> icons_{sequence::bundledControlSvg("window-close"),
            sequence::bundledControlSvg("window-maximise"), sequence::bundledControlSvg("window-minimise")};
        AppKitControlButtons controls_{std::array<std::string, 3>{"Close", "Maximise", "Minimise"},
            [this](std::size_t index) { activateControl(index); },
            [this](std::size_t index) { repaintArea(window_.captionControls()[index]); }, false};
        sequence::View surface_;
    };

    static constexpr int titleHeight = 26;
    Workspace& workspace;
    Document* document_;
    juce::String name_;
    std::uint32_t backgroundColour;
    Frame frame_{*this};
    std::unique_ptr<AppKitDocumentHost> nativeHost;
    bool attached_ = false;
    bool visible_ = false;
    bool active_ = false;
    bool filled = false;
    Rect bounds_;
    Rect floatingBounds;
    JUCE_DECLARE_WEAK_REFERENCEABLE(Window)
};

class Workspace::Background final {
public:
    explicit Background(const Workspace& owner) : workspace_(owner),
        surface_([this](auto& painter) { paint(painter); }, sequence::ViewOptions{
            .failureVariable = "PRODUCER_WORKSPACE_BACKGROUND_SURFACE_FAILURE",
            .surfaceName = "Document workspace background", .stackBelowSubviews = true}) {}

    sequence::View& surface() { return surface_; }

    Region update(const std::vector<Window*>& frames) {
        const auto bounds = workspace_.getLocalBounds();
        Region next;
        if (!bounds.empty()) next.push_back(bounds);
        std::vector<const Window*> windows;
        Region nextShadows;
        for (const auto* window : frames) {
            if (!window->isVisible()) continue;
            windows.push_back(window);
            subtract(next, window->getBounds());
            if (window->castsWorkspaceShadow()) nextShadows.push_back(window->getBounds());
        }

        auto damage = exposed_;
        subtract(damage, next);
        auto revealed = next;
        subtract(revealed, exposed_);
        include(damage, revealed);
        exposed_ = std::move(next);

        Region shadowDamage;
        const auto addMovedShadows = [&](const auto& oldBounds, const auto& newBounds) {
            for (const auto bounds : oldBounds)
                if (std::ranges::find(newBounds, bounds) == newBounds.end())
                    include(shadowDamage, bounds.expanded(windowShadowRadius + 2).intersect(workspace_.getLocalBounds()));
        };
        addMovedShadows(shadows_, nextShadows);
        addMovedShadows(nextShadows, shadows_);
        if (shadowDamage.empty() && shadows_ != nextShadows) {
            for (const auto bounds : nextShadows)
                include(shadowDamage, bounds.expanded(windowShadowRadius + 2).intersect(workspace_.getLocalBounds()));
        }
        shadows_ = std::move(nextShadows);
        if (workspace_.documentBackdrops) {
            auto nextBodyShadows = bodyShadows(windows);
            if (nextBodyShadows != bodyShadows_) {
                for (const auto* pass : {&bodyShadows_, &nextBodyShadows})
                    for (const auto& shadow : *pass)
                        include(shadowDamage, shadow.clips);
                bodyShadows_ = std::move(nextBodyShadows);
            }
        }
        include(damage, shadowDamage);

        if (surface_.attached())
            for (const auto area : damage) surface_.invalidate(area);
        return shadowDamage;
    }

private:
    struct BodyShadow {
        Rect caster;
        Region clips;
        bool operator==(const BodyShadow&) const = default;
    };

    std::vector<BodyShadow> bodyShadows(const std::vector<const Window*>& windows) const {
        std::vector<BodyShadow> shadows;
        for (std::size_t index = 0; index < windows.size(); ++index) {
            const auto& caster = *windows[index];
            if (!caster.castsWorkspaceShadow()) continue;
            const auto outer = caster.getBounds();
            const auto extent = outer.expanded(windowShadowRadius + 2).intersect(workspace_.getLocalBounds());
            Region clips;
            for (std::size_t receiver = 0; receiver < index; ++receiver) {
                const auto& window = *windows[receiver];
                subtract(clips, window.getBounds());
                const auto client = window.contentBounds().translated(window.getPosition());
                include(clips, client.intersect(extent));
            }
            for (std::size_t covering = index; covering < windows.size(); ++covering)
                subtract(clips, windows[covering]->getBounds());
            if (!clips.empty()) shadows.push_back({outer, std::move(clips)});
        }
        return shadows;
    }

    void paint(sequence::Painter& painter) const {
        for (const auto region : exposed_) {
            painter.clip(region, [&] {
                painter.fill(region, 0xffababab);
                for (const auto shadow : shadows_)
                    painter.rectangleShadow(shadow, windowShadowRadius, windowShadowOffset, windowShadowInk);
            });
        }
        for (const auto& shadow : bodyShadows_)
            for (const auto area : shadow.clips) {
                const auto region = area.intersect(painter.dirty());
                if (region.empty()) continue;
                painter.clip(region, [&] {
                    painter.rectangleShadow(shadow.caster, windowShadowRadius, windowShadowOffset, windowShadowInk);
                });
            }
    }

    const Workspace& workspace_;
    Region exposed_;
    Region shadows_;
    std::vector<BodyShadow> bodyShadows_;
    sequence::View surface_;
};

class Workspace::DocumentBackdrops final {
public:
    explicit DocumentBackdrops(const Workspace& owner) : workspace_(owner),
        surface_([this](auto& painter) { paint(painter); }, sequence::ViewOptions{
            .failureVariable = "PRODUCER_CHILD_WINDOW_BODY_SURFACE_FAILURE", .surfaceName = "Document body background",
            .stackBelowSubviews = true}) {}

    sequence::View& surface() { return surface_; }

    void update(const std::vector<Window*>& frames) {
        std::vector<Document> next;
        for (const auto* window : frames) {
            if (window->isVisible())
                next.push_back({window->getBounds(), window->backdropColour()});
        }
        if (documents_ == next) return;

        Region damage;
        const auto includeChanges = [&damage](const auto& previous, const auto& current) {
            for (const auto& document : previous)
                if (std::ranges::find(current, document) == current.end()) include(damage, document.bounds);
        };
        includeChanges(documents_, next);
        includeChanges(next, documents_);
        if (damage.empty()) {
            for (const auto& document : next) include(damage, document.bounds);
        }
        documents_ = std::move(next);
        if (surface_.attached())
            for (const auto area : damage) surface_.invalidate(area.intersect(workspace_.getLocalBounds()));
    }

private:
    void paint(sequence::Painter& painter) const {
        for (const auto& document : documents_)
            painter.fill(document.bounds.intersect(painter.dirty()), document.colour);
    }

    struct Document {
        Rect bounds;
        std::uint32_t colour;
        bool operator==(const Document&) const = default;
    };

    const Workspace& workspace_;
    std::vector<Document> documents_;
    sequence::View surface_;
};

struct Workspace::ManagedDocuments {
    struct Entry {
        std::unique_ptr<Document> ownedDocument;
        std::unique_ptr<Window> window;
    };
    explicit ManagedDocuments(Workspace& workspace, bool separateViews) {
        if (separateViews) host=std::make_unique<AppKitWorkspaceView>([&workspace](void* view){
            for(const auto& entry:workspace.managed->documents){
                auto& window=*entry.window;
                if(window.nativeDocumentView()==view&&!window.interactionBlocked()){
                    auto* document=window.getDocument();
                    if(document!=workspace.selectedDocument())workspace.selectDocument(document);
                    return;
                }
            }
        });
    }
    std::unique_ptr<AppKitWorkspaceView> host;
    std::vector<Entry> documents;
    DocumentReference active;
};

class Workspace::MinimisedItem final
{
public:
    explicit MinimisedItem(Window& frame) : window(&frame), document(frame.getDocument()) {}
    WindowReference window;
    DocumentReference document;

};

Workspace::Workspace(bool maximiseOnOpen, bool useDocumentBackdrops) : maximiseNextDocument(maximiseOnOpen) {
    const auto* documentLayout = std::getenv("PRODUCER_APPKIT_WINDOWS");
    independentDocumentLayout_ = documentLayout && std::string_view(documentLayout) == "1";
    managed=std::make_unique<ManagedDocuments>(*this,true);
    juce::Logger::writeToLog(independentDocumentLayout_ ? "Document workspace: AppKit views"
                                                      : "Document workspace: shared AppKit views");
    background = std::make_unique<Background>(*this);
    frameInput = std::make_unique<AppKitDocumentFrameInput>(
        [this](auto position, int clickCount) { return documentFrameAt(position, clickCount); },
        [this](auto position, bool finished) { dragDocumentFrame(position, finished); });
    if (useDocumentBackdrops) documentBackdrops = std::make_unique<DocumentBackdrops>(*this);
    strip=std::make_unique<NativeMinimisedStrip>([this](std::size_t index,bool close){
        if(index>=minimised.size())return;
        juce::MessageManager::callAsync([owner=Reference(this),
                target=minimised[index]->document,close]{
            if(!owner||!target)return;
            if(close)owner->closeDocumentAsync(target,true,{});
            else owner->setActiveDocument(target);
        });
    });
}

Workspace::~Workspace() {
    frameInput.reset();
    if(managed)closeManagedDocuments(false,{});
    documentBackdrops.reset();
    background.reset();
}

Workspace::Window* Workspace::windowFor(const Document* document) const {
    if (!managed || !document) return nullptr;
    const auto found = std::ranges::find_if(managed->documents, [document](const auto& entry) {
        return entry.window->getDocument() == document;
    });
    return found == managed->documents.end() ? nullptr : found->window.get();
}



void Workspace::placeInWindow(void* layoutAnchor, void* layoutUnderlay, Bounds bounds) {
    const auto anchorChanged = std::exchange(windowLayoutAnchor_, layoutAnchor) != layoutAnchor;
    const auto underlayChanged = std::exchange(windowLayoutUnderlay_, layoutUnderlay) != layoutUnderlay;
    const auto previous = std::exchange(bounds_, bounds);
    if (bounds.origin() != previous.origin()) moved();
    if (bounds.width != previous.width || bounds.height != previous.height) resized();
    if (anchorChanged || underlayChanged || windowPresented_ != isPresented()) moved();
}

bool Workspace::isPresented() const {
    return NativeAppKitWindow::viewIsShowing(windowLayoutAnchor_);
}

std::vector<Workspace::Window*> Workspace::windowsBackToFront() const {
    std::vector<Window*> windows;
    windows.reserve(managed->documents.size());
    for (const auto& entry : managed->documents) windows.push_back(entry.window.get());
    std::ranges::sort(windows,[this](auto* a,auto* b) { return stackingIndex(*a)<stackingIndex(*b); });
    return windows;
}

sequence::Point Workspace::workspacePointFromScreen(sequence::Point point) const {
    const auto location = NativeAppKitWindow::viewPointFromScreen(windowLayoutAnchor_, point);
    return Point{std::round(location.x), std::round(location.y)} - getPosition();
}

Workspace::Window* Workspace::frontWindowAt(sequence::Point position) const {
    if (!getLocalBounds().contains(position)) return nullptr;
    Window* target = nullptr;
    int front = -1;
    for (const auto& entry : managed->documents) {
        auto& window = *entry.window;
        if (!window.isVisible() || !window.getBounds().contains(position)) continue;
        const auto index = stackingIndex(window);
        if (index <= front) continue;
        front = index;
        target = &window;
    }
    return target;
}

ProjectTreeDropHit Workspace::projectTreeDropAt(sequence::Point screen, const juce::var& description) const {
    if (!NativeAppKitWindow::screenPointHitsView(windowLayoutAnchor_, screen)) return {};
    const auto position = workspacePointFromScreen(screen);
    auto* window = frontWindowAt(position);
    if (!window || window->interactionBlocked()) return {};
    return window->projectTreeDropAt(position, description);
}

void Workspace::nativeEditorFocusChanged(void* responder) {
    if (!usesNativeDocumentViews()) return;
    for (const auto& entry : managed->documents) {
        auto& window = *entry.window;
        if (window.isVisible() && window.containsNativeResponder(responder) && !window.interactionBlocked()) {
            documentActivated(window);
            return;
        }
    }
}

unsigned Workspace::documentFrameAt(sequence::Point point, int clickCount) {
    if (!isPresented()) return 0;
    const auto position = workspacePointFromScreen(point);
    auto* target = frontWindowAt(position);
    if (!target || target->interactionBlocked()) return 0;
    const auto hit = target->frameHitAt(position);
    if (!clickCount || !hit) return hit;

    if (hit == AppKitDocumentFrameInput::caption) {
        target->activateCaption();
        if (clickCount > 1) {
            maximise(*target);
            return hit;
        }
    } else {
        selectDocument(target->getDocument());
    }
    frameDrag = FrameDrag{WindowReference(target), target->getBounds(),
                          {std::round(point.x), std::round(point.y)}, hit};
    return hit;
}

void Workspace::dragDocumentFrame(sequence::Point point, bool finished) {
    if (finished) {
        frameDrag.reset();
        return;
    }
    if (!frameDrag) return;
    if (auto* window = static_cast<Window*>(frameDrag->window); window && window->isVisible() && window != static_cast<Window*>(maximised)) {
        const Point position{std::round(point.x), std::round(point.y)};
        const auto delta = position - frameDrag->position;
        if (frameDrag->hit == AppKitDocumentFrameInput::caption) window->moveFrom(frameDrag->bounds, delta);
        else window->resizeFrom(frameDrag->bounds, delta, frameDrag->hit);
    }
}

void Workspace::updateBackground() {
    if (!background) return;
    const auto frames = windowsBackToFront();
    if (documentBackdrops) documentBackdrops->update(frames);
    const auto shadowDamage = background->update(frames);
    for (auto* window : frames) {
        window->placeFrame();
        if (!shadowDamage.empty() && window->isVisible()) window->repaintShadowedChrome(shadowDamage);
    }
}

void Workspace::placeBackground() {
    if (!background) return;
    const auto frame = getBounds();
    const auto host = isPresented() ? windowLayoutUnderlay_ : nullptr;
    const auto place = [&](sequence::View& surface) {
        if (host && !frame.empty()) surface.attach(host, frame);
        else surface.detach();
    };
    // The shadow surface goes above the document colours. Each underlay is inserted below the existing subviews.
    place(background->surface());
    if (documentBackdrops) place(documentBackdrops->surface());
}

void Workspace::paintChromeShadows(sequence::Painter& painter, const Window& window, sequence::Rect bounds) const {
    if (independentDocumentLayout_) return;

    const auto windows=windowsBackToFront();
    const auto current=std::ranges::find(windows,&window);
    if(current==windows.end())return;
    painter.clip(bounds, [&] {
        for (auto next=current+1;next!=windows.end();++next) {
            const auto* other=*next;
            if (!other->isVisible() || !other->castsWorkspaceShadow()) continue;
            const auto origin = window.getPosition();
            painter.rectangleShadow(other->getBounds().translated({-origin.x, -origin.y}),
                windowShadowRadius, windowShadowOffset, windowShadowInk);
        }
    });
}

bool Workspace::addDocument(Document* document, std::uint32_t colour, bool deleteWhenRemoved) {
    if (!document || windowFor(document)) return false;
    auto window = std::make_unique<Window>(*this, *document, colour);
    const auto* previous=windowFor(getActiveDocument());
    const auto offset=previous&&previous->getPosition()==Point{4,4}?20.0f:4.0f;
    window->setTopLeftPosition(offset,offset);
    auto* added=window.get();
    managed->documents.push_back({std::unique_ptr<Document>(deleteWhenRemoved ? document : nullptr),std::move(window)});
    added->attach(managed->host->nativeView());
    selectDocument(document);
    resized();
    return true;
}

int Workspace::getNumDocuments() const noexcept {
    if(managed)return static_cast<int>(managed->documents.size());
    return 0;
}

Workspace::Document* Workspace::getDocument(int index) const noexcept {
    if(managed)return juce::isPositiveAndBelow(index,getNumDocuments())
        ?managed->documents[static_cast<std::size_t>(index)].window->getDocument():nullptr;
    return nullptr;
}

Workspace::Document* Workspace::selectedDocument() const noexcept {
    if(managed)return managed->active;
    return nullptr;
}

void Workspace::selectDocument(Document* document) {
    if(managed){
        if(auto* window=windowFor(document)){
            window->bringToFront(true);
            if (usesNativeDocumentViews()) window->placeFrame();
        }
        return;
    }
}

void Workspace::documentActivated(Window& window) {
    auto* document=window.getDocument();
    if(!document||managed->active==document)return;
    if(auto* previous=windowFor(managed->active))previous->setManagedActive(false);
    managed->active=document;
    window.setManagedActive(true);
    window.bringToFront(false);
    window.placeFrame();
    updateBackground();
    activeDocumentChanged();
}

int Workspace::stackingIndex(Window& window) const {
    if(usesNativeDocumentViews())return managed->host->stackingIndex(
        window.nativeDocumentView()
    );
    return -1;
}

Workspace::Document* Workspace::getActiveDocument() const noexcept {
    auto* document=selectedDocument();
    const auto* window=windowFor(document);
    return window&&window->isVisible()?document:nullptr;
}

void Workspace::focusActiveDocument() {
    if (auto* window = windowFor(getActiveDocument()); window && !window->interactionBlocked())
        window->focusNativeContents();
}


bool Workspace::usesNativeDocumentViews() const noexcept {
    return managed && managed->host;
}

void Workspace::setNativeDragOverlay(Bounds bounds, DragOverlayPainter paint) {
    if (usesNativeDocumentViews()) {
        managed->host->setDragOverlay(bounds, std::move(paint));
    }
}

std::vector<Workspace::Document*> Workspace::documentsFrontToBack() const {
    std::vector<Document*> documents;
    auto* active = getActiveDocument();
    if (active != nullptr)
        documents.push_back(active);

    if(managed){
        for(int i=0;i<getNumDocuments();++i)
            if(auto* document=getDocument(i);document!=active)documents.push_back(document);
        std::sort(documents.begin()+(active!=nullptr?1:0),documents.end(),[this](auto* left,auto* right){
            return stackingIndex(*windowFor(left))>stackingIndex(*windowFor(right));
        });
        return documents;
    }
    return documents;
}

void Workspace::setActiveDocument(Document* document) {
    auto* window=windowFor(document);
    if(!window)return;
    const bool wasMinimised=isMinimised(document);
    const auto* previous=selectedDocument();
    if(wasMinimised)showRestored(*window);
    const bool keepMaximised=std::exchange(maximiseNextDocument,false)||maximised;
    if(keepMaximised&&maximised!=window)maximise(*window);
    else selectDocument(document);
    if(wasMinimised&&previous==selectedDocument()&&activeChanged)activeChanged();
}

void Workspace::activeDocumentChanged() {if(activeChanged)activeChanged();}

std::optional<Workspace::Bounds> Workspace::floatingDocumentBounds(Document* document) const {
    const auto* window = windowFor(document);
    if (window == nullptr || window == static_cast<Window*>(maximised)) return {};
    const auto actual = window->getBounds();
    const auto state = std::find_if(constrained.begin(), constrained.end(), [window, actual](const auto& entry) {
        return static_cast<Window*>(entry.window) == window && entry.applied == actual;
    });
    return state == constrained.end() ? actual : state->preferred;
}

void Workspace::setFloatingDocumentBounds(Document* document, Bounds bounds) {
    if (auto* window = windowFor(document); window != nullptr && window != static_cast<Window*>(maximised)) {
        window->setBounds(bounds);
    }
}

void Workspace::tryToCloseDocumentAsync(Document* document,std::function<void(bool)> done) {
    if(confirmCloseDocument)confirmCloseDocument(document,std::move(done));
    else done(true);
}

void Workspace::closeManagedDocument(Document* document,bool check,std::function<void(bool)> done) {
    auto finish=[owner=Reference(this),
                 target=DocumentReference(document),done=std::move(done)](bool allowed){
        if(owner&&allowed&&target){
            auto& entries=owner->managed->documents;
            const auto entry=std::find_if(entries.begin(),entries.end(),[&target](const auto& item){
                return item.window->getDocument()==static_cast<Document*>(target);
            });
            if(entry!=entries.end()){
                const bool wasActive=owner->managed->active==static_cast<Document*>(target);
                entry->window->detach();
                entries.erase(entry);
                if(wasActive){
                    owner->managed->active=nullptr;
                    owner->activateFrontWindow();
                }
            }
        }
        if(owner&&!allowed&&target&&owner->getActiveDocument()==static_cast<Document*>(target))
            owner->selectDocument(target);
        if(done)done(allowed);
    };
    if(check&&document&&windowFor(document))tryToCloseDocumentAsync(document,std::move(finish));
    else finish(true);
}

void Workspace::closeManagedDocuments(bool check,std::function<void(bool)> done) {
    if(!check){
        while(getNumDocuments()>0)closeManagedDocument(getDocument(getNumDocuments()-1),false,{});
        if(done)done(true);
        return;
    }
    if(getNumDocuments()==0){if(done)done(true);return;}
    closeManagedDocument(getDocument(getNumDocuments()-1),true,
        [owner=Reference(this),done=std::move(done)](bool allowed){
            if(owner&&allowed)owner->closeManagedDocuments(true,std::move(done));
            else if(done)done(false);
        });
}

void Workspace::closeDocumentAsync(Document* document,bool check,std::function<void(bool)> done) {
    const DocumentReference target(
        check&&document==getActiveDocument()&&returnTargetForClose?returnTargetForClose(document):nullptr);
    const bool restoreMaximised=target&&maximised==windowFor(document);
    auto after=[safe=Reference(this),target,restoreMaximised,done=std::move(done)](bool closed){
            if(safe&&closed){
                safe->afterClose();
                if(target){
                    safe->setActiveDocument(target);
                    if(auto* window=safe->windowFor(target);restoreMaximised&&window&&safe->maximised!=window)
                        safe->maximise(*window);
                }
            }
            if(done)done(closed);
        };
    if(managed){closeManagedDocument(document,check,std::move(after));return;}
    after(true);
}

void Workspace::closeAllDocumentsAsync(bool check,std::function<void(bool)> done) {
    auto after=[safe=Reference(this),done=std::move(done)](bool closed){
            if(safe)safe->afterClose();
            if(done)done(closed);
        };
    if(managed){closeManagedDocuments(check,std::move(after));return;}
    after(true);
}

void Workspace::closeProjectDocuments(const std::function<bool(const Document&)>& keep) {
    maximiseNextDocument=maximiseNextDocument||isMaximised();
    if(!keep){closeAllDocumentsAsync(false,{});return;}
    for(int i=getNumDocuments();i-- >0;)
        if(auto* document=getDocument(i);!keep(*document))closeDocumentAsync(document,false,{});
}

void Workspace::afterClose() {
    std::erase_if(minimised,[](const auto& item){return !item->window;});
    const auto* previouslyVisible=getActiveDocument();
    updateWindowVisibility();
    fitWindows();
    if(auto* document=getActiveDocument()){
        // JUCE can select the next document before its hidden child window is shown.
        if(document!=previouslyVisible){
            selectDocument(document);
            activeDocumentChanged();
        }
    }else if(getNumDocuments()>0)activateFrontWindow();
    if(layoutChanged)layoutChanged();
}

juce::String Workspace::documentTitle(const Document& document) const {
    if (const auto* window = windowFor(&document)) return window->name();
    return juce::String(document.editorWindowTitle());
}

void Workspace::setDocumentTitle(Document& document, const juce::String& title) {
    if (auto* window = windowFor(&document)) {
        window->setName(title);
        if (isMinimised(&document)) syncMinimisedItems();
    }
}


bool Workspace::isMaximised() const noexcept {return maximised!=nullptr;}
bool Workspace::maximisesOnOpen() const noexcept {return isMaximised()||maximiseNextDocument;}

bool Workspace::isMinimised(const Document* document) const {
    return document&&std::any_of(minimised.begin(),minimised.end(),[document](const auto& item){return item->document==document;});
}

void Workspace::minimiseActive() {
    if(auto* window=windowFor(getActiveDocument()))minimise(*window);
}

void Workspace::toggleActiveSize() {
    if(auto* window=windowFor(getActiveDocument()))maximise(*window);
}

void Workspace::minimise(Window& window) {
    if(isMinimised(window.getDocument()))return;
    const bool wasActive=getActiveDocument()==window.getDocument();
    if(maximised==&window)leaveMaximised();
    minimised.push_back(std::make_unique<MinimisedItem>(window));
    updateWindowVisibility();
    if(wasActive)activateFrontWindow();
    if(layoutChanged)layoutChanged();
    strip->revealLast();
}

void Workspace::showRestored(Window& window) {
    std::erase_if(minimised,[&window](const auto& item){return item->window==&window;});
    window.setVisible(true);
    if(layoutChanged)layoutChanged();
    fitWindows();
}

void Workspace::activateFrontWindow() {
    Document* front=nullptr;
    int z=-1;
    for(int i=0;i<getNumDocuments();++i){
        auto* document=getDocument(i);
        auto* window=windowFor(document);
        if(window&&window->isVisible()&&stackingIndex(*window)>z){
            z=stackingIndex(*window);
            front=document;
        }
    }
    if(front)selectDocument(front);
    else {
        if(activeChanged)activeChanged();
    }
}

void Workspace::leaveMaximised() {
    if(auto* window=static_cast<Window*>(maximised)){
        maximised=nullptr;
        window->fillWorkspace(false);
    }
}

void Workspace::updateWindowVisibility() {
    for(int i=0;i<getNumDocuments();++i){
        auto* document=getDocument(i);
        if(auto* window=windowFor(document))
            window->setVisible(!isMinimised(document)&&(!maximised||maximised==window));
    }
}

void Workspace::maximise(Window& window) {
    if(maximised==&window){restoreActiveSize();return;}
    leaveMaximised();
    maximised=&window;
    window.setVisible(true);
    window.fillWorkspace(true);
    updateWindowVisibility();
    selectDocument(window.getDocument());
    if(layoutChanged)layoutChanged();
}

void Workspace::restoreActiveSize() {
    if(!maximised)return;
    auto* document=maximised->getDocument();
    leaveMaximised();
    updateWindowVisibility();
    fitWindows();
    if(layoutChanged)layoutChanged();
    selectDocument(document);
}

void Workspace::syncMinimisedItems() {
    std::vector<NativeMinimisedStrip::Item> items;
    items.reserve(minimised.size());
    const bool japanese=juce::LocalisedStrings::getCurrentMappings()!=nullptr;
    for(const auto& item:minimised){
        const auto name=item->document?documentTitle(*item->document):juce::String{};
        items.push_back({name.toStdString(),japanese?producerJapaneseTextHeight(name,12,9):12.0f});
    }
    strip->setItems(std::move(items));
}

int Workspace::minimisedBarHeight(int width) const {
    if(minimised.empty())return 0;
    const auto contentWidth=4+stripItemWidth*static_cast<int>(minimised.size());
    return stripRowHeight+(contentWidth>width?stripScrollbarHeight:0);
}

void Workspace::layoutMinimisedBar(Bounds bounds) {
    syncMinimisedItems();
    strip->attach(windowLayoutAnchor_, bounds);
}

void Workspace::fitWindows() {
    if(getWidth()<=0||getHeight()<=0)return;
    std::erase_if(constrained,[](const auto& state){return !state.window;});
    for(int i=0;i<getNumDocuments();++i)if(auto* window=windowFor(getDocument(i));window&&window->isVisible()&&window!=maximised){
        const auto state=std::find_if(constrained.begin(),constrained.end(),[window](const auto& entry){return entry.window==window;});
        const auto actual=window->getBounds();
        const auto preferred=state!=constrained.end()&&actual==state->applied?state->preferred:actual;
        const auto fitted = fitInside(preferred, getLocalBounds());
        if(fitted!=preferred){
            if(state==constrained.end())constrained.push_back({window,preferred,fitted});
            else *state={window,preferred,fitted};
        } else if(state!=constrained.end())constrained.erase(state);
        window->setBounds(fitted);
    }
}

void Workspace::resized() {
    if(usesNativeDocumentViews()){
        moved();
    }
    if(maximised)maximised->setBounds(getLocalBounds());
    fitWindows();
    placeBackground();
    updateBackground();
}

void Workspace::moved() {
    windowPresented_ = isPresented();
    if (frameInput) frameInput->setAnchor(windowPresented_ ? windowLayoutAnchor_ : nullptr);
    placeBackground();
    if(usesNativeDocumentViews()){
        managed->host->updateFrame(windowLayoutAnchor_, getBounds(), windowPresented_);
    }
}


void Workspace::arrange(Arrangement arrangement) {
    auto* activeDocument=getActiveDocument();
    leaveMaximised();
    updateWindowVisibility();
    constrained.clear();
    std::vector<Window*> windows;
    for(int i=0;i<getNumDocuments();++i)if(auto* window=windowFor(getDocument(i));window&&window->isVisible())windows.push_back(window);
    if(arrangement==Arrangement::cascade){
        const auto active=std::find(windows.begin(),windows.end(),windowFor(activeDocument));
        if(active!=windows.end())std::rotate(active,active+1,windows.end());
    }
    const int count=static_cast<int>(windows.size());
    const auto place = [](Window& window,int x,int y,int width,int height) {
        window.setBounds({static_cast<float>(x),static_cast<float>(y),static_cast<float>(width),static_cast<float>(height)});
    };
    for(int i=0;i<count;++i){
        auto& window=*windows[static_cast<std::size_t>(i)];
        if(arrangement==Arrangement::horizontal){
            const auto y=i*getHeight()/count;
            place(window,0,y,getWidth(),(i+1)*getHeight()/count-y);
        } else if(arrangement==Arrangement::vertical){
            const auto x=i*getWidth()/count;
            place(window,x,0,(i+1)*getWidth()/count-x,getHeight());
        } else {
            const auto offset=18*(i%5);
            place(window,offset,offset,std::max(0,getWidth()-90),std::max(0,getHeight()-90));
        }
    }
    if(layoutChanged)layoutChanged();
    if(activeDocument)selectDocument(activeDocument);
}
}
