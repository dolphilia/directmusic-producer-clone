#include <juce_audio_basics/juce_audio_basics.h>
#include <atomicwrite/atomicwrite.h>
#include <producer/project/document.h>
#include <producer/formats/project.h>
#include <producer/formats/midi_segment.h>
#include <producer/formats/compose_chords.h>
#include <producer/project/session.h>
#include <producer/engine/audio_player.h>
#include <producer/engine/midi_take.h>

#include "appearance/MenuCommandBinding.h"
#include "appearance/ClassicMessageWindow.h"
#include "appearance/ReskiaDragImage.h"
#include "appearance/SaveConfirmationWindow.h"
#include "appearance/ApplicationSettings.h"
#include "appearance/SecondaryToolbar.h"
#include "appearance/OutputStatusToolbar.h"
#include "appearance/FloatingStatusWindow.h"
#include "appearance/DlsConditionsToolbar.h"
#include "appearance/PluginInstruments.h"
#include "playback/HalionStartupCheck.h"
#include "playback/ParameterTake.h"
#include "playback/PluginRack.h"
#include "appearance/TransportOptions.h"
#include "appearance/ExportRangeContent.h"
#include "appearance/TextChoiceContent.h"
#include "appearance/TextEntryContent.h"
#include "appearance/Workspace.h"
#include "appearance/AddWavePartWindow.h"
#include "appearance/AlternateTempoWindow.h"
#include "appearance/AppKitApplication.h"
#include "appearance/NativeApplicationCommands.h"
#include "appearance/ApplicationWarningWindow.h"
#include "appearance/AppKitContentSheet.h"
#include "appearance/AppKitControlButtons.h"
#include "appearance/AppKitMainMenu.h"
#include "appearance/AppKitProjectTreeDockControl.h"
#include "appearance/AppKitProjectTreeRows.h"
#include "appearance/AppKitFilePanel.h"
#include "appearance/AppKitHorizontalScrollbar.h"
#include "appearance/NativeExportToolbar.h"
#include "appearance/NativeMainStatus.h"
#include "appearance/NativeToolbarDockFrame.h"
#include "appearance/NativeStandardToolbar.h"
#include "appearance/NativeTransportToolbar.h"
#include "appearance/NativeWorkspaceToolbar.h"
#include "appearance/ClassicChoicePopup.h"
#include "appearance/ClassicContextMenu.h"
#include "appearance/AppKitMenuHeadings.h"
#include "appearance/FileOutputWarningWindow.h"
#include "appearance/HalionMixerWindow.h"
#include "appearance/MidiExportStartWindow.h"
#include "editors/AddParameterWindow.h"
#include "editors/DlsInstrumentWindow.h"
#include "editors/HalionProgramBrowser.h"
#include "sequence/IntegerGeometry.h"
#include "sequence/SequenceRegion.h"
#include "appearance/ClassicButtonPaint.h"
#include "appearance/ClassicTextInput.h"
#include "appearance/ClassicWarningPaint.h"
#include "appearance/NativeBookmarksToolbar.h"
#include "appearance/NativeAppKitWindow.h"
#include "appearance/NativeIconAssets.h"
#include "appearance/PropertiesPlaceholder.h"
#include "editors/NativeFileProperties.h"
#include "editors/NativeProjectProperties.h"
#include "editors/FilePropertyValues.h"
#include "appearance/NativeDragPreview.h"
#include "appearance/ProducerNotice.h"
#include "appearance/NativeSynthStatus.h"
#include "appearance/NativeTransportOptionsControls.h"
#include "appearance/PropertyFrame.h"
#include "appearance/PropertyNumberInput.h"
#include "appearance/ViewportWheel.h"
#include "editors/Timeline.h"
#include "editors/SegmentCreation.h"
#include "editors/NewFileDialog.h"
#include "editors/BandEditor.h"
#include "editors/AudioPathEditor.h"
#include "editors/AddParameterDialog.h"
#include "editors/TimedEventDialogs.h"
#include "editors/ObjectGraphEditor.h"
#include "editors/ToolGraphEditor.h"
#include "editors/ProjectTreeDrag.h"
#include "editors/ProjectFiles.h"
#include "editors/ScriptEditor.h"
#include "editors/ScriptMessageWindow.h"
#include "appearance/HelpWindow.h"
#include <producer/formats/script.h>
#include <producer/formats/tool_graph.h>
#include "editors/DlsEditor.h"
#include "editors/WaveEditor.h"
#include "editors/WaveTrackEditor.h"
#include "editors/StyleEditor.h"
#include "editors/PatternEditor.h"
#include "editors/StylePlayerDialog.h"
#include "editors/ChordMapEditor.h"
#include <producer/formats/dls_edit.h>
#include "playback/DlsPlayback.h"
#include "playback/AudioExport.h"
#include "playback/WaveCapture.h"
#include "playback/MidiPerformanceCapture.h"
#include "playback/StylePlayer.h"
#include "playback/SegmentPlayback.h"
#include "playback/SoundFontPlayback.h"
#include "playback/ScriptTrackPlayback.h"
#include "editors/ProducerProperties.h"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <optional>
#include <map>
#include <span>
#include <system_error>

namespace dm = producer::formats::directmusic;
namespace engine = producer::engine;
namespace project = producer::project;
using ProducerDocument = producer::project::Document;

namespace {
using desktop::sequence::IntPoint;
using desktop::sequence::IntRect;
using desktop::sequence::containedIntegerBounds;
using desktop::sequence::roundedBounds;
using desktop::sequence::roundedPoint;
namespace shortcuts {
constexpr int shift = 1, control = 2, option = 4, command = 8;
constexpr char16_t space = u' ', escape = u'\x1b', backspace = u'\x7f', deleteForward = u'\uf728';
constexpr char16_t insert = u'\uf727', f1 = u'\uf704', f4 = u'\uf707', f6 = u'\uf709', f11 = u'\uf70e';
}
constexpr std::uint32_t editorWindowColour = 0xffc0c0c0u;

class ReferenceSegmentPreview final : public desktop::DirectEditorPresentation
{
public:
    ReferenceSegmentPreview(std::shared_ptr<const project::Session> reference,const ProducerDocument& source)
        : project(std::move(reference)), document(&source),
          timeline(std::make_shared<ProducerDocument>(source.root())) {
        timeline.setEnabled(false);
        timeline.refreshDocument();
    }
    void* directEditorView() const override { return timeline.directEditorView(); }
    void setDirectEditorView(void* view) override { timeline.setDirectEditorView(view); }
    void resizeEditor(int width,int height) override { timeline.resizeEditor(width,height); }
    desktop::sequence::Point preferredEditorSize() const override { return {760,540}; }
    std::string editorWindowTitle() const override {
        return (juce::String(project->name())+": "+document->name()+" (Reference)").toStdString();
    }
    const std::shared_ptr<const project::Session> project;
    const ProducerDocument* const document;
private:
    Timeline timeline;
};
struct ContainerMemberDrag final : juce::ReferenceCountedObject {
    ContainerMemberDrag(const std::shared_ptr<ProducerDocument>& document,std::size_t entry)
        :owner(document),index(entry),revision(document->revision()){}
    std::weak_ptr<ProducerDocument> owner;
    std::size_t index;
    std::uint64_t revision;
};
struct ProjectFolderDrag final : juce::ReferenceCountedObject {
    explicit ProjectFolderDrag(juce::File source):folder(std::move(source)){}
    juce::File folder;
};

class ProjectTreeSurface final {
public:
    ProjectTreeSurface(std::function<void(desktop::sequence::Painter&)> paint, desktop::sequence::ViewOptions options,
                       bool staysInFront = false)
        : staysInFront_(staysInFront), surface_(std::move(paint), std::move(options)) {}

    void clear() {
        bounds_ = {};
        surface_.detach();
        if (placeInput) placeInput(nullptr, {});
    }

    void place(void* host, IntRect bounds) {
        if (!host || bounds.isEmpty()) {
            clear();
            return;
        }
        bounds_ = bounds;
        surface_.attach(host, nativeRect(bounds));
        if (placeInput) placeInput(host, bounds);
        if (staysInFront_) surface_.raise();
        surface_.invalidate(nativeRect(bounds.withZeroOrigin()));
    }

    bool attached() const { return surface_.attached(); }
    IntRect localBounds() const { return bounds_.withZeroOrigin(); }
    void redraw(IntRect area) { surface_.invalidate(nativeRect(area)); }
    std::function<void(void*, IntRect)> placeInput;

    static desktop::sequence::Rect nativeRect(IntRect bounds) {
        return bounds.toFloat();
    }

private:
    IntRect bounds_;
    const bool staysInFront_;
    desktop::sequence::View surface_;
};

class ProjectItem;

using TreeDropDetails = desktop::ProjectTreeDropTarget::SourceDetails;

static IntPoint treeDropPosition(const TreeDropDetails& details) {
    return {static_cast<int>(details.localPosition.x), static_cast<int>(details.localPosition.y)};
}

class ProjectTree;

class ProjectTreeItem {
public:
    virtual ~ProjectTreeItem() = default;
    ProjectTreeItem* getParentItem() const { return parent_; }
    ProjectTree* getOwnerView() const { return owner_; }
    int getNumSubItems() const { return static_cast<int>(children_.size()); }
    ProjectTreeItem* getSubItem(int index) const {
        return juce::isPositiveAndBelow(index, getNumSubItems()) ? children_[static_cast<std::size_t>(index)].get() : nullptr;
    }
    bool isLastOfSiblings() const { return !parent_ || parent_->children_.back().get() == this; }
    bool isOpen() const { return open_; }
    bool isSelected() const { return selected_; }
    void addSubItem(ProjectTreeItem*);
    void setOpen(bool);
    void setSelected(bool, bool, juce::NotificationType = juce::sendNotification);
    juce::String getItemIdentifierString() const;

    template<class Comparator>
    void sortSubItems(const Comparator& comparator) {
        std::stable_sort(children_.begin(), children_.end(), [&](const auto& left, const auto& right) {
            return comparator.compareElements(left.get(), right.get()) < 0;
        });
    }

    virtual int getItemWidth() const = 0;
    virtual int getItemHeight() const = 0;
    virtual bool canBeSelected() const = 0;
    virtual bool mightContainSubItems() = 0;
    virtual juce::String getUniqueName() const = 0;
    virtual juce::String getAccessibilityName() = 0;
    virtual juce::String getTooltip() = 0;
    virtual void itemSelectionChanged(bool) = 0;
    virtual void itemOpennessChanged(bool) = 0;
    virtual bool isInterestedInDragSource(const TreeDropDetails&) = 0;
    virtual void itemDropped(const TreeDropDetails&, int) = 0;

private:
    friend class ProjectTree;
    void setOwner(ProjectTree*);
    std::unique_ptr<juce::XmlElement> opennessState(bool includeClosed) const;
    void restoreOpenness(const juce::XmlElement&);
    ProjectTreeItem* findIdentifier(const juce::String&);

    ProjectTreeItem* parent_ = nullptr;
    ProjectTree* owner_ = nullptr;
    std::vector<std::unique_ptr<ProjectTreeItem>> children_;
    bool open_ = false;
    bool selected_ = false;
};

class ProjectTree final : public desktop::ProjectTreeDropTarget, private juce::AsyncUpdater
{
public:
    using Reference = juce::WeakReference<ProjectTree>;
    ProjectTree();
    ~ProjectTree() override;
    void setRootItem(ProjectTreeItem*);
    ProjectTreeItem* getRootItem() const { return root_; }
    void setRootItemVisible(bool);
    bool isRootItemVisible() const { return rootVisible_; }
    bool areOpenCloseButtonsVisible() const { return true; }
    void setIndentSize(int size) { indent_ = size; invalidateRows(); }
    int getIndentSize() const { return indent_; }
    ProjectTreeItem* getSelectedItem(int index) const { return index == 0 ? selected_ : nullptr; }
    std::uint64_t selectionRevision() const { return selectionRevision_; }
    std::unique_ptr<juce::XmlElement> getOpennessState(bool includeScroll) const;
    void restoreOpennessState(const juce::XmlElement&, bool restoreSelection);
    void scrollToKeepItemVisible(const ProjectTreeItem*);
    void revealHorizontally(const ProjectItem&);
    void invalidateRows() { layoutDirty_ = true; triggerAsyncUpdate(); }
    bool hasNativeScrollbar() const { return vertical_.attached() || horizontal_.attached(); }
    bool usesNativeRows() const { return rows_.attached(); }
    IntRect rowBounds(const ProjectItem&, bool viewportCoordinates);
    void placeInDockedWindow(void* host, IntRect frame);
    void placeInFloatingWindow(void* host, desktop::sequence::Rect frame);
    void leaveFloatingWindow();
    IntRect getBounds() const { return bounds_; }
    IntRect getLocalBounds() const { return bounds_.withZeroOrigin(); }
    int getWidth() const { return bounds_.getWidth(); }
    int getHeight() const { return bounds_.getHeight(); }
    bool hasRenameFocus() const { return nativeRename_ && nativeRename_->focused(); }
    IntRect treeAreaOnScreen(IntRect) const;
    bool startRowDrag(ProjectItem&, const juce::var& description, IntPoint screen);
    void paintDockPreview(desktop::sequence::Painter&);
    void openContextMenu(const ProjectItem& item, IntRect anchor, const desktop::MenuModel& model, int width);
    bool snapshotContextMenu(const juce::File& file) const { return contextMenu_.snapshot(file); }
    std::function<bool()> requestContextHelp;
    std::function<desktop::ProjectTreeDropHit(desktop::sequence::Point, const juce::var&)> editorDropAt;
    ProjectItem* rowAtY(int treeY);
    bool presentationVisible() const {
        return desktop::NativeAppKitWindow::viewIsShowing(presentationHost());
    }
    void focusTree() {
        nativeRows_.focus();
    }
    bool treeHasFocus() const {
        return nativeRows_.focused();
    }
    void selectItem(ProjectTreeItem& item, juce::NotificationType notification = juce::dontSendNotification) {
        item.setSelected(true, true, notification);
        if (notification == juce::dontSendNotification) invalidateRows();
    }
    void beginRename(IntRect,juce::String,std::function<void(const juce::String&)>);
    void cancelRename();
    std::function<bool(const juce::var&,const juce::File&,bool)> canTransfer;
    std::function<void(juce::var,juce::File,bool)> transfer;
private:
    friend class ProjectTreeItem;
    struct OpenRow {
        ProjectItem* item;
        int level;
        int top;
    };
    ProjectTreeItem* root_ = nullptr;
    ProjectTreeItem* selected_ = nullptr;
    std::uint64_t selectionRevision_ = 0;
    bool rootVisible_ = true;
    bool layoutDirty_ = false;
    bool layingOut_ = false;
    int indent_ = 19;
    IntPoint contentSize_, scrollPosition_;
    IntRect viewportFrame_, verticalFrame_, horizontalFrame_;
    IntRect bounds_;
    IntRect dockedFrame_, floatingFrame_;
    void* dockedHost_ = nullptr;
    void* floatingHost_ = nullptr;
    bool floatingTree_ = false;
    void* presentationHost() const { return floatingTree_ ? floatingHost_ : dockedHost_; }
    IntRect presentationFrame() const { return floatingTree_ ? floatingFrame_ : dockedFrame_; }
    std::vector<OpenRow> openRows_;
    ProjectItem* pointerRow_ = nullptr;
    IntPoint pointerOrigin_;
    bool pressRow(const desktop::AppKitProjectTreeRows::Press&);
    void beginPointerDrag(desktop::sequence::Point);
    bool handleTreeKey(desktop::AppKitProjectTreeRows::Key);
    ProjectItem* itemForRow(desktop::AppKitProjectTreeRows::RowId) const;
    void setSelection(ProjectTreeItem&, bool selected, juce::NotificationType);
    void layoutRows();
    void setViewPosition(IntPoint);
    IntPoint constrainViewPosition(IntPoint) const;
    bool scrollWheel(float x, float y, bool shift, bool overRow);
    void scrollNearEdge(IntPoint);
    void placeRowControls(void*, IntRect frame);
    void presentRows();
    void publishAccessibleRows();
    void moveSelection(int delta);
    void pageSelection(int direction);
    bool isVisibleRow(const ProjectItem&);
    bool isInterestedInDragSource(const SourceDetails&) override { return true; }
    void itemDragEnter(const SourceDetails& details) override { itemDragMove(details); }
    template<class Visit> void visitOpenRows(Visit&&, bool includeHiddenRoot = false) const;
    IntRect rowRectangle(const ProjectItem&, int level, int top);
    IntRect subtreeBounds(const ProjectItem&);
    void paintRows(desktop::sequence::Painter&);
    static constexpr auto treeArrowExtent = desktop::AppKitHorizontalScrollbar::ArrowExtent::thickness;
    desktop::AppKitVerticalScrollbar vertical_{"Project Tree vertical scroll", [this](int y) {
        setViewPosition({scrollPosition_.x, y});
    }, "Project Tree vertical scrollbar", treeArrowExtent};
    desktop::AppKitHorizontalScrollbar horizontal_{"Project Tree horizontal scroll", [this](int x) {
        setViewPosition({x, scrollPosition_.y});
    }, desktop::AppKitHorizontalScrollbar::WheelAxis::horizontal, "Project Tree horizontal scrollbar", treeArrowExtent};
    desktop::AppKitProjectTreeRows nativeRows_;
    ProjectTreeSurface rows_{[this](auto& painter) { paintRows(painter); }, desktop::sequence::ViewOptions{
        "Project Tree rendering unavailable", {}, false, "PRODUCER_PROJECT_TREE_ROWS_SURFACE_FAILURE",
        "Project Tree rows", std::nullopt, true}};
    desktop::ProjectTreeRowDrag rowDrag_;
    desktop::ClassicContextMenu contextMenu_;
    const ProjectItem* contextMenuItem_ = nullptr;
    std::unique_ptr<desktop::ClassicTextInput> nativeRename_;
    std::uint64_t renameGeneration_ = 0;
    bool beginNativeRename(IntRect, const juce::String&);
    struct Insertion {
        ProjectItem* target = nullptr;
        IntPoint point;
    };
    Insertion insertionAt(const SourceDetails&);
    void showInsertion(Insertion);
    IntRect insertionLine_, insertionGroup_;
    std::function<void(const juce::String&)> renameFileOrDocument_;
    void itemDragMove(const SourceDetails&) override;
    void itemDragExit(const SourceDetails&) override;
    void itemDropped(const SourceDetails&) override;
    IntRect dropArea() const;
    IntRect dropHighlight;
    bool copyDrop=false;
    void handleAsyncUpdate() override {
        if (layoutDirty_) layoutRows();
        else publishAccessibleRows();
        if (usesNativeRows()) rows_.redraw(getLocalBounds());
    }
    JUCE_DECLARE_WEAK_REFERENCEABLE(ProjectTree)
};


void drawDockGuides(desktop::sequence::Painter& painter, desktop::sequence::Rect toolbar,
                    desktop::sequence::Rect tree, desktop::sequence::Rect divider) {
    for (const auto border : {toolbar, tree}) {
        if (border.empty()) continue;
        constexpr auto ink = 0xff2563a8;
        painter.fill(border, 0x3d2563a8);
        painter.outline(border, ink);
        if (border.width > 2 && border.height > 2)
            painter.outline({border.x + 1, border.y + 1, border.width - 2, border.height - 2}, ink);
    }
    const auto visible = divider.intersect(painter.dirty());
    if (visible.empty()) return;
    painter.fill(divider, 0xffffffff);
    for (auto y = std::floor(visible.y); y < visible.bottom(); ++y)
        for (auto x = divider.x + static_cast<int>(y - divider.y) % 2; x < divider.right(); x += 2)
            painter.fill({x, y, 1, 1}, 0xff000000);
}

class DockGuides final {
public:
    void show(void* windowContent, IntRect client, IntRect toolbar,
              IntRect tree, IntRect divider, IntRect workspace) {
        const auto bounds = toolbar.getUnion(tree).getUnion(divider).getIntersection(client);
        if (!windowContent || bounds.isEmpty()) {
            surface_.detach();
            return;
        }
        const auto origin = bounds.getPosition();
        toolbar_ = (toolbar - origin).toFloat();
        tree_ = (tree - origin).toFloat();
        divider_ = (divider - origin).toFloat();
        const auto region = bounds.toFloat();
        clips_ = {(bounds - origin).toFloat()};
        desktop::sequence::subtract(clips_, (workspace - origin).toFloat());
        if (clips_.empty()) {
            surface_.detach();
            return;
        }
        surface_.attach(windowContent, desktop::NativeAppKitWindow::viewBoundsFromTopLeft(windowContent, region));
        surface_.raise();
        surface_.invalidate(bounds.withZeroOrigin().toFloat());
    }

private:
    void paintNative(desktop::sequence::Painter& painter) const {
        for (const auto& clip : clips_)
            painter.clip(clip, [&] { drawDockGuides(painter, toolbar_, tree_, divider_); });
    }

    desktop::sequence::Rect toolbar_, tree_, divider_;
    std::vector<desktop::sequence::Rect> clips_;
    desktop::sequence::View surface_{[this](auto& painter) { paintNative(painter); }, {
        .unavailableMessage = "Dock guide unavailable",
        .failureVariable = "PRODUCER_DOCK_GUIDE_SURFACE_FAILURE", .surfaceName = "Dock guide"}};
};

IntRect dockGuideBounds(IntRect preview) {
    return preview.isEmpty() ? preview : preview.expanded(2, 1);
}

class ProjectTreeFrame final {
public:
    void place(void* host, IntRect content) {
        surface_.place(host, content.isEmpty() ? content : content.expanded(1));
    }

    void clear() { surface_.clear(); }

private:
    void paintNative(desktop::sequence::Painter& painter) const {
        const auto frame = ProjectTreeSurface::nativeRect(surface_.localBounds());
        painter.outline(frame, 0xffd9d9d9);
        painter.fill({0, 0, frame.width, 1}, 0xff737373);
        painter.fill({0, 0, 1, frame.height}, 0xff737373);
    }

    ProjectTreeSurface surface_{[this](auto& painter) { paintNative(painter); }, desktop::sequence::ViewOptions{
        "Project Tree frame unavailable", {}, false, "PRODUCER_PROJECT_TREE_FRAME_SURFACE_FAILURE", "Project Tree frame"}, true};
};

static desktop::FloatingStatusWindow::Point palettePoint(IntPoint point) {
    return {static_cast<float>(point.x), static_cast<float>(point.y)};
}

static IntPoint paletteScreenPoint(desktop::FloatingStatusWindow::Point point) {
    return {juce::roundToInt(point.x), juce::roundToInt(point.y)};
}

static IntRect paletteScreenBounds(const desktop::FloatingStatusWindow& window) {
    const auto bounds = window.screenContentBounds();
    return roundedBounds(bounds);
}

class FloatingProjectTreeWindow final : public desktop::FloatingStatusWindow {
public:
    FloatingProjectTreeWindow(void* ownerView, const juce::String& title, ProjectTree& tree,
                              IntPoint dropPoint, int treeWidth, std::function<int(int)> heightForWidth,
                              IntPoint dropGrip)
        : FloatingStatusWindow(ownerView, title, palettePoint(dropPoint), treeWidth, std::move(heightForWidth), palettePoint(dropGrip),
            std::nullopt, [&tree](void* host, const auto& frame) { tree.placeInFloatingWindow(host, frame); },
            NativeContentLayout::full, true) {}
};

class ProjectTreeDragControl {
public:
    using Kind = desktop::AppKitProjectTreeDockControl::Kind;

    explicit ProjectTreeDragControl(Kind kind, std::function<void(int)> resize = {})
        : input_(kind, {
            [this](auto screen) {
                cancelDrag();
                const auto start = screenPoint(screen);
                drag = Drag{start, start};
                repaintPreview({});
            },
            [this](auto screen) {
                if (!drag) return;
                const auto previous = previewBounds();
                drag->position = screenPoint(screen);
                drag->moved |= drag->position.getDistanceFrom(drag->start) >= 4;
                repaintPreview(previous);
                if (onDrag && drag->moved) onDrag(drag->start, drag->position);
            },
            [this](auto screen) {
                if (!drag) return;
                const auto state = *drag;
                const auto position = screenPoint(screen);
                cancelDrag();
                if (position != state.start && (state.moved || position.getDistanceFrom(state.start) >= 4))
                    drop(state.start, position);
            },
            [this] { return cancelDrag(); },
            std::move(resize)}) {}

    virtual ~ProjectTreeDragControl() = default;

    void place(void* host, IntRect bounds) {
        if (!host || bounds.isEmpty()) {
            cancelDrag();
            input_.detach();
            host_ = nullptr;
            bounds_ = {};
            return;
        }
        host_ = host;
        bounds_ = bounds;
        input_.attach(host_, ProjectTreeSurface::nativeRect(bounds_));
    }
    bool isVisible() const noexcept { return host_ != nullptr; }
    bool hasKeyboardFocus(bool) const { return input_.focused(); }
    IntRect getBounds() const noexcept { return bounds_; }
    bool isDragging() const noexcept { return drag.has_value(); }

    std::function<void(IntRect)> onPreviewChanged;
    std::function<void(IntPoint, IntPoint)> onDrag;
    std::function<void()> onDragEnded;
    virtual IntRect previewBounds() const { return {}; }

protected:
    struct Drag {
        IntPoint start, position;
        bool moved = false;
    };
    std::optional<Drag> drag;

    bool cancelDrag() {
        if (!drag) return false;
        const auto previous = previewBounds();
        drag.reset();
        input_.finishTracking();
        repaintPreview(previous);
        if (onDragEnded) onDragEnded();
        return true;
    }

    IntPoint ownerPoint(IntPoint screen) const {
        return screenPoint(desktop::NativeAppKitWindow::viewPointFromScreen(host_,
            {static_cast<float>(screen.x), static_cast<float>(screen.y)}));
    }
    void setNativePaneWidth(int width, int minimum, int maximum, bool right) {
        input_.setPaneWidth(width, minimum, maximum, right);
    }

private:
    static IntPoint screenPoint(desktop::sequence::Point point) {
        return roundedPoint(point);
    }
    virtual void drop(IntPoint start, IntPoint position) = 0;

    void repaintPreview(IntRect previous) {
        if (!onPreviewChanged) return;
        const auto next = previewBounds();
        if (previous == next) return;
        if (!previous.isEmpty()) onPreviewChanged(previous);
        if (!next.isEmpty()) onPreviewChanged(next);
    }

    void* host_ = nullptr;
    IntRect bounds_;
    desktop::AppKitProjectTreeDockControl input_;
};

class ProjectTreeDockHandle final : public ProjectTreeDragControl {
public:
    static constexpr int thickness = 4;
    static constexpr int resizeInset = 6;
    ProjectTreeDockHandle() : ProjectTreeDragControl(Kind::grip) {}

    std::function<void(IntPoint, IntPoint)> onDrop;
    void cancelPreview() { cancelDrag(); }

private:
    void drop(IntPoint start, IntPoint position) override {
        if (onDrop) onDrop(start, position);
    }
};

class ProjectTreeDivider final : public ProjectTreeDragControl {
public:
    static constexpr int thickness = 8;
    static constexpr int minimumWidth = 32;
    static constexpr int defaultWidth = 184;

    ProjectTreeDivider() : ProjectTreeDragControl(Kind::divider, [this](int width) { onResize(width); }) {}

    void setPaneWidth(int width, int limit, bool right) {
        if (paneWidth_ != width || maximumWidth_ != limit || onRight_ != right) cancelDrag();
        paneWidth_ = width;
        maximumWidth_ = limit;
        onRight_ = right;
        setNativePaneWidth(width, minimumWidth, limit, right);
    }
    int getPaneWidth() const noexcept { return paneWidth_; }
    std::function<void(int)> onResize;

    IntRect previewBounds() const override {
        if (!drag) return {};
        const auto width = std::clamp(widthAt(drag->start, drag->position), minimumWidth, maximumWidth_);
        const int shift = onRight_ ? paneWidth_ - width : width - paneWidth_;
        const auto bounds = getBounds();
        return {ownerPoint(drag->start).x + shift - 2, bounds.getY(), 4, bounds.getHeight()};
    }

private:
    int widthAt(IntPoint start, IntPoint position) const {
        const auto shift = position.x - start.x;
        return paneWidth_ + (onRight_ ? -shift : shift);
    }
    void drop(IntPoint start, IntPoint position) override { onResize(widthAt(start, position)); }

    int paneWidth_ = defaultWidth;
    int maximumWidth_ = defaultWidth;
    bool onRight_ = false;
};

enum class ProjectTreeSort { filename, fileType, fileSize };

class ProjectItem final : public ProjectTreeItem {
public:
    enum class Glyph {
        none, document, project, folder, objectFolder, segment, chordMap, style, pattern, motif,
        band, dls, wave, instrument, region, audioPath, script, container, toolGraph
    };
    ProjectItem(juce::String label,std::function<void()> open = {},std::function<void()> select = {},juce::String key = {})
        : label_(std::move(label)),key_(key.isEmpty()?label_:std::move(key)),open_(std::move(open)),select_(std::move(select)) {}
    bool mightContainSubItems() override { return getNumSubItems() > 0 || static_cast<bool>(loadChildren); }
    void itemOpennessChanged(bool isOpen) override {
        if(isOpen&&loadChildren){auto load=std::exchange(loadChildren,{});load();}
        invalidateTreeRows();
    }
    int getItemHeight() const override { return 16; }
    int getItemWidth() const override {
        if(!allowHorizontalScroll)return -1;
        namespace raster = desktop::sequence;
        if (!measuredCaptionWidth_)
            measuredCaptionWidth_ = static_cast<int>(std::ceil(raster::measureText(label_.toRawUTF8(), raster::Font::caption, 12.0f)));
        const int width = *measuredCaptionWidth_;
        return textX() + width + 9;
    }
    bool allowHorizontalScroll=false;
    bool unavailable=false;
    bool canBeSelected() const override {return !unavailable;}
    void setGlyph(Glyph glyph) { glyph_=glyph; }
    Glyph getGlyph() const noexcept { return glyph_; }
    static Glyph glyphFor(dm::Kind kind) {
        switch(kind) {
            case dm::Kind::project: return Glyph::project;
            case dm::Kind::segment: return Glyph::segment;
            case dm::Kind::style: return Glyph::style;
            case dm::Kind::band: return Glyph::band;
            case dm::Kind::dls: return Glyph::dls;
            case dm::Kind::wave: return Glyph::wave;
            case dm::Kind::chordMap: return Glyph::chordMap;
            case dm::Kind::audioPath: return Glyph::audioPath;
            case dm::Kind::script: return Glyph::script;
            case dm::Kind::container: return Glyph::container;
            case dm::Kind::toolGraph: return Glyph::toolGraph;
            case dm::Kind::unknown: return Glyph::document;
        }
        return Glyph::document;
    }
    void sortChildren(ProjectTreeSort order=ProjectTreeSort::filename) {
        struct Compare {
            ProjectTreeSort order;
            int compareElements(const ProjectTreeItem* left,const ProjectTreeItem* right) const {
                const auto& a=*static_cast<const ProjectItem*>(left);
                const auto& b=*static_cast<const ProjectItem*>(right);
                const bool aFolder=a.glyph_==Glyph::folder, bFolder=b.glyph_==Glyph::folder;
                if(aFolder!=bFolder)return aFolder?-1:1;
                if(!aFolder){
                    if(order==ProjectTreeSort::fileType)
                        if(const auto difference=a.fileExtension.compareIgnoreCase(b.fileExtension);difference!=0)return difference;
                    if(order==ProjectTreeSort::fileSize&&a.fileSize!=b.fileSize)return a.fileSize<b.fileSize?-1:1;
                }
                return a.label_.compareNatural(b.label_);
            }
        } compare{order};
        sortSubItems(compare);
        invalidateTreeRows();
    }
    bool isInterestedInDragSource(const TreeDropDetails& details) override {
        if(const auto* member=dynamic_cast<ContainerMemberDrag*>(details.description.getObject()))
            return memberDropTarget(details,*member)!=nullptr;
        return documentDropTarget(details)!=nullptr;
    }
    void itemDropped(const TreeDropDetails& details,int) override {
        if(const auto* member=dynamic_cast<ContainerMemberDrag*>(details.description.getObject())){
            if(auto* target=memberDropTarget(details,*member)){
                target->setOpen(true);
                juce::MessageManager::callAsync([drop=target->dropContainerMember,payload=details.description]{
                    drop(*static_cast<const ContainerMemberDrag*>(payload.getObject()));
                });
            }
            return;
        }
        auto* target=documentDropTarget(details);
        if(!target)return;
        const auto* payload=static_cast<ProjectTreeDrag*>(details.description.getObject());
        target->setOpen(true);
        // The drop can replace every Project Tree row, including the source.
        juce::MessageManager::callAsync([drop=target->dropDocument,weak=payload->document]{
            if(auto source=weak.lock())drop(source);
        });
    }
    juce::String getAccessibilityName() override {return label_;}
    juce::String getTooltip() override {return tooltip;}
    juce::String getUniqueName() const override{return key_;}
    struct NativeRow {
        std::string text;
        const char* iconName;
        int textLeft;
        bool unavailable, openFolder, linkedObject, selected, focused;

        void paint(desktop::sequence::Painter& painter, desktop::sequence::Rect bounds) const {
            namespace scene = desktop::sequence;
            const scene::Rect icon{bounds.x, bounds.y + std::floor((bounds.height - 14) / 2), 18, 14};
            desktop::paintTreeIcon(painter, icon, iconName, unavailable, openFolder);
            if (linkedObject) desktop::paintTreeIcon(painter, icon, "reference-badge");

            const auto left = bounds.x + textLeft;
            if (left >= bounds.right()) return;
            const auto textWidth = std::ceil(painter.textWidth(text, scene::Font::caption, 12)) + 4;
            const auto width = std::min(bounds.right() - left, textWidth);
            const scene::Rect label{left, bounds.y, width, bounds.height};
            if (selected) {
                painter.fill({left, label.y, width, label.height - 1}, focused ? 0xff0067b8 : 0xffd4d0c8);
                if (focused) {
                    constexpr auto ink = 0xff163a57;
                    for (auto x = left; x < label.right(); x += 2) {
                        painter.fill({x, label.y, 1, 1}, ink);
                        painter.fill({x, label.bottom() - 2, 1, 1}, ink);
                    }
                    for (auto y = label.y + 2; y < label.bottom() - 2; y += 2) {
                        painter.fill({left, y, 1, 1}, ink);
                        painter.fill({label.right() - 1, y, 1, 1}, ink);
                    }
                }
            }
            if (width > 4)
                painter.text({left + 2, label.y, width - 4, label.height}, text, scene::Font::caption, 12,
                    unavailable ? 0xff808080 : focused ? 0xffffffff : 0xff000000,
                    scene::TextAlignment::left, 1, width < textWidth);
        }
    };

    NativeRow nativeRow() const {
        const auto selected = isSelected();
        return {label_.toStdString(), glyphName(glyph_), textX(), unavailable, isOpen() && glyph_ == Glyph::objectFolder,
            linkedObject, selected, selected && getOwnerView()->treeHasFocus()};
    }

    void paintNativeBranch(desktop::sequence::Painter& painter, desktop::sequence::Rect row, int levels) const {
        namespace scene = desktop::sequence;
        auto& tree = *getOwnerView();
        if (!tree.areOpenCloseButtonsVisible() || levels < 1) return;

        const int indent = tree.getIndentSize();
        const auto centreX = row.x - indent * 0.5f;
        const auto centreY = row.y + row.height * 0.5f;
        {
            const auto drawLine = [&](scene::Point from, scene::Point to) {
                const scene::Point points[]{from, to};
                constexpr float dashes[]{1, 1};
                painter.stroke(points, 1, 0xff808080, dashes);
            };
            drawLine({centreX, centreY}, {row.x, centreY});
            if (getParentItem())
                drawLine({centreX, row.y}, {centreX, isLastOfSiblings() ? centreY : row.bottom()});

            auto x = centreX - indent;
            for (auto* parent = getParentItem(); parent != nullptr && --levels > 0; parent = parent->getParentItem()) {
                if (!parent->isLastOfSiblings())
                    drawLine({x, row.y}, {x, row.bottom()});
                x -= indent;
            }
        }

        if (getNumSubItems() == 0 && !loadChildren) return;
        static const auto expand = scene::bundledControlSvg("expand-tree");
        static const auto collapse = scene::bundledControlSvg("collapse-tree");
        const scene::Rect box{std::ceil(centreX - 4.5f), std::floor(centreY - 4.5f), 9, 9};
        painter.fill(box, 0xffffffff);
        painter.outline(box, 0xff707070);
        painter.svg({box.x + 2, box.y + 2, 5, 5}, isOpen() ? collapse : expand);
    }
    bool openEditor(bool fromKeyboard=false) {
        const auto open=fromKeyboard&&openWithReturn?openWithReturn:open_;
        if(!open)return false;
        open();
        return true;
    }
    void openFromPointer() {
        if (!openEditor() && mightContainSubItems()) setOpen(!isOpen());
    }
    void pressFromPointer(bool context, IntPoint screen) {
        selectFromPointer();
        if (context && getOwnerView()) showContextMenu({screen.x, screen.y - 1, 1, 1});
    }
    void selectFromPointer() {
        if(isSelected()&&select_)select_();
        else setSelected(true,true);
    }
    bool showContextMenuForRow(){
        auto* view=getOwnerView();
        if(!view)return false;
        auto row=renameBounds().getIntersection(view->getLocalBounds());
        if (row.isEmpty()) return false;
        return showContextMenu(view->treeAreaOnScreen(row.removeFromLeft(1)));
    }
    bool showContextMenu(IntRect anchor){
        if(!showProperties&&!populateMenu)return false;
        desktop::MenuModel menu;
        if(populateMenu)populateMenu(menu);
        if(showProperties)menu.addItem(TRANS("Properties"),showProperties);
        if(menu.getNumItems()==0||getOwnerView()==nullptr)return false;
        auto* tree=dynamic_cast<ProjectTree*>(getOwnerView());
        if(!tree)return false;
        tree->openContextMenu(*this,anchor,menu,producerPopupWidth);
        return true;
    }
    void addOpenItem(desktop::MenuModel& menu) const {
        if(open_)menu.addItem(TRANS("Open"),open_);
    }
    void useOpenMenu() {
        if(open_)populateMenu=[open=open_](auto& menu){menu.addItem(TRANS("Open"),open);};
    }
    void itemSelectionChanged(bool selected) override {
        invalidateTreeRows();
        if (selected && select_) select_();
    }
    std::shared_ptr<ProducerDocument> motifOwner;
    std::optional<std::size_t> motifIndex;
    std::function<void()> openWithReturn;
    std::function<void()> showProperties;
    std::function<void()> rename;
    IntRect renameBounds() const {
        auto* tree = static_cast<ProjectTree*>(getOwnerView());
        return tree ? tree->rowBounds(*this, true).withTrimmedLeft(textX()) : IntRect{};
    }
    std::function<void()> deleteReference;
    juce::String tooltip;
    std::function<void(desktop::MenuModel&)> populateMenu;
    std::function<void()> loadChildren;
    juce::String fileExtension;
    juce::int64 fileSize=0;
    bool linkedObject=false;
    int producerPopupWidth=88;
    std::function<bool(const ProducerDocument&)> acceptDocument;
    std::function<void(const std::shared_ptr<ProducerDocument>&)> dropDocument;
    std::function<bool(const ContainerMemberDrag&)> acceptContainerMember;
    std::function<void(const ContainerMemberDrag&)> dropContainerMember;
    std::optional<juce::File> projectFolder;
    juce::var dragDescription;
private:
    int textX() const noexcept {return glyph_==Glyph::none?3:20;}
    void invalidateTreeRows() const {
        if (auto* tree = static_cast<ProjectTree*>(getOwnerView())) tree->invalidateRows();
    }
public:
    static void paintNativeGlyph(desktop::sequence::Painter& painter, desktop::sequence::Rect area, Glyph glyph) {
        desktop::paintTreeIcon(painter, area, glyphName(glyph));
    }
private:
    static const char* glyphName(Glyph glyph) {
        switch (glyph) {
            case Glyph::document: return "document";
            case Glyph::project: return "project";
            case Glyph::folder: return "folder";
            case Glyph::objectFolder: return "object-folder";
            case Glyph::segment: return "segment";
            case Glyph::chordMap: return "chord-map";
            case Glyph::style: return "style";
            case Glyph::pattern: return "pattern";
            case Glyph::motif: return "motif";
            case Glyph::band: return "band";
            case Glyph::dls: return "dls";
            case Glyph::wave: return "wave";
            case Glyph::instrument: return "instrument";
            case Glyph::region: return "region";
            case Glyph::audioPath: return "audio-path";
            case Glyph::script: return "script";
            case Glyph::container: return "container";
            case Glyph::toolGraph: return "tool-graph";
            case Glyph::none: return nullptr;
        }
        jassertfalse;
        return nullptr;
    }
    template<class Accept>
    ProjectItem* findDropTarget(const TreeDropDetails& details,Accept accepts) {
        if(accepts(*this))return this;
        // JUCE sends a drop on an open, populated folder's row to its parent.
        auto* tree = static_cast<ProjectTree*>(getOwnerView());
        auto* hovered = tree ? tree->rowAtY(treeDropPosition(details).y) : nullptr;
        if(hovered&&hovered->getParentItem()==this&&accepts(*hovered))return hovered;
        return nullptr;
    }
    ProjectItem* documentDropTarget(const TreeDropDetails& details) {
        const auto* payload=dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto source=payload?payload->document.lock():nullptr;
        if(!source)return nullptr;
        return findDropTarget(details,[&](const auto& row){
            return row.acceptDocument&&row.dropDocument&&row.acceptDocument(*source);
        });
    }
    ProjectItem* memberDropTarget(const TreeDropDetails& details,const ContainerMemberDrag& member) {
        return findDropTarget(details,[&](const auto& row){
            return row.acceptContainerMember&&row.dropContainerMember&&row.acceptContainerMember(member);
        });
    }
    const juce::String label_,key_;
    std::function<void()> open_,select_;
    Glyph glyph_=Glyph::none;
    mutable std::optional<int> measuredCaptionWidth_;
};

void ProjectTreeItem::setOwner(ProjectTree* owner) {
    owner_ = owner;
    for (const auto& child : children_) child->setOwner(owner);
}

void ProjectTreeItem::addSubItem(ProjectTreeItem* item) {
    std::unique_ptr<ProjectTreeItem> child(item);
    child->parent_ = this;
    child->setOwner(owner_);
    children_.push_back(std::move(child));
    if (owner_) owner_->invalidateRows();
}

void ProjectTreeItem::setOpen(bool open) {
    if (open_ == open) return;
    open_ = open;
    itemOpennessChanged(open);
}

void ProjectTreeItem::setSelected(bool selected, bool, juce::NotificationType notification) {
    if (owner_) {
        owner_->setSelection(*this, selected, notification);
    } else if (selected_ != selected && (!selected || canBeSelected())) {
        selected_ = selected;
        if (notification != juce::dontSendNotification) itemSelectionChanged(selected);
    }
}

juce::String ProjectTreeItem::getItemIdentifierString() const {
    return (parent_ ? parent_->getItemIdentifierString() : juce::String{}) + "/" +
        getUniqueName().replaceCharacter('/', '\\');
}

ProjectTreeItem* ProjectTreeItem::findIdentifier(const juce::String& fullPath) {
    const auto path = "/" + getUniqueName().replaceCharacter('/', '\\');
    if (fullPath == path) return this;
    if (!fullPath.startsWith(path + "/")) return nullptr;
    const auto tail = fullPath.substring(path.length());
    const bool wasOpen = isOpen();
    setOpen(true);
    for (const auto& child : children_)
        if (auto* found = child->findIdentifier(tail)) return found;
    setOpen(wasOpen);
    return nullptr;
}

std::unique_ptr<juce::XmlElement> ProjectTreeItem::opennessState(bool includeClosed) const {
    if (!open_ && !includeClosed) return {};
    auto result = std::make_unique<juce::XmlElement>(open_ ? "OPEN" : "CLOSED");
    result->setAttribute("id", getUniqueName());
    if (open_)
        for (const auto& child : children_)
            if (auto state = child->opennessState(false)) result->addChildElement(state.release());
    return result;
}

void ProjectTreeItem::restoreOpenness(const juce::XmlElement& state) {
    if (state.hasTagName("CLOSED")) {
        setOpen(false);
        return;
    }
    if (!state.hasTagName("OPEN")) return;
    setOpen(true);
    std::vector<ProjectTreeItem*> unmatched;
    for (const auto& child : children_) unmatched.push_back(child.get());
    for (const auto* childState : state.getChildIterator()) {
        if (childState->hasTagName("SELECTED")) continue;
        const auto id = childState->getStringAttribute("id");
        const auto matched = std::ranges::find_if(unmatched, [&](const auto* child) { return child->getUniqueName() == id; });
        if (matched != unmatched.end()) {
            (*matched)->restoreOpenness(*childState);
            unmatched.erase(matched);
        }
    }
    for (auto* child : unmatched) child->setOpen(false);
}

ProjectTree::ProjectTree()
    : nativeRows_({
        [this](const auto& press) { return pressRow(press); },
        [this](auto point) { beginPointerDrag(point); },
        [this](float x, float y, bool shift, bool row) { return scrollWheel(x, y, shift, row); },
        [this](auto id, bool selected) { if (auto* item = itemForRow(id)) item->setSelected(selected, true); },
        [this](auto id, bool opened) { if (auto* item = itemForRow(id)) item->setOpen(opened); },
        [this](auto id) {
            if (auto* item = itemForRow(id)) {
                focusTree();
                scrollToKeepItemVisible(item);
            }
        },
        [this](auto id) { auto* item = itemForRow(id); return item && item->showContextMenuForRow(); },
        [this] { return treeHasFocus(); },
        [this](auto key) { return handleTreeKey(key); },
        [this] { triggerAsyncUpdate(); },
        [this] { return contextMenu_.accessibilityFocusedItem(); }}) {
    rows_.placeInput = [this](void* host, auto frame) { placeRowControls(host, frame); };
}

ProjectTree::~ProjectTree() {
    rows_.placeInput = {};
    nativeRows_.detach();
    setRootItem(nullptr);
    cancelPendingUpdate();
}

void ProjectTree::placeInDockedWindow(void* host, IntRect frame) {
    dockedHost_ = host;
    dockedFrame_ = frame;
    if (floatingTree_) return;
    if (host && frame.withZeroOrigin() != getLocalBounds()) {
        bounds_ = frame;
        layoutRows();
        return;
    }
    if (host) bounds_ = frame;
    else {
        contextMenu_.close();
        cancelRename();
    }
    presentRows();
}

void ProjectTree::placeInFloatingWindow(void* host, desktop::sequence::Rect frame) {
    if (!floatingTree_) contextMenu_.close();
    floatingTree_ = true;
    floatingHost_ = host;
    floatingFrame_ = roundedBounds(frame);
    if (host && (getWidth() != floatingFrame_.getWidth() || getHeight() != floatingFrame_.getHeight())) {
        bounds_ = bounds_.withSize(floatingFrame_.getWidth(), floatingFrame_.getHeight());
        layoutRows();
        return;
    }
    if (!host) {
        contextMenu_.close();
        cancelRename();
    }
    presentRows();
}

void ProjectTree::leaveFloatingWindow() {
    contextMenu_.close();
    floatingTree_ = false;
    floatingHost_ = nullptr;
    floatingFrame_ = {};
    presentRows();
}

void ProjectTree::presentRows() {
    rows_.place(presentationHost(), presentationFrame());
}

IntRect ProjectTree::treeAreaOnScreen(IntRect bounds) const {
    const auto screen = desktop::NativeAppKitWindow::viewBoundsOnScreen(
        presentationHost(), ProjectTreeSurface::nativeRect(bounds + presentationFrame().getPosition()));
    return roundedBounds(screen);
}

void ProjectTree::openContextMenu(const ProjectItem& item, IntRect anchor, const desktop::MenuModel& model, int width) {
    constexpr auto name = "Project Tree menu";
    constexpr auto failure = "PRODUCER_PROJECT_TREE_MENU_SURFACE_FAILURE";
    const desktop::ClassicContextMenu::Style style{.minimumWidth=width,.padding=1,.submenuPadding=1,
        .retained=true,.bridgeAccessibility=true};
    const auto pointOnScreen = anchor.getBottomLeft() - IntPoint{0, 1};
    if (!presentationVisible() || contextMenu_.visible()) return;
    const auto host = presentationHost();
    const auto position = desktop::NativeAppKitWindow::viewPointFromScreen(host,
        {static_cast<float>(pointOnScreen.x), static_cast<float>(pointOnScreen.y)});
    contextMenu_.openNative(host, {position.x, position.y, 1, 1}, model, name, failure, style,
        [safe = Reference(this)] { return safe && safe->presentationVisible(); });
    contextMenuItem_ = contextMenu_.visible() ? &item : nullptr;
}

void ProjectTree::setRootItem(ProjectTreeItem* root) {
    if (root_ == root) return;
    contextMenu_.close();
    contextMenuItem_ = nullptr;
    ++selectionRevision_;
    pointerRow_ = nullptr;
    openRows_.clear();
    nativeRows_.setRows({}, 0);
    if (auto* oldSelection = std::exchange(selected_, nullptr)) oldSelection->selected_ = false;
    if (root_) root_->setOwner(nullptr);
    root_ = root;
    if (root_) {
        root_->setOwner(this);
        if (!rootVisible_) root_->setOpen(true);
    }
    invalidateRows();
}

void ProjectTree::setRootItemVisible(bool visible) {
    if (rootVisible_ == visible) return;
    rootVisible_ = visible;
    if (root_ && !visible) root_->setOpen(true);
    invalidateRows();
}

void ProjectTree::setSelection(ProjectTreeItem& item, bool selected, juce::NotificationType notification) {
    if (item.selected_ == selected || (selected && !item.canBeSelected())) return;
    ++selectionRevision_;
    if (auto* previous = std::exchange(selected_, selected ? &item : nullptr); previous && previous != &item) {
        previous->selected_ = false;
        previous->itemSelectionChanged(false);
    }
    item.selected_ = selected;
    triggerAsyncUpdate();
    if (notification != juce::dontSendNotification) item.itemSelectionChanged(selected);
}

std::unique_ptr<juce::XmlElement> ProjectTree::getOpennessState(bool includeScroll) const {
    if (!root_) return {};
    auto result = root_->opennessState(true);
    if (includeScroll) result->setAttribute("scrollPos", scrollPosition_.y);
    if (selected_) result->createNewChildElement("SELECTED")->setAttribute("id", selected_->getItemIdentifierString());
    return result;
}

void ProjectTree::restoreOpennessState(const juce::XmlElement& state, bool restoreSelection) {
    if (!root_) return;
    root_->restoreOpenness(state);
    if (restoreSelection) {
        if (selected_) selected_->setSelected(false, false);
        if (const auto* saved = state.getChildByName("SELECTED"))
            if (auto* item = root_->findIdentifier(saved->getStringAttribute("id"))) item->setSelected(true, false);
    }
    layoutRows();
    if (state.hasAttribute("scrollPos"))
        setViewPosition({scrollPosition_.x, state.getIntAttribute("scrollPos")});
}

void ProjectTree::layoutRows() {
    if (layingOut_) return;
    const juce::ScopedValueSetter layingOut(layingOut_, true);
    openRows_.clear();
    int height = 0, widest = 0;
    visitOpenRows([&](ProjectItem& item, int level, int top) {
        openRows_.push_back({&item, level, top});
        height = top + item.getItemHeight();
        widest = std::max(widest, level * indent_ + std::max(0, item.getItemWidth()));
        return true;
    });
    constexpr auto bar = desktop::classicScrollbarThickness;
    const auto bounds = getLocalBounds();
    const bool canScroll = bounds.getWidth() > bar && bounds.getHeight() > bar;
    const int neededWidth = root_ ? widest + 50 : 0;
    bool vertical = canScroll && height > bounds.getHeight();
    const bool horizontal = canScroll && neededWidth > bounds.getWidth() - (vertical ? bar : 0);
    vertical |= horizontal && height > bounds.getHeight() - bar;
    viewportFrame_ = bounds;
    if (vertical) viewportFrame_.removeFromRight(bar);
    if (horizontal) viewportFrame_.removeFromBottom(bar);
    verticalFrame_ = vertical ? IntRect{viewportFrame_.getRight(), 0, bar, viewportFrame_.getHeight()}
                              : IntRect{};
    horizontalFrame_ = horizontal ? IntRect{0, viewportFrame_.getBottom(), viewportFrame_.getWidth(), bar}
                                  : IntRect{};
    contentSize_ = {root_ ? std::max(neededWidth, viewportFrame_.getWidth()) : 0, height};
    scrollPosition_ = constrainViewPosition(scrollPosition_);
    if (contextMenu_.visible()) {
        const auto origin = std::ranges::find(openRows_, contextMenuItem_, &OpenRow::item);
        if (origin == openRows_.end()
            || !viewportFrame_.intersects(rowRectangle(*origin->item, origin->level, origin->top) - scrollPosition_))
            contextMenu_.close();
    }
    layoutDirty_ = false;
    presentRows();
}

bool ProjectTree::pressRow(const desktop::AppKitProjectTreeRows::Press& press) {
    pointerRow_ = nullptr;
    const auto position = roundedPoint(press.local) + pointerOrigin_;
    auto* item = rowAtY(position.y);
    if (!item) return false;
    const Reference safe(this);
    auto* root = root_;
    if (!nativeRows_.focus(false)) focusTree();
    if (!safe || root_ != root) return false;
    const auto caption = rowBounds(*item, true).getX();
    if (position.x < caption) {
        if (position.x >= caption - indent_) item->setOpen(!item->isOpen());
        return false;
    }
    const auto screen = roundedPoint(press.screen);
    item->setSelected(true, true);
    if (!safe || root_ != root) return false;
    item->pressFromPointer(press.contextMenu, screen);
    if (!safe || root_ != root || press.contextMenu) return false;
    if (press.clicks > 1 && press.clicks != 3) {
        item->openFromPointer();
        return false;
    }
    if (!item->dragDescription.isVoid()) pointerRow_ = item;
    return pointerRow_ != nullptr;
}

void ProjectTree::beginPointerDrag(desktop::sequence::Point screen) {
    if (layoutDirty_) layoutRows();
    auto* item = std::exchange(pointerRow_, nullptr);
    if (!item || std::ranges::none_of(openRows_, [item](const auto& row) { return row.item == item; })) return;
    startRowDrag(*item, item->dragDescription, roundedPoint(screen));
}

IntPoint ProjectTree::constrainViewPosition(IntPoint position) const {
    const auto visible = dropArea();
    return {std::clamp(position.x, 0, contentSize_.x - visible.getWidth()),
            std::clamp(position.y, 0, contentSize_.y - visible.getHeight())};
}

void ProjectTree::setViewPosition(IntPoint position) {
    if (layoutDirty_) layoutRows();
    position = constrainViewPosition(position);
    if (position == scrollPosition_) return;
    contextMenu_.close();
    scrollPosition_ = position;
    presentRows();
}

bool ProjectTree::scrollWheel(float x, float y, bool shift, bool overRow) {
    const auto [dx,dy] = desktop::viewportWheelOffset(x,y,shift,overRow,
        !horizontalFrame_.isEmpty(),!verticalFrame_.isEmpty(),16,16);
    const IntPoint offset{dx,dy};
    if (offset.isOrigin()) return false;
    setViewPosition(scrollPosition_ + offset);
    return true;
}

void ProjectTree::scrollNearEdge(IntPoint point) {
    const auto edgeStep = [](int value, int length) {
        if (value < 20) return std::max(value - 20, -10);
        if (value > length - 20) return std::min(value - (length - 20), 10);
        return 0;
    };
    setViewPosition(scrollPosition_ + IntPoint{edgeStep(point.x, viewportFrame_.getWidth()),
                                                       edgeStep(point.y, viewportFrame_.getHeight())});
}

void ProjectTree::placeRowControls(void* host, IntRect frame) {
    if (!host) {
        nativeRows_.detach();
        vertical_.detach();
        horizontal_.detach();
        return;
    }
    const auto origin = frame.getPosition();
    const auto visible = (dropArea() + origin).getIntersection(frame);
    pointerOrigin_ = visible.getPosition() - origin;
    nativeRows_.attach(host, ProjectTreeSurface::nativeRect(visible));
    const auto vertical = ProjectTreeSurface::nativeRect(verticalFrame_ + origin);
    const auto horizontal = ProjectTreeSurface::nativeRect(horizontalFrame_ + origin);
    vertical_.attach(host, vertical, vertical, contentSize_.y, scrollPosition_.y);
    horizontal_.attach(host, horizontal, horizontal, contentSize_.x, scrollPosition_.x);
    publishAccessibleRows();
}

void ProjectTree::publishAccessibleRows() {
    using Outline = desktop::AppKitProjectTreeRows;
    const auto window = dropArea() + scrollPosition_;
    const auto begin = std::lower_bound(openRows_.begin(), openRows_.end(), window.getY(),
        [](const auto& row, int y) { return row.top + row.item->getItemHeight() < y; });
    const auto end = std::upper_bound(openRows_.begin(), openRows_.end(), window.getBottom(),
        [](int y, const auto& row) { return y < row.top; });
    const auto first = begin - std::min<std::ptrdiff_t>(2, begin - openRows_.begin());
    const auto last = end + std::min<std::ptrdiff_t>(2, openRows_.end() - end);
    std::vector<Outline::Row> rows;
    rows.reserve(static_cast<std::size_t>(last - first));
    for (auto it = first; it != last; ++it) {
        auto& item = *it->item;
        const auto parent = std::find_if(first, it, [&](const auto& row) { return row.item == item.getParentItem(); });
        const int parentIndex = parent == it ? -1 : static_cast<int>(parent - openRows_.begin());
        const IntRect bounds{-window.getX() - pointerOrigin_.x,
            it->top - window.getY() - pointerOrigin_.y, contentSize_.x, item.getItemHeight()};
        rows.push_back({reinterpret_cast<Outline::RowId>(&item), static_cast<int>(it - openRows_.begin()),
            parentIndex, it->level - 1, ProjectTreeSurface::nativeRect(bounds), item.getAccessibilityName().toStdString(),
            item.getTooltip().toStdString(), item.isSelected(), item.mightContainSubItems(), item.isOpen()});
    }
    nativeRows_.setRows(std::move(rows), static_cast<int>(openRows_.size()));
}

ProjectItem* ProjectTree::itemForRow(desktop::AppKitProjectTreeRows::RowId id) const {
    const auto item = std::ranges::find_if(openRows_, [id](const auto& row) {
        return reinterpret_cast<desktop::AppKitProjectTreeRows::RowId>(row.item) == id;
    });
    return item == openRows_.end() ? nullptr : item->item;
}

void ProjectTree::scrollToKeepItemVisible(const ProjectTreeItem* item) {
    if (!item || item->getOwnerView() != this) return;
    if (layoutDirty_) layoutRows();
    for (auto* parent = item->getParentItem(); parent; parent = parent->getParentItem())
        if (!parent->isOpen()) item = parent;
    const auto bounds = rowBounds(*static_cast<const ProjectItem*>(item), false);
    if (bounds.getHeight() == 0) return;
    const auto position = scrollPosition_;
    const int top = bounds.getY() < position.y ? bounds.getY()
        : std::max(position.y, bounds.getBottom() - dropArea().getHeight());
    if (top != position.y) setViewPosition({position.x, top});
}

void ProjectTree::revealHorizontally(const ProjectItem& item) {
    const auto row = rowBounds(item, false);
    if (row.isEmpty()) return;
    const auto left = std::max(0, row.getRight() - viewportFrame_.getWidth());
    const auto right = std::max(left, row.getX() - indent_);
    const auto x = std::clamp(scrollPosition_.x, left, right);
    setViewPosition({x, scrollPosition_.y});
}

bool ProjectTree::isVisibleRow(const ProjectItem& item) {
    return rowBounds(item, false).getHeight() > 0;
}

void ProjectTree::moveSelection(int delta) {
    if (layoutDirty_) layoutRows();
    if (openRows_.empty()) return;
    const auto* selection = selected_;
    for (auto* parent = selection ? selection->getParentItem() : nullptr; parent; parent = parent->getParentItem())
        if (!parent->isOpen()) selection = parent;
    const auto match = std::ranges::find_if(openRows_, [&](const auto& row) { return row.item == selection; });
    const int current = match == openRows_.end() ? 0 : static_cast<int>(match - openRows_.begin());
    const int end = static_cast<int>(openRows_.size()) - 1;
    const int step = delta < 0 ? -1 : 1;
    for (int index = std::clamp(current + delta, 0, end); juce::isPositiveAndBelow(index, end + 1); index += step) {
        auto& item = *openRows_[static_cast<std::size_t>(index)].item;
        if (!item.canBeSelected()) continue;
        const Reference safe(this);
        auto* root = root_;
        item.setSelected(true, true);
        if (safe && root == root_) scrollToKeepItemVisible(&item);
        return;
    }
}

void ProjectTree::pageSelection(int direction) {
    if (!selected_) return;
    const auto origin = subtreeBounds(*static_cast<ProjectItem*>(selected_));
    const int target = origin.getY() + scrollPosition_.y + direction * (getHeight() - origin.getHeight());
    for (;;) {
        const auto* previous = selected_;
        moveSelection(direction);
        if (!selected_ || selected_ == previous) return;
        const int top = rowBounds(*static_cast<ProjectItem*>(selected_), false).getY();
        if (direction < 0 ? top <= target : top >= target) return;
    }
}

bool ProjectTree::startRowDrag(ProjectItem& item, const juce::var& description, IntPoint screen) {
    if (!usesNativeRows() || description.isVoid()) return false;
    if (rowDrag_.active()) return true;

    const auto bounds = rowBounds(item, false).getIntersection({0, 0, contentSize_.x, contentSize_.y});
    if (bounds.isEmpty()) return false;
    const desktop::sequence::Rect face{0, 0, static_cast<float>(bounds.getWidth()), static_cast<float>(bounds.getHeight())};
    auto row = item.nativeRow();

    const auto safe = Reference(this);
    const auto renderedBounds = [safe] {
        if (!safe || !safe->presentationVisible()) return desktop::sequence::Rect{};
        return safe->treeAreaOnScreen(safe->getLocalBounds()).toFloat();
    };
    desktop::ProjectTreeRowDrag::Presentation presentation{
        presentationHost(),
        renderedBounds,
        [safe, renderedBounds](auto screenPoint, const auto& payload) -> desktop::ProjectTreeDropHit {
            if (!safe) return {};
            const auto box = renderedBounds();
            if (screenPoint.x >= box.x && screenPoint.x < box.right()
                && screenPoint.y >= box.y && screenPoint.y < box.bottom()
                && desktop::NativeAppKitWindow::screenPointHitsView(safe->presentationHost(), screenPoint))
                return {safe.get(), {screenPoint.x - box.x, screenPoint.y - box.y}};
            return safe->editorDropAt ? safe->editorDropAt(screenPoint, payload) : desktop::ProjectTreeDropHit{};
        }};
    const auto rowBounds = treeAreaOnScreen(bounds - scrollPosition_).toFloat();
    return rowDrag_.start(std::move(presentation), description,
        {static_cast<float>(screen.x), static_cast<float>(screen.y)},
        rowBounds,
        [row = std::move(row), face](auto& painter) {
            painter.withOpacity(face, 0.6f, [&] { row.paint(painter, face); });
        });
}

template<class Visit>
void ProjectTree::visitOpenRows(Visit&& visit, bool includeHiddenRoot) const {
    auto* root = static_cast<ProjectItem*>(getRootItem());
    if (!root) return;
    const bool showRoot = isRootItemVisible();
    const int rootLevel = static_cast<int>(showRoot) - static_cast<int>(!areOpenCloseButtonsVisible());
    int y = showRoot ? 0 : -root->getItemHeight();
    const auto walk = [&](auto&& next, ProjectItem& item, int level, bool visible) -> bool {
        if (visible && !visit(item, level, y)) return false;
        y += item.getItemHeight();
        if (item.isOpen()) {
            for (int child = 0; child < item.getNumSubItems(); ++child) {
                auto& row = *static_cast<ProjectItem*>(item.getSubItem(child));
                if (!next(next, row, level + 1, true)) return false;
            }
        }
        return true;
    };
    walk(walk, *root, rootLevel, showRoot || includeHiddenRoot);
}

IntRect ProjectTree::rowRectangle(const ProjectItem& row, int level, int top) {
    const int x = level * getIndentSize();
    const int requested = row.getItemWidth();
    const int width = std::max(0, requested < 0 ? dropArea().getWidth() - x : requested);
    return {x, top, width, row.getItemHeight()};
}

IntRect ProjectTree::rowBounds(const ProjectItem& target, bool viewportCoordinates) {
    IntRect bounds;
    visitOpenRows([&](const ProjectItem& item, int level, int top) {
        if (&item != &target) return true;
        bounds = rowRectangle(item, level, top);
        if (viewportCoordinates) bounds = bounds - scrollPosition_;
        return false;
    });
    return bounds;
}

IntRect ProjectTree::subtreeBounds(const ProjectItem& target) {
    IntRect bounds;
    std::optional<int> targetLevel;
    visitOpenRows([&](const ProjectItem& item, int level, int top) {
        if (!targetLevel) {
            if (&item == &target) {
                bounds = rowRectangle(item, level, top);
                targetLevel = level;
            }
            return true;
        }
        if (level <= *targetLevel) return false;
        bounds.setHeight(top + item.getItemHeight() - bounds.getY());
        return true;
    }, true);
    return bounds - scrollPosition_;
}

void ProjectTree::paintRows(desktop::sequence::Painter& painter) {
    const auto nativeRect = ProjectTreeSurface::nativeRect;
    const auto viewport = nativeRect(viewportFrame_);
    painter.fill(viewport, 0xffffffff);
    const auto offset = scrollPosition_;
    visitOpenRows([&](const ProjectItem& item, int level, int top) {
        const auto y = static_cast<float>(top - offset.y);
        if (y >= viewport.bottom()) return false;
        const auto acrossRow = desktop::sequence::Rect{viewport.x, y, viewport.width, static_cast<float>(item.getItemHeight())}
            .intersect(viewport);
        if (acrossRow.intersect(painter.dirty()).empty()) return true;
        const auto bounds = nativeRect(rowRectangle(item, level, top) - offset);
        painter.clip(acrossRow, [&] {
            painter.clip(bounds, [&] { item.nativeRow().paint(painter, bounds); });
            item.paintNativeBranch(painter, bounds, level);
        });
        return true;
    });

    if (!insertionLine_.isEmpty()) {
        const auto line = nativeRect(insertionLine_);
        const auto group = nativeRect(insertionGroup_.reduced(1));
        constexpr auto ink = 0x80ff0000;
        painter.clip(viewport, [&] {
            painter.roundedOutline({line.x + 2, line.y + 2, 8, 8}, 4, 2, ink);
            const desktop::sequence::Point bar[]{{line.x + 10, line.y + 6}, {line.right(), line.y + 6}};
            if (line.width > 10) painter.stroke(bar, 2, ink);
            painter.roundedOutline(group, 3, 2, ink);
        });
    }

    if (!dropHighlight.isEmpty()) {
        constexpr auto ink = 0xff2367b5;
        const auto bounds = dropHighlight;
        painter.outline(nativeRect(bounds), ink);
        if (copyDrop) {
            auto inner = bounds.reduced(2, 1);
            const auto badge = nativeRect(inner.removeFromRight(14));
            painter.fill(badge, ink);
            painter.text(badge, "+", desktop::sequence::Font::caption, 12, 0xffffffff,
                desktop::sequence::TextAlignment::centre);
        }
    }
    if (!verticalFrame_.isEmpty() && !horizontalFrame_.isEmpty()) {
        const IntRect corner{verticalFrame_.getX(), horizontalFrame_.getY(),
                                          verticalFrame_.getWidth(), horizontalFrame_.getHeight()};
        painter.fill(nativeRect(corner), 0xffc0c0c0);
    }
}

void ProjectTree::paintDockPreview(desktop::sequence::Painter& painter) {
    paintRows(painter);
    vertical_.paintPreview(painter, ProjectTreeSurface::nativeRect(verticalFrame_));
    horizontal_.paintPreview(painter, ProjectTreeSurface::nativeRect(horizontalFrame_));
}

bool ProjectTree::handleTreeKey(desktop::AppKitProjectTreeRows::Key key) {
    using Key = desktop::AppKitProjectTreeRows::Key;
    if (!root_ && key != Key::help) return false;
    auto* item = static_cast<ProjectItem*>(selected_);
    switch (key) {
        case Key::help:
            return requestContextHelp && requestContextHelp();
        case Key::rename:
            if (item && item->rename && isVisibleRow(*item)) {
                const auto rename = item->rename;
                rename();
                return true;
            }
            return false;
        case Key::erase:
            if (item && item->deleteReference && isVisibleRow(*item)) {
                const auto remove = item->deleteReference;
                remove();
                return true;
            }
            return false;
        case Key::enter:
            if (!item) return false;
            if (!isVisibleRow(*item) || item->openEditor(true)) return true;
            if (!item->mightContainSubItems()) return false;
            item->setOpen(!item->isOpen());
            return true;
        case Key::menu:
            return item && item->showContextMenuForRow();
        case Key::up:
        case Key::down:
            moveSelection(key == Key::up ? -1 : 1);
            return true;
        case Key::home:
        case Key::end:
            moveSelection(key == Key::home ? -0x3fffffff : 0x3fffffff);
            return true;
        case Key::pageUp:
        case Key::pageDown:
            pageSelection(key == Key::pageUp ? -1 : 1);
            return true;
        case Key::left:
            if (item) {
                if (item->isOpen()) item->setOpen(false);
                else if (auto* parent = item->getParentItem(); parent && (parent != root_ || rootVisible_))
                    parent->setSelected(true, true);
            }
            return true;
        case Key::right:
            if (item) {
                if (item->isOpen() || !item->mightContainSubItems()) moveSelection(1);
                else item->setOpen(true);
            }
            return true;
    }
    return false;
}


void ProjectTree::beginRename(IntRect row,juce::String name,
                              std::function<void(const juce::String&)> commit) {
    cancelRename();
    row.setWidth(getWidth()-row.getX()-3);
    row=row.getIntersection(getLocalBounds());
    if(row.isEmpty())return;
    renameFileOrDocument_=std::move(commit);
    if (beginNativeRename(row, name)) return;
    juce::MessageManager::callAsync([safe = Reference(this), generation = renameGeneration_,
                                      row, name = std::move(name)] {
        if (!safe || safe->renameGeneration_ != generation) return;
        if (safe->presentationVisible() && safe->beginNativeRename(row.getIntersection(safe->getLocalBounds()), name)) return;
        safe->cancelRename();
    });
}

bool ProjectTree::beginNativeRename(IntRect row, const juce::String& name) {
    if (!presentationVisible() || row.isEmpty()) return false;
    auto* host = presentationHost();
    const auto frame = row + presentationFrame().getPosition();
    const auto finish = [safe = Reference(this), generation = renameGeneration_](
            std::optional<std::string> value, bool restoreFocus) {
        juce::MessageManager::callAsync([safe, generation, value = std::move(value), restoreFocus] {
            if (!safe || !safe->nativeRename_ || safe->renameGeneration_ != generation) return;
            auto commit = std::move(safe->renameFileOrDocument_);
            safe->cancelRename();
            if (restoreFocus && safe->presentationVisible()) safe->focusTree();
            if (value && commit) commit(juce::String(*value).trim());
        });
    };
    auto next = std::make_unique<desktop::ClassicTextInput>("Rename", name.toStdString(),
        desktop::ClassicTextInput::Actions{[finish](std::string value) { finish(std::move(value), true); },
                                          [finish](bool restoreFocus) { finish(std::nullopt, restoreFocus); }});
    if (!next->attachAndFocus(host, ProjectTreeSurface::nativeRect(frame)))
        return false;
    nativeRename_ = std::move(next);
    juce::Logger::writeToLog("Project Tree rename: AppKit text field");
    return true;
}

void ProjectTree::cancelRename() {
    ++renameGeneration_;
    nativeRename_.reset();
    renameFileOrDocument_={};
}

IntRect ProjectTree::dropArea() const {
    return {0, 0, std::min(contentSize_.x, viewportFrame_.getWidth()),
                  std::min(contentSize_.y, viewportFrame_.getHeight())};
}

ProjectItem* ProjectTree::rowAtY(int treeY) {
    const int y = treeY + scrollPosition_.y;
    ProjectItem* found = nullptr;
    visitOpenRows([&](ProjectItem& item, int, int top) {
        if (y < top) return false;
        if (y >= top + item.getItemHeight()) return true;
        found = &item;
        return false;
    });
    return found;
}

ProjectTree::Insertion ProjectTree::insertionAt(const SourceDetails& details) {
    const auto cursor = treeDropPosition(details);
    auto* row = rowAtY(cursor.y);
    if (!row) {
        auto* root = static_cast<ProjectItem*>(getRootItem());
        return root ? Insertion{root, subtreeBounds(*root).getBottomLeft() + IntPoint{getIndentSize(), 0}}
                    : Insertion{};
    }

    auto bounds = subtreeBounds(*row);
    if (row->getNumSubItems() == 0 || !row->isOpen()) {
        const auto groupCentre = bounds.reduced(0, bounds.getHeight() / 4);
        if (cursor.y > groupCentre.getY() && cursor.y < groupCentre.getBottom()
            && row->isInterestedInDragSource(details))
            return {row, bounds.getBottomLeft() + IntPoint{getIndentSize(), 0}};
    }

    auto y = bounds.getY();
    if (cursor.y > bounds.getCentreY()) {
        y += row->getItemHeight();
        // Dragging below the last child at a shallower indent puts the line beside its ancestor.
        while (row->isLastOfSiblings() && cursor.x <= bounds.getX()) {
            auto* parent = static_cast<ProjectItem*>(row->getParentItem());
            if (!parent || !parent->getParentItem()) break;
            row = parent;
            bounds = subtreeBounds(*row);
        }
    }
    return {static_cast<ProjectItem*>(row->getParentItem()), {bounds.getX(), y}};
}

void ProjectTree::showInsertion(Insertion insertion) {
    IntRect line, group;
    if (insertion.target) {
        const auto left = insertion.point.x - 6;
        line = {left, insertion.point.y - 6, dropArea().getWidth() - left, 12};
        group = subtreeBounds(*insertion.target).withHeight(insertion.target->getItemHeight());
    }
    if (line == insertionLine_ && group == insertionGroup_) return;
    const auto dirty = insertionLine_.getUnion(insertionGroup_).getUnion(line).getUnion(group);
    insertionLine_ = line;
    insertionGroup_ = group;
    if (usesNativeRows() && !dirty.isEmpty()) rows_.redraw(dirty);
}

void ProjectTree::itemDragMove(const SourceDetails& details) {
    const auto position = treeDropPosition(details);
    scrollNearEdge(position);
    const auto candidate = insertionAt(details);
    showInsertion(candidate.target && candidate.target->isInterestedInDragSource(details) ? candidate : Insertion{});
    const auto previous=dropHighlight;
    dropHighlight={};
    copyDrop=desktop::optionKeyIsDown();
    const auto area=dropArea();
    if(const auto* row=area.contains(position)?rowAtY(position.y):nullptr;
       row&&row->projectFolder&&canTransfer&&canTransfer(details.description,*row->projectFolder,copyDrop)){
        const auto bounds = subtreeBounds(*row);
        dropHighlight=bounds.withRight(area.getRight()).getIntersection(area).reduced(1,0);
    }
    if (!previous.isEmpty() || !dropHighlight.isEmpty()) {
        const auto dirty = previous.getUnion(dropHighlight);
        if (usesNativeRows()) rows_.redraw(dirty);
    }
}
void ProjectTree::itemDragExit(const SourceDetails& details) {
    const auto dirty = std::exchange(dropHighlight, {});
    juce::ignoreUnused(details);
    showInsertion({});
    if (usesNativeRows() && !dirty.isEmpty()) rows_.redraw(dirty);
}
void ProjectTree::itemDropped(const SourceDetails& details) {
    itemDragExit(details);
    const auto copy=desktop::optionKeyIsDown();
    const auto position = treeDropPosition(details);
    if(const auto* row=dropArea().contains(position)?rowAtY(position.y):nullptr;
       row&&row->projectFolder&&canTransfer&&transfer&&canTransfer(details.description,*row->projectFolder,copy)){
        transfer(details.description,*row->projectFolder,copy);
        return;
    }
    auto* target = insertionAt(details).target;
    if (!target) target = static_cast<ProjectItem*>(getRootItem());
    if (target && target->isInterestedInDragSource(details)) target->itemDropped(details, 0);
}

juce::String documentFileName(const ProducerDocument& document) {
    return juce::String(documentDesignFileName(document));
}
juce::String segmentChoiceName(const ProducerDocument& document) {
    return documentFileName(document)+": "+juce::String(document.name());
}

enum class CloseChoice {cancel,save,discard};
using desktop::DocumentCloseChoice;
enum class ProjectAction {save,replace,close,quit};



const desktop::TextEntryContent::Layout newProjectName{
    "New Project", "Create a Project to own its documents.", "Name:", "Create", 61,
    "New Project display unavailable", "PRODUCER_PROJECT_NAME_SURFACE_FAILURE"};
const desktop::TextEntryContent::Layout newBookmarkName{
    "Add Bookmark", {}, "Name", "Add", 48, "Add Bookmark display unavailable",
    "PRODUCER_BOOKMARK_NAME_SURFACE_FAILURE"};
const desktop::TextEntryContent::Layout renameMotifName{
    "Rename Motif", {}, "Name", "OK", 43, "Rename Motif display unavailable",
    "PRODUCER_MOTIF_NAME_SURFACE_FAILURE"};
const desktop::TextEntryContent::Layout renameTreeItemName{
    "Rename", "Enter a name for the selected item.", "Name:", "OK", 43,
    "Rename display unavailable", "PRODUCER_TREE_RENAME_SURFACE_FAILURE", true};
constexpr auto composeChordsTitle = "Compose Chords";

struct ProjectChoiceForm {
    const char* title;
    const char* description;
    const char* fieldLabel;
    const char* acceptLabel;
    int acceptWidth;
    const char* failureStatus;
    const char* failureVariable;
    bool labelColon = false;
    int width = 350;
};



struct ApplicationWarningLayout {
    int width, height;
    IntRect messageBounds;
    IntPoint warningOrigin;
    std::uint32_t background = 0xfffafafa;
};



IntRect windowGeometryFromState(const juce::String& geometry) {
    const auto state = geometry.trimStart();
    juce::StringArray parts;
    parts.addTokens(state.startsWithIgnoreCase("fs ") ? state.substring(3).trimStart() : state, ",; \t\r\n", "");
    return {parts[0].getIntValue(), parts[1].getIntValue(), parts[2].getIntValue(), parts[3].getIntValue()};
}

desktop::sequence::Rect nativeWindowBounds(IntRect bounds) {
    return bounds.toFloat();
}

IntRect windowBounds(desktop::sequence::Rect bounds) {
    return roundedBounds(bounds);
}

juce::String savedWindowGeometry(const desktop::NativeAppKitWindow& window) {
    const auto bounds = windowBounds(window.normalContentBounds());
    juce::String geometry = window.isFullScreen() ? "fs " : "";
    geometry << bounds.x << ' ' << bounds.y << ' ' << bounds.width << ' ' << bounds.height;
    return geometry;
}

bool restoreNativeWindowGeometry(desktop::NativeAppKitWindow& window, const juce::String& geometry) {
    auto bounds = windowGeometryFromState(geometry);
    if (bounds.isEmpty()) return false;

    const auto area = desktop::NativeAppKitWindow::visibleScreenBoundsFor(nativeWindowBounds(bounds));
    const auto screen = containedIntegerBounds(area);
    if (!screen.isEmpty()) {
        const auto visible = screen.getIntersection(bounds);
        if (visible.getWidth() < 32 || visible.getHeight() < 32)
            bounds = bounds.withSize(std::min(bounds.getWidth(), screen.getWidth()),
                                     std::min(bounds.getHeight(), screen.getHeight())).constrainedWithin(screen);
    }
    window.setContentBounds(nativeWindowBounds(bounds));
    return true;
}

constexpr std::uint32_t propertiesWindowInk = 0xffc7c7c7;

class PropertiesWindow final {
public:
    enum class Layout { normal,pchannel,dlsRegion,dlsWave,standaloneWave,motif,patternTrack,patternCurve,patternSwitch,patternNote,chord,chordConnection,chordMap,styleTrack,styleReference,signpostGroup,signpostTrack,segmentLoop,groove,marker,markerTrack,lyric,parameterTrack,parameterCurve,embeddedAudioPath,segmentTrigger,segmentTriggerTrack,scriptRoutine,scriptTrack };
    PropertiesWindow(void* ownerView, IntRect area)
        : ownerView_(ownerView), window_(desktop::NativeAppKitWindow::Options{
            .bounds={static_cast<float>(area.getRight()-438),static_cast<float>(area.getY()+130),410,382},
            .minimum={320,200},.maximum={780,900},.style=desktop::NativeAppKitWindow::Style::standard,
            .auxiliary=true,.resizable=true,.shadow=true,
            .backdrop=desktop::NativeAppKitWindow::Backdrop{propertiesWindowInk,
                "PRODUCER_PROPERTIES_WINDOW_SURFACE_FAILURE", "Properties window background"},
            .managedParentView=ownerView},
            [this]{closeButtonPressed();},[this]{notifyGeometryChanged();},{}) {
        setName(TRANS("Properties"));
        juce::Logger::writeToLog("Properties window: AppKit");
    }
    ~PropertiesWindow() {
        geometryChanged={};
        detachNativeContent();
    }
    void* contentView() const { return window_.contentView(); }
    void setName(const juce::String& title) { window_.setTitle(title.toRawUTF8()); }
    bool isVisible() const { return window_.isVisible(); }
    bool isActiveWindow() const {
        const auto status=desktop::NativeAppKitWindow::status(contentView());
        return status && status->key;
    }
    bool snapshot(const juce::File& file) const {
        return file.getParentDirectory().createDirectory()
            && desktop::NativeAppKitWindow::snapshot(contentView(),file.getFullPathName().toRawUTF8());
    }
    bool hasEmbeddedPeer() const { return false; }
    bool shows(const desktop::AppKitPropertiesContent& pane) const { return nativeContent_ == &pane; }
    void installNativeEmptyKeys(std::function<bool(desktop::AppKitPropertiesContent::Key)> key) { empty_.commandKey=std::move(key); }
    void closeButtonPressed() {if(closeRequested)closeRequested();}
    void display(desktop::AppKitPropertiesContent& pane) {
        if (nativeContent_ == &pane) return;
        const bool regainFocus = isActiveWindow();
        detachNativeContent();
        nativeContent_=&pane;
        nativeResponder_=pane.attach(contentView());
        if(regainFocus)activate();
    }
    void displayEmpty() { display(empty_); }
    void setShown(bool shown) {
        window_.setShown(shown);
        if(shown){
            window_.attachToOwner(ownerView_);
            activate();
        }
    }
    void activate() {
        window_.activate(nativeResponder_);
        if(nativeContent_)nativeContent_->didActivate();
    }
    IntRect screenContentBounds() const {
        return windowBounds(window_.contentBounds());
    }
    juce::String geometryState() {
        return savedWindowGeometry(window_);
    }
    void placeFor(IntRect ownerArea,Layout kind,const juce::String& geometry,bool keepPosition=false) {
        const juce::ScopedValueSetter guard(placing,true);
        const auto previousPosition=screenContentBounds().getPosition();
        const auto compact=kind!=Layout::normal;
        const auto height=kind==Layout::scriptRoutine?220:
            kind==Layout::scriptTrack||kind==Layout::segmentTriggerTrack?184:
            kind==Layout::lyric?200:
            kind==Layout::signpostTrack||kind==Layout::markerTrack?192:
            kind==Layout::groove?228:
            kind==Layout::parameterCurve?208:
            kind==Layout::standaloneWave?234:kind==Layout::pchannel?187:
            kind==Layout::motif||kind==Layout::patternTrack||kind==Layout::patternCurve||
                kind==Layout::patternSwitch||kind==Layout::chord||kind==Layout::chordConnection||kind==Layout::chordMap||
                kind==Layout::styleTrack||kind==Layout::styleReference||kind==Layout::signpostGroup||kind==Layout::segmentLoop||
                kind==Layout::groove||kind==Layout::marker||kind==Layout::lyric||
                kind==Layout::parameterTrack||kind==Layout::embeddedAudioPath||
                kind==Layout::segmentTrigger?172:200;
        const auto minimumWidth=compact?391:320;
        window_.setContentLimits({static_cast<float>(minimumWidth),static_cast<float>(height)},{780,900});
        if(keepPosition){
            // Read the remembered size without moving the visible window to the old position.
            const auto saved=windowGeometryFromState(geometry);
            const auto size=saved.isEmpty()?IntRect(compact?391:410,compact?height:382):saved;
            setScreenContentBounds(size.withPosition(previousPosition));
            return;
        }
        if(geometry.isNotEmpty()&&restoreGeometry(geometry)){
            setScreenContentBounds(screenContentBounds());
            return;
        }
        if(kind==Layout::standaloneWave)
            setScreenContentBounds({ownerArea.getRight()-411,ownerArea.getBottom()-268,391,height});
        else if(kind==Layout::dlsRegion||kind==Layout::dlsWave)
            setScreenContentBounds({ownerArea.getRight()-411,ownerArea.getBottom()-245,391,204});
        else if(kind==Layout::pchannel||kind==Layout::motif||kind==Layout::patternTrack||
                kind==Layout::groove||kind==Layout::marker||kind==Layout::lyric||kind==Layout::parameterTrack)
            setScreenContentBounds({ownerArea.getRight()-410,ownerArea.getY()+130,391,height});
        else if(kind==Layout::styleReference||kind==Layout::segmentTrigger||kind==Layout::segmentTriggerTrack||
                kind==Layout::scriptRoutine||kind==Layout::scriptTrack)
            setScreenContentBounds({ownerArea.getX()+ownerArea.getWidth()*44/100,
                                  ownerArea.getY()+ownerArea.getHeight()*46/100,391,height});
        else if(kind==Layout::parameterCurve||kind==Layout::embeddedAudioPath)
            setScreenContentBounds({ownerArea.getX()+ownerArea.getWidth()*44/100,
                                  ownerArea.getY()+ownerArea.getHeight()*44/100,391,height});
        else if(kind==Layout::chord||kind==Layout::chordConnection||kind==Layout::chordMap||kind==Layout::patternCurve||kind==Layout::patternSwitch||
                kind==Layout::patternNote||kind==Layout::styleTrack||kind==Layout::signpostGroup||kind==Layout::signpostTrack||kind==Layout::segmentLoop)
            setScreenContentBounds({ownerArea.getX()+ownerArea.getWidth()*48/100,
                                  ownerArea.getY()+ownerArea.getHeight()*56/100,391,
                                  kind==Layout::patternNote?218:height});
        else setScreenContentBounds({ownerArea.getRight()-438,ownerArea.getY()+130,410,382});
    }
    std::function<void()> closeRequested,geometryChanged;
    Layout layout=Layout::normal;
private:
    void detachNativeContent() {
        if (auto* pane=std::exchange(nativeContent_,nullptr)) pane->detach();
        nativeResponder_=nullptr;
    }

    desktop::PropertiesPlaceholder empty_{TRANS("No properties available").toStdString(),
        {.textHeight=12.0f,.background=0xfff0f0f0,.top=24,.left=58}};
    desktop::AppKitPropertiesContent* nativeContent_=nullptr;
    void* nativeResponder_=nullptr;
    bool placing=false;
    void* const ownerView_;
    desktop::NativeAppKitWindow window_;
    void setScreenContentBounds(IntRect bounds) {
        window_.setContentBounds(nativeWindowBounds(bounds));
    }
    bool restoreGeometry(const juce::String& geometry) {
        return restoreNativeWindowGeometry(window_,geometry);
    }
    void notifyGeometryChanged() {
        if(!placing&&geometryChanged)geometryChanged();
    }
};
class WaveItemPropertiesWindow final {
public:
    explicit WaveItemPropertiesWindow(void* ownerView):ownerView_(ownerView) {
        empty_.close=[this]{if(closeRequested)closeRequested();};
    }
    ~WaveItemPropertiesWindow() {
        clearContentComponent();
        if(window_)window_->prepareToClose();
    }

    void clearContentComponent() {
        if(auto* item=std::exchange(item_,nullptr))item->detachProperties();
        if(auto* track=std::exchange(track_,nullptr))track->detach();
        if(std::exchange(showingEmpty_,false))empty_.detach();
        responder_=nullptr;
    }

    bool isVisible() const {return window_&&window_->isVisible();}
    bool hasEmbeddedPeer() const {return false;}
    bool showsNoProperties() const {return showingEmpty_;}
    void* contentView() const {return window_?window_->contentView():nullptr;}
    bool snapshot(const juce::File& file) const {
        return window_&&file.getParentDirectory().createDirectory()&&
            desktop::NativeAppKitWindow::snapshot(window_->contentView(),file.getFullPathName().toRawUTF8());
    }

    void display(WaveTrackProperties& track,const juce::String& title,IntRect ownerBounds,bool focus) {
        if(!ownerView_)return;
        clearContentComponent();
        place(title,ownerBounds,391,211);
        track_=&track;
        showForSelection(focus);
    }
    void display(WaveTrackEditor& item,const juce::String& title,IntRect ownerBounds,bool focus) {
        if(!ownerView_)return;
        clearContentComponent();
        const auto size = item.preferredEditorSize();
        place(title, ownerBounds, static_cast<int>(size.x), static_cast<int>(size.y));
        item_=&item;
        showForSelection(focus);
    }

    void showForSelection(bool focus) {
        if(!window_)return;
        focus=focus||!isVisible();
        if(!responder_){
            if(item_)responder_=item_->attachProperties(window_->contentView());
            else if(track_)responder_=track_->attach(window_->contentView());
            else if(showingEmpty_)responder_=empty_.attach(window_->contentView());
            window_->placeContentMoveCorner();
        }
        window_->setShown(true);
        window_->attachToOwner(ownerView_);
        if(focus)window_->activate(responder_);
    }

    void hide() {
        if(!window_)return;
        if(responder_){
            if(item_)item_->detachProperties();
            else if(track_)track_->detach();
            else if(showingEmpty_)empty_.detach();
        }
        responder_=nullptr;
        window_->setShown(false);
    }

    void showNoProperties() {
        if(showingEmpty_||!window_)return;
        const auto status=desktop::NativeAppKitWindow::status(window_->contentView());
        clearContentComponent();
        window_->setTitle("Properties");
        showingEmpty_=true;
        responder_=empty_.attach(window_->contentView());
        window_->placeContentMoveCorner();
        if(status&&status->key)window_->activate(responder_);
    }

    std::function<void()> closeRequested;

private:
    void place(const juce::String& title,IntRect ownerBounds,int width,int height) {
        const auto w=static_cast<float>(width),h=static_cast<float>(height);
        if(window_){
            auto bounds=window_->contentBounds();
            bounds.width=w;
            bounds.height=h;
            window_->setContentBounds(bounds);
        }else{
            const auto x=ownerBounds.getX()+ownerBounds.getWidth()*3/5-width/2;
            const auto y=ownerBounds.getCentreY()-26;
            window_=std::make_unique<desktop::NativeAppKitWindow>(desktop::NativeAppKitWindow::Options{
                .bounds={static_cast<float>(x),static_cast<float>(y),w,h},.minimum={1,1},.maximum={3200,2400},
                .style=desktop::NativeAppKitWindow::Style::standard,.auxiliary=true,.resizable=false,.shadow=true,
                .backdrop=desktop::NativeAppKitWindow::Backdrop{propertiesWindowInk,
                    "PRODUCER_WAVE_PROPERTIES_WINDOW_SURFACE_FAILURE","Wave Properties window background"}},
                [this]{if(closeRequested)closeRequested();},std::function<void()>{},std::function<void()>{});
            juce::Logger::writeToLog("Wave Properties window: AppKit");
        }
        window_->setTitle(title.toRawUTF8());
    }

    void* ownerView_;
    std::unique_ptr<desktop::NativeAppKitWindow> window_;
    desktop::PropertiesPlaceholder empty_{"No properties available",{.textHeight=11.0f,.background=0}};
    WaveTrackEditor* item_=nullptr;
    WaveTrackProperties* track_=nullptr;
    void* responder_=nullptr;
    bool showingEmpty_=false;
};

using TransportOptionsToolbar = desktop::NativeTransportOptionsControls;




constexpr auto midiCaptureFileTypeLabel = "File type: MIDI Files (*.mid, *.midi)";




enum Command { newFile=100,openFile,saveFile,saveAs,undo,redo,play,fromStart,stop,showPropertySheet,treeToggle,zoomIn,zoomOut,closeDocument,quit,about,
    newProject,openProject,saveProject,closeProject,cascade,tile,closeAll,stopBeat,stopMeasure,panic,importMidiFile,exportMidiFile,midiOptions,recordMidi,exportAudioFile,
    playSecondary,stopSecondary,transition,composeSegmentChords,showStylePlayer,assignAudioPath,defaultAudioPath,
    standardToolbar,bookmarksToolbar,statusBar,transportControls,transportOptions,outputStatus,secondaryToolbar,
    synthStatus,exportToolbar,dlsConditions,tileVertically,minimiseChild,resizeChild,stopBoundary,showScriptMessages,helpContents,insertProjectFiles,runtimeSaveAs,importWaveFile,workspaceToolbar,sequenceToolbar,showPluginInstruments,
    closeChild,nextChild,openSettings,helpContext,toggleMainFullScreen,toggleDefaultSynthesizerEditor,toggleHalionMixer };
constexpr int firstSecondaryShortcut=250;
bool isSecondaryShortcut(int id) {
    return id>=firstSecondaryShortcut&&id<firstSecondaryShortcut+desktop::SecondaryToolbar::shortcutRows;
}
struct ViewCommand {
    Command id;
    const char* label;
    const char* preference;
    bool initiallyVisible = false;
};
constexpr ViewCommand viewCommands[]{
    {treeToggle, "Project Tree", "tree", true},
    {standardToolbar, "Standard Toolbar", "standard", true},
    {workspaceToolbar, "Workspace Toolbar", "workspace", true},
    {sequenceToolbar, "Sequence Toolbar", "sequence", true},
    {bookmarksToolbar, "Bookmarks", "bookmarks"},
    {statusBar, "Status Bar", "status", true},
    {transportControls, "Transport Controls", "transport", true},
    {transportOptions, "Transport Options", "transport-options"},
    {outputStatus, "Output Status", "output-status"},
    {secondaryToolbar, "Secondary Segment Toolbar", "secondary"},
    {synthStatus, "Synth Status", "synth"},
    {exportToolbar, "Wave/MIDI Export Toolbar", "export"},
    {dlsConditions, "DLS Conditions (Audition)", "dls-conditions"},
    {showPropertySheet, "Properties", "properties"}
};
const ViewCommand* findViewCommand(int id) {
    const auto item = std::find_if(std::begin(viewCommands), std::end(viewCommands), [id](const auto& view){ return view.id == id; });
    return item != std::end(viewCommands) ? item : nullptr;
}
std::unique_ptr<juce::PropertiesFile> openViewSettings(const juce::File& overrideFile) {
    juce::PropertiesFile::Options options;
    options.applicationName = "View";
    options.filenameSuffix = "settings";
    options.folderName = "DirectMusic Producer";
    options.osxLibrarySubFolder = "Application Support";
    return overrideFile == juce::File{} ? std::make_unique<juce::PropertiesFile>(options)
                                       : std::make_unique<juce::PropertiesFile>(overrideFile, options);
}
constexpr std::array launchBoundaries{engine::LaunchBoundary::immediate,engine::LaunchBoundary::beat,
                                     engine::LaunchBoundary::measure,engine::LaunchBoundary::end,engine::LaunchBoundary::playMarker,
                                     engine::LaunchBoundary::grid};
constexpr int primaryQueueChoice=8;
const juce::StringArray launchChoices{"Now","Next Beat","Next Bar","Segment End","Next Play Marker","Next Grid","Default","Append to Primary Queue"};
const juce::StringArray invalidationChoices{"Use Destination's Default","Don't Cut Off","Don't Cut Off Secondary Segs","Cut Off (Regenerate Secondary Segs)"};
constexpr std::array auditionBoundaries{engine::LaunchBoundary::immediate,engine::LaunchBoundary::beat,
    engine::LaunchBoundary::measure,engine::LaunchBoundary::grid};

std::pair<engine::LaunchBoundary,std::optional<engine::LaunchAlignment>> segmentLaunchChoice(
        std::size_t choice,const dm::SegmentView& source,const dm::SegmentView& destination){
    if(choice<launchBoundaries.size())return {launchBoundaries[choice],{}};
    if(choice+1==primaryQueueChoice)return {engine::LaunchBoundary::queue,{}};
    if(const auto alignment=desktop::segmentLaunchAlignment(destination.resolution))return {engine::LaunchBoundary::immediate,alignment};
    const auto fallback=desktop::segmentLaunchBoundary(destination.resolution);
    if((destination.resolution&dm::triggerMarker)&&!dm::markerTimes(source,dm::MarkerKind::play).empty())
        return {engine::LaunchBoundary::playMarker,{}};
    return {fallback,{}};
}

producer::music::Tick segmentStart(const dm::SegmentView& segment) {
    return segment.clockLoop?producer::music::TempoMap(segment.tempos).ticks(segment.referenceStart/10000000.0):segment.playbackMusicStart();
}

std::optional<producer::music::Tick> markerEntry(const dm::SegmentView& segment) {
    const auto starts=dm::markerTimes(segment,dm::MarkerKind::enter);
    const auto at=std::lower_bound(starts.begin(),starts.end(),segmentStart(segment));
    return at==starts.end()?std::nullopt:std::optional(*at);
}
struct SecondaryLaunchChoice {
    engine::LaunchBoundary boundary=engine::LaunchBoundary::immediate;
    std::optional<engine::LaunchAlignment> alignment;
    engine::StopMode stop=engine::StopMode::immediate;
};
SecondaryLaunchChoice secondaryLaunchChoice(desktop::SecondaryAuditionOptions options,std::uint32_t resolution,
        bool hasPrimary,bool hasMarker){
    using Boundary=desktop::SecondaryAuditionOptions::Boundary;
    using Launch=engine::LaunchBoundary;
    const auto saved=options.boundary==Boundary::saved;
    auto alignment=saved?desktop::segmentLaunchAlignment(resolution):std::nullopt;
    auto boundary=Launch::immediate;
    switch(options.boundary){
        case Boundary::saved:boundary=alignment?Launch::immediate:desktop::segmentLaunchBoundary(resolution);break;
        case Boundary::immediate:break;
        case Boundary::grid:boundary=Launch::grid;break;
        case Boundary::beat:boundary=Launch::beat;break;
        case Boundary::barline:boundary=Launch::measure;break;
        case Boundary::end:boundary=Launch::end;break;
        case Boundary::alignBeat:alignment=engine::LaunchAlignment{Launch::beat,options.validStart};break;
        case Boundary::alignBarline:alignment=engine::LaunchAlignment{Launch::measure,options.validStart};break;
        case Boundary::alignEnd:alignment=engine::LaunchAlignment{Launch::end,options.validStart};break;
        case Boundary::queue:boundary=Launch::queue;break;
    }
    if(boundary==Launch::queue)
        throw std::runtime_error("End of Segment Queue needs a preceding Secondary playback instance. Choose another boundary in Audition Options.");
    auto stop=engine::StopMode::immediate;
    switch(alignment?alignment->anchor:boundary){
        case Launch::grid:stop=engine::StopMode::grid;break;
        case Launch::beat:stop=engine::StopMode::beat;break;
        case Launch::measure:stop=engine::StopMode::measure;break;
        case Launch::end:stop=engine::StopMode::end;break;
        default:break;
    }
    if(!hasPrimary)return {Launch::immediate,{},stop};
    const bool markerRequested=saved?(options.marker||(resolution&dm::triggerMarker)):(options.marker&&!alignment);
    if(hasMarker&&markerRequested){
        if(alignment)alignment->playMarker=true;
        else boundary=Launch::playMarker;
    }
    return {boundary,alignment,stop};
}

class DockableToolbar final {
public:
    static constexpr int rowHeight=30, minimumVisibleWidth=14, leftInset=6, rightInset=5;
    using Content=std::function<void(void*,desktop::sequence::Rect,desktop::sequence::Rect)>;
    explicit DockableToolbar(const char* name, bool=false) : name_(name), frame_({
        .drag=[this](auto screen,auto grip){if(onDrag)onDrag(point(screen),point(grip));},
        .drop=[this](auto screen,auto grip){if(onDrop)onDrop(point(screen),point(grip));},
        .ended=[this]{if(onDragEnded)onDragEnded();}
    }) {}
    ~DockableToolbar() = default;

    std::function<void(IntPoint screen,IntPoint grip)> onDrop, onDrag;
    std::function<void()> onDragEnded;
    const juce::String& getName() const { return name_; }
    int naturalWidth() const { return width_; }
    bool isGrabbed() const { return frame_.dragging(); }
    bool isShowing() const { return frame_.displayed(); }
    bool isVisible() const { return visible_; }
    IntRect getBounds() const { return bounds_; }
    IntPoint getPosition() const { return bounds_.getPosition(); }
    void setContentWidth(int width) { width_=width+leftInset+rightInset; }
    int heightForWidth(int width) const {
        return heightForWidth_?heightForWidth_(std::max(1,width-leftInset-rightInset)):rowHeight;
    }

    void setBounds(IntRect bounds) {
        bounds_=bounds;
        refreshNativeContent();
    }
    void setHost(void* host, bool visible) {
        if(host_==host&&visible_==visible)return;
        if(host_!=host)detach();
        host_=host;
        visible_=visible;
        refreshNativeContent();
    }
    void bindNativeContent(Content content,std::function<int(int)> heightForWidth={}) {
        detach();
        content_=std::move(content);
        heightForWidth_=std::move(heightForWidth);
        refreshNativeContent();
    }
    void refreshNativeContent() {
        if(!visible_||!host_||bounds_.isEmpty()||!content_){
            detach();
            return;
        }
        frame_.attach(host_,nativeRect(bounds_));
        const auto body=nativeRect(bounds_.withTrimmedLeft(leftInset).withTrimmedRight(rightInset));
        content_(host_,body,body);
        attached_=true;
    }

private:
    static IntPoint point(desktop::sequence::Point point) {
        return {static_cast<int>(point.x),static_cast<int>(point.y)};
    }
    static desktop::sequence::Rect nativeRect(IntRect bounds) {
        return bounds.toFloat();
    }
    void detach() {
        frame_.detach();
        if(std::exchange(attached_,false)&&content_)content_(nullptr,{},{});
    }
    juce::String name_;
    int width_=0;
    bool attached_=false, visible_=false;
    void* host_=nullptr;
    IntRect bounds_;
    desktop::NativeToolbarDockFrame frame_;
    Content content_;
    std::function<int(int)> heightForWidth_;
};


void paintDockDragOutline(desktop::sequence::Painter& painter, desktop::sequence::Rect bounds) {
    painter.outline(bounds, 0xff2563a8);
    painter.outline({1, 1, bounds.width - 2, bounds.height - 2}, 0xff2563a8);
}

class ProjectTreeDockPreview final {
public:
    ProjectTreeDockPreview(void* ownerView, ProjectTree& source, IntRect area,
                           std::function<void()> cancel) {
        screenBounds_ = source.treeAreaOnScreen(area);
        const auto screen = screenBounds_.toFloat();
        const desktop::sequence::Rect local{0, 0, screen.width, screen.height};
        preview_.show(ownerView, screen,
            [tree = ProjectTree::Reference(&source), bounds = local](auto& painter) {
                if (!tree) return;
                painter.withOpacity(bounds, 0.8f, [&] { tree->paintDockPreview(painter); });
                paintDockDragOutline(painter, bounds);
            }, {"Project Tree drag preview unavailable", {}, false,
                "PRODUCER_PROJECT_TREE_DOCK_PREVIEW_SURFACE_FAILURE", "Project Tree dock preview"}, std::move(cancel));
    }

    void setTopLeftPosition(IntPoint point) {
        screenBounds_.setPosition(point);
        preview_.move(screenBounds_.toFloat());
    }
    IntRect getScreenBounds() const { return screenBounds_; }

private:
    desktop::NativeDragPreview preview_;
    IntRect screenBounds_;
};

class DockDragPreview final {
public:
    DockDragPreview(void* layoutAnchor, IntRect area) {
        const auto region = area.toFloat();
        bounds_ = desktop::NativeAppKitWindow::viewBoundsOnScreen(layoutAnchor, region);
        const desktop::sequence::Rect face{0, 0, bounds_.width, bounds_.height};
        const auto image = desktop::NativeAppKitWindow::copyContentRegion(layoutAnchor, region);
        if (!image) return;
        preview_.show(layoutAnchor, bounds_, [face](auto& painter) { paintDockDragOutline(painter, face); },
            {"", {}, false, "PRODUCER_TOOLBAR_DRAG_SURFACE_FAILURE", "Toolbar dock preview"}, {}, image, 0.8f);
        CGImageRelease(image);
    }

    void setTopLeftPosition(IntPoint point) {
        bounds_.x = static_cast<float>(point.x);
        bounds_.y = static_cast<float>(point.y);
        preview_.move(bounds_);
    }

private:
    desktop::NativeDragPreview preview_;
    desktop::sequence::Rect bounds_;
};

constexpr auto childWindowMenuTitle = "Child Window Menu";
constexpr int childWindowMenuWidth = 18;
constexpr int unavailableMaximiseChild = 3;
constexpr int statusBarHeight = 21;
constexpr std::uint32_t mainBackgroundInk = 0xffeeeeee;

using StatusField=desktop::NativeMainStatus::Field;

class MainMenuBar final : private juce::AsyncUpdater {
public:
    struct PopupStyle {
        int width;
        const char* failure;
        const char* name;
        std::string_view (*iconForItem)(int) = nullptr;
    };

    ~MainMenuBar() override {
        cancelPendingUpdate();
        popup_.close();
    }

    void place(void* windowContent, IntRect bounds, bool enabled) {
        if (windowContent_ != windowContent) closeMenu();
        windowContent_ = windowContent;
        enabled_ = enabled;
        const auto sizeChanged = bounds_.getWidth() != bounds.getWidth() || bounds_.getHeight() != bounds.getHeight();
        bounds_ = bounds;
        if (sizeChanged) layoutHeadings();
        repaint();
    }

    int getBottom() const { return bounds_.getBottom(); }

    void setChildWindowGlyph(ProjectItem::Glyph glyph) {
        if (std::exchange(childGlyph_, glyph) != glyph) repaint();
    }

    bool snapshotPopup(const juce::File& file) const { return popup_.snapshot(file); }
    void showMenu(int index) { openMenu(index, false); }
    std::function<PopupStyle(const juce::String&)> styleForMenu;
    std::function<desktop::MenuModel(const juce::String&)> menuForName;
    std::function<void(bool)> activationChanged;
    std::function<void(std::size_t)> activateChildControl;

    void setChildControlsVisible(bool visible) {
        if (std::exchange(childControlsVisible_, visible) != visible) repaint();
    }

    void setNames(juce::StringArray names) {
        if (names == names_) return;
        closeMenu();
        names_.swapWith(names);
        headings_.clear();
        headings_.reserve(static_cast<std::size_t>(names_.size()));
        for (const auto& name : names_)
            headings_.push_back({name.toStdString(), textHeight(name), {}});
        layoutHeadings();
        repaint();
    }

private:
    static desktop::sequence::Rect nativeRect(IntRect bounds) {
        return {static_cast<float>(bounds.getX()), static_cast<float>(bounds.getY()),
                static_cast<float>(bounds.getWidth()), static_cast<float>(bounds.getHeight())};
    }

    IntRect childControlBounds(std::size_t index) const {
        return {bounds_.getWidth() - 62 + static_cast<int>(index) * 20, (bounds_.getHeight() - 16) / 2, 18, 16};
    }

    static float textHeight(const juce::String& text) {
        constexpr auto caption = desktop::sequence::Font::caption;
        constexpr float japanesePoints = 10;
        const auto nominal = producerJapaneseTextHeight(text, 12.0f, japanesePoints);
        if (nominal != japanesePoints) return nominal;
        static const auto measuredHeight = [] {
            const auto advance = desktop::sequence::measureText("字", caption, japanesePoints);
            return advance > 0 ? japanesePoints * japanesePoints / advance : japanesePoints;
        }();
        return measuredHeight;
    }

    void layoutHeadings() {
        auto row = bounds_.withZeroOrigin();
        for (int index = 0; index < names_.size(); ++index) {
            auto& heading = headings_[static_cast<std::size_t>(index)];
            const auto width = names_[index] == childWindowMenuTitle ? childWindowMenuWidth : [&] {
                const auto measured = desktop::sequence::measureText(heading.title,
                    desktop::sequence::Font::caption, heading.fontHeight);
                // The Japanese fallback can round a whole point advance slightly upwards.
                const auto tolerance = heading.fontHeight != 12.0f ? 1.0f / 64.0f : 0.0f;
                return static_cast<int>(std::ceil(measured - tolerance)) + 11;
            }();
            heading.bounds = nativeRect({row.getX(), 0, width, row.getHeight()});
            row.removeFromLeft(width);
        }
    }

    void repaint() {
        menuHost_ = headingInput_.attach(windowContent_, nativeRect(bounds_), headings_, enabled_);
        const auto area = nativeRect(bounds_.withZeroOrigin());
        if (menuHost_) {
            surface_.attach(menuHost_, area);
            surface_.invalidate(area);
        } else surface_.detach();
        if (!menuHost_ || !childControlsVisible_) {
            childControls_.detach();
            return;
        }
        std::array<desktop::AppKitControlButtons::Placement, 3> placement;
        for (std::size_t index = 0; index < placement.size(); ++index) {
            const auto bounds = childControlBounds(index);
            placement[index] = {nativeRect(bounds), area, enabled_};
        }
        childControls_.attachInView(menuHost_, placement);
    }

    void paintNative(desktop::sequence::Painter& painter) const {
        namespace scene = desktop::sequence;
        const auto area = nativeRect(bounds_.withZeroOrigin());
        painter.fill(area, 0xffffffff);
        painter.fill({0, area.bottom() - 1, area.width, 1}, 0xffb0b0b0);
        for (int index = 0; index < names_.size(); ++index) {
            const auto& heading = headings_[static_cast<std::size_t>(index)];
            const auto bounds = heading.bounds;
            const bool selected = enabled_ && index == open_;
            if (selected) painter.fill(bounds, 0xff2d91e8);
            const std::uint32_t ink = selected ? 0xffffffff : (enabled_ ? 0xff000000 : 0x80000000);
            if (names_[index] == childWindowMenuTitle) {
                ProjectItem::paintNativeGlyph(painter,
                    {bounds.x, bounds.y + std::floor((bounds.height - 14) / 2), 18, 14}, childGlyph_);
            } else {
                painter.text(bounds, heading.title, scene::Font::caption, heading.fontHeight, ink,
                    scene::TextAlignment::centre, 0.7f, true);
            }
        }
        if (childControlsVisible_) {
            for (std::size_t index = 0; index < childControlIcons_.size(); ++index)
                desktop::paintClassicWindowButton(painter, nativeRect(childControlBounds(index)), childControlIcons_[index],
                    {.enabled = enabled_, .hovered = childControls_.hovered(index), .pressed = childControls_.pressed(index)});
        }
    }

    int headingAt(desktop::sequence::Point point) const {
        for (std::size_t index = 0; index < headings_.size(); ++index) {
            const auto bounds = headings_[index].bounds;
            if (point.x >= bounds.x && point.x < bounds.right() && point.y >= bounds.y && point.y < bounds.bottom())
                return static_cast<int>(index);
        }
        return -1;
    }

    void queueMenu(int index, bool pressed) {
        pending_ = std::pair(index, pressed);
        triggerAsyncUpdate();
    }

    void handleAsyncUpdate() override {
        if (const auto selection = std::exchange(pending_, std::nullopt)) {
            if (selection->first < 0) closeMenu();
            else openMenu(selection->first, selection->second);
        }
    }

    void closeMenu() {
        popup_.close();
        if (std::exchange(open_, -1) < 0) return;
        repaint();
        if (activationChanged) activationChanged(false);
    }

    void openMenu(int index, bool pressed) {
        if (!menuForName || !styleForMenu || !desktop::NativeAppKitWindow::viewIsShowing(menuHost_) || !enabled_ || index < 0
            || index >= names_.size() || index == open_) return;
        const auto style = styleForMenu(names_[index]);
        const auto model = menuForName(names_[index]);
        const auto heading = headings_[static_cast<std::size_t>(index)].bounds;
        if (open_ < 0 && activationChanged) activationChanged(true);
        popup_.close();
        open_ = index;
        repaint();
        popup_.openNative(menuHost_, heading, model, style.name, style.failure,
            {.standard=true,.minimumWidth=style.width,.fontHeight=13,.openedOnMouseDown=pressed,.iconForItem=style.iconForItem},
            [safe = juce::WeakReference<MainMenuBar>(this)] { return safe && safe->menuHost_; },
            [this](int) { closeMenu(); },
            {
                [this](desktop::sequence::Point point, bool click) {
                    const auto local = desktop::NativeAppKitWindow::viewPointFromScreen(menuHost_, point);
                    const auto index = headingAt(local);
                    if (index < 0) return false;
                    if (index != open_) queueMenu(index, click);
                    else if (click) queueMenu(-1, false);
                    return true;
                },
                [this](int direction) { queueMenu((open_ + direction + names_.size()) % names_.size(), false); }
            });
        if (!popup_.visible()) closeMenu();
    }

    juce::StringArray names_;
    std::vector<desktop::AppKitMenuHeadings::Heading> headings_;
    desktop::ClassicContextMenu popup_;
    desktop::AppKitMenuHeadings headingInput_{[this](int index, bool pressed) {
        if (open_ < 0) openMenu(index, pressed);
    }};
    desktop::sequence::View surface_{[this](auto& painter) { paintNative(painter); }, {
        .failureVariable = "PRODUCER_MAIN_MENU_BAR_SURFACE_FAILURE", .surfaceName = "Main menu bar",
        .stackBelowSubviews = true}};
    void* windowContent_ = nullptr;
    void* menuHost_ = nullptr;
    IntRect bounds_;
    bool enabled_ = true;
    bool childControlsVisible_ = false;
    const std::array<std::string, 3> childControlIcons_{
        desktop::sequence::bundledControlSvg("window-minimise"), desktop::sequence::bundledControlSvg("window-restore"),
        desktop::sequence::bundledControlSvg("window-close")};
    desktop::AppKitControlButtons childControls_{
        std::array<std::string, 3>{"Minimise child window", "Restore child window", "Close child window"},
        [this](std::size_t index) {
            juce::MessageManager::callAsync([safe = juce::WeakReference<MainMenuBar>(this), index] {
                if (safe && safe->childControlsVisible_ && safe->enabled_ && safe->activateChildControl)
                    safe->activateChildControl(index);
            });
        },
        [this](std::size_t index) { if (menuHost_) surface_.invalidate(nativeRect(childControlBounds(index))); }, true};
    ProjectItem::Glyph childGlyph_ = ProjectItem::Glyph::document;
    int open_ = -1;
    std::optional<std::pair<int, bool>> pending_;
    JUCE_DECLARE_WEAK_REFERENCEABLE(MainMenuBar)
};


class Main final :
    private juce::Timer,
    private juce::AsyncUpdater {
    using CommandDescription = desktop::NativeApplicationCommands::Description;
    using InvocationInfo = desktop::NativeApplicationCommands::Invocation;
    using Reference = juce::WeakReference<Main>;

    std::vector<desktop::AppKitMainMenu::Item> systemMenuItems(const desktop::MenuModel& menu) {
        std::vector<desktop::AppKitMainMenu::Item> items;
        items.reserve(menu.items().size());
        for (const auto& source : menu.items()) {
            auto& item = items.emplace_back();
            item.title = source.text.toStdString();
            item.enabled = source.isEnabled;
            item.checked = source.isTicked;
            item.separator = source.isSeparator;
            if (source.subMenu) {
                item.submenu = true;
                item.children = systemMenuItems(*source.subMenu);
            } else if (source.action) {
                item.action = [action = source.action] { juce::MessageManager::callAsync(action); };
            } else if (source.invokeCommand) {
                item.action = [safe = Reference(this), invoke = source.invokeCommand] {
                    if (safe) invoke();
                };
                const auto& key = source.keyEquivalent;
                item.shortcut = {key.key, key.command, key.shift, key.option, key.control};
            }
        }
        return items;
    }

    void refreshSystemMenu() {
        if (!systemMenu) return;
        std::vector<desktop::AppKitMainMenu::Group> groups;
        for (const auto& title : applicationMenuNames())
            groups.push_back({title.toStdString(), systemMenuItems(createApplicationMenu(title))});
        systemMenu->update(std::move(groups));
    }

    void installSystemMenu() {
        desktop::MenuModel settings;
        desktop::addMenuCommand(settings, commands, openSettings);
        auto settingsItem = systemMenuItems(settings);
        const auto name = std::string("DirectMusic Producer");
        using Item = desktop::AppKitMainMenu::Item;
        systemMenu = std::make_unique<desktop::AppKitMainMenu>(desktop::AppKitMainMenu::ApplicationMenu{
            name, settingsItem.empty() ? Item{} : std::move(settingsItem.front()), TRANS("Services").toStdString(),
            TRANS("Hide").toStdString() + " " + name, TRANS("Hide Others").toStdString(),
            TRANS("Show All").toStdString(), TRANS("Quit").toStdString() + " " + name
        }, [this](const std::string& title) {
            const juce::String name(title);
            return applicationMenuNames().contains(name) ? systemMenuItems(createApplicationMenu(name))
                : std::vector<desktop::AppKitMainMenu::Item>{};
        }, [this](bool active) {
            if (active) desktop::ClassicChoicePopup::dismissOpenMenus();
            handleMenuActivation(active);
        });
        refreshSystemMenu();
    }

    juce::StringArray inWindowMenuNames() {
        auto names = applicationMenuNames();
        if (workspace.isMaximised()) names.insert(0, childWindowMenuTitle);
        return names;
    }

    void handleAsyncUpdate() override {
        updateVerticalSegmentToolbar();
        menu.setNames(inWindowMenuNames());
        refreshSystemMenu();
    }

    void refreshApplicationMenus() {
        triggerAsyncUpdate();
    }

public:
    Main(const juce::File& settingsFile, bool usesAppKitBackdrop, std::function<void()> quitApplication)
        : quitApplication_(std::move(quitApplication)),
          viewSettings(openViewSettings(settingsFile)),
          applicationSettings(desktop::loadApplicationSettings(*viewSettings)),
          japaneseUI(desktop::configureApplicationLanguage(applicationSettings.language)),
          workspace(viewSettings->getBoolValue("maximise-child-windows"), usesAppKitBackdrop) {
        transitionRequests.reserve(engine::Renderer::primaryQueueCapacity+2);
        recentProjects.addLines(viewSettings->getValue("recent-projects"));
        recentProjects.removeRange(maximumRecentProjects, recentProjects.size());
        juce::Array<int> commandIds;
        getAllCommands(commandIds);
        commands.registerCommands(commandIds, [this](int id, auto& info) { getCommandInfo(id, info); },
            [this](const auto& invocation) { return perform(invocation); }, [this] { triggerAsyncUpdate(); });
        menu.styleForMenu = [this](const juce::String& name) { return inWindowMenuStyle(name); };
        menu.menuForName = [this](const juce::String& name) {
            return name == childWindowMenuTitle ? createChildWindowMenu() : createApplicationMenu(name);
        };
        menu.activationChanged = [this](bool active) { handleMenuActivation(active); };
        menu.setNames(inWindowMenuNames());
        tree.canTransfer=[this](const auto& source,const auto& folder,bool copy){
            return canTransferTreePath(source,folder,copy);
        };
        tree.transfer=[this](auto source,auto folder,bool copy){
            // Rebuilding the tree must wait until JUCE has finished delivering the drop.
            juce::MessageManager::callAsync([safe=Reference(this),session=std::weak_ptr(projectSession),
                                            source=std::move(source),folder=std::move(folder),copy]{
                if(safe&&session.lock()==safe->projectSession)
                    safe->transferTreePath(source,folder,copy);
            });
        };
        projectTreeOnRight = viewSettings->getBoolValue("project-tree-dock-right", false);
        treeDivider.onResize = [this](int requestedWidth) {
            const auto width = std::clamp(requestedWidth, ProjectTreeDivider::minimumWidth, maximumTreeWidth());
            if (width == treeDivider.getPaneWidth()) return;
            viewSettings->setValue("project-tree-width", width);
            resized();
        };
        treeDivider.onPreviewChanged = [this](auto area) {
            updateWorkspaceDragOverlay();
            juce::ignoreUnused(area);
        };
        treeDockHandle.onDrag = [this](auto start, auto position) {
            const int width = treeDivider.getPaneWidth();
            const int gripX = projectTreeDockGripX(start, width);
            if (!projectTreeDragPreview) {
                const auto area = tree.getLocalBounds().withHeight(std::min(tree.getHeight(), projectTreeFloatingContentHeight));
                if (!area.isEmpty())
                    projectTreeDragPreview = std::make_unique<ProjectTreeDockPreview>(mainContentView(), tree, area,
                        [safe = Reference(this)] {
                            if (safe) safe->treeDockHandle.cancelPreview();
                        });
            }
            if (projectTreeDragPreview)
                projectTreeDragPreview->setTopLeftPosition(position - IntPoint{gripX, projectTreeTitleGripY}
                    + paletteScreenPoint(desktop::FloatingStatusWindow::contentOrigin()));
            showProjectTreeDockPreview(position, gripX, width);
        };
        treeDockHandle.onDragEnded = [this] {
            projectTreeDragPreview.reset();
            setDockPreview(projectTreeDockPreview, {});
        };
        treeDockHandle.onDrop = [this](auto start, auto position) {
            const int width = treeDivider.getPaneWidth();
            moveProjectTree(position, projectTreeDockGripX(start, width), width);
        };
        tree.editorDropAt = [this](auto screen, const auto& payload) { return workspace.projectTreeDropAt(screen, payload); };
        workspace.activeChanged=[this]{activeChanged();};
        workspace.layoutChanged=[this]{
            updateChildWindowMenuGlyph();
            refreshApplicationMenus();
            resized();updateWindowTitle();commands.commandStatusChanged();
        };
        workspace.confirmCloseDocument=[this](auto* editor,auto done){
            confirmEditorClose(editor,std::move(done));
        };
        workspace.returnTargetForClose=[](auto* editor)->desktop::Workspace::Document*{
            if(auto* band=dynamic_cast<BandEditor*>(editor))
                return band->returnTo.get();
            if(auto* pattern=dynamic_cast<PatternEditor*>(editor))
                return dynamic_cast<desktop::Workspace::Document*>(pattern->returnTo.get());
            return nullptr;
        };
        menu.activateChildControl = [this](std::size_t index) {
            if (index == 0) workspace.minimiseActive();
            else if (index == 1) workspace.toggleActiveSize();
            else closeActiveEditor();
        };
        tree.setIndentSize(19);
        tree.requestContextHelp=[this]{return perform(InvocationInfo(helpContext));};
        bookmarkTools.connect({
            [this]{return canRecallBookmark();},
            [this](int id){recallBookmark(id);},
            [this]{showBookmarkMenu();},
            [this]{showNewBookmark();},
            [this]{changeSelectedBookmark(true);},
            [this]{confirmRemoveAllBookmarks();}
        });
        secondaryTools.setRowCount(viewSettings->getIntValue("secondary-rows",4));
        secondaryTools.selected=[this](std::size_t row,int id){
            if(updating)return;
            unresolvedBookmarkRows[row].reset();
            const auto index=id-1;
            secondaryTargets[row]=index>=0&&index<static_cast<int>(secondaryChoices.size())?
                std::optional(secondaryChoices[static_cast<std::size_t>(index)]):std::nullopt;
            selectedSecondaryRow=row;
            commands.commandStatusChanged();
        };
        secondaryTools.pressed=[this](std::size_t row,bool immediate){
            toggleSecondaryRow(row,immediate);
        };
        secondaryTools.rowCountChanged=[this](int count){
            viewSettings->setValue("secondary-rows",count);
            if(selectedSecondaryRow>=static_cast<std::size_t>(count))selectedSecondaryRow=0;
            resized();
            commands.commandStatusChanged();
        };
        transportControls.connect({
            .activate=[this](TransportControl control,bool ctrl){
                switch(control){
                    case TransportControl::fromStart:activateTransportToolbarCommand(fromStart,ctrl);break;
                    case TransportControl::play:activateTransportToolbarCommand(play,ctrl);break;
                    case TransportControl::record:activateTransportToolbarCommand(recordMidi,ctrl);break;
                    case TransportControl::transition:transitionToSelectedSegment();break;
                    case TransportControl::tempoUp:commitCurrentTempo(1);break;
                    case TransportControl::tempoDown:commitCurrentTempo(-1);break;
                    case TransportControl::modifier:applyTempoModifier(tempoModifier.factor,!tempoModifier.enabled);break;
                    case TransportControl::count:break;
                }
            },
            .showOptions=[this](TransportControl control){
                if(control==TransportControl::transition)showTransportTransitionOptions();
                else if(control==TransportControl::modifier)showAlternateTempo();
            },
            .choosePrimary=[this](int id){selectPrimaryFromToolbar(id);},
            .applyTempo=[this]{commitCurrentTempo();}},ui("Current Tempo").toStdString(),ui("Current Tempo (BPM)").toStdString());
        restoreTransportOptions();
        updateTempoModifierButton();
        updatePrimaryCaption();
        updateTransportDisplay();
        using Control = TransportOptionsToolbar::Control;
        transportTools.setToggle(Control::metronome,metronomeOptions.enabled);
        transportTools.setToggle(Control::midi,audio.midi().status().enabled);
        transportTools.setToggle(Control::playCursor,viewSettings->getBoolValue("play-cursor",true));
        transportTools.connect({
            .toggled=[this](Control control,bool enabled){
                if(control==Control::metronome){
                    auto next=metronomeOptions;
                    next.enabled=enabled;
                    applyMetronomeOptions(next);
                }else if(control==Control::midi){
                    audio.midi().setEnabled(enabled);
                    commands.commandStatusChanged();
                }else if(control==Control::playCursor){
                    viewSettings->setValue("play-cursor",enabled);
                }
            },
            .metronomeOptions=[this]{showMetronomeOptions();},
            .performanceOptions=[this]{commands.invokeDirectly(midiOptions,true);},
            .audioPath=[this](int id){chooseTransportAudioPath(id);}});
        using StandardControl=desktop::NativeStandardToolbar::Control;
        using StandardLabel=desktop::NativeStandardToolbar::Label;
        const auto standardLabel=[this](const char* title,const char* tip) {
            return StandardLabel{title,ui(tip).toStdString()};
        };
        const auto verticalTitle=ui("Vertical"), treeTitle=ui("Project Tree"), settingsTitle=ui("Settings");
        standardTools.connect({
            standardLabel("New Files","New Files..."),standardLabel("Open","Open..."),
            standardLabel("Insert Files","Insert Files (Ctrl+I)"),standardLabel("Save As...","Save As..."),
            standardLabel("Save File","Save File"),standardLabel(treeTitle.toRawUTF8(),"Project Tree"),
            standardLabel("Tile Horizontally","Tile Horizontally"),standardLabel("Tile Vertically","Tile Vertically"),
            standardLabel(verticalTitle.toRawUTF8(),"Switch between horizontal and vertical Segment"),
            standardLabel(settingsTitle.toRawUTF8(),"Settings")},
            {.title=ui("Vertical Segment Playback Display").toStdString(),.keyboardFollow=ui("Keyboard Follow").toStdString(),
             .pageTurn=ui("Page Turn").toStdString(),.change=[this](bool pages){
                if(auto* view=currentView();view&&view->isVertical()){
                    view->setVerticalPages(pages);
                    view->focusEditor();
                }
            }},[this](StandardControl control){
                if(control==StandardControl::vertical){toggleVerticalSegment();return;}
                constexpr std::array ids{newFile,openFile,insertProjectFiles,saveAs,saveFile,treeToggle,tile,tileVertically,
                    Command{},openSettings};
                commands.invokeDirectly(ids[static_cast<std::size_t>(control)],true);
            });
        updateVerticalSegmentToolbar();
        using WorkspaceControl=desktop::NativeWorkspaceToolbar::Control;
        using WorkspaceLabel=desktop::NativeWorkspaceToolbar::Label;
        const auto workspaceLabel=[this](const char* title,const juce::String& caption,const char* tip) {
            return WorkspaceLabel{title,caption.toStdString(),ui(tip).toStdString()};
        };
        const auto beatTitle=ui("Stop at Next Beat"), measureTitle=ui("Stop at Next Measure");
        const auto zoomInTitle=ui("Zoom In"), zoomOutTitle=ui("Zoom Out"), panicTitle=ui("Panic");
        workspaceTools.connect({
            workspaceLabel("Properties",{},"Properties"), workspaceLabel("Cascade",{},"Cascade"),
            workspaceLabel(zoomInTitle.toRawUTF8(),{},"Zoom In"), workspaceLabel(zoomOutTitle.toRawUTF8(),{},"Zoom Out"),
            workspaceLabel(beatTitle.toRawUTF8(),ui(juce::String::fromUTF8("Beat ■")),"Stop at Next Beat"),
            workspaceLabel(measureTitle.toRawUTF8(),ui(juce::String::fromUTF8("Bar ■")),"Stop at Next Measure"),
            workspaceLabel(panicTitle.toRawUTF8(),panicTitle,"Panic (All Notes Off)"),
            workspaceLabel("Stop Immediately",{},"Stop Immediately")},[this](WorkspaceControl control){
            constexpr std::array ids{showPropertySheet,cascade,zoomIn,zoomOut,stopBeat,stopMeasure,panic,stop};
            const auto id=ids[static_cast<std::size_t>(control)];
            if(control==WorkspaceControl::properties||control==WorkspaceControl::cascade)commands.invokeDirectly(id,true);
            else if(control==WorkspaceControl::zoomIn||control==WorkspaceControl::zoomOut)commands.invokeDirectly(id,false);
            else perform(InvocationInfo(id));
        });
        initialiseToolbarDocks();
        setTransportAudioPathPreset(stereoReverbAudioPath);
        refreshTransportAudioPathChoices();
        outputTools.layoutChanged=[this]{resized();};
        outputTools.allNotesOff=[this]{stopMusic(true);};
        outputTools.channelNameChanged=[this]{
            for(int i=0;i<workspace.getNumDocuments();++i){
                if(auto* view=dynamic_cast<Timeline*>(workspace.getDocument(i)))view->refreshPChannelNames();
                else if(auto* band=dynamic_cast<BandEditor*>(workspace.getDocument(i)))band->refreshDocument();
            }
        };
        exportTools.connect([this](ExportControl control){
            switch(control){
                case ExportControl::waveBrowse:chooseWaveCapture();break;
                case ExportControl::waveCapture:
                    if(waveCapture)finishWaveCapture();
                    else if(fileOutputStartFailed)clearFileOutputFailure();
                    else startWaveCapture();
                    break;
                case ExportControl::midiBrowse:chooseMidiCapture();break;
                case ExportControl::midiCapture:
                    if(!midiCapture)startMidiCapture();
                    else if(midiCapture->stage()==desktop::MidiPerformanceCapture::Stage::armed)cancelMidiCapture();
                    else finishMidiCapture();
                    break;
                case ExportControl::discardMidi:cancelMidiCapture();break;
                case ExportControl::count:break;
            }
        },[this](ExportControl control){
            if(control==ExportControl::waveCapture)showWaveCaptureOptions();
            else if(control==ExportControl::midiCapture)showMidiCaptureOptions();
        });
        updateWaveCaptureControls(false);
        updateMidiCaptureControls(false);
        midiCaptureLeadIn=viewSettings->getBoolValue("midi-capture-lead-in",false);
        dlsConditionTools.changed=[this]{
            audio.stopAudition();
            sequenceAuditionNotices.clear();
            refreshDlsAuditionNotices();
        };
        propertySheet.changed=[this]{refresh();};
        propertySheet.styleSeedApplied=[this](const ProducerDocument& owner,std::size_t index){
            const auto& tracks=owner.segment().tracks;
            const auto track=std::ranges::find(tracks,index,&dm::TrackInfo::index);
            if(track!=tracks.end()&&track->classId==dm::styleTrackClass)
                appliedStyleSeeds[&owner].emplace(track->position,track->groups);
        };
        propertySheet.tabLayoutChanged=[this]{
            showPropertiesWindow(false,nullptr,{},nullptr,nullptr,true);
        };
        propertySheet.focusNativeSegmentLoop=[this]{
            if(nativeSegmentLoopProperties&&propertiesWindow&&propertiesWindow->shows(*nativeSegmentLoopProperties))
                nativeSegmentLoopProperties->focusFirst();
        };
        propertySheet.focusNativeDocumentInfo=[this]{
            if(nativeDocumentInfoProperties&&propertiesWindow&&propertiesWindow->shows(*nativeDocumentInfoProperties))
                nativeDocumentInfoProperties->focusFirst();
        };
        propertySheet.focusNativeMotif=[this]{
            if(auto* pane=shownNativeMotif())pane->focusFirst();
        };
        propertySheet.focusNativeMotifBoundary=[this]{
            if(nativeMotifBoundary&&propertiesWindow&&propertiesWindow->shows(*nativeMotifBoundary))
                nativeMotifBoundary->focusFirst();
        };
        propertySheet.focusNativePatternTrackPattern=[this]{
            if(nativePatternTrackPattern&&propertiesWindow&&propertiesWindow->shows(*nativePatternTrackPattern))
                nativePatternTrackPattern->focusFirst();
        };
        propertySheet.focusNativePatternTrackPart=[this]{
            if(nativePatternTrackPart&&propertiesWindow&&propertiesWindow->shows(*nativePatternTrackPart))
                nativePatternTrackPart->focusFirst();
        };
        propertySheet.nativeWaveSampleChanged=[this](const dm::Region* preview){synchronizeNativeWaveSample(preview);};
        propertySheet.focusNativeSegmentBoundary=[this]{
            if(nativeSegmentBoundaryProperties&&propertiesWindow&&propertiesWindow->shows(*nativeSegmentBoundaryProperties))
                nativeSegmentBoundaryProperties->focusFirst();
        };
        propertySheet.focusNativeTrackGroup=[this]{
            if(!propertiesWindow)return;
            const auto index=static_cast<std::size_t>(ProducerProperties::NativeRowsPage::track);
            if(nativePropertyRows[index]&&propertiesWindow->shows(*nativePropertyRows[index]))
                nativePropertyRows[index]->focusFirst();
        };
        propertySheet.focusNativeTrackFlags=[this]{
            if(propertiesWindow&&nativeTimedTrackProperties&&propertiesWindow->shows(*nativeTimedTrackProperties))
                nativeTimedTrackProperties->focusTrackFlag();
        };
        propertySheet.focusNativeStyleSeed=[this]{
            if(propertiesWindow&&nativeStyleSeedProperties&&propertiesWindow->shows(*nativeStyleSeedProperties))
                nativeStyleSeedProperties->focusToggle();
        };
        propertySheet.focusNativeChordTrackKey=[this]{
            if(propertiesWindow&&nativeChordTrackKeyProperties&&propertiesWindow->shows(*nativeChordTrackKeyProperties))
                nativeChordTrackKeyProperties->focusRoot();
        };
        propertySheet.containerFiles=[this](const auto& owner){
            if(owner->kind()==dm::Kind::container){
                openObjectGraph(owner,ObjectGraphEditor::Location::standalone)->addObject(
                    propertiesWindow?propertiesWindow->contentView():nullptr
                );
                return;
            }
            if(!propertiesWindow||(owner->kind()!=dm::Kind::script&&owner->kind()!=dm::Kind::segment))return;
            const auto report=[safe=Reference(this)](const auto& message){
                if(safe)safe->propertyError(message);
            };
            try{
                const auto* content=dm::embeddedContainer(owner->root());
                if(!content)return;
                auto dialog=ObjectGraphEditor::openFilesDialog(
                    propertiesWindow->contentView(),
                    owner,*content,documents,
                    [safe=Reference(this),session=projectSession,owner](const auto& draft,auto){
                        if(!safe||safe->projectSession!=session)return;
                        if(owner->apply("Add/Remove Container Files",[&](auto& root){
                            dm::setEmbeddedContainer(root,draft);
                        }))safe->refresh();
                    },report);
                if (dialog) containerFilesDialog_ = std::move(dialog);
            }catch(const std::exception& e){report(e.what());}
        };
        propertySheet.failure=[this](const auto& message){propertyError(message);};
        propertySheet.auditionChord=[this](const auto& document,auto groups,auto tick,auto tones,bool inversion) {
            const unsigned basePitch=inversion?36:48;
            std::vector<std::uint8_t> pitches;
            for(;tones;tones&=tones-1)
                pitches.push_back(static_cast<std::uint8_t>(basePitch+std::countr_zero(tones)));
            engine::SegmentPlayback material;
            if(document.kind()==dm::Kind::chordMap){
                for(const auto pitch:pitches)material.notes.push_back({0,768,0,pitch,96});
                material.length=1536;
            }else material=segmentAuditionMaterial(document,0,groups,pitches,tick,96);
            if(inversion&&!material.notes.empty()){
                // The preview clock stays at 120 BPM. The four observed tones were about 240 ms apart.
                constexpr producer::music::Tick spacing=369;
                producer::music::Tick onset=0;
                for(auto& note:material.notes){
                    note.time=onset;
                    note.duration=spacing;
                    onset+=spacing;
                }
                material.length=onset+spacing;
            }
            material.settings.voiceLimit=playback.voiceLimit;
            material.settings.soundFont=playback.soundFont;
            audio.audition(std::move(material));
        };
        propertySheet.changeGuid=[this](auto& document,const auto& id){
            return projectSession->changeDocumentGuid(document,id);
        };
        propertySheet.chooseBandDls=[this](const auto& owner,auto address,auto row){showAssignDls(owner,address,row);};
        propertySheet.chooseBandHalion=[this](const auto& owner,auto address,auto row){showAssignHalion(owner,address,row);};
        propertySheet.canChooseHalionProgram=[this](auto pchannel){return canChooseHalionProgram(pchannel);};
        propertySheet.bandGmSounds=[this](auto pchannel){return bandGmSounds(pchannel);};
        propertySheet.chordMapSources=[this](const auto& owner){
            std::vector<ProducerProperties::ChordMapChoice> choices;
            for(const auto& document:documents)if(document->kind()==dm::Kind::chordMap){
                auto label=juce::String(projectSession->name())+": "+document->name();
                const auto key=dm::chordMapKey(document->root());
                const auto intervals=producer::music::scalePitchClasses({0,key.scale});
                if(intervals==producer::music::majorScale)label+=" Major";
                choices.emplace_back(authoringSource(owner,*document),std::move(label));
            }
            return choices;
        };
        propertySheet.styleSources=[this](const auto& owner){
            std::vector<ProducerProperties::StyleChoice> choices;
            for(const auto& document:documents)if(document->kind()==dm::Kind::style){
                auto label=juce::String(projectSession->name())+": "+document->name();
                try{
                    const auto meter=dm::inspectStyle(document->root()).settings.meter;
                    label+=" "+juce::String(meter.beats)+"/"+juce::String(meter.denominator);
                }catch(const std::exception&){/* Keep the Style listed if its settings cannot be read. */}
                choices.emplace_back(authoringSource(owner,*document),std::move(label));
            }
            return choices;
        };
        propertySheet.assignStyleSource=[this](auto& view,const auto& source){assignStyleToTimeline(view,source);};
        resized();
        installSystemMenu();
        startTimerHz(30);
    }
    ~Main() override {
        stopTimer();
        clearHalionTake();
        cancelProjectFilePaste();
        midiImportPanel.reset();
        if(mainWindow_){
            rememberMainWindowState(savedWindowGeometry(*mainWindow_));
            mainWindow_->setKeyWindowChangedCallback({});
            mainWindow_->setKeyAction({});
            mainWindow_->setResponderChangedCallback({});
            mainWindow_->setUnhandledKeyCallback({});
        }
        for(auto* bar:dockBars())bar->bindNativeContent({});
        if (dismissConfirmation_) dismissConfirmation_();
        desktop::ClassicChoicePopup::dismissOpenMenus();
        audio.setOutputCapture(nullptr);
        waveCapture.reset();
        audio.setMidiPerformanceCapture(nullptr);
        midiCapture.reset();
        rememberEditorViews();
        viewSettings->setValue("maximise-child-windows",workspace.maximisesOnOpen());
        for(std::size_t i=0;i<toolbarWindows.size();++i){
            const auto key=toolbarDockKey(i);
            if(const auto& floating=toolbarWindows[i]){
                const auto position=paletteScreenBounds(*floating).getPosition();
                viewSettings->setValue(key+"float-x",position.x);
                viewSettings->setValue(key+"float-y",position.y);
            }else{
                viewSettings->removeValue(key+"float-x");
                viewSettings->removeValue(key+"float-y");
            }
        }
        if(propertiesWindow&&propertiesWindow->isVisible())rememberPropertiesBounds();
        propertiesWindow.reset();
        closeWaveItemProperties();
        performanceOptionsWindow.reset();
        if(settingsWindow)rememberSettingsWindowState();
        settingsWindow.reset();
        projectTreeWindow.reset();
        for(auto& toolbarWindow:toolbarWindows)toolbarWindow.reset();
        metronomeOptionsWindow.reset();
        alternateTempoWindow.reset();
        midiExportStartWindow.reset();
        scriptRoutineWindow.reset();
        segmentTriggerWindow.reset();
        messageWindow.reset();
        finishHelpFocusTransfer();
        helpWindow.reset();
        commands.disconnect();
        cancelPendingUpdate();
        systemMenu.reset();
        tree.setRootItem(nullptr);
        workspace.activeChanged={};workspace.layoutChanged={};workspace.closeAllDocumentsAsync(false,[](bool){});
        tree.placeInDockedWindow(nullptr, {});
        treeFrame.clear();
        treeDivider.place(nullptr, {});
        treeDockHandle.place(nullptr, {});
        workspace.placeInWindow(nullptr, nullptr, workspace.getBounds());
        stylePlayerDialog_.reset();
        newFileWindow.reset();
        newSegmentLengthDialog.reset();
        halionMixer.reset();
        pluginInstruments.reset();
        if (mainWindow_) mainWindow_->prepareToClose();
        mainWindow_.reset();
    }
    void* mainContentView() const { return mainWindow_ ? mainWindow_->contentView() : nullptr; }

    void showMainWindow() {
        const auto workArea = windowWorkArea(nullptr);
        const auto initial = workArea.isEmpty() ? getLocalBounds() : getLocalBounds().withCentre(workArea.getCentre());
        mainWindow_.emplace(desktop::NativeAppKitWindow::Options{
            .bounds = nativeWindowBounds(initial),
            .minimum = {324, 580}, .maximum = {3200, 2400}, .style = desktop::NativeAppKitWindow::Style::standard,
            .auxiliary = false, .resizable = true, .shadow = true,
            .backdrop = desktop::NativeAppKitWindow::Backdrop{mainBackgroundInk,
                "PRODUCER_MAIN_BACKDROP_SURFACE_FAILURE", "Main window background"},
            .layoutUnderlay = true}, [this]{requestApplicationQuit();}, [this] {
                if (mainWindow_) {
                    const auto size = windowBounds(mainWindow_->contentBounds());
                    const IntPoint next{size.getWidth(), size.getHeight()};
                    if (contentSize_ != next) {
                        contentSize_ = next;
                        resized();
                    }
                }
            }, [] {});
        mainWindow_->setTitle("DirectMusic Producer");
        mainWindow_->setKeyAction([this](auto key) { return mainWindowKey(key); });
        mainWindow_->setUnhandledKeyCallback([this](auto key) {
            const auto* direct = dynamic_cast<const desktop::DirectEditorPresentation*>(workspace.getActiveDocument());
            return direct && direct->directEditorView() && propertiesCommandKey(key);
        });
        mainWindow_->setResponderChangedCallback([this](void* responder) {
            workspace.nativeEditorFocusChanged(responder);
            commands.commandStatusChanged();
        });
        mainWindow_->setKeyWindowChangedCallback([safe=Reference(this)](bool key){
            if(key)juce::MessageManager::callAsync([safe]{if(safe)safe->focusOpenedProjectTree();});
        });
        const auto state=mainWindowState();
        if(state.isNotEmpty())restoreNativeWindowGeometry(*mainWindow_,state);
        restoreFloatingToolbars();
        mainWindow_->setShown(true);
        mainWindow_->activate(nullptr);
        if (state.startsWithIgnoreCase("fs ")) mainWindow_->toggleFullScreen();
        resized();
        juce::Logger::writeToLog("Main window: AppKit");
    }
    juce::String mainWindowState() const {
        return viewSettings->getValue("main-window-state");
    }
    void restoreFloatingToolbars() {
        for(std::size_t i=0;i<toolbarWindows.size();++i){
            const auto key=toolbarDockKey(i);
            if(viewSettings->containsKey(key+"float-x")&&viewSettings->containsKey(key+"float-y")){
                const IntPoint position(viewSettings->getIntValue(key+"float-x"),viewSettings->getIntValue(key+"float-y"));
                floatToolbar(i,position,{},false);
            }
        }
        toolbarLayoutReady=true;
        resized();
    }
    void rememberMainWindowState(const juce::String& state) {
        viewSettings->setValue("main-window-state",state);
    }
    producer::engine::AudioPlayer audio;
    std::unique_ptr<desktop::PluginInstruments> pluginInstruments;
    void statusDiagnostics(juce::DynamicObject& object) const {
        outputTools.diagnostics(object);
        if (waveItemWindow && waveItemWindow->isVisible())
            object.setProperty("wavePropertiesHasEmbeddedPeer", waveItemWindow->hasEmbeddedPeer());
        if (propertiesWindow && propertiesWindow->isVisible())
            object.setProperty("propertiesHasEmbeddedPeer", propertiesWindow->hasEmbeddedPeer());
        const auto appendBounds = [&object](const juce::String& property, IntRect bounds) {
            auto* geometry = new juce::DynamicObject;
            geometry->setProperty("x", bounds.getX());
            geometry->setProperty("y", bounds.getY());
            geometry->setProperty("width", bounds.getWidth());
            geometry->setProperty("height", bounds.getHeight());
            object.setProperty(property, juce::var(geometry));
        };
        if (const auto native = desktop::NativeAppKitWindow::status(mainContentView())) {
            const auto frame = native->frame;
            appendBounds("mainWindowFrame", roundedBounds(frame));
            object.setProperty("mainWindowFullScreen", native->fullScreen);
            object.setProperty("mainWindowMinimised", native->minimised);
            object.setProperty("mainWindowKey", native->key);
            object.setProperty("mainWindowEmbeddedPeer", false);
            object.setProperty("sharedEditorEmbeddedPeer", false);
            const auto* document = workspace.getActiveDocument();
            object.setProperty("activeDocumentHasPeer", false);
            object.setProperty("activeDocumentName", document ? workspace.documentTitle(*document) : juce::String{});
        }
        const auto appendPaletteGeometry=[&](const juce::String& name,ToolbarIndex index){
            const auto* palette=toolbarWindows[index].get();
            object.setProperty(name+"Floating",palette!=nullptr);
            if(palette)appendBounds(name+"Bounds",paletteScreenBounds(*palette));
        };
        appendPaletteGeometry("outputStatus",outputDockIndex);
        appendPaletteGeometry("synthStatus",synthDockIndex);
        appendPaletteGeometry("transportOptions",optionsDockIndex);
        object.setProperty("scriptMessageFloating", messageWindow != nullptr);
        if (messageWindow) {
            const auto bounds = messageWindow->screenBounds();
            appendBounds("scriptMessageBounds", {juce::roundToInt(bounds.x), juce::roundToInt(bounds.y),
                juce::roundToInt(bounds.width), juce::roundToInt(bounds.height)});
        }
        object.setProperty("propertiesWindowFloating", propertiesWindow != nullptr);
        if(propertiesWindow)appendBounds("propertiesWindowBounds",propertiesWindow->screenContentBounds());
        object.setProperty("propertiesWindowVisible", propertiesWindow && propertiesWindow->isVisible());
        if (propertiesWindow && propertiesWindow->isVisible()) {
            const auto view=propertiesWindow->contentView();
            const auto appendNativeBounds=[&](const char* name,desktop::sequence::Rect bounds){
                appendBounds(name,{juce::roundToInt(bounds.x),juce::roundToInt(bounds.y),
                    juce::roundToInt(bounds.width),juce::roundToInt(bounds.height)});
            };
            if(const auto marked=desktop::NativeAppKitWindow::markedTextBounds(view)){
                appendNativeBounds("propertiesMarkedTextBounds",*marked);
                if(const auto native=desktop::NativeAppKitWindow::status(view))
                    appendNativeBounds("propertiesNativeFrame",native->frame);
            }
        }
        object.setProperty("scriptMessageVisible", messageWindow && messageWindow->isVisible());
        object.setProperty("synthStatusVisible", synthStatusIsShowing());
        object.setProperty("transportOptionsVisible", transportTools.displayed());
        object.setProperty("defaultAudioPath", juce::String(transportTools.audioPathCaption()));
        object.setProperty("persistLatency", performanceOptions.persistLatency);
        object.setProperty("metronomeEnabled", metronomeOptions.enabled);
        object.setProperty("tempoModifierPercent",tempoModifier.factor*100);
        object.setProperty("tempoModifierEnabled",tempoModifier.enabled);
        object.setProperty("displayedCurrentTempo",currentTempoText());
        object.setProperty("waveVariation", selectedWaveVariation == autoWaveVariation ? 0 : selectedWaveVariation);
        object.setProperty("workspaceTop", workspace.getY());
        appendBounds("workspaceBounds",windowBounds(workspace.getBounds()));
        auto treeBounds = tree.presentationVisible() ? tree.getBounds() : IntRect{};
        if (projectTreeWindow && tree.presentationVisible())
            treeBounds = tree.treeAreaOnScreen(tree.getLocalBounds()) - paletteScreenBounds(*projectTreeWindow).getPosition();
        appendBounds("projectTreeBounds", treeBounds);
        appendBounds("projectTreeDividerBounds",treeDivider.isVisible()?treeDivider.getBounds():IntRect{});
        appendBounds("projectTreeDividerPreview",treeDivider.previewBounds());
        appendBounds("projectTreeDockPreview",projectTreeDockPreview);
        appendBounds("projectTreeDragPreview",projectTreeDragPreview?projectTreeDragPreview->getScreenBounds():IntRect{});
        appendBounds("projectTreeDockHandleBounds",treeDockHandle.isVisible()?treeDockHandle.getBounds():IntRect{});
        object.setProperty("projectTreeWindowFloating", projectTreeWindow != nullptr);
        object.setProperty("projectTreeWindowEmbeddedPeer", projectTreeWindow && projectTreeWindow->hasEmbeddedPeer());
        if (projectTreeWindow) appendBounds("projectTreeWindowBounds", paletteScreenBounds(*projectTreeWindow));
        object.setProperty("projectTreePlacement",projectTreeWindow?"floating":projectTreeOnRight?"right":"left");
        object.setProperty("projectTreeDragging",treeDockHandle.isDragging()||
            (projectTreeWindow&&projectTreeWindow->isTitleDragging()));
        object.setProperty("projectTreeHasFocus",tree.treeHasFocus());
        if (const auto* selected = tree.getSelectedItem(0))
            object.setProperty("projectTreeSelection", selected->getUniqueName());
        if (const auto openness = tree.getOpennessState(false))
            object.setProperty("projectTreeOpenness", openness->toString(juce::XmlElement::TextFormat{}.singleLine()));
        const auto statusBounds=mainStatus.frame(StatusField::message);
        appendBounds("statusBarBounds",viewVisible(statusBar) ? roundedBounds(statusBounds) : IntRect{});
        appendBounds("toolbarDockPreview",toolbarDockPreview);
        if (const auto* timeline = currentView())
            timeline->appendWaveDropDiagnostics(object);
        const auto bars=dockBars();
        for(std::size_t i=0;i<bars.size();++i){
            const auto name=i==standardDockIndex?juce::String("standardDock"):
                i==transportDockIndex?juce::String("transportDock"):toolbarDockKey(i).dropLastCharacters(1);
            const auto* bar=bars[i];
            const auto& placement=toolbarDockPositions[i];
            const auto* floating=toolbarWindows[i].get();
            appendBounds(name+"Bounds",dockedToolbarVisible(i)?bar->getBounds():IntRect{});
            object.setProperty(name+"Row",placement.row);
            object.setProperty(name+"Offset",placement.x);
            object.setProperty(name+"Bottom",placement.bottom);
            object.setProperty(name+"NaturalWidth",bar->naturalWidth());
            object.setProperty(name+"Grabbed",bar->isGrabbed());
            object.setProperty(name+"Floating",floating&&floating->isVisible());
            object.setProperty(name+"EmbeddedPeer",floating&&floating->hasEmbeddedPeer());
            object.setProperty(name+"TitleGrabbed",floating&&floating->isTitleDragging());
            appendBounds(name+"FloatingBounds",floating&&floating->isVisible()?paletteScreenBounds(*floating):IntRect{});
        }
    }
    bool importMidiPath(const juce::File& file,bool report=true) {
        try {
            const auto input=producer::formats::readFile(file.getFullPathName().toStdString());auto converted=producer::formats::importMidi(input,file.getFileNameWithoutExtension().toStdString());
            auto document=std::make_shared<ProducerDocument>(std::move(converted.segment),true);addDocument(std::move(document));
            if(report&&!converted.notices.empty()){juce::String message;for(const auto& line:converted.notices)message+=juce::String(line)+"\n";showNotice(desktop::MessageBoxIcon::information,"MIDI Import",message);}
            return true;
        }catch(const std::exception& e){error(e.what());return false;}
    }
    enum class ProjectOpenView { tree, firstDocument, collapsedTree };
    bool openPath(const juce::File& file,bool report=true,ProjectOpenView view=ProjectOpenView::tree) {
        if(file.hasFileExtension("mid;midi"))return importMidiPath(file,report);
        try {
            const auto path=std::filesystem::path(file.getFullPathName().toStdString());
            for(const auto& existing:documents)if(existing->path()==std::filesystem::absolute(path)){openDocument(existing);return true;}
            auto document=std::make_shared<ProducerDocument>(ProducerDocument::load(path));
            if(document->kind()==dm::Kind::project) {
                confirmProjectClose([this,path,view]{
                    try {
                        replaceProject(std::make_shared<project::Session>(project::Session::load(path)),view);
                    }catch(const std::exception& e){error(e.what());}
                });
            } else if(document->kind()==dm::Kind::wave&&(file.hasFileExtension("wav")||!document->root().find("guid"))){addDocument(std::make_shared<ProducerDocument>(dm::makeWaveDocument(document->root(),file.getFileNameWithoutExtension().toStdString()),true));}
            else addDocument(std::move(document));
            return true;
        }
        catch (const std::exception& e) { error(e.what()); return false; }
    }
    void restoreLastProject() {
        if(!applicationSettings.reopenLastProject)return;
        const auto path=viewSettings->getValue("last-project");
        if(path.isEmpty())return;
        try {
            if(juce::File::isAbsolutePath(path)&&juce::File(path).existsAsFile()){
                auto loaded=std::make_shared<project::Session>(project::Session::load(path.toStdString()));
                replaceProject(std::move(loaded),ProjectOpenView::collapsedTree);
                return;
            }
        }catch(const std::exception& e){juce::Logger::writeToLog("Previous Project could not be opened: "+juce::String(e.what()));}
        viewSettings->removeValue("last-project");
    }
    void focusOpenedProjectTree() {
        if (!projectTreeFocusPending) return;
        if (!desktop::NativeAppKitWindow::hasKeyWindow(mainContentView())) return;
        projectTreeFocusPending=false;
        if(tree.presentationVisible()&&rootItem&&rootItem->isSelected()&&!workspace.getActiveDocument())
            tree.focusTree();
    }
    void demo() { addDocument(std::make_shared<ProducerDocument>(dm::newSegment("Sequence Demo",true))); }
    bool auditionActiveDls(){
        try{
            const auto source=active();
            if(!source||source->kind()!=dm::Kind::dls)return false;
            const auto queries=dlsAuditionQueries();
            const auto view=dm::inspectDls(source->root(),&queries);
            const auto selected=std::find_if(view.regions.begin(),view.regions.end(),[&](const auto& region){
                return dm::dlsConditionAllows(region.condition)&&!view.waves[region.wave].mono.empty()&&
                    region.velocityLow<=96&&region.velocityHigh>=96;
            });
            if(selected==view.regions.end())return false;
            const auto key=std::clamp<int>(selected->unityNote,selected->keyLow,selected->keyHigh);
            auto samples=desktop::auditionDls(source->root(),selected->instrument,{},&queries);
            audio.audition({{0,1536,0,static_cast<std::uint8_t>(key),96}},std::move(samples),3072,{},playback.voiceLimit);
            return true;
        }catch(const std::exception& e){error(e.what());return false;}
    }
    bool auditionActiveWave(){
        const auto source=active();
        return source&&source->kind()==dm::Kind::wave&&auditionWaveFromStart(source);
    }
    void exportAudioPath(const juce::File& file,producer::music::Tick begin,producer::music::Tick end,double rate,
            std::function<void(bool)> done,bool split=false){
        try{
            if(!primaryDocument)throw std::runtime_error("Choose a Primary Segment for audio export");
            auto request=exportRequest(*primaryDocument,file,begin,end,rate);
            request.splitInstrumentOutputs=split;
            auto segment=primaryDocument->segment();
            auto scoreKey=desktop::playbackDocumentKey(request.source.root(),request.source.path());
            auto tempo=scoreTempo(primaryDocument);
            auto complete=[safe=Reference(this),request=std::move(request),done=std::move(done)]
                (auto rack,auto problem) mutable{
                if(!safe)return;
                try{
                    if(!problem.empty())throw std::runtime_error(problem);
                    request.instruments=std::move(rack);
                    if(request.instruments){
                        auto job=std::make_shared<desktop::AudioExportJob>(std::move(request));
                        safe->finishCommandLineExport(std::move(job),std::move(done));
                    }else done(desktop::exportAudio(request));
                }catch(const std::exception& e){juce::Logger::writeToLog(e.what());safe->error(e.what());done(false);}
            };
            if(pluginInstruments)pluginInstruments->prepareExport(rate,std::move(complete),std::move(segment),std::move(tempo),begin,std::move(scoreKey));
            else complete(std::shared_ptr<engine::InstrumentRack>{},std::string{});
        }catch(const std::exception& e){juce::Logger::writeToLog(e.what());error(e.what());if(done)done(false);}
    }
    void finishCommandLineExport(std::shared_ptr<desktop::AudioExportJob> job,std::function<void(bool)> done){
        using Stage=desktop::AudioExportJob::Stage;
        switch(job->stage()){
            case Stage::succeeded:done(true);return;
            case Stage::failed:
                try{job->rethrowFailure();}
                catch(const std::exception& failure){juce::Logger::writeToLog(failure.what());error(failure.what());}
                done(false);
                return;
            case Stage::cancelled:done(false);return;
            default:break;
        }
        juce::Timer::callAfterDelay(25,[safe=Reference(this),job=std::move(job),done=std::move(done)]() mutable{
            if(safe)safe->finishCommandLineExport(std::move(job),std::move(done));
        });
    }
    bool projectInstrumentsReady() const noexcept {return !pluginInstruments||pluginInstruments->ready();}
    bool playMusic(bool report = true,bool beginning = false,std::optional<std::uint64_t> recording={}) {
        if(halionProgramBrowser&&halionProgramBrowser->active())halionProgramBrowser->stopAudition();
        if(waitingForInstrumentPlay()){stopMusic(false,false);return false;}
        if(!projectInstrumentsReady()){
            if(!recording&&halionPrimary()&&!audio.primaryClockRunning()){
                queuedInstrumentPlay=InstrumentPlay{primaryDocument,primaryDocument->revision(),
                    halionStartPosition(primaryDocument,beginning),report,beginning};
                commands.commandStatusChanged();
                updateTransportDisplay();
                return true;
            }
            if(report)error("Project instruments are loading.");
            return false;
        }
        if(pluginInstruments){
            if(const auto why=pluginInstruments->defaultError();!why.empty()){
                if(report)error(why);
                return false;
            }
        }
        if(primaryStyle&&!recording)return playPrimaryStyle(report);
        if(!primaryDocument)return false;
        commitLoopComposition();
        if(noDefaultAudioPath()){
            if(beginning){
                const auto start=segmentStart(primaryDocument->segment());
                rememberCursor(primaryDocument,start);
                if(auto* view=viewFor(primaryDocument))view->revealStart(start);
            }
            return false;
        }
        transitionRequests.clear();
        try {
            const auto* view=currentView();
            const auto audition=view&&view->document==primaryDocument?view->wavePartAudition():std::nullopt;
            auto wave=prepareWaveStart(*primaryDocument,selectedWaveVariation,nullptr,audition);
            const auto& segment=primaryDocument->segment();
            std::optional<project::DocumentSnapshot> recomposed,afterLoop;
            if(!segment.signposts.empty()){
                const auto source=primaryDocument->snapshot();
                const auto catalog=desktop::snapshotCatalog(documents);
                auto& random=juce::Random::getSystemRandom();
                recomposed=desktop::recomposeSegment(source,segment,catalog,desktop::RecomposeWhen::play,
                    static_cast<std::uint32_t>(random.nextInt()));
                afterLoop=desktop::recomposeSegment(recomposed?*recomposed:source,segment,catalog,desktop::RecomposeWhen::loop,
                    static_cast<std::uint32_t>(random.nextInt()));
            }
            const bool auditionPatternDisplays=view&&view->document==primaryDocument&&
                std::ranges::any_of(segment.tracks,[](const auto& track){return track.classId==dm::patternTrackClass;});
            if(!updateAudio(true,true,&wave.selection,false,auditionPatternDisplays,
                recomposed?&*recomposed:nullptr,afterLoop?&*afterLoop:nullptr))return false;
            auto at=beginning?std::nullopt:std::optional(cursorFor(primaryDocument));
            // Clocktime Length uses the beginning. Clock Time Looping uses its reference Start.
            if(beginning&&!segment.clockLoop&&segment.referenceLength.value_or(0)>0)at=0;
            const auto source=primaryDocument;
            const auto start=halionStartPosition(source,beginning);
            const auto gmDelay=[safe=Reference(this),source,start,recording]{
                return safe&&!recording&&safe->pluginInstruments
                    ?safe->pluginInstruments->primeGmSounds(source->segment().bands,start):0;
            };
            auto launch=[safe=Reference(this),source,at,start,report,beginning,recording,auditionPatternDisplays,
                         wave=std::move(wave),recomposed=std::move(recomposed),afterLoop=std::move(afterLoop)]() mutable {
                if(!safe)return false;
                try{
                    if(!safe->audio.start(at,recording,beginning)){
                        if(recomposed||afterLoop)safe->audioRevision=UINT64_MAX;
                        safe->pendingLoopComposition.reset();
                        if(report){const auto why=safe->audio.stats().error;safe->error(why.empty()?"No audio output device":why);}
                        return false;
                    }
                    safe->transitionPosition.reset();
                    if(beginning){
                        safe->rememberCursor(source,start);
                        if(auto* view=safe->viewFor(source))view->revealStart(start);
                    }
                    safe->rememberWaveStart(*source,wave);
                    safe->keepActiveWaveSelection(wave.selection);
                    if(auditionPatternDisplays&&safe->activePatternAudition)
                        safe->patternAuditionHistory.insert_or_assign(source.get(),safe->activePatternAudition->history);
                    if(recomposed&&source->apply("Recompose on Play",[&](auto& root){root=recomposed->root();})){
                        if(safe->pendingLoopComposition)safe->pendingLoopComposition->revision=source->revision();
                        safe->refreshComposedPlayback(*source);
                    }
                    return true;
                }catch(const std::exception& e){if(report)safe->error(e.what());return false;}
            };
            const auto request=gmStartRequest+1;
            const auto revision=source->revision();
            auto launchPrepared=[safe=Reference(this),source,revision,start,beginning,request,report,launch](std::string problem) mutable {
                if(!safe||safe->gmStartRequest!=request)return;
                safe->pendingGmStart=false;
                safe->performanceNotice.clear();
                safe->commands.commandStatusChanged();
                if(!problem.empty()){
                    if(report)safe->error(problem);
                    return;
                }
                if(safe->primaryDocument==source&&source->revision()==revision&&!safe->audio.primaryClockRunning()&&
                    safe->halionStartPosition(source,beginning)==start)launch();
            };
            const auto& tempo=scoreTempo(source);
            const auto startSeconds=beginning&&segment.clockLoop?segment.referenceStart/10000000.0:tempo.seconds(start);
            const bool preparingHalion=pluginInstruments&&pluginInstruments->prepareBandPrograms(segment,tempo,startSeconds,
                desktop::playbackDocumentKey(source->root(),source->path()),
                [safe=Reference(this),request,gmDelay,launchPrepared](std::string problem) mutable {
                    if(!safe||safe->gmStartRequest!=request)return;
                    const auto wait=problem.empty()?gmDelay():0;
                    if(wait>0)
                        juce::Timer::callAfterDelay(wait,
                            [launchPrepared=std::move(launchPrepared)]() mutable{launchPrepared({});});
                    else launchPrepared(std::move(problem));
                });
            const auto delay=preparingHalion?0:gmDelay();
            if(preparingHalion){lastHalionPreload.reset();halionPreloadError.clear();}
            if(!preparingHalion&&!delay)return launch();
            pendingGmStart=true;
            gmStartRequest=request;
            performanceNotice=preparingHalion?"Loading HALion Programs…":"Loading HALion Sonic sounds…";
            commands.commandStatusChanged();
            if(!preparingHalion)
                juce::Timer::callAfterDelay(delay,[launchPrepared=std::move(launchPrepared)]() mutable{launchPrepared({});});
            return true;
        }catch(const std::exception& e){if(report)error(e.what());return false;}
    }
    void probeStartTick(producer::music::Tick tick){rememberCursor(primaryDocument,tick);}
    bool probeHalionKeyboard(std::uint32_t channel,producer::music::Tick tick){
        if(!halionPrimary()||!projectInstrumentsReady()||!lastHalionPreload||lastHalionPreload->position!=tick||
            halionPreloadError.isNotEmpty())return false;
        constexpr std::array<std::uint8_t,1> note{60};
        auditionSegmentPitches(*primaryDocument,channel,UINT32_MAX,note,tick);
        return true;
    }
    void transportDiagnostics(juce::DynamicObject& output) const {
        const auto timing=audio.transportPosition();
        output.setProperty("transportActive",timing.active());
        output.setProperty("projectInstrumentsReady",projectInstrumentsReady());
        if(pluginInstruments){
            if(const auto product=pluginInstruments->defaultHalion())
                output.setProperty("projectDefaultInstrument",desktop::halionPluginName(*product));
            const auto problem=pluginInstruments->defaultError();
            if(!problem.empty())output.setProperty("projectInstrumentError",juce::String(problem));
        }
        output.setProperty("waitingForInstrumentPlay",waitingForInstrumentPlay());
        output.setProperty("halionPreloading",halionPreloading);
        output.setProperty("countingIn",timing.phase==engine::TransportPhase::countingIn);
        output.setProperty("recording",bool(recordTake));
        output.setProperty("transportRun",static_cast<juce::int64>(timing.run));
        output.setProperty("transportLoops",static_cast<juce::int64>(timing.loops));
        output.setProperty("transportEndedNaturally",timing.phase==engine::TransportPhase::ended);
        output.setProperty("transportTick",static_cast<juce::int64>(timing.tick));
        output.setProperty("transportElapsed",timing.elapsed);
        output.setProperty("transportOffset",timing.offset);
        if(const auto& replaced=timing.replacedPrimary){
            output.setProperty("replacedPrimaryTick",static_cast<juce::int64>(replaced->tick));
            output.setProperty("replacedPrimaryElapsed",replaced->elapsed);
            output.setProperty("replacedPrimaryOffset",replaced->offset);
        }
        output.setProperty("cancelledCountInRemaining",timing.cancelledCountInRemaining);
        const auto fileOutput=audio.playingFileOutput();
        output.setProperty("activeFileOutputBuffers",fileOutput?static_cast<int>(fileOutput->buffers):0);
        output.setProperty("displayedElapsed",juce::String(mainStatus.caption(StatusField::elapsed)));
        output.setProperty("displayedOffset",juce::String(mainStatus.caption(StatusField::offset)));
        output.setProperty("displayedNote",juce::String(mainStatus.caption(StatusField::note)));
        if(const auto sourceTick=audio.transitionStatus().sourceTick)
            output.setProperty("transitionSourceTick",static_cast<juce::int64>(*sourceTick));
        output.setProperty("playCursor",followsTransportCursor());
        juce::Array<juce::var> primaryQueue;
        for(const auto& request:transitionRequests)if(request.cue){
            auto* cue=new juce::DynamicObject;
            cue->setProperty("name",juce::String(request.target->name()));
            cue->setProperty("token",static_cast<juce::int64>(request.token));
            cue->setProperty("phase",static_cast<int>(request.cue->status().phase));
            primaryQueue.add(juce::var(cue));
        }
        output.setProperty("primaryQueue",primaryQueue);
        if(auto* view=currentView()){
            const auto timeline=view->viewState();
            output.setProperty("timelineLeft",static_cast<juce::int64>(timeline.left));
            output.setProperty("timelineZoom",timeline.zoom);
            output.setProperty("verticalSegment",view->isVertical());
            output.setProperty("verticalPlaybackPages",timeline.verticalPages);
            if(view->isVertical()){
                output.setProperty("verticalOrigin",static_cast<juce::int64>(timeline.verticalOrigin));
                output.setProperty("verticalZoom",timeline.verticalZoom);
                if(const auto tick=view->playhead())
                    output.setProperty("verticalPlayhead",static_cast<juce::int64>(*tick));
            }
            output.setProperty("editCursor",static_cast<juce::int64>(timeline.cursor));
            output.setProperty("timelineAppKitKeyboardFocus",view->hasAppKitKeyboardFocus());
            output.setProperty("timelineNotePointer",view->notePointer());
            if(const auto playhead=view->playhead())output.setProperty("playhead",static_cast<juce::int64>(*playhead));
        }
        juce::Array<juce::var> rows;
        for(std::size_t index=0;index<secondarySlots.size();++index){
            const auto& slot=secondarySlots[index];
            if(!slot.toolbarRow)continue;
            const auto state=audio.secondaryStatus(index);
            auto* row=new juce::DynamicObject;
            row->setProperty("number",static_cast<int>(*slot.toolbarRow)+1);
            row->setProperty("name",juce::String(slot.previewName.empty()?slot.document->name():slot.previewName));
            row->setProperty("token",static_cast<juce::int64>(slot.token));
            row->setProperty("phase",state.launch.token==slot.token?static_cast<int>(state.launch.phase):0);
            row->setProperty("active",state.launch.token==slot.token&&state.active);
            row->setProperty("countingIn",state.launch.token==slot.token&&state.countingIn);
            row->setProperty("stopping",slot.stopping);
            row->setProperty("position",static_cast<juce::int64>(state.position));
            rows.add(juce::var(row));
        }
        output.setProperty("secondaryRows",rows);
        if(waveCapture){
            const auto captured=waveCapture->frames();
            output.setProperty("waveCaptureFrames",static_cast<juce::int64>(captured));
            if(captured)output.setProperty("waveCaptureStartFrame",static_cast<juce::int64>(waveCapture->startFrame()));
        }
        output.setProperty("waveCaptureResult",waveCaptureResult);
        output.setProperty("fileOutputStartFailed",fileOutputStartFailed);
        if(midiCapture)output.setProperty("midiCaptureStage",static_cast<int>(midiCapture->stage()));
        output.setProperty("midiCaptureResult",midiCaptureResult);
    }
    void scriptDiagnostics(juce::DynamicObject& output) const {
        output.setProperty("scriptCalls",static_cast<juce::int64>(scriptCallCount));
        output.setProperty("scriptErrors",static_cast<juce::int64>(scriptErrorCount));
        if(!lastScriptCall)return;
        const auto& last=*lastScriptCall;
        output.setProperty("scriptRoutine",juce::String(last.routine));
        output.setProperty("scriptTick",static_cast<juce::int64>(last.time));
        output.setProperty("scriptLogicalTick",static_cast<juce::int64>(last.logical));
        output.setProperty("scriptOutputFrame",static_cast<juce::int64>(last.outputFrame));
        output.setProperty("scriptLoop",static_cast<juce::int64>(last.loop));
        output.setProperty("scriptIssue",juce::String(last.error));
        if(!last.messages.empty())output.setProperty("scriptMessage",juce::String(last.messages.back()));
    }
    juce::String diagnosticPrimaryName() const {
        if(const auto ref=audio.referencedPrimary();ref&&audio.playing())return juce::String::fromUTF8(ref->name.c_str());
        if(const auto* script=displayedScriptPrimary(audio.transitionStatus());script&&audio.playing())
            return juce::String(script->name);
        if(playingStyle)return juce::String(playingStyle->music.name);
        if(const auto document=audioDocument.lock())return document->name();
        return {};
    }
    void stylePlayerDiagnostics(juce::DynamicObject& output) const {
        const auto* dialog = stylePlayerDialog_.get();
        if(!dialog||!dialog->isShowing())return;
        const auto bounds=dialog->screenBounds();
        output.setProperty("stylePlayerBounds",juce::Array<juce::var>{
            juce::roundToInt(bounds.x),juce::roundToInt(bounds.y),juce::roundToInt(bounds.width),juce::roundToInt(bounds.height)});
    }
    void performanceDemo() {
        auto root=dm::newSegment("Transport Load");dm::setSegmentSettings(root,{12288,0,0,0,UINT32_MAX});
        std::vector<std::size_t> tracks;for(const auto& t:dm::inspectSegment(root).tracks)if(t.classId==0xd2ac2886)tracks.push_back(t.index);
        for(unsigned i=1;i<8;++i)tracks.push_back(dm::addTrack(root,dm::TrackType::sequence));
        for(unsigned ch=0;ch<8;++ch){
            for(unsigned n=0;n<8;++n)dm::insertNote(root,tracks[ch],{0,12288,ch,static_cast<std::uint8_t>(48+(ch*8+n)%36),18});
            producer::music::Curve c;c.channel=ch;c.duration=0;c.shape=1;c.start=c.end=40;dm::insertCurve(root,tracks[ch],c);
        }
        addDocument(std::make_shared<ProducerDocument>(std::move(root),true));
    }
    bool performanceEdit(unsigned iteration) {
        if(!primaryDocument||!audio.playing())return false;
        const auto& s=primaryDocument->segment();if(s.notes.size()!=64)return false;auto n=s.notes[iteration%s.notes.size()];n.note.velocity=static_cast<std::uint8_t>(19+(iteration/64)%2);
        primaryDocument->apply("Load-test note edit",[&](auto& root){dm::changeNote(root,n.track,n.index,n.note);});refresh();
        if(iteration%8==0){primaryDocument->undo();refresh();primaryDocument->redo();refresh();}
        return true;
    }
    bool snapshot(const juce::File& file) {
        return desktop::NativeAppKitWindow::snapshot(mainContentView(), file.getFullPathName().toRawUTF8());
    }
    bool timelinePresentationStep(bool zoom, bool forward) {
        auto* timeline = currentView();
        if (!timeline || timeline->isVertical() || !timeline->hasNativeSequenceView()) return false;
        const auto before = timeline->viewState();
        if (zoom) timeline->zoomTime(forward);
        else timeline->scrollDirectEditor({}, forward ? -1.0f : 1.0f, 0, false);
        const auto after = timeline->viewState();
        return zoom ? after.zoom != before.zoom : after.left != before.left;
    }
    bool timelinePresentationPlayheadStep(bool forward, bool scroll) {
        auto* timeline = currentView();
        if (!timeline || timeline->isVertical() || !timeline->hasNativeSequenceView()) return false;
        const producer::music::Tick tick = forward ? 12288 : 3072;
        if (tick >= timeline->document->segment().length) return false;
        if (scroll && !timelinePresentationStep(false, forward)) return false;
        timelinePresentationPlayhead = tick;
        timeline->setPlayhead(tick);
        return true;
    }
    bool snapshotNativeSequence(const juce::File& file) {
        const auto* timeline=currentView();
        return timeline&&timeline->snapshotNativeSequence(file);
    }
    bool snapshotNativeWaveform(const juce::File& file) {
        const auto* wave=dynamic_cast<const WaveEditor*>(workspace.getActiveDocument());
        return wave&&wave->snapshotNativeWaveform(file);
    }
    bool snapshotProperties(const juce::File& file) const {
        if (waveItemWindow && waveItemWindow->isVisible())
            return waveItemWindow->snapshot(file);
        return propertiesWindow && propertiesWindow->isVisible() && propertiesWindow->snapshot(file);
    }
    bool snapshotScriptMessages(const juce::File& file) const {
        return messageWindow && file.getParentDirectory().createDirectory()
            && messageWindow->snapshot(file.getFullPathName().toRawUTF8());
    }
    bool snapshotHelp(const juce::File& file) const { return helpWindow && helpWindow->snapshot(file); }
    bool snapshotNewFileChoices(const juce::File& file) const {
        return newFileWindow && file.getParentDirectory().createDirectory()
            && newFileWindow->snapshot(file.getFullPathName().toRawUTF8());
    }
    bool snapshotNativeMenu(const juce::File& file) const {
        if (menu.snapshotPopup(file)) return true;
        if (waveCaptureMenu_ && waveCaptureMenu_->snapshot(file)) return true;
        if (propertySheet.snapshotBandPatchMenu(file)) return true;
        if (tree.snapshotContextMenu(file)) return true;
        const auto* active = workspace.getActiveDocument();
        if (const auto* editor = dynamic_cast<const Timeline*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const ScriptEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const ToolGraphEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const AudioPathEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const DlsEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const PatternEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const StyleEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const ChordMapEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const BandEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        if (const auto* editor = dynamic_cast<const WaveEditor*>(active))
            if (editor->snapshotContextMenu(file)) return true;
        return false;
    }
    bool snapshotSaveConfirmation(const juce::File& file) const {
        return documentSaveConfirmation && file.getParentDirectory().createDirectory()
            && documentSaveConfirmation->snapshot(file.getFullPathName().toRawUTF8());
    }
    bool snapshotFileOutputWarning(const juce::File& file) const {
        return fileOutputWarning && file.getParentDirectory().createDirectory()
            && fileOutputWarning->snapshot(file.getFullPathName().toRawUTF8());
    }
    bool snapshotApplicationWarning(const juce::File& file) const {
        return applicationWarning && file.getParentDirectory().createDirectory()
            && applicationWarning->snapshot(file.getFullPathName().toRawUTF8());
    }
    bool snapshotTrackChoices(const juce::File& file) const {
        return addTracksDialog && file.getParentDirectory().createDirectory()
            && addTracksDialog->snapshot(file.getFullPathName().toRawUTF8());
    }
    bool snapshotAddParameter(const juce::File& file) const {
        return addParameterDialog && file.getParentDirectory().createDirectory()
            && addParameterDialog->snapshot(file.getFullPathName().toRawUTF8());
    }
    bool snapshotPluginAssignment(const juce::File& file) const {
        return pluginInstruments && pluginInstruments->snapshotAssignment(file);
    }
    bool snapshotPluginParameters(const juce::File& file) const {
        return pluginInstruments && pluginInstruments->snapshotParameters(file);
    }
    bool snapshotGrooveEmbellishment(const juce::File& file) const {
        return nativeGrooveProperties&&propertiesWindow&&propertiesWindow->isVisible()&&propertiesWindow->shows(*nativeGrooveProperties)
            &&file.getParentDirectory().createDirectory()
            &&nativeGrooveProperties->snapshotEmbellishment(file.getFullPathName().toRawUTF8());
    }
    bool snapshotEchoCurveFrame(const juce::File& file) const {
        return nativeEchoCurveProperties&&propertiesWindow&&propertiesWindow->isVisible()
            &&propertiesWindow->shows(*nativeEchoCurveProperties)&&file.getParentDirectory().createDirectory()
            &&nativeEchoCurveProperties->snapshotFrame(file.getFullPathName().toRawUTF8());
    }
    bool snapshotSegmentLength(const juce::File& file) const {
        return propertySheet.snapshotSegmentLength(file);
    }
    bool snapshotMotifLength(const juce::File& file) const {
        return propertySheet.snapshotMotifLength(file);
    }
    bool snapshotStyleSeed(const juce::File& file) const {
        return propertySheet.snapshotStyleSeed(file);
    }
    bool snapshotClockTimeWarning(const juce::File& file) const {
        return nativeSegmentLoopProperties&&propertiesWindow&&propertiesWindow->isVisible()
            &&propertiesWindow->shows(*nativeSegmentLoopProperties)&&file.getParentDirectory().createDirectory()
            &&nativeSegmentLoopProperties->snapshotClockWarning(file.getFullPathName().toRawUTF8());
    }
    bool snapshotTextEntry(const char* title, const juce::File& file) const {
        return file.getParentDirectory().createDirectory() && textEntrySheet_.snapshot(title, file.getFullPathName().toRawUTF8());
    }
    bool snapshotExportRange(const juce::File& file) const {
        return file.getParentDirectory().createDirectory() &&
            exportRangeSheet_.snapshot(desktop::ExportRangeContent::title,file.getFullPathName().toRawUTF8());
    }
    bool snapshotDlsProfile(const juce::File& file) const {
        return dlsConditionTools.snapshotProfile(file);
    }
    bool snapshotScriptVariable(const juce::File& file) const {
        const auto* editor = dynamic_cast<const ScriptEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotVariableForm(file);
    }
    bool snapshotWaveStreaming(const juce::File& file) const {
        const auto* editor = dynamic_cast<const WaveEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotStreamingForm(file);
    }
    bool snapshotProjectChoice(const juce::File& file) const {
        if (stylePlayerDialog_ && stylePlayerDialog_->snapshot(file)) return true;
        if (file.getParentDirectory().createDirectory() && projectChoiceSheet_.snapshot(file.getFullPathName().toRawUTF8())) return true;
        const auto* active = workspace.getActiveDocument();
        if (const auto* editor = dynamic_cast<const AudioPathEditor*>(active))
            return editor->snapshotForm(file);
        if (const auto* editor = dynamic_cast<const ToolGraphEditor*>(active))
            return editor->snapshotToolProperties(file);
        if (const auto* editor = dynamic_cast<const ObjectGraphEditor*>(active))
            return editor->snapshotContentIdentifier(file) || editor->snapshotReferenceForm(file);
        return false;
    }
    bool snapshotSequenceController(const juce::File& file) const {
        const auto* view = currentView();
        return view && view->snapshotSequenceController(file);
    }
    bool snapshotMuteRemap(const juce::File& file) const {
        const auto* view = currentView();
        return view && view->snapshotMuteRemap(file);
    }
    bool snapshotNoteBatch(const juce::File& file) const {
        const auto* view = currentView();
        return view && view->snapshotNoteBatch(file);
    }
    bool snapshotNoteColour(const juce::File& file) const {
        return propertySheet.snapshotNoteColour(file);
    }
    bool snapshotQuantizeDivisions(const juce::File& file) const {
        const auto* view = currentView();
        return view && view->snapshotQuantizeDivisions(file);
    }
    bool snapshotDlsRegionWave(const juce::File& file) const {
        const auto* editor = dynamic_cast<const DlsEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotRegionWaveChoices(file);
    }
    bool snapshotDlsCollectionChoices(const juce::File& file) const {
        const auto* editor = dynamic_cast<const DlsEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotCollectionChoices(file);
    }
    bool snapshotChordMapChoices(const juce::File& file) const {
        const auto* editor = dynamic_cast<const ChordMapEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotDetailChoices(file);
    }
    bool snapshotWavePropertyPageChoices(const juce::File& file) const {
        const auto* editor = dynamic_cast<const WaveEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotPropertyPageChoices(file);
    }
    bool snapshotWaveTrackChoices(const juce::File& file) const {
        return waveTrackSheet && waveItemWindow && waveItemWindow->isVisible() && waveTrackSheet->snapshotChoices(file);
    }
    bool snapshotPlacementWaveSourceChoices(const juce::File& file) const {
        if (waveItemSheet && waveItemWindow && waveItemWindow->isVisible() && waveItemSheet->snapshotPlacementSourceChoices(file))
            return true;
        const auto* editor = dynamic_cast<const WaveTrackEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotPlacementSourceChoices(file);
    }
    bool snapshotWaveTrackDocumentChoices(const juce::File& file) const {
        const auto* editor = dynamic_cast<const WaveTrackEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotDocumentChoices(file);
    }
    bool snapshotStyleBands(const juce::File& file) const {
        const auto* editor = dynamic_cast<const StyleEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotBandChoices(file);
    }
    bool snapshotPatternChoices(const juce::File& file) const {
        const auto* editor = dynamic_cast<const PatternEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotChoices(file);
    }
    bool snapshotAudioPathChoices(const juce::File& file) const {
        const auto* editor = dynamic_cast<const AudioPathEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotChoices(file);
    }
    bool snapshotAudioPathPaletteDrag(const juce::File& file) const {
        const auto* editor = dynamic_cast<const AudioPathEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotPaletteDrag(file);
    }
    bool snapshotAudioPathEffectCellDrag(const juce::File& file) const {
        const auto* editor = dynamic_cast<const AudioPathEditor*>(workspace.getActiveDocument());
        return editor && editor->snapshotEffectCellDrag(file);
    }
    bool snapshotAlertChoices(const juce::File& file) const {
        if (propertiesWindow && file.getParentDirectory().createDirectory()) {
            const auto path = file.getFullPathName();
            if (nativeDlsRegionProperties && propertiesWindow->shows(*nativeDlsRegionProperties)
                && nativeDlsRegionProperties->snapshotChoices(path.toRawUTF8())) return true;
            if (nativeMotifBoundary && propertiesWindow->shows(*nativeMotifBoundary)
                && nativeMotifBoundary->snapshotChoices(path.toRawUTF8())) return true;
            if (nativeSegmentBoundaryProperties && propertiesWindow->shows(*nativeSegmentBoundaryProperties)
                && nativeSegmentBoundaryProperties->snapshotChoices(path.toRawUTF8())) return true;
            if (nativePatternTrackPart && propertiesWindow->shows(*nativePatternTrackPart)
                && nativePatternTrackPart->snapshotChoices(path.toRawUTF8())) return true;
        }
        if (ObjectGraphEditor::snapshotContainerFileChoices(file)) return true;
        if (metronomeOptionsWindow && file.getParentDirectory().createDirectory()
            && desktop::MetronomeOptionsWindow::snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (transitionOptionsWindow && file.getParentDirectory().createDirectory()
            && transitionOptionsWindow->snapshot(file.getFullPathName().toRawUTF8())) return true;
        if (scriptRoutineWindow && file.getParentDirectory().createDirectory()
            && scriptRoutineWindow->snapshot(file.getFullPathName().toRawUTF8())) return true;
        if (segmentTriggerWindow && file.getParentDirectory().createDirectory()
            && segmentTriggerWindow->snapshot(file.getFullPathName().toRawUTF8())) return true;
        if (performanceOptionsWindow && file.getParentDirectory().createDirectory()
            && performanceOptionsWindow->snapshot(file.getFullPathName().toRawUTF8())) return true;
        if (secondaryTools.snapshotOptions(file)) return true;
        if (dlsInstrumentDialog && dlsInstrumentDialog->snapshot(file.getFullPathName().toRawUTF8())) return true;
        if (file.getParentDirectory().createDirectory() && projectChoiceSheet_.snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (stylePlayerDialog_ && stylePlayerDialog_->snapshotClassicChoices(file)) return true;
        if (dlsConditionTools.snapshotProfileChoices(file)) return true;
        if (const auto* editor = dynamic_cast<const ScriptEditor*>(workspace.getActiveDocument());
            editor && editor->snapshotVariableChoices(file)) return true;
        if (const auto* editor = dynamic_cast<const WaveEditor*>(workspace.getActiveDocument());
            editor && editor->snapshotStreamingChoices(file)) return true;
        if (!propertiesWindow || !propertiesWindow->isVisible()) return false;
        if (nativeSignpostProperties && propertiesWindow->shows(*nativeSignpostProperties)
            && file.getParentDirectory().createDirectory()
            && nativeSignpostProperties->snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (nativeTimedTrackProperties && propertiesWindow->shows(*nativeTimedTrackProperties)
            && file.getParentDirectory().createDirectory()
            && nativeTimedTrackProperties->snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (nativeScriptProperties && propertiesWindow->shows(*nativeScriptProperties)
            && file.getParentDirectory().createDirectory()
            && nativeScriptProperties->snapshotLanguage(file.getFullPathName().toRawUTF8())) return true;
        if (nativeStyleReferenceProperties && propertiesWindow->shows(*nativeStyleReferenceProperties)
            && file.getParentDirectory().createDirectory()
            && nativeStyleReferenceProperties->snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (nativeParameterCurveProperties && propertiesWindow->shows(*nativeParameterCurveProperties)
            && file.getParentDirectory().createDirectory()
            && nativeParameterCurveProperties->snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (nativeEchoCurveProperties && propertiesWindow->shows(*nativeEchoCurveProperties)
            && file.getParentDirectory().createDirectory()
            && nativeEchoCurveProperties->snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (nativeCurveProperties && propertiesWindow->shows(*nativeCurveProperties)
            && file.getParentDirectory().createDirectory()
            && nativeCurveProperties->snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        if (nativeChordScaleProperties && propertiesWindow->shows(*nativeChordScaleProperties)
            && file.getParentDirectory().createDirectory()
            && nativeChordScaleProperties->snapshotChoices(file.getFullPathName().toRawUTF8())) return true;
        for(const auto& pane:nativePropertyRows)
            if(pane&&propertiesWindow->shows(*pane)&&file.getParentDirectory().createDirectory()
                &&pane->snapshotChoices(file.getFullPathName().toRawUTF8()))return true;
        if (nativeGrooveProperties && propertiesWindow->shows(*nativeGrooveProperties)
            && file.getParentDirectory().createDirectory()
            && nativeGrooveProperties->snapshotRepeat(file.getFullPathName().toRawUTF8())) return true;
        return scriptRoutineProperties.content
            && propertiesWindow->shows(*scriptRoutineProperties.content)
            && file.getParentDirectory().createDirectory()
            && scriptRoutineProperties.content->snapshotChoices(file.getFullPathName().toRawUTF8());
    }
    bool snapshotToolGraphPaletteDrag(const juce::File& file) const {
        const auto* graph = dynamic_cast<const ToolGraphEditor*>(workspace.getActiveDocument());
        return graph && graph->snapshotPaletteDrag(file);
    }
    bool snapshotTriggerChoices(const juce::File& file) const {
        if (segmentTriggerWindow && file.getParentDirectory().createDirectory()
            && segmentTriggerWindow->snapshot(file.getFullPathName().toRawUTF8())) return true;
        return propertiesWindow && propertiesWindow->isVisible() && triggerProperties.content
            && propertiesWindow->shows(*triggerProperties.content)
            && file.getParentDirectory().createDirectory()
            && triggerProperties.content->snapshotChoices(file.getFullPathName().toRawUTF8());
    }
    bool snapshotPChannelChoices(const juce::File& file) const {
        const auto* active = workspace.getActiveDocument();
        if (const auto* timeline = dynamic_cast<const Timeline*>(active)) return timeline->snapshotPChannelChoices(file);
        if (const auto* band = dynamic_cast<const BandEditor*>(active)) return band->snapshotPChannelChoices(file);
        if (const auto* graph = dynamic_cast<const ToolGraphEditor*>(active)) return graph->snapshotPChannelChoices(file);
        return false;
    }
    bool snapshotApplicationSettings(const juce::File& file) const {
        return settingsWindow && settingsWindow->snapshot(file);
    }
    bool snapshotGuid(const juce::File& file) const { return propertySheet.snapshotGuid(file); }
    void requestApplicationQuit() { quitApplication_(); }

    void requestQuit(std::function<void()> done) {
        confirmProjectClose([this,done=std::move(done)]() mutable {
            if(!exportJob&&!waveCapture&&!midiCapture){done();return;}
            if(exportJob)exportJob->cancel();
            if(waveCapture)finishWaveCapture();
            if(midiCapture)finishMidiCapture();
            quitAfterExport=std::move(done);
        },ProjectAction::quit);
    }

    juce::StringArray applicationMenuNames() {
        juce::StringArray names{ui("File"),ui("Edit"),ui("View"),ui("Add-Ins")};
        if(dynamic_cast<ChordMapEditor*>(workspace.getActiveDocument()))names.insert(3,ui("Chordmap"));
        if(workspace.getNumDocuments()>0)names.add(ui("Window"));
        names.add(ui("Help"));
        return names;
    }
    desktop::MenuModel createApplicationMenu(const juce::String& name) {
        desktop::MenuModel result;
        const auto add = [&](int id) { desktop::addMenuCommand(result, commands, id); };
        if(name==ui("File")) {
            const auto document=saveTarget();
            const auto addImport=[&]{
                desktop::MenuModel formats;
                desktop::addMenuCommand(formats, commands, importMidiFile,ui("MIDI File as Segment..."));
                desktop::addMenuCommand(formats, commands, importWaveFile,ui("Wave File as Wave Document..."));
                result.addSubMenu(ui("Import"),std::move(formats));
            };
            const auto addSaveDocument=[&]{
                if(document){
                    const auto file=documentFileName(*document);
                    desktop::addMenuCommand(result, commands, saveFile,ui("Save %s",file));
                    desktop::addMenuCommand(result, commands, saveAs,ui("Save %s As...",file));
                }else{
                    add(saveFile);add(saveAs);
                }
            };
            const auto addSaveProject=[&]{
                if(projectOpen)
                    desktop::addMenuCommand(result, commands, saveProject,ui("Save Project %s",juce::String(projectSession->name())));
                else
                    add(saveProject);
            };
            const bool containerInTree=document&&document->kind()==dm::Kind::container&&workspace.getNumDocuments()==0;
            const bool frontToolGraph=document&&document==active()&&document->kind()==dm::Kind::toolGraph;
            if(frontToolGraph){
                add(newFile);add(openProject);add(insertProjectFiles);result.addSeparator();
                addImport();result.addSeparator();
                addSaveDocument();
                result.addSeparator();
                addSaveProject();
                add(closeProject);
            }else if(document&&document->kind()==dm::Kind::wave){
                add(newFile);add(newProject);add(openProject);add(openFile);add(insertProjectFiles);result.addSeparator();
                addImport();result.addSeparator();
                addSaveDocument();
                result.addSeparator();
                addSaveProject();
                add(closeProject);result.addSeparator();add(exportMidiFile);add(exportAudioFile);
            }else{
                add(newProject);add(openProject);
                addSaveProject();
                add(closeProject);result.addSeparator();
                add(newFile);add(openFile);add(insertProjectFiles);addImport();add(exportMidiFile);add(exportAudioFile);result.addSeparator();
                if(!containerInTree)addSaveDocument();
            }
            if(!containerInTree){
                result.addSeparator();add(runtimeSaveAs);
                result.addSeparator();add(closeDocument);
            }
            if(frontToolGraph){
                result.addSeparator();add(newProject);add(openFile);add(exportMidiFile);add(exportAudioFile);
            }
            result.addSeparator();
            const auto safe=Reference(this);
            result.addItem(ui("Open Reference Project..."),[safe]{if(safe)safe->chooseReferenceProject();});
            for(const auto& reference:projectSession->referenceProjects())
                result.addItem(ui("Close Reference Project %s",juce::String(reference->name())),[safe,reference]{
                    if(safe)safe->confirmReferenceProjectClose(reference);
                });
            juce::Array<juce::File> available;
            juce::StringArray filenames;
            for(const auto& path:recentProjects){
                const juce::File file(path);
                if(!file.existsAsFile())continue;
                available.add(file);
                filenames.add(file.getFileName());
            }
            if(!available.isEmpty()){
                result.addSeparator();
                for(int i=0;i<available.size();++i){
                    const auto file=available[i];
                    const auto& name=filenames[i];
                    const auto label=filenames.indexOf(name,false,filenames.indexOf(name)+1)>=0?file.getFullPathName():name;
                    result.addItem(juce::String(i+1)+" "+label,[safe=Reference(this),file]{
                        if(safe)safe->openPath(file);
                    });
                }
                result.addSeparator();
            }
            add(quit);
        }
        if(name==ui("Edit")) {
            const auto addSettings=[&]{result.addSeparator();add(openSettings);};
            add(undo);add(redo);result.addSeparator();
            if(treeHasEditFocus()){
                for(int id:{editCut,editCopy,editPaste,editDelete})add(id);
                addSettings();
                return result;
            }
            if(const auto* pattern=dynamic_cast<PatternEditor*>(workspace.getActiveDocument());
               pattern&&pattern->isVariationChoices()){
                add(editCopy);add(editPaste);
                addSettings();
                return result;
            }
            if(dynamic_cast<WaveEditor*>(workspace.getActiveDocument())){
                for(int id:{editCut,editCopy,editPaste,editDelete,editSelectAll})add(id);
                addSettings();
                return result;
            }
            add(editCut);add(editCopy);
            if(workspace.getActiveDocument()==nullptr){
                add(editPaste);add(editDelete);
                addSettings();
                return result;
            }
            if(currentView()&&!currentView()->selectedWavePart()){
                desktop::MenuModel modes;
                desktop::addMenuCommand(modes, commands, editPaste,ui("Merge"));
                desktop::addMenuCommand(modes, commands, editPasteOverwrite,ui("Overwrite"));
                const bool canPaste=modes.containsAnyActiveItems();
                result.addSubMenu(ui("Paste"),std::move(modes),canPaste);
            }else {add(editPaste);add(editPasteOverwrite);}
            add(editSelectAll);
            result.addSeparator();desktop::MenuModel insert;
            for(int id:{editInsertNote,editInsertTempo,editInsertMeter,editInsertCurve,editInsertChord,editInsertSignpost,editInsertCommand,editInsertMarker,editInsertLyric,editInsertMute,editInsertParam,editInsertSegmentRef,editInsertStyleRef,editInsertScriptCall})desktop::addMenuCommand(insert, commands, id);
            desktop::MenuModel tracks;for(int id:{editAddSequence,editAddTempo,editAddMeter,editAddBands,editAddChord,editAddSignpost,editAddCommand,editAddMarker,editAddLyric,editAddMute,editAddParam,editAddSegmentRef,editAddStyleTrack,editAddScriptTrack})desktop::addMenuCommand(tracks, commands, id);
            const bool canInsertTrack=tracks.containsAnyActiveItems();
            insert.addSubMenu(ui("Track"),std::move(tracks),canInsertTrack);
            const bool canInsert=insert.containsAnyActiveItems();
            result.addSubMenu(ui("Insert"),std::move(insert),canInsert);add(editDelete);
            result.addSeparator();
            add(editAddTracks);add(editAddSequencePart);
            result.addSeparator();add(editQuantizeNotes);add(editQuantize);add(editVelocity);
            add(composeSegmentChords);
            add(assignAudioPath);
            addSettings();
        }
        if(name==ui("View")) {
            for(const auto& view : viewCommands) {
                if(!viewFeatureEnabled(view.id))continue;
                if(view.id==showPropertySheet)result.addSeparator();
                add(view.id);
                if(view.id==synthStatus){
                    add(toggleDefaultSynthesizerEditor);
                    add(toggleHalionMixer);
                }
            }
            result.addSeparator();
            add(toggleMainFullScreen);
            if(projectWasClosed)return result;
            result.addSeparator();
            if(workspace.getNumDocuments()>0){add(zoomIn);add(zoomOut);}
            auto* timeline=currentView();
            const bool segmentActive=timeline&&timeline->document->kind()==dm::Kind::segment;
            if(applicationSettings.verticalEnabled)
                result.addItem(ui("Vertical Segment (Experimental)"),segmentActive,
                    segmentActive&&timeline->isVertical(),
                    [safe=Reference(this)]{if(safe)safe->toggleVerticalSegment();});
            desktop::MenuModel transport;
            for(int id:{fromStart,play,stop,stopBoundary,stopBeat,stopMeasure,panic,recordMidi,midiOptions,playSecondary,stopSecondary,transition,defaultAudioPath})
                desktop::addMenuCommand(transport, commands, id);
            desktop::MenuModel variations;
            const auto addVariation = [&](int choice, const juce::String& label) {
                variations.addItem(label, true, selectedWaveVariation == choice,
                    [safe = Reference(this), choice] {
                        if (safe) safe->changeWaveVariation(choice);
                    });
            };
            addVariation(autoWaveVariation,ui("Auto"));
            for (int choice = 1; choice <= 32; ++choice) addVariation(choice, juce::String(choice));
            transport.addSubMenu(ui("Wave Variation"),std::move(variations),transitionRequests.empty());
            result.addSubMenu(ui("Transport"),std::move(transport));
        }
        if(name==ui("Chordmap")){
            if(auto* view=dynamic_cast<ChordMapEditor*>(workspace.getActiveDocument())){
                auto menu=view->chordMapMenu();
                return menu;
            }
        }
        if(name==ui("Add-Ins")){
            add(showScriptMessages);add(showStylePlayer);add(showPluginInstruments);
        }
        if(name==ui("Window")) {
            add(cascade);add(tile);add(tileVertically);result.addSeparator();
            add(closeAll);result.addSeparator();
            int number = 1;
            for (auto* editor : workspace.documentsFrontToBack()) {
                auto label = juce::String(number++) + " " + workspace.documentTitle(*editor);
                if (workspace.isMinimised(editor))
                    label += ui(" (Minimised)");
                result.addItem(label, true, editor == workspace.getActiveDocument(),
                    [safe = Reference(this), target = desktop::Workspace::DocumentReference(editor)] {
                        if (safe && target)
                            safe->activateWindowMenuEditor(*target);
                    });
            }
            result.addSeparator();add(minimiseChild);add(resizeChild);
        }
        if(name==ui("Help")){
            add(helpContents);result.addSeparator();add(about);
        }
        return result;
    }
    using WindowFocus = desktop::NativeAppKitWindow::FocusReturn;
    using FocusActivation = desktop::NativeAppKitWindow::FocusActivation;
    WindowFocus focusBeforeMenu() {
        auto restore = mainWindow_ ? mainWindow_->captureFocus() : WindowFocus{};
        if (!restore) return {};
        return [safe = Reference(this), active = desktop::Workspace::DocumentReference(workspace.getActiveDocument()),
                restore = std::move(restore)](FocusActivation activation) {
            return safe && safe->workspace.getActiveDocument() == static_cast<desktop::Workspace::Document*>(active)
                && restore(activation);
        };
    }
    static void restoreMenuFocus(WindowFocus target) {
        if (target) juce::MessageManager::callAsync([target = std::move(target)] {
            target(FocusActivation::preserveKeyWindow);
        });
    }
    void handleMenuActivation(bool active) {
        if(active)menuReturnFocus=focusBeforeMenu();
        else restoreMenuFocus(std::exchange(menuReturnFocus, {}));
    }
    void getAllCommands(juce::Array<int>& list)
    {
        const int ids[]{newFile,openFile,saveFile,saveAs,undo,redo,play,fromStart,stop,zoomIn,zoomOut,closeDocument,quit,about,newProject,openProject,saveProject,closeProject,cascade,tile,tileVertically,closeAll,stopBoundary,stopBeat,stopMeasure,panic,importMidiFile,exportMidiFile,midiOptions,recordMidi,exportAudioFile,playSecondary,stopSecondary,transition,composeSegmentChords,showStylePlayer,assignAudioPath,defaultAudioPath,showPluginInstruments};
        list.addArray(ids,static_cast<int>(std::size(ids)));for(int id=editCut;id<=editQuantizeNotes;++id)list.add(id);
        list.add(minimiseChild);list.add(resizeChild);list.add(closeChild);list.add(nextChild);
        list.add(showScriptMessages);
        list.add(helpContents);
        list.add(helpContext);
        list.add(insertProjectFiles);
        list.add(importWaveFile);
        list.add(runtimeSaveAs);
        list.add(openSettings);
        list.add(toggleMainFullScreen);
        list.add(toggleDefaultSynthesizerEditor);
        list.add(toggleHalionMixer);
        for(const auto& view : viewCommands)list.add(view.id);
        for(int row=0;row<desktop::SecondaryToolbar::shortcutRows;++row)list.add(firstSecondaryShortcut+row);
    }
    bool canZoomActiveDocument(bool in) const {
        const auto* dls=dynamic_cast<const DlsEditor*>(workspace.getActiveDocument());
        const auto* wave=dynamic_cast<const WaveEditor*>(workspace.getActiveDocument());
        const auto* timeline=currentView();
        return (dls&&dls->canZoomWave(in))||(wave&&wave->canZoom(in))||
            (timeline&&timeline->document->kind()==dm::Kind::segment);
    }
    void updateWorkspaceToolbar(bool playing) {
        workspaceTools.update({.properties=propertiesVisible(),.cascade=workspace.getNumDocuments()>0,
            .zoomIn=canZoomActiveDocument(true),.zoomOut=canZoomActiveDocument(false),.playing=playing,
            .projectOpen=projectOpen,.auxiliaryStop=showAuxiliaryStop});
        workspaceDock.setContentWidth(workspaceTools.contentWidth());
    }
    void getCommandInfo(int id,CommandDescription& info)
    {
        const auto addShortcut = [&](int code, int flags) {
            info.addDefaultKeypress({static_cast<char16_t>(code), (flags & shortcuts::shift) != 0,
                (flags & shortcuts::control) != 0, (flags & shortcuts::option) != 0, (flags & shortcuts::command) != 0});
        };
        if(isSecondaryShortcut(id)){
            const auto row=static_cast<std::size_t>(id-firstSecondaryShortcut);
            const auto title=ui("Play / Stop Secondary %s",juce::String(static_cast<int>(row)+1));
            info.setInfo(title,title,"Transport",0);
            const auto slot=secondaryEngineSlot(row);
            info.setActive(secondaryTools.isShowing()&&row<static_cast<std::size_t>(secondaryTools.rowCount())&&
                (slot?!secondarySlots[*slot].stopping:canStartSecondary(row)));
            addShortcut('1'+static_cast<int>(row),shortcuts::control|shortcuts::option);
            return;
        }
        if(const auto* view=findViewCommand(id)){
            const auto label=ui(view->label);
            info.setInfo(label,label,"View",0);
            info.setActive(view->preference!=nullptr&&viewFeatureEnabled(view->id));
            info.setTicked(id==showPropertySheet?propertiesVisible():viewVisible(*view));
            if(id==showPropertySheet)addShortcut(shortcuts::f11,0);
            if(id==treeToggle)addShortcut(shortcuts::f11,shortcuts::shift);
            return;
        }
        if(id==toggleDefaultSynthesizerEditor){
            const auto product=projectOpen&&pluginInstruments?pluginInstruments->defaultHalion():std::nullopt;
            const auto label=ui(!product?"Default Synthesizer Editor":
                *product==desktop::HalionProduct::sonic?"HALion Sonic 7 Editor":"HALion 7 Editor");
            info.setInfo(label,label,"View",0);
            info.setActive(product&&pluginInstruments->canToggleDefaultEditor());
            info.setTicked(product&&pluginInstruments->defaultEditorVisible());
            return;
        }
        if(id==toggleHalionMixer){
            const auto label=ui("HALion Mixer");
            info.setInfo(label,label,"View",0);
            info.setActive(projectOpen&&pluginInstruments&&pluginInstruments->defaultHalion());
            info.setTicked(halionMixer&&halionMixer->shown());
            return;
        }
        const auto d = target();
        bool text = tree.hasRenameFocus();
        if (const auto* wave = dynamic_cast<const WaveEditor*>(workspace.getActiveDocument()))
            text = text || wave->hasNativeInputFocus();
        if (const auto* wave = dynamic_cast<const WaveTrackEditor*>(workspace.getActiveDocument()))
            text = text || wave->hasNativeInputFocus();
        if (const auto* map = dynamic_cast<const ChordMapEditor*>(workspace.getActiveDocument()))
            text = text || map->hasNativeInputFocus();
        if (const auto* style = dynamic_cast<const StyleEditor*>(workspace.getActiveDocument()))
            text = text || style->hasNativeInputFocus();
        if (const auto* pattern = dynamic_cast<const PatternEditor*>(workspace.getActiveDocument()))
            text = text || pattern->hasNativeInputFocus();
        text = text || (waveItemSheet && waveItemSheet->hasNativeInputFocus())
                    || (waveTrackSheet && waveTrackSheet->hasNativeInputFocus());
        const auto* historyDocument=projectPropertiesSelected?&projectSession->project():d.get();
        if((id>=editCut&&id<=editInsertScriptCall)||id==editQuantizeNotes) {
            const char* names[]{"Cut","Copy","Paste","Paste Overwrite","Delete","Select All","Quantize to Snap","Edit Velocity...","Insert Tempo","Insert Time Signature","Insert Controller","Sequence","Tempo","Time Signature","Band","Chord","Insert Chord","SignPost","Insert SignPost","Command","Insert Command","Marker","Insert Marker","Lyric","Insert Lyric","Mute","Insert Mute Event","Param","Insert Parameter Curve","Segment Trigger","Insert / Assign Segment Trigger","Style","Insert / Assign Style Reference","Script","Insert Script Routine"};
            const auto* name=id==editQuantizeNotes?"Quantize...":names[id-editCut];
            auto* activeEditor=workspace.getActiveDocument();
            const auto* pattern=dynamic_cast<PatternEditor*>(activeEditor);
            const bool treeEdit=treeHasEditFocus();
            if(!treeEdit&&pattern&&pattern->isVariationChoices()){
                if(id==editCopy)name="Copy Row(s)";
                if(id==editPaste)name="Paste Row(s)";
            }
            const auto label=ui(name);
            info.setInfo(label,label,"Sequence",0);
            if(id==editCut)addShortcut('x',shortcuts::command);
            if(id==editCopy)addShortcut('c',shortcuts::command);
            if(id==editPaste)addShortcut('v',shortcuts::command);
            if(id==editPasteOverwrite)addShortcut('v',shortcuts::command|shortcuts::shift);
            if(id==editSelectAll)addShortcut('a',shortcuts::command);
            if(id==editDelete){addShortcut(shortcuts::deleteForward,0);addShortcut(shortcuts::backspace,0);}
            if(id==editCut)addShortcut('x',shortcuts::control);
            if(id==editCopy)addShortcut('c',shortcuts::control);
            if(id==editPaste)addShortcut('v',shortcuts::control);
            if(id==editSelectAll)addShortcut('a',shortcuts::control);
            if(id==editQuantizeNotes)addShortcut('q',shortcuts::control);
            if(id==editVelocity)addShortcut('l',shortcuts::control);
            if(treeEdit&&isTreeClipboardCommand(id))info.setActive(canEditTree(id));
            else if(const auto* item=selectedMotifTreeItem())info.setActive(canEditTreeMotif(id,item->motifIndex));
            else if(treeEdit&&id==editDelete)info.setActive(false);
            else if(auto* wave=dynamic_cast<WaveEditor*>(activeEditor))info.setActive(!text&&wave->canPcmCommand(id,clipboard));
            else if(auto* dls=dynamic_cast<DlsEditor*>(activeEditor))info.setActive(!text&&dls->canPcmCommand(id,clipboard));
            else if(pattern)info.setActive(!text&&pattern->canCommand(id));
            else {auto* view=currentView();info.setActive(!text&&view&&view->document==d&&view->canCommand(id,clipboard));}
            return;
        }

        juce::String title;
        switch(id) {
            case newProject:title="New Project...";addShortcut('n',shortcuts::command|shortcuts::shift);break;
            case openProject:title="Open Project...";break;
            case saveProject:title="Save Project";addShortcut('s',shortcuts::command|shortcuts::shift);break;
            case closeProject:title=projectOpen?ui("Close Project %s",juce::String(projectSession->name())):ui("Close Project");break;
            case cascade:title="Cascade";break;
            case tile:title="Tile Horizontally";break;
            case tileVertically:title="Tile Vertically";break;
            case minimiseChild:title="Minimise Child";break;
            case resizeChild:title=workspace.isMaximised()?"Restore Child":"Maximise Child";break;
            case closeChild:title="Close Child";addShortcut(shortcuts::f4,shortcuts::control);break;
            case nextChild:title="Next Window";addShortcut(shortcuts::f6,shortcuts::control);break;
            case closeAll:title="Close All";break;
            case newFile:title="New Files...";addShortcut('n',shortcuts::command);break;
            case editAddTracks:
                title="Add Track(s)...";
                addShortcut(shortcuts::insert,shortcuts::control);
                addShortcut('t',shortcuts::command|shortcuts::shift);
                break;
            case editAddSequencePart:
                title=currentView()&&currentView()->selectedPatternPart()?"Add Pattern Part(s)...":"Add Sequence Part(s)...";
                addShortcut(shortcuts::insert,shortcuts::control|shortcuts::shift);
                break;
            case editInsertNote:title="Insert Note";break;
            case openFile:title="Open...";addShortcut('o',shortcuts::command);break;
            case insertProjectFiles:title="Insert Files into Project...";addShortcut('i',shortcuts::control);break;
            case importMidiFile:title="Import MIDI File...";addShortcut('i',shortcuts::command);break;
            case importWaveFile:title="Import Wave File...";break;
            case exportMidiFile:title="Export MIDI File...";addShortcut('e',shortcuts::command|shortcuts::shift);break;
            case exportAudioFile:title="Export Audio...";addShortcut('e',shortcuts::command|shortcuts::option);break;
            case saveFile:title="Save File";addShortcut('s',shortcuts::command);break;
            case saveAs:title="Save As...";addShortcut('s',shortcuts::command|shortcuts::option);break;
            case runtimeSaveAs:title="Runtime Save As...";break;
            case undo:
                title=historyDocument&&!historyDocument->undoLabel().empty()
                    ?ui("Undo %s",juce::String(std::string(historyDocument->undoLabel()))):ui("Undo");
                addShortcut('z',shortcuts::command);
                addShortcut('z',shortcuts::control);
                break;
            case redo:
                title=historyDocument&&!historyDocument->redoLabel().empty()
                    ?ui("Redo %s",juce::String(std::string(historyDocument->redoLabel()))):ui("Redo");
                addShortcut('z',shortcuts::command|shortcuts::shift);
                addShortcut('y',shortcuts::control);
                break;
            case play:title="Play / Stop";addShortcut(shortcuts::space,0);break;
            case fromStart:title="Play From Start";break;
            case stop:title="Stop Immediately";break;
            case stopBoundary:title="Stop at Boundary";break;
            case stopBeat:title="Stop at Next Beat";break;
            case stopMeasure:title="Stop at Next Measure";break;
            case playSecondary:title="Play Secondary";break;
            case stopSecondary:title="Stop Secondary";break;
            case transition:title="Transition...";break;
            case composeSegmentChords:title="Compose Chords...";break;
            case showStylePlayer:title="StylePlayer...";break;
            case showPluginInstruments:title="Plug-in Instruments...";info.setActive(projectOpen);break;
            case showScriptMessages:title="Message Window";break;
            case assignAudioPath:title="Assign AudioPath...";break;
            case defaultAudioPath:title="Default AudioPath...";break;
            case midiOptions:title="MIDI/Performance Options...";break;
            case openSettings:
                title="Settings...";
                addShortcut(',',shortcuts::command);
                break;
            case recordMidi:title="Record MIDI";addShortcut('r',shortcuts::control);break;
            case panic:title="Panic (All Notes Off)";addShortcut(shortcuts::escape,0);break;
            case zoomIn:title="Zoom In";break;
            case zoomOut:title="Zoom Out";break;
            case toggleMainFullScreen: {
                const auto window = desktop::NativeAppKitWindow::status(mainContentView());
                title = window && window->fullScreen ? "Exit Full Screen" : "Enter Full Screen";
                addShortcut('f', shortcuts::control | shortcuts::command);
                const auto label = ui(title);
                info.setInfo(label, label, "Producer", 0);
                info.setActive(window && !window->minimised && !desktop::NativeAppKitWindow::viewBlockedByModal(mainContentView()));
                return;
            }
            case closeDocument:title="Close";addShortcut('w',shortcuts::command);break;
            case quit:title="Quit";addShortcut('q',shortcuts::command);break;
            case helpContents:title="Contents";break;
            case helpContext:title="Context Help";addShortcut(shortcuts::f1,0);break;
            case about:title="About DirectMusic Producer...";break;
            default:break;
        }
        int flags = 0;
        const auto label=ui(title);
        info.setInfo(label,label,"Producer",flags);
        if(id==saveProject||id==closeProject||id==insertProjectFiles)info.setActive(projectOpen);
        if(id==saveFile||id==saveAs) info.setActive(saveTarget()!=nullptr);
        if(id==closeDocument)info.setActive(workspace.getActiveDocument()!=nullptr||propertiesHasFocus()||messagesHaveFocus()||helpHasFocus());
        if(id==minimiseChild||id==resizeChild||id==closeChild||id==nextChild)info.setActive(workspace.getActiveDocument()!=nullptr);
        if(id==zoomIn||id==zoomOut)info.setActive(canZoomActiveDocument(id==zoomIn));
        if(id==editAddTracks)info.setActive(!text&&currentView()&&currentView()->document->kind()==dm::Kind::segment);
        if(id==editAddSequencePart||id==editInsertNote){
            if(const auto* pattern=dynamic_cast<PatternEditor*>(workspace.getActiveDocument());pattern&&id==editInsertNote)
                info.setActive(!text&&pattern->document==d&&pattern->canCommand(id));
            else info.setActive(!text&&currentView()&&currentView()->document==d&&currentView()->canCommand(id,clipboard));
        }
        if(id==exportMidiFile||id==exportAudioFile)info.setActive(d&&d->kind()==dm::Kind::segment&&(id!=exportAudioFile||(!exportJob&&!preparingPluginExport)));
        if(id==runtimeSaveAs)info.setActive(canExportRuntime(saveTarget()));
        if(id==undo||id==redo){
            const auto* style=dynamic_cast<StyleEditor*>(workspace.getActiveDocument());
            const auto* script=dynamic_cast<ScriptEditor*>(workspace.getActiveDocument());
            const bool documentHistory=!text||(style&&style->document.get()==historyDocument&&style->hasCommittedTempoFocus())||
                (script&&script->document.get()==historyDocument&&script->hasSourceFocus());
            info.setActive(documentHistory&&historyDocument&&(id==undo?historyDocument->canUndo():historyDocument->canRedo()));
        }
        if(id==play||id==fromStart)info.setActive((hasPlayableTransportTarget()||
            (id==play&&audio.playing())||(id==fromStart&&showClosedProjectStop))&&!text);
        if(id==stop)info.setActive(waitingForInstrumentPlay()||audio.playing()||audio.auditioning()||hasSecondaries()||pendingScriptPrimary.has_value());
        if(id==stopBoundary)info.setActive(audio.primaryClockRunning()||waveTransportAuditioning());
        if(id==stopBeat||id==stopMeasure)info.setActive(audio.primaryClockRunning());
        if(id==panic)info.setActive(!text);
        if(id==midiOptions)info.setActive(!recordTake);
        if(id==recordMidi)info.setActive(!text&&(recordTake||(!primaryStyle&&waveTransport.document.expired()&&chordMapTransport.expired()&&
            transitionRequests.empty()&&transportDocument()&&midiRecordingInputReady())));
        if(id==playSecondary)info.setActive(canStartSecondary(selectedSecondaryRow));
        if(id==stopSecondary)info.setActive(secondaryEngineSlot(selectedSecondaryRow).has_value());
        if(id==transition)info.setActive(canTransition());
        if(id==composeSegmentChords)info.setActive(canComposeChords());
        if(id==assignAudioPath)info.setActive(d&&d->kind()==dm::Kind::segment);
        if(id==showStylePlayer)info.setActive(!recordTake);
        if(id==showScriptMessages)info.setTicked(messageWindow&&messageWindow->isVisible());
        if(id==fromStart&&recordTake)info.setActive(false);
        if(id==cascade||id==tile||id==tileVertically||id==closeAll)info.setActive(workspace.getNumDocuments()>0);
    }
    bool perform(const InvocationInfo& invocation)
    {
        if(invocation.commandID==toggleDefaultSynthesizerEditor)
            return projectOpen&&pluginInstruments&&pluginInstruments->toggleDefaultEditor();
        if(invocation.commandID==toggleHalionMixer)return toggleHalionMixerWindow();
        if(invocation.commandID==openSettings){
            showApplicationSettings();
            return true;
        }
        if(invocation.commandID==helpContents||invocation.commandID==helpContext){
            openHelp(invocation.commandID==helpContext);
            commands.commandStatusChanged();
            return true;
        }
        commitLoopComposition();
        if(isSecondaryShortcut(invocation.commandID)){
            toggleSecondaryRow(static_cast<std::size_t>(invocation.commandID-firstSecondaryShortcut),false);
            return true;
        }
        if(const auto* view=findViewCommand(invocation.commandID)){
            if(!view->preference||!viewFeatureEnabled(view->id))return false;
            if(view->id==showPropertySheet){
                const bool visible=propertiesVisible();
                if(!visible){
                    const auto selected=propertyTarget.lock();
                    if(fileProperties.expired()&&(!selected||selected->kind()!=dm::Kind::wave)&&
                       showSelectedWaveProperties(currentView(),true))return true;
                }
                setViewVisible(showPropertySheet,!visible);
                return true;
            }
            setViewVisible(view->id,!viewVisible(*view));
            return true;
        }
        if((invocation.commandID>=editCut&&invocation.commandID<=editInsertScriptCall)||
           invocation.commandID==editQuantizeNotes) {
            try{
                const auto id=invocation.commandID;
                auto* activeEditor=workspace.getActiveDocument();
                const bool treeEdit=treeHasEditFocus();
                if(treeEdit&&isTreeClipboardCommand(id))editTree(id);
                else if(const auto* item=selectedMotifTreeItem())editTreeMotif(id,item->motifOwner,item->motifIndex);
                else if(treeEdit&&id==editDelete)return false;
                else {
                    if(id==editCut||id==editCopy){
                        CommandDescription info(id);
                        getCommandInfo(id,info);
                        if((info.flags&CommandDescription::isDisabled)==0){
                            cancelProjectFilePaste();
                            treeClipboard.reset();
                        }
                    }
                    if(auto* wave=dynamic_cast<WaveEditor*>(activeEditor))wave->performPcmCommand(id,clipboard);
                    else if(auto* dls=dynamic_cast<DlsEditor*>(activeEditor))dls->performPcmCommand(id,clipboard);
                    else if(auto* pattern=dynamic_cast<PatternEditor*>(activeEditor))pattern->perform(id);
                    else if(auto* view=currentView())view->perform(id,clipboard);
                }
            }
            catch(const std::exception& e){error(e.what());}commands.commandStatusChanged();return true;
        }
        switch(invocation.commandID) {
            case newProject:confirmProjectClose([this]{showNewProject();});break;
            case closeProject:confirmProjectClose([this]{replaceProject(nullptr);},ProjectAction::close);break;
            case openProject:chooseOpen();break;
            case saveProject:saveProjectFromCommand();break;
            case cascade:arrangeChildWindows(desktop::Workspace::Arrangement::cascade);break;
            case tile:arrangeChildWindows(desktop::Workspace::Arrangement::horizontal);break;
            case tileVertically:arrangeChildWindows(desktop::Workspace::Arrangement::vertical);break;
            case minimiseChild:workspace.minimiseActive();break;
            case resizeChild:workspace.toggleActiveSize();break;
            case toggleMainFullScreen:
                return desktop::NativeAppKitWindow::toggleFullScreen(mainContentView());
            case closeChild:closeActiveEditor();break;
            case nextChild:activateNextChild();break;
            case closeAll:
                if(flushScripts())workspace.closeAllDocumentsAsync(true,{});
                break;
            case newFile:showNewFiles();break;
            case editAddTracks:if(auto* view=currentView())showAddTracks(view->document);break;
            case editAddSequencePart:case editInsertNote:
                if(auto* view=currentView())try{
                    const auto wave=view->selectedWavePart();
                    if(invocation.commandID==editAddSequencePart&&wave
                        &&invocation.invocationMethod==InvocationInfo::fromKeyPress)
                        showAddWavePart(view->document,wave->track);
                    else view->perform(invocation.commandID,clipboard);
                }catch(const std::exception& e){error(e.what());}
                else if(auto* pattern=dynamic_cast<PatternEditor*>(workspace.getActiveDocument());
                        pattern&&invocation.commandID==editInsertNote)
                    pattern->perform(invocation.commandID);
                break;
            case openFile:chooseOpen();break;
            case insertProjectFiles:chooseInsertProjectFiles();break;
            case importMidiFile:chooseMediaImport(true);break;
            case importWaveFile:chooseMediaImport(false);break;
            case exportMidiFile:chooseMidiExport();break;
            case exportAudioFile:chooseAudioExport();break;
            case composeSegmentChords:showComposeChords();break;
            case showStylePlayer:openStylePlayer();break;
            case showPluginInstruments:projectPluginInstruments().show();break;
            case showScriptMessages:
                if(messageWindow&&messageWindow->isVisible())messageWindow->closeButtonPressed();
                else openScriptMessages();
                break;
            case assignAudioPath:showAudioPathAssignment(target());break;
            case defaultAudioPath:
                setViewVisible(transportOptions,true);
                transportTools.showAudioPaths();
                break;
            case saveFile:save(false);break;
            case saveAs:save(true);break;
            case runtimeSaveAs:if(const auto owner=saveTarget())exportRuntimeDocument(owner);break;
            case undo:if(flushScripts()){
                if(projectPropertiesSelected){if(projectSession->undoProjectEdit()){restoreProjectInstruments();refresh();}break;}
                const auto document=target();
                const auto label=document?std::string_view(document->undoLabel()):std::string_view{};
                // A playback control keeps the cut pending until focus returns to editing.
                const bool playbackControlFocus =
                    workspaceTools.hasPlaybackControlFocus()||transportControls.hasPlaybackControlFocus();
                if(label==Timeline::cutSegmentTriggerLabel&&invocation.invocationMethod==InvocationInfo::fromKeyPress&&playbackControlFocus)
                    break;
                const bool showAudioPath=label=="Move Parameter Curve"||
                    (label==Timeline::flipParameterCurvesVerticallyLabel&&viewVisible(showPropertySheet))||
                    scriptHistoryShowsAudioPath(document.get(),label);
                const bool triggerEdit=label==Timeline::cutSegmentTriggerLabel||
                    label==Timeline::pasteSegmentTriggerLabel||label==Timeline::overwriteSegmentTriggerLabel;
                clearTargetSelection(document&&isPatternTrackPropertyEdit(document->undoLabel()),!showAudioPath&&!triggerEdit);
                edit([this,document,showAudioPath,triggerEdit](auto& d) {
                const bool loopSearch=d.kind()==dm::Kind::wave&&d.undoLabel()=="Find Best Loop End";
                if(!projectSession->undo(d))return;
                if(triggerEdit)
                    if(auto* view=viewFor(document))view->segmentTriggerEditUndone();
                if(d.kind()==dm::Kind::wave){
                    updateWaveReferenceLoops(target());
                    if(loopSearch)if(auto* view=dynamic_cast<WaveEditor*>(workspace.getActiveDocument());view&&view->document.get()==&d)
                        view->recenterAfterLoopSearchUndo();
                }
                if(showAudioPath&&dm::embeddedAudioPath(d.root()))
                    if(auto* view=currentView();view&&view->document.get()==&d){
                        view->focusEditor();
                        setEmbeddedAudioPathProperties(view->document);
                    }
            });}break;
            case redo:if(flushScripts()){
                if(projectPropertiesSelected){if(projectSession->redoProjectEdit()){restoreProjectInstruments();refresh();}break;}
                const auto document=target();
                const bool showAudioPath=document&&scriptHistoryShowsAudioPath(document.get(),document->redoLabel());
                clearTargetSelection(document&&isPatternTrackPropertyEdit(document->redoLabel()),!showAudioPath);
                edit([this,document,showAudioPath](auto& d) {
                if(!projectSession->redo(d))return;
                if(d.kind()==dm::Kind::wave)updateWaveReferenceLoops(target());
                if(showAudioPath){
                    currentView()->focusEditor();
                    setEmbeddedAudioPathProperties(document);
                }
            });}break;
            case play:
                if(audio.primaryClockRunning())stopMusic();
                else if(const auto wave=waveTransport.document.lock()){
                    if(waveTransportAuditioning())stopWaveAudition();
                    else auditionWaveFromStart(wave,waveTransport.poolWave);
                }else if(chordMapTransport.expired())playMusic();
                break;
            case fromStart:
                if(showClosedProjectStop){stopMusic();break;}
                if(!audio.primaryClockRunning())if(const auto wave=waveTransport.document.lock()){
                    if(waveTransportAuditioning())stopWaveAudition();
                    else auditionWaveFromStart(wave,waveTransport.poolWave);
                    break;
                }
                if(audio.primaryClockRunning()||chordMapTransport.expired())playMusic(true,true);
                break;
            case stop:if(waveAudition)stopWaveAudition();else stopMusic();break;
            case stopBoundary:
                if(!audio.primaryClockRunning()&&waveTransportAuditioning())stopWaveAudition();
                else audio.stopAt(engine::StopMode::configured,true);
                break;
            case stopBeat:audio.stopAt(producer::engine::StopMode::beat);break;
            case stopMeasure:audio.stopAt(producer::engine::StopMode::measure);break;
            case playSecondary:startSecondary(selectedSecondaryRow);break;
            case stopSecondary:stopSecondaryRow(selectedSecondaryRow,true);break;
            case transition:showTransition();break;
            case panic:stopMusic(true);break;
            case midiOptions:showMidiOptions();break;
            case recordMidi:toggleRecording();break;
            case zoomIn:case zoomOut:
                if(auto* view=currentView())view->zoomTime(invocation.commandID==zoomIn);
                else if(auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument()))dls->zoomWave(invocation.commandID==zoomIn);
                else if(auto* wave=dynamic_cast<WaveEditor*>(workspace.getActiveDocument()))wave->zoom(invocation.commandID==zoomIn);
                break;
            case closeDocument:
                if(helpHasFocus())helpWindow->closeButtonPressed();
                else if(messagesHaveFocus())messageWindow->closeButtonPressed();
                else if(propertiesHasFocus())setViewVisible(showPropertySheet,false);
                else closeActiveEditor();
                break;
            case quit:requestApplicationQuit();break;
            case about:showNotice(desktop::MessageBoxIcon::information,"DirectMusic Producer","macOS reconstruction\nC++20 / JUCE 9\nOriginal-style authoring, under development.");break;
            default:return false;
        }
        commands.commandStatusChanged(); return true;
    }
    bool mainWindowKey(desktop::NativeAppKitWindow::KeyAction key) {
        using Key = desktop::NativeAppKitWindow::KeyAction;
        switch (key) {
            case Key::contextHelp:
                return perform(InvocationInfo(helpContext));
            case Key::editMenu:
                menu.showMenu(inWindowMenuNames().indexOf(ui("Edit")));
                return true;
            case Key::nextDocument:
                return activateNextChild();
        }
        return false;
    }
    bool activateNextChild() {
        auto* active=workspace.getActiveDocument();
        if(!active)return false;
        const int count=workspace.getNumDocuments();
        int current=0;
        while(current<count&&workspace.getDocument(current)!=active)++current;
        for(int offset=1;offset<count;++offset){
            auto* next=workspace.getDocument((current+offset)%count);
            if(!workspace.isMinimised(next)){
                activateWindowMenuEditor(*next);
                break;
            }
        }
        return true;
    }
    desktop::MenuModel createChildWindowMenu() {
        desktop::MenuModel popup;
        if (!workspace.isMaximised() || workspace.getActiveDocument() == nullptr) return popup;
        using Item = desktop::MenuModel::Item;
        const auto addCommand = [this, &popup](Item item) {
            desktop::bindMenuCommand(item, commands);
            popup.addItem(std::move(item));
        };
        auto restore = Item{ui("Restore")}.setID(resizeChild);
        auto minimise = Item{ui("Minimise")}.setID(minimiseChild);
        auto maximise = Item{ui("Maximise")}.setID(unavailableMaximiseChild).setEnabled(false);
        auto close = Item{ui("Close")}.setID(closeChild);
        addCommand(std::move(restore));
        popup.addItem(1,ui("Move"),false);
        popup.addItem(2,ui("Size"),false);
        addCommand(std::move(minimise));
        popup.addItem(std::move(maximise));
        popup.addSeparator();
        close.shortcutKeyDescription = "Ctrl+F4";
        addCommand(std::move(close));
        popup.addSeparator();
        auto next = Item{ui("Next Window")}.setID(nextChild);
        next.shortcutKeyDescription = "Ctrl+F6";
        addCommand(std::move(next));
        return popup;
    }
    ProjectItem::Glyph activeChildGlyph() const {
        using Glyph=ProjectItem::Glyph;
        const auto* child=workspace.getActiveDocument();
        if(dynamic_cast<const ReferenceSegmentPreview*>(child))return Glyph::segment;
        if(dynamic_cast<const BandEditor*>(child))return Glyph::instrument;
        if(dynamic_cast<const PatternEditor*>(child))return Glyph::pattern;
        if(dynamic_cast<const AudioPathEditor*>(child))return Glyph::audioPath;
        if(dynamic_cast<const ObjectGraphEditor*>(child))return Glyph::folder;
        if(dynamic_cast<const ToolGraphEditor*>(child))return Glyph::document;
        if(const auto* editor=dynamic_cast<const DocumentEditor*>(child)){
            const auto found=treeDocuments.find(editor->document.get());
            if(found!=treeDocuments.end()&&found->second->getGlyph()!=Glyph::none)return found->second->getGlyph();
        }
        return Glyph::document;
    }
    void updateChildWindowMenuGlyph() {
        if (workspace.isMaximised()) menu.setChildWindowGlyph(activeChildGlyph());
    }
    void resized()
    {
        const bool hasMaximisedChild=workspace.isMaximised();
        menu.place(mainContentView(),{0,0,getWidth(),20},true);
        menu.setChildControlsVisible(hasMaximisedChild);
        int y=menu.getBottom();
        updateVerticalSegmentToolbar();
        updateWorkspaceToolbar(audio.primaryClockRunning());
        transportDock.setContentWidth(desktop::NativeTransportToolbar::contentWidth);
        bookmarksDock.setContentWidth(desktop::NativeBookmarksToolbar::contentWidth);
        exportTools.setDiscardVisible(midiCapture!=nullptr);
        exportDock.setContentWidth(exportTools.contentWidth());
        transportOptionsDock.setContentWidth(TransportOptionsToolbar::contentWidth);
        outputDock.setContentWidth(outputTools.dockedWidth());
        secondaryDock.setContentWidth(secondaryTools.dockedWidth());
        synthDock.setContentWidth(desktop::NativeSynthStatus::contentWidth);
        dlsConditionsDock.setContentWidth(276);
        sequenceDock.setContentWidth(Timeline::sequenceToolbarWidth);
        const auto bars=dockBars();
        auto* windowLayoutAnchor = mainWindow_ ? mainWindow_->layoutAnchor() : nullptr;
        for(std::size_t i=0;i<bars.size();++i){
            const bool visible=toolbarVisible(i);
            bars[i]->setHost(toolbarWindows[i] ? nullptr : windowLayoutAnchor, visible);
            if(auto* window=toolbarWindows[i].get()){
                window->showPalette(visible);
                if(i!=secondaryDockIndex&&!window->isTitleDragging())window->fitToolbar(bars[i]->naturalWidth());
            }
        }
        if(toolbarLayoutReady){
            const bool wrappedTop=wrapDockedToolbars(toolbarDockPositions,false);
            const bool wrappedBottom=wrapDockedToolbars(toolbarDockPositions,true);
            if(wrappedTop||wrappedBottom){
                compactDockRows(toolbarDockPositions);
                rememberToolbarDocks();
            }
        }
        upperDockEnd=applyDockLayout(false,y);
        y=upperDockEnd;
        if (exportJob) y += rangeExportToolbar.place(mainWindow_ ? mainWindow_->contentView() : nullptr, y, getWidth());
        else rangeExportToolbar.detach();
        const bool treeVisible=viewVisible(treeToggle),statusVisible=viewVisible(statusBar);
        const bool treeDocked = treeVisible && !projectTreeWindow;
        const int paneWidth = treeDocked ? preferredTreeDockWidth() : 0;
        const int left = projectTreeOnRight ? 0 : paneWidth;
        const auto bottom=statusBarEdge();
        lowerDockStart=applyDockLayout(true,bottom);
        const int height=std::max(0,lowerDockStart-y);
        if (projectTreeWindow) projectTreeWindow->showPalette(treeVisible);
        IntRect dividerBounds, gripBounds;
        if (!treeDocked) treeFrame.clear();
        if (treeDocked) {
            constexpr int bevel = ProjectTreeDockHandle::thickness;
            const int paneLeft = projectTreeOnRight ? getWidth() - paneWidth : 0;
            IntRect panel(paneLeft, y + bevel, paneWidth, std::max(0, height - 2 * bevel));
            treeDivider.setPaneWidth(paneWidth, maximumTreeWidth(), projectTreeOnRight);
            if (projectTreeOnRight) {
                dividerBounds = panel.removeFromLeft(ProjectTreeDivider::thickness);
                // Leave the native window resize edge outside the Tree grip.
                panel.removeFromRight(ProjectTreeDockHandle::resizeInset);
                gripBounds = panel.removeFromRight(bevel);
            } else {
                dividerBounds = panel.removeFromRight(ProjectTreeDivider::thickness);
                panel.removeFromLeft(bevel);
                gripBounds = panel.withY(y).withHeight(bevel);
            }
            tree.placeInDockedWindow(windowLayoutAnchor, panel);
            treeFrame.place(windowLayoutAnchor, panel);
        }
        if (!treeDocked) tree.placeInDockedWindow(nullptr, {});
        treeDivider.place(windowLayoutAnchor, dividerBounds);
        treeDockHandle.place(windowLayoutAnchor, gripBounds);
        const auto workspaceWidth=std::max(0,getWidth()-paneWidth);
        const auto stripHeight=std::min(height,workspace.minimisedBarHeight(workspaceWidth));
        workspace.placeInWindow(windowLayoutAnchor, mainWindow_ ? mainWindow_->layoutUnderlay() : nullptr,
                                nativeWindowBounds({left, y, workspaceWidth, height - stripHeight}));
        updateWorkspaceDragOverlay();
        workspace.layoutMinimisedBar(nativeWindowBounds({left,y+height-stripHeight,workspaceWidth,stripHeight}));
        const auto statusStrip=getLocalBounds().removeFromBottom(statusBarHeight);
        auto statusArea=statusStrip.reduced(4,2);
        desktop::NativeMainStatus::Layout statusFields{};
        const auto saveField=[&](StatusField field,IntRect bounds){
            statusFields[static_cast<std::size_t>(field)]=(bounds - statusStrip.getPosition()).toFloat();
        };
        const auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument());
        const auto* wave=dynamic_cast<WaveEditor*>(workspace.getActiveDocument());
        const bool waveView=(dls&&dls->openedPoolWave())||wave;
        const bool showDocumentStatus=statusVisible&&!projectWasClosed&&!workspaceIsIdle();
        if(!projectWasClosed){
            int positionWidth = 166;
            if (japaneseUI) {
                const auto offsetCaption = ui("Offset %s", "-00:00:00.000");
                const int offsetWidth = static_cast<int>(std::ceil(desktop::sequence::measureText(offsetCaption.toRawUTF8(),
                    desktop::sequence::Font::caption, desktop::NativeMainStatus::fontHeight)));
                positionWidth = std::max(positionWidth, offsetWidth + 10);
            }
            constexpr int preferredNoteWidth=118;
            constexpr int minimumStatusWidth=120;
            constexpr int fieldGap=2;
            const auto availableFieldWidth=[&]{
                return std::max(0,statusArea.getWidth()-minimumStatusWidth-fieldGap);
            };
            const auto takeField=[&](int width){
                const auto bounds=statusArea.removeFromRight(width);
                if(width>0)statusArea.removeFromRight(fieldGap);
                return bounds;
            };
            const int preferredOffsetWidth=wave&&wave->showsSelectionStatus()?510:waveView?226:positionWidth;
            const auto offsetBounds=takeField(std::min(preferredOffsetWidth,availableFieldWidth()));
            const int preferredElapsedWidth=waveView?88:positionWidth;
            const auto elapsedBounds=takeField(availableFieldWidth()>=preferredElapsedWidth?preferredElapsedWidth:0);
            const auto noteBounds=takeField(availableFieldWidth()>=preferredNoteWidth?preferredNoteWidth:0);
            saveField(StatusField::offset,offsetBounds);
            saveField(StatusField::mix,offsetBounds);
            saveField(StatusField::elapsed,elapsedBounds);
            saveField(StatusField::note,noteBounds);
        }
        saveField(StatusField::message,statusArea);
        const bool band=dynamic_cast<const BandEditor*>(workspace.getActiveDocument())!=nullptr;
        mainStatus.setVisible(StatusField::elapsed,showDocumentStatus&&!band);
        mainStatus.setVisible(StatusField::offset,showDocumentStatus&&!band);
        mainStatus.setVisible(StatusField::note,showDocumentStatus&&!band&&!mainStatus.caption(StatusField::note).empty());
        mainStatus.setVisible(StatusField::mix,showDocumentStatus&&band&&!mainStatus.caption(StatusField::mix).empty());
        mainStatus.attach(mainWindow_ && statusVisible ? mainWindow_->contentView() : nullptr,
            statusStrip.toFloat(), statusFields);
    }
private:
    static std::string_view childWindowMenuIcon(int command) {
        switch (command) {
            case resizeChild: return "window-menu-restore";
            case minimiseChild: return "window-menu-minimise";
            case unavailableMaximiseChild: return "window-menu-maximise";
            case closeChild: return "window-menu-close";
            default: return {};
        }
    }

    MainMenuBar::PopupStyle inWindowMenuStyle(const juce::String& name) const {
        if (name == childWindowMenuTitle)
            return {195, "PRODUCER_CHILD_WINDOW_MENU_SURFACE_FAILURE", "Child window menu", childWindowMenuIcon};
        static constexpr std::pair<const char*, MainMenuBar::PopupStyle> menus[]{
            {"File", {271, "PRODUCER_FILE_MENU_SURFACE_FAILURE", "File menu"}},
            {"Edit", {267, "PRODUCER_EDIT_MENU_SURFACE_FAILURE", "Edit menu"}},
            {"View", {294, "PRODUCER_VIEW_MENU_SURFACE_FAILURE", "View menu"}},
            {"Chordmap", {211, "PRODUCER_CHORDMAP_MENU_SURFACE_FAILURE", "Chordmap menu"}},
            {"Window", {211, "PRODUCER_WINDOW_MENU_SURFACE_FAILURE", "Window menu"}},
            {"Add-Ins", {211, "PRODUCER_ADD_INS_MENU_SURFACE_FAILURE", "Add-Ins menu"}},
            {"Help", {256, "PRODUCER_HELP_MENU_SURFACE_FAILURE", "Help menu"}}
        };
        for (const auto& [label, style] : menus)
            if (name == ui(label)) return style;
        return {211, nullptr, "Main menu"};
    }

    const std::function<void()> quitApplication_;
    int getWidth() const noexcept { return contentSize_.x; }
    int getHeight() const noexcept { return contentSize_.y; }
    IntRect getLocalBounds() const noexcept { return {getWidth(), getHeight()}; }
    IntPoint contentSize_{1280, 800};
    std::optional<desktop::NativeAppKitWindow> mainWindow_;
    std::unique_ptr<juce::PropertiesFile> viewSettings;
    desktop::ApplicationSettings applicationSettings;
    const bool japaneseUI;
    std::unique_ptr<desktop::ApplicationSettingsWindow> settingsWindow;
    WindowFocus settingsReturnFocus;
    static constexpr int maximumRecentProjects=4;
    juce::StringArray recentProjects;

    juce::String ui(juce::StringRef english) const { return desktop::applicationText(japaneseUI,english); }
    juce::String ui(juce::StringRef english,const juce::String& value) const {
        return ui(english).replaceFirstOccurrenceOf("%s",value);
    }
    void rememberSettingsWindowState() {
        viewSettings->setValue("application-settings-window",settingsWindow->windowState());
    }
    void showApplicationSettings() {
        if(!settingsWindow){
            settingsWindow=std::make_unique<desktop::ApplicationSettingsWindow>(
                mainContentView(),commands,
                [this](void* ownerView) { if (!recordTake) showMidiOptions(ownerView); },
                applicationSettings,japaneseUI);
            if(const auto state=viewSettings->getValue("application-settings-window");state.isNotEmpty())
                settingsWindow->restorePlacement(state);
            settingsWindow->onClose=[this]{
                rememberSettingsWindowState();
                restoreWindowFocus(settingsReturnFocus);
            };
            settingsWindow->onChange=[this](const auto& next){
                const bool verticalChanged=applicationSettings.verticalEnabled!=next.verticalEnabled;
                const bool toolbarsChanged=applicationSettings.workspaceToolbarEnabled!=next.workspaceToolbarEnabled
                    ||applicationSettings.sequenceToolbarEnabled!=next.sequenceToolbarEnabled;
                applicationSettings=next;
                desktop::saveApplicationSettings(*viewSettings,applicationSettings);
                if(!verticalChanged&&!toolbarsChanged)return;
                if(verticalChanged){
                    for(auto* document:workspace.documentsFrontToBack())
                        if(auto* timeline=dynamic_cast<Timeline*>(document))
                            timeline->setVerticalAvailable(next.verticalEnabled);
                    updateVerticalSegmentToolbar();
                }
                commands.commandStatusChanged();
                refreshApplicationMenus();
                resized();
            };
        }
        if(!settingsWindow->isVisible())settingsReturnFocus=focusBeforeMenu();
        settingsWindow->show();
    }
    int maximumTreeWidth() const {
        constexpr int minimumWorkspaceWidth = 34;
        return std::max(ProjectTreeDivider::minimumWidth, getWidth() - minimumWorkspaceWidth);
    }

    int preferredTreeDockWidth() const {
        const int width = viewSettings->getIntValue("project-tree-width", ProjectTreeDivider::defaultWidth);
        return std::clamp(width, ProjectTreeDivider::minimumWidth, maximumTreeWidth());
    }

    static constexpr int projectTreeTitleGripY = 13;
    static constexpr int projectTreeFloatingContentHeight = 279;

    IntPoint mainPointFromScreen(IntPoint screen) const {
        if (!mainWindow_) return {};
        const auto point = desktop::NativeAppKitWindow::viewPointFromScreen(mainWindow_->layoutAnchor(),
            {static_cast<float>(screen.x), static_cast<float>(screen.y)});
        return roundedPoint(point);
    }

    IntRect mainScreenBounds() const {
        return mainWindow_ ? windowBounds(mainWindow_->contentBounds()) : IntRect{};
    }

    static IntRect windowWorkArea(void* view) {
        const auto area = desktop::NativeAppKitWindow::visibleScreenBounds(view);
        return containedIntegerBounds(area);
    }

    int projectTreeDockGripX(IntPoint start, int width) const {
        const int paneLeft = projectTreeOnRight ? getWidth() - width : 0;
        return mainPointFromScreen(start).x - paneLeft;
    }

    std::optional<bool> projectTreeDockSide(IntPoint screen, int gripX, int width) const {
        const auto position = mainPointFromScreen(screen);
        const int paneLeft = position.x - gripX;
        constexpr int edgeTolerance = 4;
        if (position.x >= 0 && position.x < getWidth()
            && position.y >= workspace.getY() && position.y < lowerDockStart) {
            if (position.x < getWidth() / 2 && paneLeft <= edgeTolerance) return false;
            if (position.x >= getWidth() / 2 && paneLeft + width >= getWidth() - edgeTolerance) return true;
        }
        return std::nullopt;
    }

    void showProjectTreeDockPreview(IntPoint screen, int gripX, int width) {
        IntRect area;
        if (const auto right = projectTreeDockSide(screen, gripX, width)) {
            const int dockWidth = preferredTreeDockWidth();
            area = { *right ? getWidth() - dockWidth : 0, workspace.getY(),
                     dockWidth, lowerDockStart - workspace.getY() };
        }
        setDockPreview(projectTreeDockPreview, area);
    }

    bool projectTreeWindowHasFocus() const {
        if (!projectTreeWindow) return false;
        return projectTreeWindow->isActiveWindow();
    }

    void dockProjectTree(bool right) {
        if (!projectTreeWindow && projectTreeOnRight == right) return;
        const bool treeHadFocus = tree.treeHasFocus();
        const bool windowHadFocus = projectTreeWindowHasFocus();
        if (projectTreeWindow) {
            projectTreeWindow.reset();
            tree.leaveFloatingWindow();
        }
        projectTreeOnRight = right;
        viewSettings->setValue("project-tree-dock-right", right);
        resized();
        if (treeHadFocus) tree.focusTree();
        else if (windowHadFocus) restoreEditorFocus(false);
    }

    void moveProjectTree(IntPoint screen, int gripX, int width) {
        if (const auto right = projectTreeDockSide(screen, gripX, width)) {
            dockProjectTree(*right);
            return;
        }
        if (projectTreeWindow) {
            projectTreeWindow->constrainToDisplay();
            return;
        }
        const bool treeHadFocus = tree.treeHasFocus();
        const auto contentOrigin = paletteScreenPoint(desktop::FloatingStatusWindow::contentOrigin());
        projectTreeWindow = std::make_unique<FloatingProjectTreeWindow>(mainContentView(), "Project Tree", tree,
            screen, width - 2 * contentOrigin.x, [](int) { return projectTreeFloatingContentHeight; },
            IntPoint{gripX, projectTreeTitleGripY});
        auto& window = *projectTreeWindow;
        window.titleDragged = [this, &window, contentOrigin](auto position, int gripXInContent, int) {
            showProjectTreeDockPreview(paletteScreenPoint(position), gripXInContent + contentOrigin.x,
                                       paletteScreenBounds(window).getWidth());
        };
        window.titleDragEnded = [this] { setDockPreview(projectTreeDockPreview, {}); };
        const auto safe = Reference(this);
        const auto floating = desktop::FloatingStatusWindow::Reference(&window);
        window.titleDrop = [safe, floating, contentOrigin](auto release, int gripXInContent, int) {
            juce::MessageManager::callAsync([safe, floating, release, gripXInContent, contentOrigin] {
                if (safe && floating)
                    safe->moveProjectTree(paletteScreenPoint(release), gripXInContent + contentOrigin.x,
                                          paletteScreenBounds(*floating).getWidth());
            });
        };
        window.hide = [this] { setViewVisible(treeToggle, false); };
        resized();
        window.bringPaletteToFront(treeHadFocus);
        if (treeHadFocus) tree.focusTree();
    }

    void closeActiveEditor() {
        if(auto* editor=workspace.getActiveDocument())workspace.closeDocumentAsync(editor,true,{});
    }
    void updateWindowTitle() {
        if (!mainWindow_) return;
        juce::String title="DirectMusic Producer";
        if(auto* editor=dynamic_cast<DocumentEditor*>(workspace.getActiveDocument())){
            if(workspace.isMaximised())title+=" - ["+juce::String(editor->title())+"]";
            else title+=" - "+documentFileName(*editor->document);
        }
        mainWindow_->setTitle(title.toRawUTF8());
    }
    bool viewFeatureEnabled(Command id) const {
        switch(id){
            case workspaceToolbar:return applicationSettings.workspaceToolbarEnabled;
            case sequenceToolbar:return applicationSettings.sequenceToolbarEnabled;
            default:return true;
        }
    }
    bool viewVisible(const ViewCommand& view) const {
        return view.preference && viewFeatureEnabled(view.id)
            && viewSettings->getBoolValue(view.preference,view.initiallyVisible);
    }
    bool viewVisible(Command id) const {return viewVisible(*findViewCommand(id));}
    void setViewVisible(Command id,bool visible,bool activate=true) {
        const bool hidingFocusedTree = id == treeToggle && !visible
            && (tree.treeHasFocus() || treeDivider.hasKeyboardFocus(false)
                || projectTreeWindowHasFocus());
        if(id==synthStatus&&visible&&!viewVisible(synthStatus)){
            synthTools.clearCpu();
        }
        viewSettings->setValue(findViewCommand(id)->preference,visible);
        if(id!=showPropertySheet){
            resized();
            if(hidingFocusedTree)restoreEditorFocus(false);
        }else if(visible){
            refreshProperties();
            if(activate&&propertiesWindow&&propertiesWindow->isVisible()){
                propertiesWindow->activate();
                if(nativeEchoCurveProperties&&propertiesWindow->shows(*nativeEchoCurveProperties))
                    nativeEchoCurveProperties->focusFirst();
                if(nativeSegmentLoopProperties&&propertiesWindow->shows(*nativeSegmentLoopProperties))
                    nativeSegmentLoopProperties->focusFirst();
                if(propertySheet.focusNativeDocumentInfo)propertySheet.focusNativeDocumentInfo();
                if(propertySheet.focusNativeSegmentBoundary)propertySheet.focusNativeSegmentBoundary();
                if(propertySheet.focusNativeMotif)propertySheet.focusNativeMotif();
                if(const auto page=propertySheet.nativeRowsPage();page==ProducerProperties::NativeRowsPage::namedObject){
                    const auto& pane=nativePropertyRows[static_cast<std::size_t>(*page)];
                    if(pane&&propertiesWindow->shows(*pane))pane->focusFilesOnActivation();
                }
                if(propertySheet.showsParameterTrackProperties()&&propertySheet.focusNativeTrackGroup)
                    propertySheet.focusNativeTrackGroup();
            }
        } else {
            const bool waveWasVisible=waveItemWindow&&waveItemWindow->isVisible();
            if(waveWasVisible)waveItemWindow->hide();
            if(propertiesWindow&&propertiesWindow->isVisible()){
                rememberPropertiesBounds();
                propertySheet.discardLoopConfirmation();
                scriptRoutineProperties.view=nullptr;
                propertiesWindow->setShown(false);
                triggerProperties.view=nullptr;
                if(std::exchange(restoreMotifTreeFocus,false)&&tree.presentationVisible()&&tree.getSelectedItem(0)){
                    focusMainWindow();
                    tree.focusTree();
                }else restoreEditorFocus();
            }else if(waveWasVisible)restoreEditorFocus();
        }
        commands.commandStatusChanged();
    }
    bool propertiesVisible() const {
        return (propertiesWindow&&propertiesWindow->isVisible())||(waveItemWindow&&waveItemWindow->isVisible());
    }
    bool propertiesHasFocus() const {
        return propertiesWindow&&propertiesWindow->isVisible()
            &&propertiesWindow->isActiveWindow();
    }
    const char* propertiesBoundsPreference() const {
        switch(propertiesWindow->layout){
            case PropertiesWindow::Layout::pchannel:return "pchannel-properties-window";
            case PropertiesWindow::Layout::dlsRegion:return "dls-region-properties-window";
            case PropertiesWindow::Layout::dlsWave:return "dls-wave-properties-window";
            case PropertiesWindow::Layout::standaloneWave:return "wave-properties-window";
            case PropertiesWindow::Layout::motif:return "motif-properties-window";
            case PropertiesWindow::Layout::patternTrack:return "pattern-track-properties-window";
            case PropertiesWindow::Layout::patternCurve:return "pattern-curve-properties-window";
            case PropertiesWindow::Layout::patternSwitch:return "pattern-switch-properties-window";
            case PropertiesWindow::Layout::patternNote:return "pattern-note-properties-window";
            case PropertiesWindow::Layout::chord:return "chord-properties-window";
            case PropertiesWindow::Layout::chordConnection:return "connection-properties-window";
            case PropertiesWindow::Layout::chordMap:return "chordmap-properties-window";
            case PropertiesWindow::Layout::styleTrack:return "style-track-properties-window";
            case PropertiesWindow::Layout::styleReference:return "style-reference-properties-window";
            case PropertiesWindow::Layout::signpostGroup:
            case PropertiesWindow::Layout::signpostTrack:return "signpost-group-properties-window";
            case PropertiesWindow::Layout::segmentLoop:return "segment-loop-properties-window";
            case PropertiesWindow::Layout::groove:return "groove-level-properties-window";
            case PropertiesWindow::Layout::marker:return "marker-properties-window";
            case PropertiesWindow::Layout::markerTrack:return "properties-window";
            case PropertiesWindow::Layout::lyric:return "lyric-properties-window";
            case PropertiesWindow::Layout::parameterTrack:return "parameter-track-properties-window";
            case PropertiesWindow::Layout::parameterCurve:return "parameter-curve-properties-window";
            case PropertiesWindow::Layout::embeddedAudioPath:return "embedded-audio-path-properties-window";
            case PropertiesWindow::Layout::segmentTrigger:return "segment-trigger-properties-window";
            case PropertiesWindow::Layout::segmentTriggerTrack:return "segment-trigger-track-properties-window";
            case PropertiesWindow::Layout::scriptRoutine:return "script-routine-properties-window";
            case PropertiesWindow::Layout::scriptTrack:return "script-track-properties-window";
            default:return "properties-window";
        }
    }
    void rememberPropertiesBounds() {
        viewSettings->setValue(propertiesBoundsPreference(),propertiesWindow->geometryState());
    }
    desktop::NativeSegmentTriggerProperties& bindSegmentTriggerProperties(Timeline& view) {
        const auto address=view.selectedSegmentRefAddress();
        const auto revision=view.document->revision();
        auto& binding=triggerProperties;
        if(binding.content&&static_cast<Timeline*>(binding.view)==&view&&binding.address==address&&
            ((binding.revision==revision&&binding.choicesRevision==triggerChoicesRevision)||binding.committing))return *binding.content;
        const bool replacingVisibleForm=binding.content&&propertiesWindow->isVisible()&&
            propertiesWindow->shows(*binding.content);
        auto safe=Timeline::Reference(&view);
        const auto meter=dm::trackMeter(view.document->segment(),view.selectedSegmentRefTrack()->index);
        std::vector<desktop::TriggerSource> segments,styles;
        std::optional<dm::SegmentTrigger> selected;
        if(address){
            std::tie(segments,styles)=segmentTriggerSources(*view.document,true);
            selected=*view.selectedSegmentRef();
            if(selected->reference&&view.document->projectFileId()&&selected->reference->projectFileId()&&
               !(selected->itemFlags&dm::triggerMotif)){
                if(const auto target=projectSession->segmentTriggerTarget(*view.document,*selected))
                    selected->reference=projectSession->segmentTriggerReferenceFor(*view.document,*target,*selected->reference);
                else selected->reference.reset();
            }
        }
        const auto change=[this,safe,address](const auto& event){
            auto& binding=triggerProperties;
            if(!safe||!address||binding.view!=safe||safe->selectedSegmentRefAddress()!=address||
                safe->document->revision()!=binding.revision||binding.committing)return false;
            const juce::ScopedValueSetter guard(binding.committing,true);
            auto edit=event;
            const auto& prior=safe->selectedSegmentRef()->reference;
            if(prior&&prior->projectFileId()&&edit.reference&&edit.reference->projectFileId()&&
               (safe->selectedSegmentRef()->itemFlags&dm::triggerMotif)==(edit.itemFlags&dm::triggerMotif)){
                const auto id=*edit.reference->projectFileId();
                edit.reference->projectAssociation=prior->projectAssociation;
                producer::formats::putGuid(edit.reference->projectAssociation,0,id);
            }
            const bool resumed=edit.reference&&projectSession->resumeSegmentLink(*safe->document,*edit.reference);
            safe->editSegmentRef(edit);
            if(resumed)refresh();
            if(safe){
                binding.revision=safe->document->revision();
                binding.choicesRevision=triggerChoicesRevision;
            }
            return bool(safe);
        };
        const auto page=replacingVisibleForm?binding.content->selectedPage():0;
        auto content=desktop::SegmentTriggerDialog::modelessEditor(selected?&*selected:nullptr,meter,
            std::move(segments),std::move(styles),page,change,[this](const auto& message){error(message);});
        content->commandKey=[this](auto key){return propertiesCommandKey(key);};
        binding.view=safe;
        binding.address=address;
        binding.revision=revision;
        binding.choicesRevision=triggerChoicesRevision;
        const juce::ScopedValueSetter guard(binding.committing,true);
        propertiesWindow->display(*content);
        binding.content=std::move(content);
        return *binding.content;
    }
    desktop::NativeScriptRoutineProperties& bindScriptRoutineProperties(Timeline& view) {
        auto& binding=scriptRoutineProperties;
        const auto track=view.selectedScriptTrack()->index;
        const auto address=view.selectedScriptCallAddress();
        const bool multiple=view.multipleScriptRoutinesSelected();
        const auto revision=view.document->revision();
        if(binding.content&&static_cast<Timeline*>(binding.view)==&view&&binding.track==track&&
            binding.multiple==multiple&&(binding.committing||(binding.address==address&&binding.revision==revision)))
            return *binding.content;
        const auto safe=Timeline::Reference(&view);
        const auto meter=dm::trackMeter(view.document->segment(),track);
        binding.view=nullptr;
        auto content=desktop::ScriptRoutineDialog::modelessEditor(view.selectedScriptCall(),multiple,meter,
            view.document->segment().length,
            address?scriptRoutineSources(*view.document,true):std::vector<desktop::ScriptSource>{},
            [this,safe](const auto& event){
                auto& binding=scriptRoutineProperties;
                if(!safe||!binding.address||binding.view!=safe||currentView()!=static_cast<Timeline*>(safe)||
                    safe->selectedScriptCallAddress()!=binding.address||safe->document->revision()!=binding.revision||
                    binding.committing||!propertiesWindow||!propertiesWindow->isVisible())return false;
                const juce::ScopedValueSetter guard(binding.committing,true);
                safe->editScriptCall(event);
                if(safe){
                    binding.address=safe->selectedScriptCallAddress();
                    binding.revision=safe->document->revision();
                }
                return bool(safe);
            },[this](const auto& message){error(message);});
        content->commandKey=[this](auto key){return propertiesCommandKey(key);};
        propertiesWindow->display(*content);
        binding.content=std::move(content);
        binding.view=safe;
        binding.track=track;
        binding.address=address;
        binding.multiple=multiple;
        binding.revision=revision;
        return *binding.content;
    }
    desktop::NativeFileProperties& bindContainerReference(const std::shared_ptr<ProducerDocument>& owner,
                                                  std::size_t index,const dm::ContainedObject& item) {
        auto& binding=containerReferenceProperties;
        const auto revision=owner->revision();
        const bool openCache=std::exchange(openContainerReferenceCache,false);
        if(binding.content&&binding.owner.lock()==owner&&binding.index==index&&binding.revision==revision){
            if(openCache)binding.content->selectPage(2);
            return *binding.content;
        }
        const auto tab=openCache?2:binding.content&&binding.owner.lock()==owner?
            binding.content->selectedPage()
            :0;
        juce::File designFile;
        if(item.reference){
            try{
                const auto catalog=desktop::snapshotCatalog(documents);
                project::ContainerResolver resolver(catalog);
                const auto& source=resolver.entry(owner->snapshot(),index);
                if(!source.path().empty())designFile=juce::File(source.path().string());
            }catch(const std::exception&){
                // Keep the stored link visible when its source is unavailable.
            }
        }
        auto pages=ObjectGraphEditor::modelessReferenceProperties(*owner,item,designFile,tab,
            [safe=Reference(this),owner=std::weak_ptr(owner),index,revision](bool keep){
                juce::MessageManager::callAsync([safe,owner,index,revision,keep]{
                    const auto document=owner.lock();
                    if(!safe||!document||std::ranges::find(safe->documents,document)==safe->documents.end())return;
                    if(document->revision()!=revision){safe->refreshProperties();return;}
                    try{
                        const auto view=dm::inspectContainer(document->root());
                        const auto& item=view.objects.at(index);
                        if(document->apply("Container Reference Cache",[&](auto& root){
                            dm::setContainedProperties(root,index,item.alias,keep,item.referenceAtRuntime);
                        }))safe->refresh();
                    }catch(const std::exception& e){safe->error(e.what());}
                });
            });
        pages->commandKey=[this](auto event){return propertiesCommandKey(event);};
        propertiesWindow->display(*pages);
        binding.owner=owner;
        binding.index=index;
        binding.revision=revision;
        binding.content=std::move(pages);
        return *binding.content;
    }
    bool propertiesCommandKey(desktop::NativeAppKitWindow::KeyStroke key) {
        return commands.keyPressed(key);
    }

    void showTimedTrackProperties(desktop::NativeTimedTrackProperties::State state) {
        const auto kind=propertySheet.showsScriptTrackProperties()?PropertiesWindow::Layout::scriptTrack:
            propertySheet.showsSignpostTrackProperties()?PropertiesWindow::Layout::signpostTrack:
            propertySheet.showsMarkerTrackProperties()?PropertiesWindow::Layout::markerTrack:
            propertySheet.showsPatternTrackProperties()?PropertiesWindow::Layout::patternTrack:PropertiesWindow::Layout::segmentTriggerTrack;
        auto labels=propertySheet.timedTrackPropertiesLabels();
        if(!nativeTimedTrackProperties||!propertiesWindow->shows(*nativeTimedTrackProperties)||nativeTimedTrackKind!=kind
            ||nativeTimedTrackExternalTabs!=labels.externalTabs){
            nativeTimedTrackExternalTabs=labels.externalTabs;
            auto content=std::make_unique<desktop::NativeTimedTrackProperties>(std::move(labels),
                desktop::NativeTimedTrackProperties::Actions{
                    .changeGroups=[this](auto groups){propertySheet.changeTimedTrackGroups(groups);},
                    .changeFlag=[this](auto flag,bool enabled){propertySheet.changeTimedTrackFlag(flag,enabled);},
                    .changeActivity=[this](auto activity){propertySheet.changeTimedTrackActivity(activity);},
                    .pageSelected=[this](auto index){propertySheet.rememberNativeSignpostTrackPage(index);},
                    .externalTabSelected=[this](auto index,bool keepTabFocus){propertySheet.openNativeTrackTab(index,keepTabFocus);}});
            content->commandKey=[this](auto key){return propertiesCommandKey(key);};
            content->update(std::move(state));
            if(kind==PropertiesWindow::Layout::signpostTrack)content->restorePage(propertySheet.nativeSignpostTrackPage());
            propertiesWindow->display(*content);
            nativeTimedTrackProperties=std::move(content);
            nativeTimedTrackKind=kind;
        }else nativeTimedTrackProperties->update(std::move(state));
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeBandInstrumentProperties(const ProducerProperties::NativeBandInstrumentTarget& target) {
        const auto labels=propertySheet.nativeBandInstrumentLabels();
        if(!nativeBandInstrumentProperties||nativeBandInstrumentLabels!=labels){
            const auto synchronize=[this]{
                if(nativeBandInstrumentProperties&&propertiesWindow&&propertiesWindow->shows(*nativeBandInstrumentProperties)
                    &&propertySheet.nativeBandInstrumentTarget())
                    nativeBandInstrumentProperties->update(propertySheet.nativeBandInstrumentState(),false);
            };
            auto pane=std::make_unique<desktop::NativeBandInstrumentProperties>(labels,desktop::NativeBandInstrumentProperties::Actions{
                .editField=[this,synchronize](std::size_t field,const auto& value,int delta){
                    propertySheet.changeNativeBandInstrumentField(field,value,delta);
                    synchronize();
                },
                .toggle=[this,synchronize](std::size_t field,bool enabled){
                    propertySheet.changeNativeBandInstrumentFlag(field,enabled);
                    synchronize();
                },
                .chooseInstrument=[this](void* owner,desktop::sequence::Rect anchor){propertySheet.chooseNativeBandPatch(owner,anchor);},
                .instrumentMenuVisible=[this]{return propertySheet.nativeBandPatchMenuVisible();},
                .dismissInstrumentMenu=[this]{propertySheet.closeNativeBandPatchMenu();},
                .openTab=[this](std::size_t index,bool keepTabFocus){propertySheet.openNativeBandInstrumentTab(index,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeBandInstrumentState(),true);
            propertiesWindow->display(*pane);
            nativeBandInstrumentProperties=std::move(pane);
            nativeBandInstrumentLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeBandInstrumentProperties)||nativeBandInstrumentDocument.lock()!=target.document
                ||nativeBandInstrumentAddress!=target.address||nativeBandInstrumentIndex!=target.instrument;
            nativeBandInstrumentProperties->update(propertySheet.nativeBandInstrumentState(),reset);
            propertiesWindow->display(*nativeBandInstrumentProperties);
        }
        nativeBandInstrumentDocument=target.document;
        nativeBandInstrumentAddress=target.address;
        nativeBandInstrumentIndex=target.instrument;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeBandEventProperties(const ProducerProperties::NativeBandEventTarget& target) {
        if(!nativeBandEventProperties){
            const auto synchronize=[this]{
                if(nativeBandEventProperties&&propertiesWindow&&propertiesWindow->shows(*nativeBandEventProperties)
                    &&propertySheet.nativeBandEventTarget())
                    nativeBandEventProperties->update(propertySheet.nativeBandEventState(),false);
            };
            nativeBandEventProperties=std::make_unique<desktop::NativeBandEventProperties>(propertySheet.nativeBandEventLabels(),
                desktop::NativeBandEventProperties::Actions{
                    .rename=[this,synchronize](const auto& name){propertySheet.renameNativeBandEvent(name);synchronize();},
                    .editPosition=[this,synchronize](std::size_t field,const auto& value,int delta){
                        propertySheet.changeNativeBandEventPosition(field,value,delta);
                        synchronize();
                    }});
            nativeBandEventProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const bool reset=!propertiesWindow->shows(*nativeBandEventProperties)||nativeBandEventDocument.lock()!=target.first
            ||nativeBandEventAddress!=target.second;
        nativeBandEventDocument=target.first;
        nativeBandEventAddress=target.second;
        nativeBandEventProperties->update(propertySheet.nativeBandEventState(),reset);
        propertiesWindow->display(*nativeBandEventProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeLyricProperties(Timeline& view) {
        if(!nativeLyricProperties){
            nativeLyricProperties=std::make_unique<desktop::NativeLyricProperties>(propertySheet.nativeLyricLabels(),
                desktop::NativeLyricProperties::Actions{
                    .changeText=[this](const auto& text){propertySheet.changeNativeLyricText(text);},
                    .changeTiming=[this](auto timing){propertySheet.changeNativeLyricTiming(timing);},
                    .changePosition=[this](auto field,const auto& text,int delta){propertySheet.changeNativeLyricPosition(field,text,delta);}});
            nativeLyricProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto address=view.selectedLyricAddress();
        const auto reset=!propertiesWindow->shows(*nativeLyricProperties)||static_cast<Timeline*>(nativeLyricView)!=&view||nativeLyricAddress!=address;
        nativeLyricView=&view;
        nativeLyricAddress=address;
        nativeLyricProperties->update(propertySheet.nativeLyricState(),reset);
        propertiesWindow->display(*nativeLyricProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeMarkerProperties(Timeline& view) {
        if(!nativeMarkerProperties){
            nativeMarkerProperties=std::make_unique<desktop::NativeMarkerProperties>(propertySheet.nativeMarkerLabels(),
                [this](auto field,const auto& value){propertySheet.changeNativeMarkerPosition(field,value);});
            nativeMarkerProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto address=view.selectedMarkerAddress();
        const auto reset=!propertiesWindow->shows(*nativeMarkerProperties)||static_cast<Timeline*>(nativeMarkerView)!=&view||nativeMarkerAddress!=address;
        nativeMarkerView=&view;
        nativeMarkerAddress=address;
        nativeMarkerProperties->update(propertySheet.nativeMarkerState(),reset);
        propertiesWindow->display(*nativeMarkerProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeSignpostProperties(desktop::NativeSignpostProperties::State state) {
        if(!nativeSignpostProperties){
            const auto update=[this]{
                if(const auto state=propertySheet.nativeSignpostState())nativeSignpostProperties->update(*state);
            };
            nativeSignpostProperties=std::make_unique<desktop::NativeSignpostProperties>(propertySheet.nativeSignpostSettings(),
                [this,update](auto group){propertySheet.changeSignpostGroup(group);update();},
                [this,update](auto cadence){propertySheet.changeSignpostCadence(cadence);update();});
            nativeSignpostProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        nativeSignpostProperties->update(state);
        propertiesWindow->display(*nativeSignpostProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeDlsPlaybackProperties(const ProducerProperties::NativeDlsPropertyTarget& target) {
        const auto labels=propertySheet.nativeDlsPlaybackLabels();
        if(!nativeDlsPlaybackProperties||nativeDlsPlaybackLabels!=labels){
            const auto sync=[this]{
                if(nativeDlsPlaybackProperties&&propertiesWindow&&propertiesWindow->shows(*nativeDlsPlaybackProperties)
                    &&propertySheet.nativeDlsPlaybackTarget())
                    nativeDlsPlaybackProperties->update(propertySheet.nativeDlsPlaybackState(),false);
            };
            auto pane=std::make_unique<desktop::NativeDlsPlaybackProperties>(labels,desktop::NativeDlsPlaybackProperties::Actions{
                .toggle=[this,sync](auto check,bool enabled){propertySheet.changeNativeDlsPlaybackCheck(check,enabled);sync();},
                .selectPlayback=[this,sync](auto mode){propertySheet.changeNativeDlsPlaybackMode(mode);sync();},
                .edit=[this,sync](auto field,const auto& value,int delta){
                    propertySheet.changeNativeDlsPlaybackNumber(field,value,delta);sync();
                },
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeDlsPlaybackTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeDlsPlaybackState(),true);
            propertiesWindow->display(*pane);
            nativeDlsPlaybackProperties=std::move(pane);
            nativeDlsPlaybackLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeDlsPlaybackProperties)||nativeDlsPlaybackDocument.lock()!=target.first
                ||nativeDlsPlaybackAddress!=target.second;
            nativeDlsPlaybackProperties->update(propertySheet.nativeDlsPlaybackState(),reset);
            propertiesWindow->display(*nativeDlsPlaybackProperties);
        }
        nativeDlsPlaybackDocument=target.first;
        nativeDlsPlaybackAddress=target.second;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeDlsRegionProperties(const ProducerProperties::NativeDlsPropertyTarget& target) {
        const auto labels=propertySheet.nativeDlsRegionLabels();
        if(!nativeDlsRegionProperties||nativeDlsRegionLabels!=labels){
            const auto sync=[this]{
                if(nativeDlsRegionProperties&&propertiesWindow&&propertiesWindow->shows(*nativeDlsRegionProperties)
                    &&propertySheet.nativeDlsRegionTarget())
                    nativeDlsRegionProperties->update(propertySheet.nativeDlsRegionState(),false);
            };
            auto pane=std::make_unique<desktop::NativeDlsRegionProperties>(labels,desktop::NativeDlsRegionProperties::Actions{
                .toggle=[this,sync](auto check,bool enabled){propertySheet.changeNativeDlsRegionCheck(check,enabled);sync();},
                .edit=[this,sync](auto field,const auto& value,int delta){
                    propertySheet.changeNativeDlsRegionField(field,value,delta);sync();
                },
                .slide=[this,sync](auto field,double value){propertySheet.changeNativeDlsRegionLevel(field,value);sync();},
                .chooseChannel=[this,sync](auto channel){propertySheet.changeNativeDlsRegionChannel(channel);sync();},
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeDlsRegionTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeDlsRegionState(),true);
            propertiesWindow->display(*pane);
            nativeDlsRegionProperties=std::move(pane);
            nativeDlsRegionLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeDlsRegionProperties)||nativeDlsRegionDocument.lock()!=target.first
                ||nativeDlsRegionAddress!=target.second;
            nativeDlsRegionProperties->update(propertySheet.nativeDlsRegionState(),reset);
            propertiesWindow->display(*nativeDlsRegionProperties);
        }
        nativeDlsRegionDocument=target.first;
        nativeDlsRegionAddress=target.second;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    desktop::NativeMotifProperties* shownNativeMotif() const {
        if(propertiesWindow)for(const auto& pane:nativeMotifProperties)
            if(pane&&propertiesWindow->shows(*pane))return pane.get();
        return nullptr;
    }

    void showNativeMotifProperties(const ProducerProperties::NativeMotifTarget& target) {
        const auto labels=propertySheet.nativeMotifLabels();
        const auto index=labels.tabs.selected;
        auto& pane=nativeMotifProperties.at(index);
        if(!pane||nativeMotifLabels[index]!=labels){
            const auto sync=[this]{
                if(auto* current=shownNativeMotif();current&&propertySheet.nativeMotifTarget())
                    current->update(propertySheet.nativeMotifState(),false);
            };
            auto replacement=std::make_unique<desktop::NativeMotifProperties>(labels,desktop::NativeMotifProperties::Actions{
                .rename=[this,sync](const auto& name){propertySheet.changeNativeMotifName(name);sync();},
                .openLength=[this](void* owner){
                    propertySheet.openNativeMotifLength(owner,[safe=Reference(this)]{
                        if(safe)if(auto* current=safe->shownNativeMotif())current->focusLength();
                    });
                },
                .setResetOrder=[this,sync](bool reset){propertySheet.changeNativeMotifResetOrder(reset);sync();},
                .setInfinite=[this,sync](bool infinite){propertySheet.changeNativeMotifInfinite(infinite);sync();},
                .resetLoop=[this,sync]{propertySheet.resetNativeMotifLoop();sync();},
                .editRepeats=[this,sync](const auto& text,int delta){propertySheet.changeNativeMotifRepeats(text,delta);sync();},
                .editTime=[this,sync](auto row,auto column,const auto& values,int delta){
                    propertySheet.changeNativeMotifTime(row,column,values,delta);sync();
                },
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeMotifTab(tab,keepTabFocus);}});
            replacement->commandKey=[this](auto key){return propertiesCommandKey(key);};
            replacement->update(propertySheet.nativeMotifState(),true);
            propertiesWindow->display(*replacement);
            pane=std::move(replacement);
            nativeMotifLabels[index]=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*pane)||nativeMotifDocument.lock()!=target.first
                ||nativeMotifIndex!=target.second;
            pane->update(propertySheet.nativeMotifState(),reset);
            propertiesWindow->display(*pane);
        }
        nativeMotifDocument=target.first;
        nativeMotifIndex=target.second;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeMotifBoundary(const ProducerProperties::NativeMotifTarget& target) {
        const auto labels=propertySheet.nativeMotifBoundaryLabels();
        if(!nativeMotifBoundary||nativeMotifBoundaryLabels!=labels){
            auto replacement=std::make_unique<desktop::NativeSegmentBoundaryProperties>(labels,
                desktop::NativeSegmentBoundaryProperties::Actions{
                    .edit=[this](auto field,int value){
                        propertySheet.changeNativeMotifBoundary(field,value);
                        if(nativeMotifBoundary&&propertiesWindow&&propertiesWindow->shows(*nativeMotifBoundary)
                            &&propertySheet.nativeMotifBoundaryTarget())
                            nativeMotifBoundary->update(propertySheet.nativeMotifBoundaryState(),false);
                    },
                    .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeMotifTab(tab,keepTabFocus);}});
            replacement->commandKey=[this](auto key){return propertiesCommandKey(key);};
            replacement->update(propertySheet.nativeMotifBoundaryState(),true);
            propertiesWindow->display(*replacement);
            nativeMotifBoundary=std::move(replacement);
            nativeMotifBoundaryLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeMotifBoundary)||nativeMotifBoundaryDocument.lock()!=target.first
                ||nativeMotifBoundaryIndex!=target.second;
            nativeMotifBoundary->update(propertySheet.nativeMotifBoundaryState(),reset);
            propertiesWindow->display(*nativeMotifBoundary);
        }
        nativeMotifBoundaryDocument=target.first;
        nativeMotifBoundaryIndex=target.second;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativePatternTrackPattern(const ProducerProperties::NativePatternTrackTarget& target) {
        const auto labels=propertySheet.nativePatternTrackPatternLabels();
        if(!nativePatternTrackPattern||nativePatternTrackPatternLabels!=labels){
            const auto sync=[this]{
                if(nativePatternTrackPattern&&propertiesWindow&&propertiesWindow->shows(*nativePatternTrackPattern)
                    &&propertySheet.nativePatternTrackPatternTarget())
                    nativePatternTrackPattern->update(propertySheet.nativePatternTrackPatternState(),false);
            };
            auto pane=std::make_unique<desktop::NativePatternTrackPatternProperties>(labels,
                desktop::NativePatternTrackPatternProperties::Actions{
                    .rename=[this,sync](const auto& name){propertySheet.changeNativePatternTrackName(name);sync();},
                    .setResetOrder=[this,sync](bool reset){propertySheet.changeNativePatternTrackResetOrder(reset);sync();},
                    .openLayout=[this](bool length,void* owner){
                        propertySheet.openNativePatternTrackLayout(length,owner,[safe=Reference(this),length]{
                            if(safe&&safe->nativePatternTrackPattern&&safe->propertiesWindow
                                &&safe->propertiesWindow->shows(*safe->nativePatternTrackPattern))
                                safe->nativePatternTrackPattern->focusLayout(length);
                        });
                    },
                    .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativePatternTrackTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativePatternTrackPatternState(),true);
            propertiesWindow->display(*pane);
            nativePatternTrackPattern=std::move(pane);
            nativePatternTrackPatternLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativePatternTrackPattern)||nativePatternTrackDocument.lock()!=target.first
                ||nativePatternTrackIndex!=target.second;
            nativePatternTrackPattern->update(propertySheet.nativePatternTrackPatternState(),reset);
            propertiesWindow->display(*nativePatternTrackPattern);
        }
        nativePatternTrackDocument=target.first;
        nativePatternTrackIndex=target.second;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativePatternTrackPart(const ProducerProperties::NativePatternTrackPartTarget& target) {
        const auto labels=propertySheet.nativePatternTrackPartLabels();
        if(!nativePatternTrackPart||nativePatternTrackPartLabels!=labels){
            const auto sync=[this]{
                if(nativePatternTrackPart&&propertiesWindow&&propertiesWindow->shows(*nativePatternTrackPart)
                    &&propertySheet.nativePatternTrackPartTarget())
                    nativePatternTrackPart->update(propertySheet.nativePatternTrackPartState(),false);
            };
            auto pane=std::make_unique<desktop::NativePatternTrackPartProperties>(labels,
                desktop::NativePatternTrackPartProperties::Actions{
                    .editNumber=[this,sync](auto field,const auto& text,int delta){propertySheet.changeNativePatternTrackPartNumber(field,text,delta);sync();},
                    .editText=[this,sync](auto field,const auto& text){propertySheet.changeNativePatternTrackPartText(field,text);sync();},
                    .choose=[this,sync](auto field,int value){propertySheet.changeNativePatternTrackPartChoice(field,value);sync();},
                    .open=[this](auto button,void* owner){
                        propertySheet.openNativePatternTrackPartAction(button,owner,[safe=Reference(this),button]{
                            if(safe&&safe->nativePatternTrackPart&&safe->propertiesWindow
                                &&safe->propertiesWindow->shows(*safe->nativePatternTrackPart))
                                safe->nativePatternTrackPart->focusButton(button);
                        });
                    },
                    .setAutomatic=[this,sync](bool enabled){propertySheet.changeNativePatternTrackPartAutomatic(enabled);sync();},
                    .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativePatternTrackTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativePatternTrackPartState(),true);
            propertiesWindow->display(*pane);
            nativePatternTrackPart=std::move(pane);
            nativePatternTrackPartLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativePatternTrackPart)||nativePatternTrackPartDocument.lock()!=target.first
                ||nativePatternTrackPartAddress!=target.second;
            nativePatternTrackPart->update(propertySheet.nativePatternTrackPartState(),reset);
            propertiesWindow->display(*nativePatternTrackPart);
        }
        nativePatternTrackPartDocument=target.first;
        nativePatternTrackPartAddress=target.second;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void synchronizeNativeWaveSample(const dm::Region* preview=nullptr) {
        if(nativeWaveSampleProperties&&propertiesWindow&&propertiesWindow->shows(*nativeWaveSampleProperties)
            &&propertySheet.nativeWaveSampleTarget())
            nativeWaveSampleProperties->update(propertySheet.nativeWaveSampleState(preview),false);
    }

    void showNativeWaveSampleProperties(const ProducerProperties::NativeWaveTarget& target) {
        const auto labels=propertySheet.nativeWaveSampleLabels();
        if(!nativeWaveSampleProperties||nativeWaveSampleLabels!=labels){
            auto pane=std::make_unique<desktop::NativeWaveSampleProperties>(labels,desktop::NativeWaveSampleProperties::Actions{
                .edit=[this](auto field,const auto& value,int delta){
                    propertySheet.changeNativeWaveSampleNumber(field,value,delta);synchronizeNativeWaveSample();
                },
                .toggle=[this](auto check,bool enabled){
                    propertySheet.changeNativeWaveSampleCheck(check,enabled);synchronizeNativeWaveSample();
                },
                .slide=[this](auto field,double value){
                    propertySheet.changeNativeWaveSampleLevel(field,value);synchronizeNativeWaveSample();
                },
                .selectPlayback=[this](unsigned mode){propertySheet.changeNativeWaveSamplePlayback(mode);synchronizeNativeWaveSample();},
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeWaveSampleTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeWaveSampleState(),true);
            propertiesWindow->display(*pane);
            nativeWaveSampleProperties=std::move(pane);
            nativeWaveSampleLabels=labels;
        }else{
            const auto reset=!propertiesWindow->shows(*nativeWaveSampleProperties)
                ||nativeWaveSampleDocument.lock()!=target.document||nativeWaveSampleIndex!=target.wave;
            nativeWaveSampleProperties->update(propertySheet.nativeWaveSampleState(),reset);
            propertiesWindow->display(*nativeWaveSampleProperties);
        }
        nativeWaveSampleDocument=target.document;
        nativeWaveSampleIndex=target.wave;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeWaveCompressionProperties(const ProducerProperties::NativeWaveTarget& target) {
        const auto labels=propertySheet.nativeWaveCompressionLabels();
        if(!nativeWaveCompressionProperties||nativeWaveCompressionLabels!=labels){
            const auto sync=[this]{
                if(nativeWaveCompressionProperties&&propertiesWindow&&propertiesWindow->shows(*nativeWaveCompressionProperties)
                    &&propertySheet.nativeWaveCompressionTarget())
                    nativeWaveCompressionProperties->update(propertySheet.nativeWaveCompressionState(),false);
            };
            auto pane=std::make_unique<desktop::NativeWaveCompressionProperties>(labels,desktop::NativeWaveCompressionProperties::Actions{
                .stream=[this,sync](bool enabled){propertySheet.changeNativeWaveStreaming(false,enabled);sync();},
                .noPreroll=[this,sync](bool enabled){propertySheet.changeNativeWaveStreaming(true,enabled);sync();},
                .readAhead=[this,sync](const auto& value,int delta){propertySheet.changeNativeWaveReadAhead(value,delta);sync();},
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeWaveCompressionTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeWaveCompressionState(),true);
            propertiesWindow->display(*pane);
            nativeWaveCompressionProperties=std::move(pane);
            nativeWaveCompressionLabels=labels;
        }else{
            const auto reset=!propertiesWindow->shows(*nativeWaveCompressionProperties)
                ||nativeWaveCompressionDocument.lock()!=target.document||nativeWaveCompressionIndex!=target.wave;
            nativeWaveCompressionProperties->update(propertySheet.nativeWaveCompressionState(),reset);
            propertiesWindow->display(*nativeWaveCompressionProperties);
        }
        nativeWaveCompressionDocument=target.document;
        nativeWaveCompressionIndex=target.wave;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeWaveInfoProperties(const ProducerProperties::NativeWaveTarget& target) {
        const auto labels=propertySheet.nativeWaveInfoLabels();
        if(!nativeWaveInfoProperties||nativeWaveInfoLabels!=labels){
            auto pane=std::make_unique<desktop::NativeWaveInfoProperties>(labels,desktop::NativeWaveInfoProperties::Actions{
                .edit=[this](auto index,const auto& text){
                    propertySheet.changeNativeWaveInfo(index,text);
                    if(nativeWaveInfoProperties&&propertiesWindow&&propertiesWindow->shows(*nativeWaveInfoProperties)
                        &&propertySheet.nativeWaveInfoTarget())
                        nativeWaveInfoProperties->update(propertySheet.nativeWaveInfoState(),false);
                },
                .editGuid=[this]{
                    if(!propertiesWindow)return;
                    propertySheet.openNativeWaveInfoGuid(propertiesWindow->contentView(),
                        [safe=Reference(this)]{
                            if(safe&&safe->nativeWaveInfoProperties&&safe->propertiesWindow
                                &&safe->propertiesWindow->shows(*safe->nativeWaveInfoProperties))
                                safe->nativeWaveInfoProperties->focusGuid();
                        });
                },
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeWaveInfoTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeWaveInfoState(),true);
            propertiesWindow->display(*pane);
            nativeWaveInfoProperties=std::move(pane);
            nativeWaveInfoLabels=labels;
        }else{
            const auto reset=!propertiesWindow->shows(*nativeWaveInfoProperties)||nativeWaveInfoDocument.lock()!=target.document
                ||nativeWaveInfoIndex!=target.wave;
            nativeWaveInfoProperties->update(propertySheet.nativeWaveInfoState(),reset);
            propertiesWindow->display(*nativeWaveInfoProperties);
        }
        nativeWaveInfoDocument=target.document;
        nativeWaveInfoIndex=target.wave;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeDocumentInfoProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeDocumentInfoLabels();
        if(!nativeDocumentInfoProperties||nativeDocumentInfoLabels!=labels){
            auto properties=std::make_unique<desktop::NativeDocumentInfoProperties>(labels,
                desktop::NativeDocumentInfoProperties::Actions{
                    .edit=[this](auto field,const auto& value){
                        propertySheet.changeNativeDocumentInfo(field,value);
                        if(nativeDocumentInfoProperties&&propertiesWindow&&propertiesWindow->shows(*nativeDocumentInfoProperties)
                            &&propertySheet.nativeDocumentInfoDocument())nativeDocumentInfoProperties->update(propertySheet.nativeDocumentInfoState(),false);
                    },
                    .editGuid=[this]{
                        if(!propertiesWindow)return;
                        propertySheet.openNativeDocumentInfoGuid(propertiesWindow->contentView(),
                            [safe=Reference(this)]{
                                if(safe&&safe->nativeDocumentInfoProperties&&safe->propertiesWindow
                                    &&safe->propertiesWindow->shows(*safe->nativeDocumentInfoProperties))
                                    safe->nativeDocumentInfoProperties->focusGuid();
                            });
                    },
                    .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeDocumentInfoTab(tab,keepTabFocus);}});
            properties->commandKey=[this](auto key){return propertiesCommandKey(key);};
            properties->update(propertySheet.nativeDocumentInfoState(),true);
            propertiesWindow->display(*properties);
            nativeDocumentInfoProperties=std::move(properties);
            nativeDocumentInfoLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeDocumentInfoProperties)||nativeDocumentInfoDocument.lock()!=document;
            nativeDocumentInfoProperties->update(propertySheet.nativeDocumentInfoState(),reset);
            propertiesWindow->display(*nativeDocumentInfoProperties);
        }
        nativeDocumentInfoDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeSegmentLoopProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeSegmentLoopLabels();
        if(!nativeSegmentLoopProperties||nativeSegmentLoopLabels!=labels){
            const auto sync=[this]{
                if(propertiesWindow&&nativeSegmentLoopProperties&&propertiesWindow->shows(*nativeSegmentLoopProperties)
                    &&propertySheet.nativeSegmentLoopDocument())nativeSegmentLoopProperties->update(propertySheet.nativeSegmentLoopState(),false);
            };
            auto properties=std::make_unique<desktop::NativeSegmentLoopProperties>(labels,
                desktop::NativeSegmentLoopProperties::Actions{
                    .edit=[this,sync](auto field,const auto& text,int delta){propertySheet.changeNativeSegmentLoop(field,text,delta);sync();},
                    .cancel=[this,sync]{propertySheet.cancelNativeSegmentLoop();sync();},
                    .setInfinite=[this,sync](bool set){propertySheet.setNativeSegmentLoopInfinite(set);sync();},
                    .setClock=[this,sync](bool set){propertySheet.setNativeSegmentLoopClock(set);sync();},
                    .resetLoop=[this,sync]{propertySheet.resetNativeSegmentLoop();sync();},
                    .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeSegmentLoopTab(tab,keepTabFocus);},
                    .warningPlacement=[this]{
                        const auto b=IntRect{221,122}.withCentre(mainScreenBounds().getCentre())
                            .constrainedWithin(windowWorkArea(mainContentView()).reduced(12));
                        return desktop::sequence::Rect{static_cast<float>(b.getX()),static_cast<float>(b.getY()),221,122};
                    }});
            properties->commandKey=[this](auto key){return propertiesCommandKey(key);};
            properties->update(propertySheet.nativeSegmentLoopState(),true);
            propertiesWindow->display(*properties);
            nativeSegmentLoopProperties=std::move(properties);
            nativeSegmentLoopLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeSegmentLoopProperties)||nativeSegmentLoopDocument.lock()!=document;
            nativeSegmentLoopProperties->update(propertySheet.nativeSegmentLoopState(),reset);
            propertiesWindow->display(*nativeSegmentLoopProperties);
        }
        nativeSegmentLoopDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeSegmentBoundaryProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeSegmentBoundaryLabels();
        if(!nativeSegmentBoundaryProperties||nativeSegmentBoundaryLabels!=labels){
            auto properties=std::make_unique<desktop::NativeSegmentBoundaryProperties>(labels,
                desktop::NativeSegmentBoundaryProperties::Actions{
                    .edit=[this](auto field,int value){
                        propertySheet.changeNativeSegmentBoundary(field,value);
                        if(nativeSegmentBoundaryProperties&&propertiesWindow&&propertiesWindow->shows(*nativeSegmentBoundaryProperties)
                            &&propertySheet.nativeSegmentBoundaryDocument())
                            nativeSegmentBoundaryProperties->update(propertySheet.nativeSegmentBoundaryState(),false);
                    },
                    .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeSegmentBoundaryTab(tab,keepTabFocus);}});
            properties->commandKey=[this](auto key){return propertiesCommandKey(key);};
            properties->update(propertySheet.nativeSegmentBoundaryState(),true);
            propertiesWindow->display(*properties);
            nativeSegmentBoundaryProperties=std::move(properties);
            nativeSegmentBoundaryLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeSegmentBoundaryProperties)||nativeSegmentBoundaryDocument.lock()!=document;
            nativeSegmentBoundaryProperties->update(propertySheet.nativeSegmentBoundaryState(),reset);
            propertiesWindow->display(*nativeSegmentBoundaryProperties);
        }
        nativeSegmentBoundaryDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeSegmentOverviewProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeSegmentOverviewLabels();
        if(!nativeSegmentOverviewProperties||nativeSegmentOverviewLabels!=labels){
            const auto sync=[this]{
                if(nativeSegmentOverviewProperties&&propertiesWindow&&propertiesWindow->shows(*nativeSegmentOverviewProperties)
                    &&propertySheet.nativeSegmentOverviewDocument())
                    nativeSegmentOverviewProperties->update(propertySheet.nativeSegmentOverviewState(),false);
            };
            auto properties=std::make_unique<desktop::NativeSegmentOverviewProperties>(labels,
                desktop::NativeSegmentOverviewProperties::Actions{
                    .rename=[this,sync](const auto& text){propertySheet.changeNativeSegmentOverviewText(true,text);sync();},
                    .changeTempo=[this,sync](const auto& text){propertySheet.changeNativeSegmentOverviewText(false,text);sync();},
                    .changeNumber=[this,sync](auto field,const auto& text,int delta){propertySheet.changeNativeSegmentOverviewNumber(field,text,delta);sync();},
                    .cancel=[this,sync]{propertySheet.cancelNativeSegmentOverview();sync();},
                    .setExtend=[this,sync](bool enabled){propertySheet.setNativeSegmentOverviewExtend(enabled);sync();},
                    .setEmbeddedAudioPath=[this,sync](bool enabled){propertySheet.setNativeSegmentOverviewAudioPath(enabled);sync();},
                    .openLength=[this](void* owner){
                        propertySheet.openNativeSegmentOverviewLength(owner,[safe=Reference(this)]{
                            if(safe&&safe->nativeSegmentOverviewProperties&&safe->propertiesWindow
                                &&safe->propertiesWindow->shows(*safe->nativeSegmentOverviewProperties))
                                safe->nativeSegmentOverviewProperties->focusLength();
                        });
                    },
                    .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeSegmentOverviewTab(tab,keepTabFocus);}});
            properties->commandKey=[this](auto key){return propertiesCommandKey(key);};
            properties->update(propertySheet.nativeSegmentOverviewState(),true);
            propertiesWindow->display(*properties);
            nativeSegmentOverviewProperties=std::move(properties);
            nativeSegmentOverviewLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeSegmentOverviewProperties)||nativeSegmentOverviewDocument.lock()!=document;
            nativeSegmentOverviewProperties->update(propertySheet.nativeSegmentOverviewState(),reset);
            propertiesWindow->display(*nativeSegmentOverviewProperties);
        }
        nativeSegmentOverviewDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativePropertyRows(ProducerProperties::NativeRowsPage page) {
        const auto index=static_cast<std::size_t>(page);
        const auto document=propertySheet.nativeRowsDocument();
        const auto labels=propertySheet.nativeRowsLabels(page==ProducerProperties::NativeRowsPage::fallback);
        const auto bandAddress=propertySheet.nativeBandDetailsAddress();
        auto& pane=nativePropertyRows[index];
        if(!pane||nativePropertyRowsLabels[index]!=labels){
            auto properties=std::make_unique<desktop::NativePropertyRows>(labels,desktop::NativePropertyRows::Actions{
                .edit=[this,page,index](const auto& key,const auto& value){
                    propertySheet.changeNativeRow(page,key,value);
                    if(nativePropertyRows[index]&&propertiesWindow&&propertiesWindow->shows(*nativePropertyRows[index])
                        &&(propertySheet.nativeRowsPage()==page||
                            (page==ProducerProperties::NativeRowsPage::fallback&&propertySheet.nativeFallbackRowsAvailable())))
                        nativePropertyRows[index]->update(propertySheet.nativeRowsState(page),false);
                },
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeRowsTab(tab,keepTabFocus);},
                .openExtraBars=[this,index](void* owner){
                    propertySheet.showSequenceExtraBarsDialog(owner,[safe=Reference(this),index]{
                        if(safe&&safe->propertiesWindow&&safe->nativePropertyRows[index]
                            &&safe->propertiesWindow->shows(*safe->nativePropertyRows[index]))
                            safe->nativePropertyRows[index]->focusFirst();
                    });
                },
                .openFiles=[this,page] {
                    if(propertySheet.nativeRowsPage()==page&&propertySheet.containerFiles)
                        if(const auto document=propertySheet.nativeRowsDocument())propertySheet.containerFiles(document);
                }});
            properties->commandKey=[this](auto key){return propertiesCommandKey(key);};
            properties->update(propertySheet.nativeRowsState(page),true);
            propertiesWindow->display(*properties);
            pane=std::move(properties);
            nativePropertyRowsLabels[index]=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*pane)||nativePropertyRowsDocuments[index].lock()!=document
                ||(bandAddress&&nativeRowsBandAddress!=bandAddress);
            pane->update(propertySheet.nativeRowsState(page),reset);
            propertiesWindow->display(*pane);
        }
        nativePropertyRowsDocuments[index]=document;
        if(bandAddress)nativeRowsBandAddress=bandAddress;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeStyleSeedProperties() {
        const auto labels=propertySheet.nativeStyleSeedLabels();
        if(!nativeStyleSeedProperties||nativeStyleSeedPropertiesLabels!=labels){
            auto pane=std::make_unique<desktop::NativeStyleSeedProperties>(labels,desktop::NativeStyleSeedProperties::Actions{
                .toggle=[this](bool enabled){propertySheet.changeNativeStyleSeedEnabled(enabled);},
                .generate=[this]{propertySheet.generateNativeStyleSeed();},
                .edit=[this](void* owner){
                    propertySheet.showStyleSeedDialog(owner,[safe=Reference(this)]{
                        if(safe&&safe->propertiesWindow&&safe->nativeStyleSeedProperties
                            &&safe->propertiesWindow->shows(*safe->nativeStyleSeedProperties))
                            safe->nativeStyleSeedProperties->focusEdit();
                    });
                },
                .openTab=[this](std::size_t index,bool keepTabFocus){propertySheet.openNativeStyleSeedTab(index,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeStyleSeedState());
            propertiesWindow->display(*pane);
            nativeStyleSeedProperties=std::move(pane);
            nativeStyleSeedPropertiesLabels=labels;
        }else{
            nativeStyleSeedProperties->update(propertySheet.nativeStyleSeedState());
            propertiesWindow->display(*nativeStyleSeedProperties);
        }
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeChordTrackKeyProperties(const ProducerProperties::ChordTrackKeyTarget& target) {
        const auto labels=propertySheet.nativeChordTrackKeyLabels();
        if(!nativeChordTrackKeyProperties||nativeChordTrackKeyLabels!=labels){
            const auto update=[this]{
                if(nativeChordTrackKeyProperties&&propertiesWindow&&propertiesWindow->shows(*nativeChordTrackKeyProperties)
                    &&propertySheet.nativeChordTrackKeyTarget())
                    nativeChordTrackKeyProperties->update(propertySheet.nativeChordTrackKeyState(),false);
            };
            auto pane=std::make_unique<desktop::NativeChordTrackKeyProperties>(labels,desktop::NativeChordTrackKeyProperties::Actions{
                .edit=[this,update](std::size_t field,const std::string& value,int delta){
                    propertySheet.editNativeChordTrackKey(field,value,delta);
                    update();
                },
                .changeSpelling=[this,update](bool flats){propertySheet.changeNativeChordTrackKeySpelling(flats);update();},
                .toggleTone=[this,update](unsigned note){propertySheet.toggleNativeChordTrackKeyTone(note);update();},
                .openTab=[this](std::size_t tab,bool keepFocus){propertySheet.openNativeChordTrackKeyTab(tab,keepFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeChordTrackKeyState(),true);
            propertiesWindow->display(*pane);
            nativeChordTrackKeyProperties=std::move(pane);
            nativeChordTrackKeyLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeChordTrackKeyProperties)
                ||nativeChordTrackKeyDocument.lock()!=target.first||nativeChordTrackKeyTrack!=target.second;
            nativeChordTrackKeyProperties->update(propertySheet.nativeChordTrackKeyState(),reset);
            propertiesWindow->display(*nativeChordTrackKeyProperties);
        }
        nativeChordTrackKeyDocument=target.first;
        nativeChordTrackKeyTrack=target.second;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeChordScaleProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeChordScaleLabels();
        if(!nativeChordScaleProperties||nativeChordScaleLabels!=labels){
            const auto synchronize=[this]{
                if(nativeChordScaleProperties&&propertiesWindow&&propertiesWindow->shows(*nativeChordScaleProperties)
                    &&propertySheet.nativeChordScaleDocument()){
                    nativeChordScaleProperties->update(propertySheet.nativeChordScaleState(),false);
                    return true;
                }
                return false;
            };
            auto pane=std::make_unique<desktop::NativeChordScaleProperties>(labels,desktop::NativeChordScaleProperties::Actions{
                .transpose=[this,synchronize](int delta){
                    propertySheet.transposeNativeChord(delta);
                    if(synchronize())nativeChordScaleProperties->focusSignpostRoot();
                },
                .spellWithFlats=[this,synchronize](bool flats){propertySheet.setNativeChordSpelling(flats);synchronize();},
                .toggle=[this,synchronize](unsigned level,unsigned note,bool scale){
                    propertySheet.toggleNativeChordScaleTone(level,note,scale);
                    synchronize();
                },
                .play=[this]{propertySheet.playNativeMapChord();},
                .rows={
                    .edit=[this,synchronize](const auto& key,const auto& value){
                        propertySheet.changeNativeChordScaleField(key,value);
                        synchronize();
                    },
                    .openTab=[this](std::size_t tab,bool keepTabFocus){propertySheet.openNativeChordScaleTab(tab,keepTabFocus);}}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeChordScaleState(),true);
            propertiesWindow->display(*pane);
            nativeChordScaleProperties=std::move(pane);
            nativeChordScaleLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeChordScaleProperties)||nativeChordScaleDocument.lock()!=document;
            nativeChordScaleProperties->update(propertySheet.nativeChordScaleState(),reset);
            propertiesWindow->display(*nativeChordScaleProperties);
        }
        nativeChordScaleDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeChordInversionProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeChordInversionLabels();
        if(!nativeChordInversionProperties||nativeChordInversionLabels!=labels){
            auto pane=std::make_unique<desktop::NativeChordInversionProperties>(labels,desktop::NativeChordInversionProperties::Actions{
                .changeLegal=[this](unsigned level,std::uint32_t allowed){
                    propertySheet.changeChordInversion(level,allowed);
                    if(nativeChordInversionProperties&&propertiesWindow&&propertiesWindow->shows(*nativeChordInversionProperties)
                        &&propertySheet.nativeChordInversionDocument())
                        nativeChordInversionProperties->update(propertySheet.nativeChordInversionState(),false);
                },
                .audition=[this](std::uint64_t tones){propertySheet.auditionChordInversion(tones);},
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeChordInversionTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeChordInversionState(),true);
            propertiesWindow->display(*pane);
            nativeChordInversionProperties=std::move(pane);
            nativeChordInversionLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeChordInversionProperties)||nativeChordInversionDocument.lock()!=document;
            nativeChordInversionProperties->update(propertySheet.nativeChordInversionState(),reset);
            propertiesWindow->display(*nativeChordInversionProperties);
        }
        nativeChordInversionDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeTimingProperties(const ProducerProperties::TimingTarget& target) {
        const auto kind=target.second;
        const auto index=static_cast<std::size_t>(kind);
        const auto labels=propertySheet.nativeTimingLabels(kind);
        auto& properties=nativeTimingProperties[index];
        if(!properties||nativeTimingPropertiesLabels[index]!=labels){
            auto pane=std::make_unique<desktop::NativeTimingProperties>(labels,desktop::NativeTimingProperties::Actions{
                .edit=[this,kind,index](std::size_t field,const auto& text,int delta){
                    propertySheet.changeNativeTiming(kind,field,text,delta);
                    const auto current=propertySheet.nativeTimingTarget();
                    if(current&&current->second==kind&&nativeTimingProperties[index]&&propertiesWindow
                        &&propertiesWindow->shows(*nativeTimingProperties[index]))
                        nativeTimingProperties[index]->update(propertySheet.nativeTimingState(kind),false);
                },
                .openMeter=[this,index](void* owner){
                    propertySheet.openNativeTimingMeter(owner,[safe=Reference(this),index]{
                        if(safe&&safe->nativeTimingProperties[index]&&safe->propertiesWindow
                            &&safe->propertiesWindow->shows(*safe->nativeTimingProperties[index]))
                            safe->nativeTimingProperties[index]->focusMeter();
                    });
                }});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeTimingState(kind),true);
            propertiesWindow->display(*pane);
            properties=std::move(pane);
            nativeTimingPropertiesLabels[index]=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*properties)||nativeTimingDocument.lock()!=target.first;
            properties->update(propertySheet.nativeTimingState(kind),reset);
            propertiesWindow->display(*properties);
        }
        nativeTimingDocument=target.first;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeSwitchPointProperties(Timeline& timeline) {
        const auto labels=propertySheet.nativeSwitchPointLabels();
        if(!nativeSwitchPointProperties||nativeSwitchPointLabels!=labels){
            auto pane=std::make_unique<desktop::NativeSwitchPointProperties>(labels,[this](std::size_t index,bool enabled){
                propertySheet.changeNativeSwitchPoint(index,enabled);
                if(nativeSwitchPointProperties&&propertiesWindow&&propertiesWindow->shows(*nativeSwitchPointProperties))
                    nativeSwitchPointProperties->update(propertySheet.nativeSwitchPointState(),false);
            });
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeSwitchPointState(),true);
            propertiesWindow->display(*pane);
            nativeSwitchPointProperties=std::move(pane);
            nativeSwitchPointLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeSwitchPointProperties)||nativeSwitchPointTimeline!=&timeline;
            nativeSwitchPointProperties->update(propertySheet.nativeSwitchPointState(),reset);
            propertiesWindow->display(*nativeSwitchPointProperties);
        }
        nativeSwitchPointTimeline=&timeline;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativePatternVariationProperties(const ProducerProperties::PatternVariationTarget& target) {
        const auto kind=target.second;
        const auto index=static_cast<std::size_t>(kind);
        const auto labels=propertySheet.nativeRowsLabels();
        auto& pane=nativePatternVariationProperties[index];
        if(!pane||nativePatternVariationLabels[index]!=labels){
            auto properties=std::make_unique<desktop::NativePatternVariationProperties>(labels,
                desktop::NativePatternVariationProperties::Actions{
                    .edit=[this,index,kind](std::uint32_t mask){
                        propertySheet.changeNativePatternVariations(kind,mask);
                        auto& current=nativePatternVariationProperties[index];
                        const auto currentTarget=propertySheet.nativePatternVariationTarget();
                        if(current&&currentTarget&&currentTarget->second==kind&&propertiesWindow&&propertiesWindow->shows(*current))
                            current->update(propertySheet.nativePatternVariationState(kind),false);
                    },
                    .openTab=[this](std::size_t tab,bool keepTabFocus){propertySheet.openNativePatternVariationTab(tab,keepTabFocus);}});
            properties->commandKey=[this](auto key){return propertiesCommandKey(key);};
            properties->update(propertySheet.nativePatternVariationState(kind),true);
            propertiesWindow->display(*properties);
            pane=std::move(properties);
            nativePatternVariationLabels[index]=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*pane)||nativePatternVariationDocument.lock()!=target.first;
            pane->update(propertySheet.nativePatternVariationState(kind),reset);
            propertiesWindow->display(*pane);
        }
        nativePatternVariationDocument=target.first;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeNoteProperties(const ProducerProperties::NativeNoteTarget& target) {
        const auto kind=target.second;
        const auto index=static_cast<std::size_t>(kind);
        const auto labels=propertySheet.nativeNoteLabels(kind);
        auto& pane=nativeNoteProperties[index];
        if(!pane||nativeNoteLabels[index]!=labels){
            const auto sync=[this,index,kind]{
                auto& current=nativeNoteProperties[index];
                const auto active=propertySheet.nativeNoteTarget();
                if(current&&active&&active->second==kind&&propertiesWindow&&propertiesWindow->shows(*current))
                    current->update(propertySheet.nativeNoteState(kind),false);
            };
            auto properties=std::make_unique<desktop::NativeNoteProperties>(labels,desktop::NativeNoteProperties::Actions{
                .edit=[this,sync,kind](std::size_t field,const auto& text,int delta){
                    propertySheet.changeNativeNoteField(kind,field,text,delta);
                    sync();
                },
                .editExtra=[this,sync](std::size_t field,const auto& text){
                    propertySheet.changeNativeNoteExtra(field,text);
                    sync();
                },
                .openTab=[this](std::size_t tab,bool keepTabFocus){propertySheet.openNativeNoteTab(tab,keepTabFocus);}});
            properties->commandKey=[this](auto key){return propertiesCommandKey(key);};
            properties->update(propertySheet.nativeNoteState(kind),true);
            propertiesWindow->display(*properties);
            pane=std::move(properties);
            nativeNoteLabels[index]=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*pane)||nativeNoteDocument.lock()!=target.first;
            pane->update(propertySheet.nativeNoteState(kind),reset);
            propertiesWindow->display(*pane);
        }
        nativeNoteDocument=target.first;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeCurveResetProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeCurveResetLabels();
        if(!nativeCurveResetProperties||nativeCurveResetLabels!=labels){
            const auto sync=[this]{
                if(nativeCurveResetProperties&&propertiesWindow&&propertiesWindow->shows(*nativeCurveResetProperties)
                    &&propertySheet.nativeCurveResetDocument())
                    nativeCurveResetProperties->update(propertySheet.nativeCurveResetState(),false);
            };
            auto pane=std::make_unique<desktop::NativeCurveResetProperties>(labels,desktop::NativeCurveResetProperties::Actions{
                .enable=[this,sync](bool enabled){propertySheet.changeNativeCurveResetEnabled(enabled);sync();},
                .edit=[this,sync](std::size_t field,const auto& value,int delta){
                    propertySheet.changeNativeCurveResetField(field,value,delta);
                    sync();
                },
                .openTab=[this](std::size_t tab,bool keepTabFocus){propertySheet.openNativeCurveResetTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeCurveResetState(),true);
            propertiesWindow->display(*pane);
            nativeCurveResetProperties=std::move(pane);
            nativeCurveResetLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeCurveResetProperties)||nativeCurveResetDocument.lock()!=document;
            nativeCurveResetProperties->update(propertySheet.nativeCurveResetState(),reset);
            propertiesWindow->display(*nativeCurveResetProperties);
        }
        nativeCurveResetDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeCurveProperties(const std::shared_ptr<ProducerDocument>& document) {
        const auto labels=propertySheet.nativeCurveLabels();
        if(!nativeCurveProperties||nativeCurveLabels!=labels){
            const auto sync=[this]{
                if(nativeCurveProperties&&propertiesWindow&&propertiesWindow->shows(*nativeCurveProperties)
                    &&propertySheet.nativeCurveDocument())
                    nativeCurveProperties->update(propertySheet.nativeCurveState(),false);
            };
            auto pane=std::make_unique<desktop::NativeCurveProperties>(labels,desktop::NativeCurveProperties::Actions{
                .edit=[this,sync](std::size_t field,const auto& value,int delta,bool live){
                    propertySheet.changeNativeCurveField(field,value,delta,live);
                    sync();
                },
                .editController=[this,sync](const auto& key,const auto& value){
                    propertySheet.changeNativeCurveController(key,value);
                    sync();
                },
                .changeShape=[this,sync](std::size_t index){propertySheet.changeNativeCurveShape(index);sync();},
                .flip=[this,sync](bool vertical){propertySheet.flipNativeCurve(vertical);sync();},
                .openTab=[this](auto tab,bool keepTabFocus){propertySheet.openNativeCurveTab(tab,keepTabFocus);}});
            pane->commandKey=[this](auto key){return propertiesCommandKey(key);};
            pane->update(propertySheet.nativeCurveState(),true);
            propertiesWindow->display(*pane);
            nativeCurveProperties=std::move(pane);
            nativeCurveLabels=labels;
        }else{
            const bool reset=!propertiesWindow->shows(*nativeCurveProperties)||nativeCurveDocument.lock()!=document;
            nativeCurveProperties->update(propertySheet.nativeCurveState(),reset);
            propertiesWindow->display(*nativeCurveProperties);
        }
        nativeCurveDocument=document;
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeEchoCurveProperties(Timeline& view) {
        if(!nativeEchoCurveProperties){
            const auto update=[this]{
                if(propertiesWindow&&propertiesWindow->shows(*nativeEchoCurveProperties)&&propertySheet.nativeEchoCurveView())
                    nativeEchoCurveProperties->update(propertySheet.nativeEchoCurveState(),false);
            };
            nativeEchoCurveProperties=std::make_unique<desktop::NativeEchoCurveProperties>(
                propertySheet.nativeEchoCurveLabels(),desktop::NativeEchoCurveProperties::Actions{
                    .edit=[this,update](auto field,const auto& value,int delta){propertySheet.changeNativeEchoCurve(field,value,delta);update();},
                    .cancel=[this,update]{propertySheet.cancelNativeEchoCurve();update();},
                    .chooseShape=[this,update](int selected){propertySheet.chooseNativeEchoShape(selected);update();},
                    .changeMode=[this,update](auto index,bool enabled){propertySheet.changeNativeEchoMode(index,enabled);update();},
                    .flip=[this,update](bool horizontal){propertySheet.flipNativeEchoCurve(horizontal);update();}});
            nativeEchoCurveProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto address=view.selectedParamCurveAddress();
        const bool reset=!propertiesWindow->shows(*nativeEchoCurveProperties)
            ||static_cast<Timeline*>(nativeEchoCurveView)!=&view||nativeEchoCurveAddress!=address;
        nativeEchoCurveView=&view;
        nativeEchoCurveAddress=address;
        nativeEchoCurveProperties->update(propertySheet.nativeEchoCurveState(),reset);
        propertiesWindow->display(*nativeEchoCurveProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeParameterCurveProperties(Timeline& view) {
        if(!nativeParameterCurveProperties){
            nativeParameterCurveProperties=std::make_unique<desktop::NativeParameterCurveProperties>(
                propertySheet.nativeParameterCurveLabels(),desktop::NativeParameterCurveProperties::Actions{
                    .edit=[this](auto field,const auto& value){propertySheet.changeNativeParameterCurve(field,value);},
                    .choose=[this](auto group,int choice){propertySheet.chooseNativeParameterCurve(group,choice);},
                    .flip=[this](bool horizontal){propertySheet.flipNativeParameterCurve(horizontal);},
                    .openTab=[this](auto tab){propertySheet.openNativeParameterCurveTab(tab);}});
            nativeParameterCurveProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto address=view.selectedParamCurveAddress();
        const bool reset=!propertiesWindow->shows(*nativeParameterCurveProperties)
            ||static_cast<Timeline*>(nativeParameterCurveView)!=&view||nativeParameterCurveAddress!=address;
        nativeParameterCurveView=&view;
        nativeParameterCurveAddress=address;
        nativeParameterCurveProperties->update(propertySheet.nativeParameterCurveState(),reset);
        propertiesWindow->display(*nativeParameterCurveProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeStyleReferenceProperties(Timeline& view) {
        if(!nativeStyleReferenceProperties){
            nativeStyleReferenceProperties=std::make_unique<desktop::NativeStyleReferenceProperties>(
                propertySheet.nativeStyleReferenceLabels(),desktop::NativeStyleReferenceProperties::Actions{
                    .chooseSource=[this](std::size_t index){propertySheet.chooseNativeStyleReference(index);},
                    .editMeasure=[this](const auto& value){propertySheet.changeNativeStyleReferenceMeasure(value);},
                    .stepMeasure=[this](int delta){propertySheet.stepNativeStyleReferenceMeasure(delta);}});
            nativeStyleReferenceProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto* reference=view.selectedStyleRef();
        const auto address=std::pair{reference->track,reference->index};
        const bool reset=!propertiesWindow->shows(*nativeStyleReferenceProperties)
            ||static_cast<Timeline*>(nativeStyleReferenceView)!=&view||nativeStyleReferenceAddress!=address;
        nativeStyleReferenceView=&view;
        nativeStyleReferenceAddress=address;
        nativeStyleReferenceProperties->update(propertySheet.nativeStyleReferenceState(),reset);
        propertiesWindow->display(*nativeStyleReferenceProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeScriptProperties(const std::shared_ptr<ProducerDocument>& document) {
        if(!nativeScriptProperties){
            nativeScriptProperties=std::make_unique<desktop::NativeScriptProperties>(
                propertySheet.nativeScriptLabels(),desktop::NativeScriptProperties::Actions{
                    .rename=[this](const auto& value){propertySheet.changeNativeScript("script.name",value);},
                    .changeLanguage=[this](const auto& value){propertySheet.changeNativeScript("script.language",value);},
                    .changeFlag=[this](std::size_t index,bool enabled){
                        propertySheet.changeNativeScript(index==0?"script.load":"script.download",enabled?"1":"0");}});
            nativeScriptProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto reset=!propertiesWindow->shows(*nativeScriptProperties)||nativeScriptDocument.lock()!=document;
        nativeScriptDocument=document;
        nativeScriptProperties->update(propertySheet.nativeScriptState(),reset);
        propertiesWindow->display(*nativeScriptProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }

    void showNativeEmbeddedAudioPathProperties(const producer::formats::Chunk& path,bool openOnFirstTab) {
        if(!nativeEmbeddedAudioPathProperties){
            nativeEmbeddedAudioPathProperties=std::make_unique<desktop::NativeEmbeddedAudioPathProperties>(
                propertySheet.nativeEmbeddedAudioPathLabels());
            nativeEmbeddedAudioPathProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        auto values=propertySheet.nativeEmbeddedAudioPathValues(path);
        propertiesWindow->setName(ui("%s Audiopath Properties",juce::String(values.front())));
        nativeEmbeddedAudioPathProperties->update(std::move(values),openOnFirstTab);
        propertiesWindow->display(*nativeEmbeddedAudioPathProperties);
    }

    void showNativeChordMapProperties(const std::shared_ptr<ProducerDocument>& document) {
        if(!nativeChordMapProperties){
            nativeChordMapProperties=std::make_unique<desktop::NativeChordMapProperties>(
                propertySheet.nativeChordMapLabels(),desktop::NativeChordMapProperties::Actions{
                    .rename=[this](const auto& name){
                        if(const auto map=nativeChordMapDocument.lock())propertySheet.renameChordMap(*map,juce::String(name));
                    },
                    .changeMode=[this](bool variable){
                        if(const auto map=nativeChordMapDocument.lock())propertySheet.changeChordMapMode(*map,variable);
                    }});
            nativeChordMapProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto reset=!propertiesWindow->shows(*nativeChordMapProperties)||nativeChordMapDocument.lock()!=document;
        nativeChordMapDocument=document;
        nativeChordMapProperties->update(propertySheet.nativeChordMapState(*document),reset);
        propertiesWindow->display(*nativeChordMapProperties);
        propertiesWindow->setName(ui("%s Chordmap Properties",juce::String(document->name())));
    }

    void showNativeChordConnectionProperties(ChordMapEditor& editor) {
        if(!nativeChordConnectionProperties){
            nativeChordConnectionProperties=std::make_unique<desktop::NativeChordConnectionProperties>(
                propertySheet.nativeChordConnectionLabels(),[this](auto field,const auto& value,int delta){
                    auto* map=nativeChordConnectionEditor.get();
                    if(!map||!nativeChordConnectionAddress)return;
                    propertySheet.editNativeChordConnection(*map,*nativeChordConnectionAddress,field,value,delta);
                });
            nativeChordConnectionProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto selected=editor.selectedPathConnection();
        const auto address=selected?std::optional{selected->address}:std::nullopt;
        const auto reset=!propertiesWindow->shows(*nativeChordConnectionProperties)||
            nativeChordConnectionEditor.get()!=&editor||nativeChordConnectionAddress!=address;
        nativeChordConnectionEditor=&editor;
        nativeChordConnectionAddress=address;
        nativeChordConnectionProperties->update(propertySheet.nativeChordConnectionState(editor),reset);
        propertiesWindow->display(*nativeChordConnectionProperties);
        propertiesWindow->setName(TRANS("Connection Properties"));
    }

    void showNativeGrooveProperties(Timeline& view) {
        if(!nativeGrooveProperties){
            nativeGrooveProperties=std::make_unique<desktop::NativeGrooveProperties>(propertySheet.nativeGrooveLabels(),
                [this](auto field,const auto& value){propertySheet.changeNativeGroove(field,value);});
            nativeGrooveProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        const auto event=std::pair{view.selectedCommandTrack()->index,view.selectedCommand()->time};
        const auto reset=!propertiesWindow->shows(*nativeGrooveProperties)||static_cast<Timeline*>(nativeGrooveView)!=&view||nativeGrooveAddress!=event;
        nativeGrooveView=&view;
        nativeGrooveAddress=event;
        nativeGrooveProperties->update(propertySheet.nativeGrooveState(),reset);
        propertiesWindow->display(*nativeGrooveProperties);
        propertiesWindow->setName(propertySheet.windowTitle());
    }
    void showPropertiesWindow(bool noProperties=false,ChordMapEditor* connectionEditor=nullptr,
                              const std::shared_ptr<ProducerDocument>& chordMap={},
                              const producer::formats::Chunk* embeddedAudioPath=nullptr,
                              const dm::ContainedObject* containerReference=nullptr,
                              bool keepTabPosition=false) {
        if (!viewVisible(showPropertySheet)) return;
        if (!desktop::NativeAppKitWindow::viewIsShowing(mainContentView())) return;
        const bool newWindow=!propertiesWindow;
        if(newWindow){
            propertiesWindow=std::make_unique<PropertiesWindow>(mainContentView(),mainScreenBounds());
            propertiesWindow->geometryChanged=[this]{rememberPropertiesBounds();};
            propertiesWindow->closeRequested=[this]{setViewVisible(showPropertySheet,false);};
            propertiesWindow->installNativeEmptyKeys([this](auto event){return propertiesCommandKey(event);});
        }
        auto* triggerView=noProperties||containerReference?nullptr:propertySheet.segmentTriggerView();
        auto* scriptView=noProperties||connectionEditor||chordMap||embeddedAudioPath||containerReference?
            nullptr:propertySheet.scriptRoutineView();
        if(!scriptView)scriptRoutineProperties.view=nullptr;
        const auto* timeline=currentView();
        const bool emptyTriggerProperties=noProperties&&timeline&&timeline->showsEmptyPropertiesAfterSegmentTriggerUndo();
        const auto timedTrack=!noProperties&&!connectionEditor&&!chordMap&&!embeddedAudioPath&&!containerReference?
            propertySheet.timedTrackPropertiesState():std::nullopt;
        const auto signpost=!noProperties&&!connectionEditor&&!chordMap&&!embeddedAudioPath&&!containerReference?
            propertySheet.nativeSignpostState():std::nullopt;
        const auto layout=containerReference?PropertiesWindow::Layout::normal
            :connectionEditor?PropertiesWindow::Layout::chordConnection
            :chordMap?PropertiesWindow::Layout::chordMap
            :embeddedAudioPath?PropertiesWindow::Layout::embeddedAudioPath
            :scriptView?PropertiesWindow::Layout::scriptRoutine
            :propertySheet.showsScriptTrackProperties()?PropertiesWindow::Layout::scriptTrack
            :timedTrack&&propertySheet.showsSegmentTriggerTrackProperties()?PropertiesWindow::Layout::segmentTriggerTrack
            :timedTrack&&propertySheet.showsSignpostTrackProperties()?PropertiesWindow::Layout::signpostTrack
            :timedTrack&&propertySheet.showsMarkerTrackProperties()?PropertiesWindow::Layout::markerTrack
            :triggerView||emptyTriggerProperties||(!noProperties&&(propertySheet.showsSegmentTriggerTrackProperties()||
                propertySheet.showsSequencePropertiesAfterTriggerDrag()))?PropertiesWindow::Layout::segmentTrigger
            :propertySheet.showsStandaloneWaveProperties()?PropertiesWindow::Layout::standaloneWave
            :propertySheet.showsWaveProperties()?PropertiesWindow::Layout::dlsWave
            :propertySheet.showsDlsRegionProperties()?PropertiesWindow::Layout::dlsRegion
            :propertySheet.showsPChannelProperties()?PropertiesWindow::Layout::pchannel
            :propertySheet.showsMotifProperties()?PropertiesWindow::Layout::motif
            :propertySheet.showsSegmentLoopProperties()?PropertiesWindow::Layout::segmentLoop
            :propertySheet.showsGrooveLevelProperties()?PropertiesWindow::Layout::groove
            :propertySheet.showsMarkerProperties()?PropertiesWindow::Layout::marker
            :propertySheet.showsLyricProperties()?PropertiesWindow::Layout::lyric
            :(noProperties||propertySheet.showsChordProperties())?PropertiesWindow::Layout::chord
            :propertySheet.showsSignpostProperties()?PropertiesWindow::Layout::signpostGroup
            :propertySheet.showsPatternCurveProperties()?PropertiesWindow::Layout::patternCurve
            :propertySheet.showsPatternSwitchProperties()?PropertiesWindow::Layout::patternSwitch
            :propertySheet.showsPatternNoteProperties()?PropertiesWindow::Layout::patternNote
            :propertySheet.showsStyleReferenceProperties()?PropertiesWindow::Layout::styleReference
            :propertySheet.showsStyleTrackProperties()?PropertiesWindow::Layout::styleTrack
            :propertySheet.showsParameterTrackProperties()?PropertiesWindow::Layout::parameterTrack
            :propertySheet.showsEchoParameterCurveProperties()?PropertiesWindow::Layout::parameterCurve
            :propertySheet.showsPatternTrackProperties()?PropertiesWindow::Layout::patternTrack:PropertiesWindow::Layout::normal;
        const bool changedLayout=newWindow||propertiesWindow->layout!=layout;
        if(changedLayout){
            const bool keepCurveBounds=embeddedAudioPath&&propertiesWindow->isVisible()&&
                propertiesWindow->layout==PropertiesWindow::Layout::parameterCurve;
            const bool keepPosition=propertiesWindow->isVisible()&&(keepTabPosition||
                (scriptView&&propertiesWindow->layout==PropertiesWindow::Layout::normal));
            if(!newWindow&&propertiesWindow->isVisible())rememberPropertiesBounds();
            propertiesWindow->layout=layout;
            propertiesWindow->placeFor(mainScreenBounds(),layout,viewSettings->getValue(
                keepCurveBounds?"parameter-curve-properties-window":propertiesBoundsPreference()),keepPosition);
        }
        if(containerReference){
            auto& panel=bindContainerReference(target(),propertyContainerMember->first,*containerReference);
            propertiesWindow->display(panel);
            propertiesWindow->setName(juce::String(panel.title()));
        }else if(connectionEditor){
            showNativeChordConnectionProperties(*connectionEditor);
        }else if(chordMap){
            showNativeChordMapProperties(chordMap);
        }else if(embeddedAudioPath){
            showNativeEmbeddedAudioPathProperties(*embeddedAudioPath,changedLayout);
        }else if(!noProperties&&!fileProperties.expired()&&nativeFileProperties){
            propertiesWindow->display(*nativeFileProperties);
            propertiesWindow->setName(juce::String(nativeFileProperties->title()));
        }else if(!noProperties&&projectPropertiesSelected&&nativeProjectProperties){
            propertiesWindow->display(*nativeProjectProperties);
            propertiesWindow->setName(ui("%s Project Properties",juce::String(projectSession->name())));
        }else if(scriptView){
            propertiesWindow->display(bindScriptRoutineProperties(*scriptView));
            propertiesWindow->setName(TRANS("Script Routine Properties"));
        }else if(auto script=!noProperties?propertySheet.nativeScriptDocument():nullptr;script){
            showNativeScriptProperties(script);
        }else if(triggerView){
            propertiesWindow->display(bindSegmentTriggerProperties(*triggerView));
            propertiesWindow->setName(propertySheet.windowTitle());
        }else if(timedTrack){
            showTimedTrackProperties(*timedTrack);
        }else if(auto trackKey=!noProperties?propertySheet.nativeChordTrackKeyTarget():std::nullopt;trackKey){
            showNativeChordTrackKeyProperties(*trackKey);
        }else if(auto chord=!noProperties?propertySheet.nativeChordInversionDocument():nullptr;chord){
            showNativeChordInversionProperties(chord);
        }else if(auto chord=!noProperties?propertySheet.nativeChordScaleDocument():nullptr;chord){
            showNativeChordScaleProperties(chord);
        }else if(auto timing=!noProperties?propertySheet.nativeTimingTarget():std::nullopt;timing){
            showNativeTimingProperties(*timing);
        }else if(auto* point=!noProperties?propertySheet.nativeSwitchPointView():nullptr;point){
            showNativeSwitchPointProperties(*point);
        }else if(auto variation=!noProperties?propertySheet.nativePatternVariationTarget():std::nullopt;variation){
            showNativePatternVariationProperties(*variation);
        }else if(auto note=!noProperties?propertySheet.nativeNoteTarget():std::nullopt;note){
            showNativeNoteProperties(*note);
        }else if(auto reset=!noProperties?propertySheet.nativeCurveResetDocument():nullptr;reset){
            showNativeCurveResetProperties(reset);
        }else if(auto curve=!noProperties?propertySheet.nativeCurveDocument():nullptr;curve){
            showNativeCurveProperties(curve);
        }else if(signpost){
            showNativeSignpostProperties(*signpost);
        }else if(auto* style=!noProperties?propertySheet.nativeStyleReferenceView():nullptr;style){
            showNativeStyleReferenceProperties(*style);
        }else if(!noProperties&&propertySheet.showsNativeStyleSeed()){
            showNativeStyleSeedProperties();
        }else if(auto* parameter=!noProperties?propertySheet.nativeParameterCurveView():nullptr;parameter){
            showNativeParameterCurveProperties(*parameter);
        }else if(auto* echo=!noProperties?propertySheet.nativeEchoCurveView():nullptr;echo){
            showNativeEchoCurveProperties(*echo);
        }else if(auto loop=!noProperties?propertySheet.nativeSegmentLoopDocument():nullptr;loop){
            showNativeSegmentLoopProperties(loop);
        }else if(auto playback=!noProperties?propertySheet.nativeDlsPlaybackTarget():std::nullopt;playback){
            showNativeDlsPlaybackProperties(*playback);
        }else if(auto region=!noProperties?propertySheet.nativeDlsRegionTarget():std::nullopt;region){
            showNativeDlsRegionProperties(*region);
        }else if(auto motif=!noProperties?propertySheet.nativeMotifTarget():std::nullopt;motif){
            showNativeMotifProperties(*motif);
        }else if(auto motif=!noProperties?propertySheet.nativeMotifBoundaryTarget():std::nullopt;motif){
            showNativeMotifBoundary(*motif);
        }else if(auto pattern=!noProperties?propertySheet.nativePatternTrackPatternTarget():std::nullopt;pattern){
            showNativePatternTrackPattern(*pattern);
        }else if(auto part=!noProperties?propertySheet.nativePatternTrackPartTarget():std::nullopt;part){
            showNativePatternTrackPart(*part);
        }else if(auto wave=!noProperties?propertySheet.nativeWaveInfoTarget():std::nullopt;wave){
            showNativeWaveInfoProperties(*wave);
        }else if(auto wave=!noProperties?propertySheet.nativeWaveCompressionTarget():std::nullopt;wave){
            showNativeWaveCompressionProperties(*wave);
        }else if(auto wave=!noProperties?propertySheet.nativeWaveSampleTarget():std::nullopt;wave){
            showNativeWaveSampleProperties(*wave);
        }else if(auto info=!noProperties?propertySheet.nativeDocumentInfoDocument():nullptr;info){
            showNativeDocumentInfoProperties(info);
        }else if(auto boundary=!noProperties?propertySheet.nativeSegmentBoundaryDocument():nullptr;boundary){
            showNativeSegmentBoundaryProperties(boundary);
        }else if(auto overview=!noProperties?propertySheet.nativeSegmentOverviewDocument():nullptr;overview){
            showNativeSegmentOverviewProperties(overview);
        }else if(auto instrument=!noProperties?propertySheet.nativeBandInstrumentTarget():std::nullopt;instrument){
            showNativeBandInstrumentProperties(*instrument);
        }else if(auto rows=!noProperties?propertySheet.nativeRowsPage():std::nullopt;rows){
            showNativePropertyRows(*rows);
        }else if(auto band=!noProperties?propertySheet.nativeBandEventTarget():std::nullopt;band){
            showNativeBandEventProperties(*band);
        }else if(auto* lyric=!noProperties&&!connectionEditor&&!chordMap&&!embeddedAudioPath?
            propertySheet.nativeLyricView():nullptr;lyric){
            showNativeLyricProperties(*lyric);
        }else if(auto* marker=!noProperties&&!connectionEditor&&!chordMap&&!embeddedAudioPath?
            propertySheet.nativeMarkerView():nullptr;marker){
            showNativeMarkerProperties(*marker);
        }else if(auto* groove=!noProperties&&!connectionEditor&&!chordMap&&!embeddedAudioPath?
            propertySheet.nativeGrooveView():nullptr;groove){
            showNativeGrooveProperties(*groove);
        }else if(!noProperties&&propertySheet.nativeFallbackRowsAvailable()){
            showNativePropertyRows(ProducerProperties::NativeRowsPage::fallback);
        }else{
            propertiesWindow->displayEmpty();
            propertiesWindow->setName(noProperties?TRANS("Properties"):propertySheet.windowTitle());
        }
        if(!triggerView)triggerProperties.view=nullptr;
        if(!propertiesWindow->isVisible()){
            propertiesWindow->setShown(true);
            commands.commandStatusChanged();
        }
    }
    void arrangeChildWindows(desktop::Workspace::Arrangement arrangement) {
        workspace.arrange(arrangement);
        restoreEditorFocus(false);
    }
    void focusMainWindow() {
        if (mainWindow_) mainWindow_->focus();
    }
    void restoreEditorFocus(bool selectEditorProperties=true) {
        focusMainWindow();
        if (auto* editor = workspace.getActiveDocument(); editor) {
            if(selectEditorProperties)useEditorProperties();
            workspace.focusActiveDocument();
        } else if(tree.presentationVisible())tree.focusTree();
        refreshProperties();
    }
    void activateWindowMenuEditor(desktop::Workspace::Document& target) {
        const bool alreadyActive = workspace.getActiveDocument() == &target;
        if (auto* editor = dynamic_cast<DocumentEditor*>(&target))
            selectTreeDocument(editor->document);
        workspace.setActiveDocument(&target);
        if (workspace.getActiveDocument() == &target) {
            if (alreadyActive)
                activeChanged();
            restoreEditorFocus();
        }
    }
    void restoreWindowFocus(WindowFocus& previous) {
        auto restore = std::exchange(previous, {});
        if (!restore || !restore(FocusActivation::activateWindow)) restoreEditorFocus();
        commands.commandStatusChanged();
    }
    struct ScriptFocusTarget {
        juce::WeakReference<ScriptEditor> editor;
        ScriptEditor::NativeFocus focus;
    };
    std::optional<ScriptFocusTarget> focusedNativeScript() const {
        if(auto* script=dynamic_cast<ScriptEditor*>(workspace.getActiveDocument()))
            if(auto focus=script->nativeEditorFocus())return ScriptFocusTarget{script,*focus};
        return std::nullopt;
    }
    bool restoreNativeScript(std::optional<ScriptFocusTarget>& previous) {
        const auto target=std::exchange(previous,std::nullopt);
        if(!target||!target->editor||workspace.getActiveDocument()!=target->editor.get())return false;
        focusMainWindow();
        if(!target->editor->restoreNativeEditorFocus(target->focus))return false;
        commands.commandStatusChanged();
        return true;
    }
    ScriptMessageWindow& scriptMessages() {
        if(!messageWindow){
            messageWindow=std::make_unique<ScriptMessageWindow>(mainContentView());
            messageWindow->closed=[this]{
                if(restoreNativeScript(messageScriptFocus)){
                    messageFocus=nullptr;
                    return;
                }
                restoreWindowFocus(messageFocus);
            };
        }
        return *messageWindow;
    }
    bool messagesHaveFocus() const {
        return messageWindow && messageWindow->isVisible() && messageWindow->isActiveWindow();
    }
    void openScriptMessages() {
        auto& window=scriptMessages();
        if (!messagesHaveFocus()) {
            messageScriptFocus = focusedNativeScript();
            messageFocus = focusBeforeMenu();
        }
        window.show();
        commands.commandStatusChanged();
    }
    bool helpHasFocus() const {
        return helpWindow && helpWindow->isVisible() && helpWindow->isActiveWindow();
    }
    juce::String helpTopicForFocus() const {
        if(propertiesHasFocus()&&propertySheet.showsPatternTrackProperties())
            return "pattern-track-properties";
        if(messagesHaveFocus())
            return "message-window";
        const auto* active=workspace.getActiveDocument();
        if(const auto* view=currentView()){
            if(view->hasPatternCCFocus()||view->selectionKind()==Timeline::Selection::patternSwitch)
                return "pattern-variations";
            if(view->selectedPatternNote()||view->selectedPatternPart())
                return "pattern-track";
            using Selection=Timeline::Selection;
            switch(view->selectionKind()){
                case Selection::note:return "sequence-track#edit-notes";
                case Selection::curve:return "sequence-controller-curves";
                case Selection::tempo:return "segment-tempo-meter#tempo";
                case Selection::meter:return "segment-tempo-meter#time-signature";
                case Selection::wave:return "wave-track";
                case Selection::band:return "band-track";
                case Selection::chord:return "chord-track";
                case Selection::signpost:case Selection::chordMapRef:case Selection::chordMapHeader:return "compose-chords";
                case Selection::command:return "segment-cues#groove";
                case Selection::marker:return "segment-cues#markers";
                case Selection::lyric:return "segment-cues#lyric";
                case Selection::mute:return "segment-mute";
                case Selection::parameter:return "parameter-control";
                case Selection::segmentRef:return "segment-trigger-script#triggers";
                case Selection::scriptCall:return "segment-trigger-script#scripts";
                case Selection::styleRef:return "style-track";
                case Selection::segment:case Selection::trackHeader:case Selection::patternSwitch:break;
            }
            if(const auto selected=view->selectedTrackHeader()){
                const auto& segment=view->document->segment();
                if(const auto track=std::ranges::find(segment.tracks,*selected,&dm::TrackInfo::index);track!=segment.tracks.end()){
                    switch(track->classId){
                        case dm::patternTrackClass:return "pattern-track";
                        case dm::sequenceTrackClass:return "sequence-track";
                        case dm::tempoTrackClass:return "segment-tempo-meter#tempo";
                        case dm::meterTrackClass:return "segment-tempo-meter#time-signature";
                        case dm::waveTrackClass:return "wave-track";
                        case dm::bandTrackClass:return "band-track";
                        case dm::chordTrackClass:return "chord-track";
                        case dm::signpostTrackClass:case dm::chordMapTrackClass:return "compose-chords";
                        case dm::commandTrackClass:return "segment-cues#groove";
                        case dm::markerTrackClass:return "segment-cues#markers";
                        case dm::lyricTrackClass:return "segment-cues#lyric";
                        case dm::muteTrackClass:return "segment-mute";
                        case dm::paramTrackClass:return "parameter-control";
                        case dm::segmentTriggerClass:return "segment-trigger-script#triggers";
                        case dm::scriptTrackClass:return "segment-trigger-script#scripts";
                        case dm::styleTrackClass:return "style-track";
                    }
                }
            }
            return propertiesHasFocus()?"segment-settings#properties":"segment";
        }
        if(const auto* pattern=dynamic_cast<const PatternEditor*>(active)){
            if(pattern->embeddedTrack)return "pattern-track";
            if(pattern->isMotif())return "motifs";
            return "pattern-editor";
        }
        if(dynamic_cast<const StyleEditor*>(active))return "style-designer";
        if(dynamic_cast<const BandEditor*>(active))return "band-editor";
        if(dynamic_cast<const DlsEditor*>(active))return "dls-designer";
        if(dynamic_cast<const WaveEditor*>(active))return "wave-editor";
        if(dynamic_cast<const WaveTrackEditor*>(active))return "wave-track";
        if(dynamic_cast<const ChordMapEditor*>(active))return "chordmap-designer";
        if(dynamic_cast<const AudioPathEditor*>(active))return "audio-path";
        if(dynamic_cast<const ScriptEditor*>(active))
            return "script";
        if(dynamic_cast<const ToolGraphEditor*>(active))
            return "toolgraph";
        if(dynamic_cast<const ObjectGraphEditor*>(active))
            return "container";
        return "home";
    }
    void openHelp(bool contextual) {
        const auto topic=contextual&&!helpHasFocus()?helpTopicForFocus():juce::String{};
        if(!helpWindow){
            try {
                const auto screen = windowWorkArea(mainContentView());
                const auto frame = IntRect{740, 480}.withCentre(mainScreenBounds().getCentre())
                    .constrainedWithin(screen.reduced(12)).toFloat();
                helpWindow = std::make_unique<desktop::HelpWindow>(mainContentView(),
                    frame, japaneseUI);
            }
            catch(const std::exception& e){error(e.what());return;}
            helpWindow->closed=[this]{restoreHelpFocus();};
        }
        if(!helpHasFocus()){
            finishHelpFocusTransfer();
            helpScriptControlFocus = focusedNativeScript();
            helpFocus = focusBeforeMenu();
            if (auto* script = dynamic_cast<ScriptEditor*>(workspace.getActiveDocument());
                script && script->beginNativeSourceHelpTransfer())
                helpScriptFocus = script;
        }
        helpWindow->show(topic);
    }
    void finishHelpFocusTransfer() {
        if(helpScriptFocus)helpScriptFocus->endNativeSourceHelpTransfer(false);
        helpScriptFocus=nullptr;
    }
    void restoreHelpFocus() {
        const auto script=helpScriptFocus;
        helpScriptFocus=nullptr;
        finishHelpFocusTransfer();
        if (restoreNativeScript(helpScriptControlFocus)) helpFocus = {};
        else restoreWindowFocus(helpFocus);
        if(script)script->endNativeSourceHelpTransfer(true);
    }
    void rememberProjectPath() {
        const auto& path=projectSession->project().path();
        if(path.empty()){
            viewSettings->removeValue("last-project");
            return;
        }
        const juce::String fullPath(path.string());
        viewSettings->setValue("last-project",fullPath);
        addRecentProject(juce::File(fullPath));
    }
    void addRecentProject(const juce::File& file) {
        const auto path=file.getFullPathName();
        recentProjects.removeString(path);
        recentProjects.insert(0,path);
        recentProjects.removeRange(maximumRecentProjects,recentProjects.size());
        saveRecentProjects();
    }
    void saveRecentProjects() {
        const auto history=recentProjects.joinIntoString("\n");
        if(history!=viewSettings->getValue("recent-projects")){
            viewSettings->setValue("recent-projects",history);
            refreshApplicationMenus();
        }
    }
    juce::String transportAudioPathKey() const {
        const auto path=projectSession->project().path().string();
        return path.empty()?juce::String{}:"transport-audio-path."+juce::Base64::toBase64(path.data(),path.size());
    }
    static juce::String audioPathIdentifier(const producer::formats::Chunk& path){
        const auto* guid=path.find("guid");
        return guid&&guid->data.size()==16?juce::Base64::toBase64(guid->data.data(),guid->data.size()):juce::String{};
    }
    void resetLatencyAfterAudioPathChange(){
        if(performanceOptions.persistLatency||!performanceOptions.midi.latencyAdjustmentMs)return;
        performanceOptions.midi.latencyAdjustmentMs=0;
        audio.midi().setOutputLatencyAdjustment(0);
        desktop::savePerformanceOptions(*viewSettings,performanceOptions);
    }
    void rememberTransportAudioPath(){
        const auto key=transportAudioPathKey();
        if(key.isEmpty())return;
        const auto document=transportAudioPathDocument.lock();
        const auto id=document?audioPathIdentifier(document->root()):juce::String{};
        viewSettings->setValue(key,id.isNotEmpty()?id:"preset:"+juce::String(transportAudioPathPreset));
    }
    const producer::formats::Chunk* transportAudioPath() const {
        if(const auto document=transportAudioPathDocument.lock())return &document->root();
        return standardTransportAudioPath?&*standardTransportAudioPath:nullptr;
    }
    const producer::formats::Chunk* playbackDefaultAudioPath() const {
        if(audio.primaryClockRunning())return activeTransportAudioPath?&*activeTransportAudioPath:nullptr;
        return transportAudioPath();
    }
    void rememberActiveAudioPath(){
        const auto* path=transportAudioPath();
        activeTransportAudioPath=path?std::optional(*path):std::nullopt;
    }
    bool noDefaultAudioPath() const {
        return transportAudioPathPreset==noAudioPath&&transportAudioPathDocument.expired();
    }
    void setTransportAudioPathPreset(int preset){
        const auto name=transportAudioPathNames.at(static_cast<std::size_t>(preset-1));
        standardTransportAudioPath.reset();
        if(preset==dry3dAudioPath)standardTransportAudioPath=dm::standardAudioPath(dm::StandardAudioPath::dry3d,name);
        if(preset==monoAudioPath)standardTransportAudioPath=dm::standardAudioPath(dm::StandardAudioPath::mono,name);
        if(preset==stereoReverbAudioPath)
            standardTransportAudioPath=dm::standardAudioPath(dm::StandardAudioPath::stereoReverb,name);
        transportAudioPathPreset=preset;
    }
    void refreshTransportAudioPathChoices(){
        std::vector<desktop::NativeToolbarChoice::Item> items;
        const auto addOption=[&](const juce::String& caption,int id){items.push_back({id,caption.toStdString()});};
        transportAudioPathChoices.clear();
        auto selected=transportAudioPathPreset;
        const auto current=transportAudioPathDocument.lock();
        for(const auto& document:documents)if(document->kind()==dm::Kind::audioPath){
            const auto id=firstProjectAudioPath+static_cast<int>(transportAudioPathChoices.size());
            transportAudioPathChoices.push_back(document);
            const auto filename=juce::File(juce::String(document->path().string())).getFileName();
            const auto name=juce::String(document->name());
            addOption(filename.isEmpty()?name:filename+": "+name,id);
            if(document==current)selected=id;
        }
        if(selected<firstProjectAudioPath)transportAudioPathDocument.reset();
        for(std::size_t i=0;i<transportAudioPathNames.size();++i)
            addOption(transportAudioPathNames[i],1+static_cast<int>(i));
        transportTools.setAudioPaths(std::move(items),selected);
    }
    void chooseTransportAudioPath(int id){
        if(id==0)return;
        const auto previous=transportAudioPathDocument.lock();
        const auto preset=transportAudioPathPreset;
        try{
            if(id>=firstProjectAudioPath){
                const auto& document=transportAudioPathChoices.at(static_cast<std::size_t>(id-firstProjectAudioPath));
                if(previous==document)return;
                std::vector<std::string> notices;
                (void)desktop::prepareAudioPath(document->root(),notices);
                transportAudioPathDocument=document;
            }else{
                if(!previous&&id==preset)return;
                setTransportAudioPathPreset(id);
                transportAudioPathDocument.reset();
            }
            if(audio.playing()||updateAudio(true,false,nullptr,true)){
                resetLatencyAfterAudioPathChange();
                rememberTransportAudioPath();
                return;
            }
        }catch(const std::exception& e){error(e.what());}
        transportAudioPathDocument=previous;
        setTransportAudioPathPreset(preset);
        refreshTransportAudioPathChoices();
    }
    juce::String documentViewKey(const ProducerDocument& document,const juce::String& prefix) const {
        const auto& projectPath=projectSession->project().path();
        if(projectPath.empty()||document.path().empty())return {};
        auto identity=projectPath.string();
        identity.push_back('\0');
        identity+=document.path().string();
        return prefix+juce::Base64::toBase64(identity.data(),identity.size());
    }
    juce::String toolGraphViewKey(const ToolGraphEditor& editor) const {
        const auto key=documentViewKey(*editor.document,"tool-graph.");
        return key.isEmpty()?key:key+"."+juce::String(static_cast<int>(editor.location));
    }
    void rememberEditorView(desktop::Workspace::Document* editor) {
        if(const auto* graph=dynamic_cast<ToolGraphEditor*>(editor)){
            const auto widths=graph->paneWidths();
            const auto key=toolGraphViewKey(*graph);
            if(widths&&key.isNotEmpty()){
                juce::XmlElement xml("ToolGraph");
                xml.setAttribute("groups",widths->groups);
                xml.setAttribute("palette",widths->palette);
                viewSettings->setValue(key,&xml);
            }
            return;
        }
        const auto* timeline=dynamic_cast<Timeline*>(editor);
        if(!timeline)return;
        const auto key=documentViewKey(*timeline->document,"timeline.");
        if(key.isEmpty())return;
        const auto state=timeline->viewState();
        juce::XmlElement xml("Timeline");
        xml.setAttribute("left",juce::String(static_cast<juce::int64>(state.left)));
        xml.setAttribute("cursor",juce::String(static_cast<juce::int64>(state.cursor)));
        xml.setAttribute("zoom",state.zoom);
        xml.setAttribute("pitch",state.topPitch);
        xml.setAttribute("track",state.track);
        xml.setAttribute("snap",state.snap);
        xml.setAttribute("controller",state.controller);
        xml.setAttribute("vertical",state.vertical);
        if(state.verticalView)xml.setAttribute("verticalView",true);
        if(state.verticalPages)xml.setAttribute("verticalPages",true);
        if(state.hasVerticalLayout){
            auto* layout=xml.createNewChildElement("VerticalLayout");
            layout->setAttribute("origin",juce::String(static_cast<juce::int64>(state.verticalOrigin)));
            layout->setAttribute("zoom",state.verticalZoom);
            layout->setAttribute("offset",state.verticalColumnsOffset);
            layout->setAttribute("music",state.verticalMusic);
            layout->setAttribute("clock",state.verticalClock);
            for(const auto& column:state.verticalColumns){
                auto* item=layout->createNewChildElement("Column");
                item->setAttribute("key",column.key);
                item->setAttribute("width",column.width);
                item->setAttribute("pitch",column.pitch);
            }
            for(const auto& [track,channel]:state.verticalFoldedControllers){
                auto* item=layout->createNewChildElement("FoldedControllers");
                item->setAttribute("track",juce::String(static_cast<juce::int64>(track)));
                item->setAttribute("channel",juce::String(static_cast<juce::int64>(channel)));
            }
        }
        if(state.channel)xml.setAttribute("channel",juce::String(static_cast<juce::int64>(*state.channel)));
        if(state.chordFlats)xml.setAttribute("chordFlats",true);
        const auto writeControllerLaneHeights=[](juce::XmlElement& part,const std::map<int,int>& heights){
            for(const auto& [controller,height]:heights){
                auto* lane=part.createNewChildElement("ControllerLane");
                lane->setAttribute("controller",controller);
                lane->setAttribute("height",height);
            }
        };
        for(const auto& part:state.parts){
            auto* element=xml.createNewChildElement("Part");
            element->setAttribute("track",part.track);
            element->setAttribute("channel",juce::String(static_cast<juce::int64>(part.channel)));
            element->setAttribute("expanded",part.expanded);
            element->setAttribute("pitch",part.pitch);
            element->setAttribute("controller",part.controller);
            element->setAttribute("ccExpanded",part.ccExpanded);
            element->setAttribute("keyHeight",part.keyHeight);
            if(part.pianoHeight)element->setAttribute("pianoHeight",*part.pianoHeight);
            writeControllerLaneHeights(*element,part.controllerLaneHeights);
        }
        for(const auto& part:state.waveParts){
            auto* element=xml.createNewChildElement("WavePart");
            element->setAttribute("track",part.track);
            element->setAttribute("channel",juce::String(static_cast<juce::int64>(part.channel)));
            element->setAttribute("index",juce::String(static_cast<juce::int64>(part.index)));
            if(part.legacyVisible)element->setAttribute("visible",juce::String(static_cast<juce::int64>(*part.legacyVisible)));
            element->setAttribute("firstLayer",juce::String(part.firstLayer));
            element->setAttribute("expanded",part.expanded);
            if(part.layerHeight)element->setAttribute("layerHeight",*part.layerHeight);
        }
        for(const auto& part:state.patternParts){
            auto* element=xml.createNewChildElement("PatternPart");
            element->setAttribute("track",part.track);
            element->setAttribute("reference",part.reference);
            element->setAttribute("display",part.display);
            element->setAttribute("pianoHeight",part.pianoHeight);
            writeControllerLaneHeights(*element,part.controllerLaneHeights);
        }
        for(const auto& track:state.muteTracks){
            auto* element=xml.createNewChildElement("MuteTrack");
            element->setAttribute("track",track.track);
            element->setAttribute("channel",juce::String(static_cast<juce::int64>(track.firstChannel)));
            element->setAttribute("expanded",track.expanded);
        }
        for(const auto track:state.chordFunctionality)
            xml.createNewChildElement("ChordFunctionality")->setAttribute("track",juce::String(static_cast<juce::int64>(track)));
        viewSettings->setValue(key,&xml);
    }
    void rememberEditorViews() {
        for(int i=0;i<workspace.getNumDocuments();++i)rememberEditorView(workspace.getDocument(i));
    }
    void rememberClosedEditorView(desktop::Workspace::Document* editor) {
        rememberEditorView(editor);
        const auto* timeline=dynamic_cast<Timeline*>(editor);
        if(!timeline||timeline->document->path().empty())return;
        closedTimelines.insert_or_assign(timeline->document.get(),ClosedTimeline{
            workspace.floatingDocumentBounds(editor),timeline->selectedScriptCallAddress(),timeline->document->revision()});
    }
    std::optional<Timeline::ViewState> readTimelineView(const ProducerDocument& document) const {
        const auto key=documentViewKey(document,"timeline.");
        const auto xml=key.isEmpty()?nullptr:viewSettings->getXmlValue(key);
        Timeline::ViewState state;
        if(!xml||!xml->hasTagName("Timeline")){
            if(document.kind()!=dm::Kind::segment)return {};
            const auto* layout=document.root().find("LIST","sgdl");
            const auto* design=layout?layout->find("segd"):nullptr;
            if(!design||design->data.size()<24)return {};
            // The original authoring format stores pixels per tick, plus the first visible tick.
            const auto scale=producer::formats::readDouble(design->data,16);
            if(!std::isfinite(scale)||scale<=0)return {};
            state.zoom=scale*Timeline::ticksPerZoomPoint;
            if(design->data.size()>=92){
                const auto top=producer::formats::read32(design->data,88);
                if(top<=INT32_MAX)state.vertical=static_cast<int>(top);
            }
            if(design->data.size()>=124){
                constexpr std::array snapChoices{1,2,8,9};
                const auto snap=producer::formats::read32(design->data,120);
                if(snap<snapChoices.size())state.snap=snapChoices[snap];
            }
            if(design->data.size()>=136){
                const auto left=producer::formats::readDouble(design->data,128);
                if(std::isfinite(left)&&left>=INT32_MIN&&left<=INT32_MAX)state.left=std::llround(left);
            }
            return state;
        }
        state.left=xml->getStringAttribute("left").getLargeIntValue();
        state.cursor=xml->getStringAttribute("cursor").getLargeIntValue();
        state.zoom=xml->getDoubleAttribute("zoom",state.zoom);
        state.topPitch=xml->getIntAttribute("pitch",state.topPitch);
        state.track=xml->getIntAttribute("track",state.track);
        state.snap=xml->getIntAttribute("snap",state.snap);
        state.controller=xml->getIntAttribute("controller",state.controller);
        state.vertical=xml->getIntAttribute("vertical",state.vertical);
        state.verticalView=xml->getBoolAttribute("verticalView");
        state.verticalPages=xml->getBoolAttribute("verticalPages");
        if(const auto* layout=xml->getChildByName("VerticalLayout")){
            state.hasVerticalLayout=true;
            state.verticalOrigin=layout->getStringAttribute("origin").getLargeIntValue();
            state.verticalZoom=layout->getDoubleAttribute("zoom",state.verticalZoom);
            state.verticalColumnsOffset=layout->getIntAttribute("offset");
            state.verticalMusic=layout->getBoolAttribute("music",true);
            state.verticalClock=layout->getBoolAttribute("clock");
            for(const auto* item:layout->getChildWithTagNameIterator("Column"))
                state.verticalColumns.push_back({
                    item->getStringAttribute("key"),item->getIntAttribute("width"),item->getIntAttribute("pitch")});
            for(const auto* item:layout->getChildWithTagNameIterator("FoldedControllers")){
                const auto track=item->getStringAttribute("track","-1").getLargeIntValue();
                const auto channel=item->getStringAttribute("channel","-1").getLargeIntValue();
                if(track>=0&&channel>=0&&channel<0xfffffffcu)
                    state.verticalFoldedControllers.emplace(static_cast<std::size_t>(track),static_cast<std::uint32_t>(channel));
            }
        }
        state.chordFlats=xml->getBoolAttribute("chordFlats");
        const auto readChannel=[](const juce::XmlElement& element)->std::optional<std::uint32_t>{
            const auto value=element.getStringAttribute("channel","-1").getLargeIntValue();
            if(value<0||value>=0xfffffffcu)return {};
            return static_cast<std::uint32_t>(value);
        };
        state.channel=readChannel(*xml);
        const auto readControllerLaneHeights=[](const juce::XmlElement& part){
            std::map<int,int> laneHeights;
            for(const auto* lane:part.getChildWithTagNameIterator("ControllerLane")){
                const auto controller=lane->getIntAttribute("controller"),height=lane->getIntAttribute("height");
                if(controller>0&&height>0)laneHeights.emplace(controller,height);
            }
            return laneHeights;
        };
        for(const auto* part:xml->getChildWithTagNameIterator("Part"))if(const auto channel=readChannel(*part)){
            const auto pianoHeight=part->getIntAttribute("pianoHeight");
            state.parts.push_back({part->getIntAttribute("track",-1),*channel,
                part->getBoolAttribute("expanded"),part->getIntAttribute("pitch",84),part->getIntAttribute("controller",1),
                part->getBoolAttribute("ccExpanded",true),part->getIntAttribute("keyHeight",11),
                pianoHeight>0?std::optional(pianoHeight):std::nullopt,readControllerLaneHeights(*part)});
        }
        for(const auto* part:xml->getChildWithTagNameIterator("WavePart"))if(const auto channel=readChannel(*part)){
            const auto index=part->getStringAttribute("index","0").getLargeIntValue();
            if(index<0||index>UINT32_MAX)continue;
            const auto visible=part->getStringAttribute("visible","-1").getLargeIntValue();
            std::optional<std::uint32_t> legacyVisible;
            if(visible>=0&&visible<=UINT32_MAX)legacyVisible=static_cast<std::uint32_t>(visible);
            const auto layerHeight=part->getIntAttribute("layerHeight",0);
            state.waveParts.push_back({part->getIntAttribute("track",-1),*channel,static_cast<std::uint32_t>(index),
                legacyVisible,static_cast<std::uint32_t>(std::max(0,part->getIntAttribute("firstLayer",0))),
                part->getBoolAttribute("expanded"),layerHeight>0?std::optional(layerHeight):std::nullopt});
        }
        for(const auto* part:xml->getChildWithTagNameIterator("PatternPart")){
            const auto height=part->getIntAttribute("pianoHeight");
            if(height>0)state.patternParts.push_back({part->getIntAttribute("track",-1),
                part->getIntAttribute("reference",-1),part->getIntAttribute("display",-1),height,readControllerLaneHeights(*part)});
        }
        for(const auto* track:xml->getChildWithTagNameIterator("MuteTrack"))
            if(const auto channel=readChannel(*track))state.muteTracks.push_back({
                track->getIntAttribute("track",-1),*channel,track->getBoolAttribute("expanded",true)});
        for(const auto* track:xml->getChildWithTagNameIterator("ChordFunctionality")){
            const auto index=track->getStringAttribute("track","-1").getLargeIntValue();
            if(index>=0)state.chordFunctionality.insert(static_cast<std::size_t>(index));
        }
        return state;
    }
    struct ToolbarDockPosition {
        bool bottom=false;
        int row=0,x=0;
    };
    enum ToolbarIndex : std::size_t {
        standardDockIndex, bookmarksDockIndex, transportDockIndex, optionsDockIndex, outputDockIndex,
        secondaryDockIndex, synthDockIndex, exportDockIndex, conditionsDockIndex, workspaceDockIndex,
        sequenceDockIndex, toolbarCount
    };
    static constexpr std::array<Command,toolbarCount> dockedToolbarCommands{
        standardToolbar,bookmarksToolbar,transportControls,transportOptions,outputStatus,
        secondaryToolbar,synthStatus,exportToolbar,dlsConditions,workspaceToolbar,sequenceToolbar
    };
    using ToolbarPositions=std::array<ToolbarDockPosition,toolbarCount>;
    using ToolbarBounds=std::array<IntRect,toolbarCount>;
    DockableToolbar standardDock{"Standard Toolbar"},bookmarksDock{"Bookmarks",true},
        transportDock{"Transport Controls"},transportOptionsDock{"Transport Options"},
        outputDock{"Output Status"},secondaryDock{"Secondary Segment Toolbar"},synthDock{"Synth Status"},
        exportDock{"Wave/MIDI Export Toolbar",true},dlsConditionsDock{"DLS Conditions (Audition)"},
        workspaceDock{"Workspace Toolbar"},sequenceDock{"Sequence Toolbar"};
    Timeline::Reference sequenceToolbarView;
    std::array<std::unique_ptr<desktop::FloatingStatusWindow>,toolbarCount> toolbarWindows;
    ToolbarPositions toolbarDockPositions;
    std::unique_ptr<DockDragPreview> toolbarDragPreview;
    IntRect toolbarDockPreview;
    bool toolbarLayoutReady=false;
    int upperDockEnd=0,lowerDockStart=0;

    std::array<DockableToolbar*,toolbarCount> dockBars() {
        return {&standardDock,&bookmarksDock,&transportDock,&transportOptionsDock,&outputDock,
            &secondaryDock,&synthDock,&exportDock,&dlsConditionsDock,&workspaceDock,&sequenceDock};
    }
    std::array<const DockableToolbar*,toolbarCount> dockBars() const {
        return {&standardDock,&bookmarksDock,&transportDock,&transportOptionsDock,&outputDock,
            &secondaryDock,&synthDock,&exportDock,&dlsConditionsDock,&workspaceDock,&sequenceDock};
    }
    static juce::String toolbarDockKey(std::size_t index) {
        return juce::String(findViewCommand(dockedToolbarCommands[index])->preference)+"-dock-";
    }
    void initialiseToolbarDocks() {
        standardDock.bindNativeContent([this](void* host,auto frame,auto clip){
            standardTools.attach(host,frame,clip,false);
        });
        bookmarksDock.bindNativeContent([this](void* host,auto frame,auto clip){
            bookmarkTools.attach(host,frame,clip,false);
        },desktop::NativeBookmarksToolbar::heightForWidth);
        workspaceDock.bindNativeContent([this](void* host,auto frame,auto clip){
            workspaceTools.attach(host,frame,clip,false);
        });
        transportDock.bindNativeContent([this](void* host,auto frame,auto clip){
            transportControls.attach(host,frame,clip,false);
        });
        exportDock.bindNativeContent([this](void* host,auto frame,auto clip){
            exportTools.attach(host,frame,clip,false);
        },[this](int width){return exportTools.heightForWidth(width);});
        transportOptionsDock.bindNativeContent([this](void* host,auto frame,auto clip){
            transportTools.attach(host,frame,clip,false);
        });
        outputDock.bindNativeContent([this](void* host,auto frame,auto clip){
            outputTools.attachNative(host,frame,clip,false);
        },[this](int width){return outputTools.dockedHeight(width);});
        secondaryDock.bindNativeContent([this](void* host,auto frame,auto clip){
            secondaryTools.attachNative(host,frame,clip,false);
        },[this](int width){return secondaryTools.dockedHeight(width);});
        synthDock.bindNativeContent([this](void* host,auto frame,auto clip){
            if(host)synthTools.attach(host,frame,clip);
            else synthTools.detach();
        });
        dlsConditionsDock.bindNativeContent([this](void* host,auto frame,auto clip){
            dlsConditionTools.attachNative(host,frame,clip,false);
        });
        sequenceDock.bindNativeContent([this](void* host,auto frame,auto clip){
            if(sequenceToolbarView&&!toolbarWindows[sequenceDockIndex])
                sequenceToolbarView->attachSequenceToolbar(host,frame,clip,false);
        },Timeline::sequenceToolbarHeightForWidth);
        const auto bars=dockBars();
        const bool legacyRows=!viewSettings->getBoolValue("toolbar-dock-rows");
        for(std::size_t i=0;i<bars.size();++i){
            const auto key=toolbarDockKey(i);
            auto& position=toolbarDockPositions[i];
            position.bottom=viewSettings->getBoolValue(key+"bottom");
            int defaultRow=static_cast<int>(i);
            if(legacyRows&&i==transportDockIndex)defaultRow=1;
            position.row=std::clamp(viewSettings->getIntValue(key+"row",defaultRow),0,3200);
            position.x=std::clamp(viewSettings->getIntValue(key+"x"),0,3200);
            bars[i]->onDrag=[this,i](auto screen,auto grip){
                auto& bar=*dockBars()[i];
                if(!toolbarDragPreview&&mainWindow_)
                    toolbarDragPreview=std::make_unique<DockDragPreview>(mainWindow_->layoutAnchor(),bar.getBounds());
                if(toolbarDragPreview)toolbarDragPreview->setTopLeftPosition(screen-grip);
                showToolbarDockPreview(i,mainPointFromScreen(screen),grip.x);
            };
            bars[i]->onDragEnded=[this]{clearToolbarDrag();};
            bars[i]->onDrop=[this,i](auto screen,auto grip){
                if(dropToolbar(i,mainPointFromScreen(screen),grip.x))return;
                if(auto* window=toolbarWindows[i].get()){
                    window->placeAt(palettePoint(screen-grip-dockBars()[i]->getPosition()));
                    window->constrainToDisplay();
                }else floatToolbar(i,screen,grip,true);
            };
        }
        if(legacyRows){
            auto& standard=toolbarDockPositions[standardDockIndex];
            auto& transport=toolbarDockPositions[transportDockIndex];
            standard.row=2*standard.row+1;
            transport.row=2*transport.row+1;
            toolbarDockPositions[bookmarksDockIndex].row=
                standard.bottom||(!transport.bottom&&transport.row<standard.row)?0:standard.row+1;
            for(std::size_t i=optionsDockIndex;i<bars.size();++i)
                toolbarDockPositions[i].row+=std::max(standard.row,transport.row);
        }
        if(!viewSettings->containsKey(toolbarDockKey(workspaceDockIndex)+"row"))
            toolbarDockPositions[workspaceDockIndex]=toolbarDockPositions[standardDockIndex];
        if(!viewSettings->containsKey(toolbarDockKey(sequenceDockIndex)+"row"))
            toolbarDockPositions[sequenceDockIndex]=toolbarDockPositions[standardDockIndex];
    }
    void returnToolbarToDock(std::size_t index) {
        toolbarWindows[index].reset();
        resized();
        restoreEditorFocus();
    }
    void floatToolbar(std::size_t index,IntPoint screen,IntPoint grip,bool activate) {
        auto& bar=*dockBars()[index];
        auto& window=toolbarWindows[index];
        const bool isSecondary=index==secondaryDockIndex;
        const auto floatingGrip=activate?grip+paletteScreenPoint(desktop::FloatingStatusWindow::contentOrigin())
                                        :IntPoint{};
        const int width=isSecondary?279:bar.naturalWidth();
        const auto resize = isSecondary ? std::optional{desktop::FloatingStatusWindow::ResizeLimits{{230, 100}, {780, 900}}}
                                        : std::nullopt;
        desktop::FloatingStatusWindow::NativeContent nativeContent;
        if(index==standardDockIndex)nativeContent=[this](void* host,const auto& frame){
            standardTools.attach(host,frame,frame,true);
        };
        if(index==bookmarksDockIndex)nativeContent=[this](void* host,const auto& frame){
            bookmarkTools.attach(host,frame,frame,true);
        };
        if(index==workspaceDockIndex)nativeContent=[this](void* host,const auto& frame){
            workspaceTools.attach(host,frame,frame,true);
        };
        if(index==transportDockIndex)nativeContent=[this](void* host,const auto& frame){
            transportControls.attach(host,frame,frame,true);
        };
        if(index==exportDockIndex)nativeContent=[this](void* host,const auto& frame){
            exportTools.attach(host,frame,frame,true);
        };
        if(index==optionsDockIndex)nativeContent=[this](void* host,const auto& frame){
            transportTools.attach(host,frame,frame,true);
        };
        if(index==outputDockIndex)nativeContent=[this](void* host,const auto& frame){
            outputTools.attachNative(host,frame,frame,true);
        };
        if(index==synthDockIndex)nativeContent=[this](void* host,const auto& frame){
            if(host)synthTools.attach(host,frame,frame,true);
            else synthTools.detach();
        };
        if(index==conditionsDockIndex)nativeContent=[this](void* host,const auto& frame){
            dlsConditionTools.attachNative(host,frame,frame,true);
        };
        if(index==sequenceDockIndex)nativeContent=[this](void* host,const auto& frame){
            if(sequenceToolbarView)sequenceToolbarView->attachSequenceToolbar(host,frame,frame,true);
        };
        if(index==secondaryDockIndex)nativeContent=[this](void* host,const auto& frame){
            secondaryTools.attachNative(host,frame,frame,true);
        };
        const auto height=[&bar,isSecondary,this](int available){
            return isSecondary?std::clamp((secondaryTools.rowCount()+1)*DockableToolbar::rowHeight,85,410)
                              :bar.heightForWidth(available);
        };
        bar.setHost(nullptr, bar.isVisible());
        window=std::make_unique<desktop::FloatingStatusWindow>(mainContentView(),bar.getName(),palettePoint(screen),width,
            height,palettePoint(floatingGrip),resize,std::move(nativeContent),
            desktop::FloatingStatusWindow::NativeContentLayout::toolbar,index==synthDockIndex);
        const auto safe=Reference(this);
        const auto floating=desktop::FloatingStatusWindow::Reference(window.get());
        window->dock=[safe,floating,index]{
            juce::MessageManager::callAsync([safe,floating,index]{
                if(safe&&floating)safe->returnToolbarToDock(index);
            });
        };
        window->hide=isSecondary?window->dock:std::function<void()>{[this,index]{
            setViewVisible(dockedToolbarCommands[index],false);
            restoreEditorFocus();
        }};
        window->titleDragged=[this,index](auto screen,int x,int centreOffset){
            showToolbarDockPreview(index,floatingToolbarDropPoint(paletteScreenPoint(screen),centreOffset),x);
        };
        window->titleDragEnded=[this]{clearToolbarDrag();};
        window->titleDrop=[safe,floating,index](auto position,int x,int centreOffset){
            juce::MessageManager::callAsync([safe,floating,index,position,x,centreOffset]{
                if(!safe||!floating)return;
                if(!safe->dropToolbar(index,safe->floatingToolbarDropPoint(paletteScreenPoint(position),centreOffset),x))
                    floating->constrainToDisplay();
            });
        };
        resized();
        if(activate)window->bringPaletteToFront(true);
    }
    int statusBarEdge() const {return getHeight()-(viewVisible(statusBar)?statusBarHeight:0);}
    IntPoint floatingToolbarDropPoint(IntPoint screen,int centreOffset) const {
        auto point=mainPointFromScreen(screen);
        // The toolbar itself can reach the lower dock while the title is above it.
        if(point.y>=getHeight()/2&&point.y+centreOffset<statusBarEdge())point.y+=centreOffset;
        return point;
    }
    void rememberToolbarDocks() {
        viewSettings->setValue("toolbar-dock-rows",true);
        for(std::size_t i=0;i<toolbarDockPositions.size();++i){
            const auto key=toolbarDockKey(i);
            const auto& dock=toolbarDockPositions[i];
            viewSettings->setValue(key+"bottom",dock.bottom);
            viewSettings->setValue(key+"row",dock.row);
            viewSettings->setValue(key+"x",dock.x);
        }
    }
    bool toolbarVisible(std::size_t index) const {
        return viewVisible(dockedToolbarCommands[index])&&(index!=sequenceDockIndex||sequenceToolbarView!=nullptr);
    }
    bool dockedToolbarVisible(std::size_t index) const {
        return !toolbarWindows[index]&&toolbarVisible(index);
    }
    std::vector<std::size_t> toolbarDockOrder(const ToolbarPositions& positions,bool bottom,
            std::optional<std::size_t> include={},std::optional<std::size_t> exclude={}) const {
        std::vector<std::size_t> order;
        for(std::size_t i=0;i<positions.size();++i)
            if(i!=exclude&&positions[i].bottom==bottom&&(i==include||dockedToolbarVisible(i)))order.push_back(i);
        std::stable_sort(order.begin(),order.end(),[&](auto a,auto b){
            const auto& lhs=positions[a];
            const auto& rhs=positions[b];
            return std::pair(lhs.row,lhs.x)<std::pair(rhs.row,rhs.x);
        });
        return order;
    }
    static void compactDockRows(ToolbarPositions& positions) {
        for(bool bottom:{false,true}){
            std::vector<int> rows;
            for(const auto& position:positions)if(position.bottom==bottom)rows.push_back(position.row);
            std::sort(rows.begin(),rows.end());
            rows.erase(std::unique(rows.begin(),rows.end()),rows.end());
            for(auto& position:positions)if(position.bottom==bottom)
                position.row=static_cast<int>(std::lower_bound(rows.begin(),rows.end(),position.row)-rows.begin());
        }
    }
    int lastDockX(std::size_t index) const {
        const int minimumWidth=index==sequenceDockIndex
            ?Timeline::sequenceToolbarMinimumWidth+DockableToolbar::leftInset+DockableToolbar::rightInset
            :DockableToolbar::minimumVisibleWidth;
        return std::max(0,getWidth()-minimumWidth);
    }
    bool wrapDockedToolbars(ToolbarPositions& positions,bool bottom,std::optional<std::size_t> include={}) const {
        int previousRow=-1,right=0,extraRows=0;
        const auto bars=dockBars();
        for(const auto index:toolbarDockOrder(positions,bottom,include)){
            auto& position=positions[index];
            if(position.row!=previousRow)right=0;
            previousRow=position.row;
            if(right>lastDockX(index)){
                ++extraRows;
                position.x=0;
                right=0;
            }
            position.row+=extraRows;
            right=std::max(right,std::min(position.x,lastDockX(index)))+bars[index]->naturalWidth();
        }
        return extraRows>0;
    }
    std::pair<ToolbarBounds,int> calculateDockLayout(const ToolbarPositions& positions,bool bottom,int edge,
            std::optional<std::size_t> include={}) const {
        ToolbarBounds bounds{};
        int previousRow=-1,y=0,rowHeight=0,right=0;
        const auto bars=dockBars();
        for(const auto index:toolbarDockOrder(positions,bottom,include)){
            const auto& position=positions[index];
            if(position.row!=previousRow){
                y+=rowHeight;
                rowHeight=right=0;
                previousRow=position.row;
            }
            const auto x=std::min(lastDockX(index),std::max(right,position.x));
            const auto width=std::min(bars[index]->naturalWidth(),getWidth()-x);
            const auto height=bars[index]->heightForWidth(width);
            bounds[index]={x,y,width,height};
            right=x+width;
            rowHeight=std::max(rowHeight,height);
        }
        const int extent=y+rowHeight;
        const int start=bottom?edge-extent:edge;
        for(auto& bound:bounds)if(!bound.isEmpty())bound.translate(0,start);
        return {bounds,bottom?start:edge+extent};
    }
    int applyDockLayout(bool bottom,int edge) {
        const auto [bounds,end]=calculateDockLayout(toolbarDockPositions,bottom,edge);
        const auto bars=dockBars();
        for(const auto index:toolbarDockOrder(toolbarDockPositions,bottom))bars[index]->setBounds(bounds[index]);
        return end;
    }
    std::optional<ToolbarPositions> planToolbarDrop(std::size_t index,IntPoint point,int gripX) const {
        if(point.x<0||point.x>=getWidth())return {};
        constexpr int rowEdge=5;
        const int upper=menu.getBottom(),lower=statusBarEdge(),rowHeight=DockableToolbar::rowHeight;
        const bool bottom=point.y>=std::min(lower-rowHeight,lowerDockStart-rowEdge)&&point.y<lower;
        const bool top=point.y>=upper&&point.y<std::max(upper+rowHeight,upperDockEnd+rowEdge);
        if(!top&&!bottom)return {};

        const auto bars=dockBars();
        auto positions=toolbarDockPositions;
        const auto order=toolbarDockOrder(positions,bottom,{},index);
        auto& moved=positions[index];
        moved={bottom,0,std::clamp(point.x-gripX,0,lastDockX(index))};
        // Each row may contain bars of different heights, such as Output Status and Transport.
        std::map<int,IntRect> rows;
        for(const auto other:order)
            rows[positions[other].row]=rows[positions[other].row].getUnion(bars[other]->getBounds());
        bool shareRow=false;
        for(const auto& [row,bounds]:rows){
            moved.row=row;
            if(point.y<bounds.getY()+rowEdge)break;
            if(point.y<bounds.getBottom()-rowEdge){
                shareRow=true;
                break;
            }
            moved.row=row+1;
            if(point.y<bounds.getBottom())break;
        }
        if(shareRow){
            int right=0;
            bool inserted=false;
            for(const auto other:order){
                auto& neighbour=positions[other];
                if(neighbour.row!=moved.row)continue;
                const auto bounds=bars[other]->getBounds();
                if(!inserted&&(moved.x<bounds.getX()||
                    (moved.x==bounds.getX()&&point.x<bounds.getCentreX()))){
                    moved.x=std::max(right,moved.x);
                    right=moved.x+bars[index]->naturalWidth();
                    inserted=true;
                }
                neighbour.x=std::max(right,bounds.getX());
                right=neighbour.x+bars[other]->naturalWidth();
            }
            if(!inserted)moved.x=std::max(right,moved.x);
            moved.x=std::min(moved.x,lastDockX(index));
            // A bar that cannot leave a visible grip beside its neighbours gets a new row.
            if(!inserted&&right>lastDockX(index)){
                ++moved.row;
                moved.x=0;
                shareRow=false;
            }
        }
        if(!shareRow)
            for(std::size_t i=0;i<positions.size();++i)
                if(i!=index&&positions[i].bottom==bottom&&positions[i].row>=moved.row)++positions[i].row;

        wrapDockedToolbars(positions,bottom,index);
        compactDockRows(positions);
        return positions;
    }
    void updateWorkspaceDragOverlay() {
        const auto toolbar = dockGuideBounds(toolbarDockPreview);
        const auto treeDock = dockGuideBounds(projectTreeDockPreview);
        const auto divider = treeDivider.previewBounds();
        const auto nativeWorkspace = workspace.usesNativeDocumentViews();
        const auto workspaceBounds = windowBounds(workspace.getBounds());
        dockGuides.show(mainWindow_ ? mainWindow_->contentView() : nullptr, getLocalBounds(),
            toolbar, treeDock, divider, nativeWorkspace ? workspaceBounds : IntRect{});
        if (!nativeWorkspace) return;
        const auto visible = toolbar.getUnion(treeDock).getUnion(divider).getIntersection(workspaceBounds);
        const auto origin = visible.getPosition();
        const auto local = [origin](IntRect bounds) {
            return (bounds - origin).toFloat();
        };
        workspace.setNativeDragOverlay(nativeWindowBounds(visible - workspaceBounds.getPosition()),
            [toolbar = local(toolbar), treeDock = local(treeDock), divider = local(divider)](auto& painter) {
                drawDockGuides(painter, toolbar, treeDock, divider);
            });
    }
    void setDockPreview(IntRect& current, IntRect area) {
        if(area==current)return;
        current=area;
        updateWorkspaceDragOverlay();
    }
    void showToolbarDockPreview(std::size_t index,IntPoint point,int gripX) {
        if(const auto positions=planToolbarDrop(index,point,gripX)){
            const bool bottom=(*positions)[index].bottom;
            const auto [bounds,end]=calculateDockLayout(*positions,bottom,bottom?statusBarEdge():menu.getBottom(),index);
            setDockPreview(toolbarDockPreview,bounds[index]);
        }else setDockPreview(toolbarDockPreview,{});
    }
    void clearToolbarDrag() {
        toolbarDragPreview.reset();
        setDockPreview(toolbarDockPreview,{});
    }
    bool dropToolbar(std::size_t index,IntPoint point,int gripX) {
        const auto positions=planToolbarDrop(index,point,gripX);
        if(!positions)return false;
        toolbarDockPositions=*positions;
        rememberToolbarDocks();
        if(toolbarWindows[index])returnToolbarToDock(index);
        else resized();
        return true;
    }
    desktop::NativeApplicationCommands commands;
    std::unique_ptr<desktop::AppKitMainMenu> systemMenu;
    MainMenuBar menu;
    WindowFocus menuReturnFocus;
    desktop::NativeMainStatus mainStatus;
    std::unique_ptr<ProjectItem> projectTreeRoot;
    ProjectItem* rootItem=nullptr;
    std::map<const ProducerDocument*,ProjectItem*> treeDocuments;
    std::map<const ProducerDocument*,std::vector<ProjectItem*>> treeStylePatterns;
    std::map<std::filesystem::path,ProjectItem*> treeFolders;
    struct TreeClipboard {
        std::optional<project::DocumentSnapshot> snapshot;
        juce::var source;
        std::weak_ptr<project::Session> session;
        std::optional<desktop::ProjectFileClipboard::Token> clipboardRevision;
        bool cut;
    };
    std::optional<TreeClipboard> treeClipboard;
    struct ProjectFilePaste {
        std::weak_ptr<project::Session> session;
        std::filesystem::path projectPath;
        juce::File folder;
        std::uint64_t selectionRevision;
        desktop::ProjectFileClipboard::Token token;
    };
    desktop::ProjectFileClipboard projectFileClipboard;
    std::optional<ProjectFilePaste> pendingProjectFilePaste;
    ProjectTree tree;
    ProjectTreeDivider treeDivider;
    ProjectTreeDockHandle treeDockHandle;
    ProjectTreeFrame treeFrame;
    DockGuides dockGuides;
    std::unique_ptr<ProjectTreeDockPreview> projectTreeDragPreview;
    IntRect projectTreeDockPreview;
    std::unique_ptr<desktop::FloatingStatusWindow> projectTreeWindow;
    bool projectTreeOnRight = false;
    desktop::Workspace workspace;
    using TransportControl=desktop::NativeTransportToolbar::Control;
    desktop::NativeTransportToolbar transportControls;
    struct PrimaryStyle {
        std::shared_ptr<ProducerDocument> owner;
        std::size_t pattern;
        juce::String name;
        double tempo;
        bool motif;
    };
    std::optional<PrimaryStyle> primaryStyle;
    struct PlayingStyle {
        std::shared_ptr<ProducerDocument> owner;
        std::size_t pattern;
        engine::SegmentPlayback music;
        std::vector<std::uint32_t> variations;
    };
    std::optional<PlayingStyle> playingStyle;
    struct WaveTransportTarget {
        std::weak_ptr<ProducerDocument> document;
        std::optional<std::size_t> poolWave;
    } waveTransport;
    std::weak_ptr<ProducerDocument> chordMapTransport;
    struct WaveAudition {
        std::weak_ptr<ProducerDocument> document;
        std::optional<std::size_t> poolWave;
        std::uint64_t run;
        double sampleRate,sourceOffset;
    };
    std::optional<WaveAudition> waveAudition;
    static constexpr int minimumTempoPercent=static_cast<int>(engine::PlaybackSettings::minimumSpeed*100),
        maximumTempoPercent=static_cast<int>(engine::PlaybackSettings::maximumSpeed*100);
    desktop::TempoModifierOptions tempoModifier;
    desktop::NativeBookmarksToolbar bookmarkTools;
    std::vector<dm::PlaybackBookmark> playbackBookmarks;
    std::optional<dm::BookmarkTarget> unresolvedBookmarkPrimary;
    juce::String bookmarkProblem;
    static constexpr int autoWaveVariation=33;
    int selectedWaveVariation=autoWaveVariation;
    static std::uint32_t manualWaveMask(int choice) noexcept{return choice==autoWaveVariation?0:std::uint32_t{1}<<(choice-1);}
    struct WaveStart {
        desktop::WaveVariations selection;
        std::optional<desktop::WaveVariationState> next;
    };
    const std::uint32_t waveRandomSeed=static_cast<std::uint32_t>(juce::Random::getSystemRandom().nextInt());
    std::uint32_t nextChordPathSeed=0;
    std::map<const ProducerDocument*,desktop::WaveVariationState> waveStates;
    struct CachedWaveThumbnail {
        std::weak_ptr<ProducerDocument> owner;
        std::uint64_t revision=UINT64_MAX;
        Timeline::WaveThumbnail data;
    };
    std::map<const ProducerDocument*,CachedWaveThumbnail> waveThumbnails;
    std::optional<desktop::WaveVariations> activeWaveSelection;
    std::optional<desktop::PreparedPatternAudition> activePatternAudition;
    std::map<const ProducerDocument*,desktop::PatternAuditionHistory> patternAuditionHistory;
    std::map<const ProducerDocument*,desktop::AppliedStyleSeeds> appliedStyleSeeds;
    desktop::OutputStatusToolbar outputTools{audio,*viewSettings};
    desktop::DlsConditionsToolbar dlsConditionTools{*viewSettings};
    std::uint32_t dlsAuditionRate=0;
    std::vector<std::string> sequenceAuditionNotices;
    desktop::SecondaryToolbar secondaryTools;
    std::unique_ptr<ScriptMessageWindow> messageWindow;
    WindowFocus messageFocus;
    std::optional<ScriptFocusTarget> messageScriptFocus;
    std::optional<ScriptFocusTarget> helpScriptControlFocus;
    std::unique_ptr<desktop::HelpWindow> helpWindow;
    WindowFocus helpFocus;
    juce::WeakReference<ScriptEditor> helpScriptFocus;
    desktop::TransitionOptions transitionOptions;
    std::weak_ptr<ProducerDocument> transitionBridge;
    std::unique_ptr<desktop::TransitionOptionsDialog> transitionOptionsWindow;
    desktop::NativeStandardToolbar standardTools;
    desktop::NativeWorkspaceToolbar workspaceTools;
    static constexpr int noAudioPath=1,dry3dAudioPath=2,monoAudioPath=3,stereoReverbAudioPath=5,firstProjectAudioPath=6;
    static constexpr std::array transportAudioPathNames{"No Default Audiopath","Standard 3D (Dry)","Standard Mono",
        "Standard Stereo","Standard Stereo & Reverb"};
    TransportOptionsToolbar transportTools;
    desktop::NativeSynthStatus synthTools{[this]{audio.resetSynthPeaks();}};
    using ExportControl=desktop::NativeExportToolbar::Control;
    desktop::NativeExportToolbar exportTools;
    struct TempoEditTarget {
        std::shared_ptr<ProducerDocument> owner;
        std::uint64_t revision;
        double bpm;
        std::optional<std::pair<std::size_t,std::size_t>> marker;
        producer::music::Tick time=0;
        bool operator==(const TempoEditTarget&) const = default;
    };
    std::optional<TempoEditTarget> tempoEditTarget;
    std::shared_ptr<ProducerDocument> primaryDocument;
    struct SecondaryTarget {
        std::shared_ptr<ProducerDocument> document;
        std::optional<std::size_t> motif;
        bool operator==(const SecondaryTarget&) const=default;
    };
    struct SecondaryCandidate {
        SecondaryTarget target;
        juce::String label;
    };
    std::vector<SecondaryCandidate> secondaryCandidates;
    std::vector<SecondaryTarget> secondaryChoices;
    std::set<const ProducerDocument*> secondaryOpenedDocuments;
    std::array<std::optional<SecondaryTarget>,desktop::SecondaryToolbar::maximumRows> secondaryTargets;
    std::array<std::optional<dm::BookmarkTarget>,desktop::SecondaryToolbar::maximumRows> unresolvedBookmarkRows;
    std::size_t selectedSecondaryRow=0;
    struct SecondaryPlayback {
        std::shared_ptr<ProducerDocument> document;
        std::uint64_t token=0,outputGeneration=0;
        std::string notice;
        std::optional<std::size_t> stylePattern={};
        std::string previewName={};
        project::PlayingSegment scriptInstance={};
        std::string scriptAlias={};
        std::uint64_t scriptContext=0;
        std::optional<std::size_t> toolbarRow={};
        engine::StopMode stopMode=engine::StopMode::immediate;
        bool stopping=false;
        bool occupied() const noexcept {return document||scriptContext;}
    };
    std::array<SecondaryPlayback,engine::SecondaryBank::capacity> secondarySlots;
    std::map<std::pair<const ProducerDocument*,std::size_t>,desktop::StyleVariationState> styleVariations;
    struct TransitionRequest {
        std::shared_ptr<ProducerDocument> target,bridge;
        std::string targetNotice,bridgeNotice;
        desktop::WaveVariations targetWave,bridgeWave;
        std::uint64_t token,outputGeneration;
        std::shared_ptr<const engine::PrimaryQueueStatus> cue;
        std::weak_ptr<ProducerDocument> visibleSource;
    };
    std::vector<TransitionRequest> transitionRequests;
    struct TransitionPosition {
        std::weak_ptr<ProducerDocument> source;
        producer::music::Tick tick,editCursor;
    };
    std::optional<TransitionPosition> transitionPosition;
    struct ScriptPrimary {
        std::shared_ptr<ProducerDocument> document;
        std::string alias,name,notice,sourceKey;
        project::PlayingSegment instance;
        std::uint64_t token,outputGeneration,context;
        bool ending=false;
    };
    std::optional<ScriptPrimary> scriptPrimary,pendingScriptPrimary;
    const ScriptPrimary* displayedScriptPrimary(engine::LaunchStatus transition) const {
        if(pendingScriptPrimary&&!pendingScriptPrimary->ending&&transition.token==pendingScriptPrimary->token&&
            transition.phase==engine::LaunchPhase::bridge)return &*pendingScriptPrimary;
        return scriptPrimary?&*scriptPrimary:nullptr;
    }
    desktop::ScriptTrackPlayback scriptTracks;
    std::string scriptTrackStatus;
    std::optional<desktop::ScriptTrackReport> lastScriptCall;
    std::uint64_t scriptCallCount=0,scriptErrorCount=0;
    std::uint64_t nextLaunchToken=1;
    std::weak_ptr<ProducerDocument> audioDocument;
    std::uint64_t audioRevision=UINT64_MAX;
    std::uint32_t audioPreparedRate=0;
    std::vector<std::pair<const ProducerDocument*,std::uint64_t>> audioDependencies;
    struct PendingLoopComposition {
        std::weak_ptr<ProducerDocument> source;
        std::uint64_t revision;
        project::DocumentSnapshot snapshot;
        std::shared_ptr<const std::atomic_bool> used;
    };
    std::optional<PendingLoopComposition> pendingLoopComposition;
    std::string audioNotice;
    producer::engine::PlaybackSettings playback;
    desktop::MetronomeOptions metronomeOptions;
    desktop::PerformanceOptions performanceOptions;
    juce::String performanceNotice;
    std::map<ProducerDocument*,producer::music::Tick> cursors;
    std::optional<producer::music::Tick> timelinePresentationPlayhead;
    std::map<const ProducerDocument*,double> segmentElapsed;
    struct ClosedTimeline {
        std::optional<desktop::Workspace::Bounds> bounds;
        std::optional<std::pair<std::size_t,std::size_t>> scriptCall;
        std::uint64_t revision;
    };
    std::map<const ProducerDocument*,ClosedTimeline> closedTimelines;
    bool wasPlaying=false;
    bool showAuxiliaryStop=false;
    std::uint64_t handledTransportEnd=0;
    double displayedElapsed=0;
    std::weak_ptr<const ProducerDocument> cancelledCountInSource;
    std::weak_ptr<const ProducerDocument> scoreTempoSource;
    std::uint64_t scoreTempoRevision=UINT64_MAX;
    producer::music::TempoMap scoreTempoMap;
    std::unique_ptr<producer::engine::MidiTake> recordTake;
    struct HalionTake {
        std::weak_ptr<project::Session> session;
        std::shared_ptr<ProducerDocument> document;
        std::shared_ptr<desktop::HostedInstrument> voice;
        dm::ParamAddress address;
        producer::music::InstrumentParameter target;
        std::uint64_t revision,parameterRevision;
        float initial;
        bool discrete;
        std::optional<std::uint64_t> run;
        desktop::ParameterTake captured;
        bool failed=false;
    };
    std::optional<HalionTake> halionTake;
    juce::String halionTakeStatus;
    std::shared_ptr<ProducerDocument> recordDocument;
    std::size_t recordTrack=0;
    std::uint64_t nextTake=1,recordDropStart=0,seenDisconnects=0;
    unsigned midiPollTicks=0;
    std::function<void(bool)> afterTake;
    ProducerProperties propertySheet;
    struct {
        std::unique_ptr<desktop::NativeSegmentTriggerProperties> content;
        Timeline::Reference view;
        std::optional<std::pair<std::size_t,std::size_t>> address;
        std::uint64_t revision=0,choicesRevision=0;
        bool committing=false;
    } triggerProperties;
    std::uint64_t triggerChoicesRevision=0;
    struct {
        std::unique_ptr<desktop::NativeScriptRoutineProperties> content;
        Timeline::Reference view;
        std::size_t track=SIZE_MAX;
        std::optional<std::pair<std::size_t,std::size_t>> address;
        std::uint64_t revision=0;
        bool committing=false;
        bool multiple=false;
    } scriptRoutineProperties;
    struct {
        std::unique_ptr<desktop::NativeFileProperties> content;
        std::weak_ptr<ProducerDocument> owner;
        std::size_t index=0;
        std::uint64_t revision=0;
    } containerReferenceProperties;
    std::unique_ptr<desktop::NativeFileProperties> nativeFileProperties;
    std::unique_ptr<desktop::NativeProjectProperties> nativeProjectProperties;
    std::unique_ptr<desktop::NativeTimedTrackProperties> nativeTimedTrackProperties;
    PropertiesWindow::Layout nativeTimedTrackKind=PropertiesWindow::Layout::normal;
    std::optional<desktop::NativeTimedTrackProperties::TrackTabs> nativeTimedTrackExternalTabs;
    std::unique_ptr<desktop::NativeLyricProperties> nativeLyricProperties;
    std::unique_ptr<desktop::NativeBandEventProperties> nativeBandEventProperties;
    std::weak_ptr<ProducerDocument> nativeBandEventDocument;
    std::optional<dm::BandAddress> nativeBandEventAddress;
    std::unique_ptr<desktop::NativeBandInstrumentProperties> nativeBandInstrumentProperties;
    std::optional<desktop::NativeBandInstrumentProperties::Labels> nativeBandInstrumentLabels;
    std::weak_ptr<ProducerDocument> nativeBandInstrumentDocument;
    std::optional<dm::BandAddress> nativeBandInstrumentAddress;
    std::size_t nativeBandInstrumentIndex=SIZE_MAX;
    Timeline::Reference nativeLyricView;
    std::optional<std::pair<std::size_t,std::size_t>> nativeLyricAddress;
    std::unique_ptr<desktop::NativeMarkerProperties> nativeMarkerProperties;
    std::unique_ptr<desktop::NativeSignpostProperties> nativeSignpostProperties;
    std::unique_ptr<desktop::NativeChordMapProperties> nativeChordMapProperties;
    std::unique_ptr<desktop::NativeEmbeddedAudioPathProperties> nativeEmbeddedAudioPathProperties;
    std::weak_ptr<ProducerDocument> nativeChordMapDocument;
    std::unique_ptr<desktop::NativeChordConnectionProperties> nativeChordConnectionProperties;
    ChordMapEditor::Reference nativeChordConnectionEditor;
    std::optional<ChordMapEditor::ConnectionAddress> nativeChordConnectionAddress;
    std::unique_ptr<desktop::NativeGrooveProperties> nativeGrooveProperties;
    std::unique_ptr<desktop::NativeScriptProperties> nativeScriptProperties;
    std::unique_ptr<desktop::NativeStyleReferenceProperties> nativeStyleReferenceProperties;
    std::unique_ptr<desktop::NativeStyleSeedProperties> nativeStyleSeedProperties;
    std::optional<desktop::NativeStyleSeedProperties::Labels> nativeStyleSeedPropertiesLabels;
    std::unique_ptr<desktop::NativeChordTrackKeyProperties> nativeChordTrackKeyProperties;
    std::optional<desktop::NativeChordTrackKeyProperties::Labels> nativeChordTrackKeyLabels;
    std::weak_ptr<ProducerDocument> nativeChordTrackKeyDocument;
    std::size_t nativeChordTrackKeyTrack=SIZE_MAX;
    std::array<std::unique_ptr<desktop::NativeTimingProperties>,2> nativeTimingProperties;
    std::array<std::optional<desktop::NativeTimingProperties::Labels>,2> nativeTimingPropertiesLabels;
    std::weak_ptr<ProducerDocument> nativeTimingDocument;
    std::unique_ptr<desktop::NativeSwitchPointProperties> nativeSwitchPointProperties;
    std::optional<desktop::NativeSwitchPointProperties::Labels> nativeSwitchPointLabels;
    Timeline::Reference nativeSwitchPointTimeline;
    std::array<std::unique_ptr<desktop::NativePatternVariationProperties>,2> nativePatternVariationProperties;
    std::array<std::optional<desktop::NativePatternVariationProperties::Labels>,2> nativePatternVariationLabels;
    std::weak_ptr<ProducerDocument> nativePatternVariationDocument;
    std::array<std::unique_ptr<desktop::NativeNoteProperties>,2> nativeNoteProperties;
    std::array<std::optional<desktop::NativeNoteProperties::Labels>,2> nativeNoteLabels;
    std::weak_ptr<ProducerDocument> nativeNoteDocument;
    std::unique_ptr<desktop::NativeCurveResetProperties> nativeCurveResetProperties;
    std::optional<desktop::NativeCurveResetProperties::Labels> nativeCurveResetLabels;
    std::weak_ptr<ProducerDocument> nativeCurveResetDocument;
    std::unique_ptr<desktop::NativeCurveProperties> nativeCurveProperties;
    std::optional<desktop::NativeCurveProperties::Labels> nativeCurveLabels;
    std::weak_ptr<ProducerDocument> nativeCurveDocument;
    std::unique_ptr<desktop::NativeChordInversionProperties> nativeChordInversionProperties;
    std::optional<desktop::NativeChordInversionProperties::Labels> nativeChordInversionLabels;
    std::weak_ptr<ProducerDocument> nativeChordInversionDocument;
    std::unique_ptr<desktop::NativeChordScaleProperties> nativeChordScaleProperties;
    std::optional<desktop::NativeChordScaleProperties::Labels> nativeChordScaleLabels;
    std::weak_ptr<ProducerDocument> nativeChordScaleDocument;
    Timeline::Reference nativeStyleReferenceView;
    std::pair<std::size_t,std::size_t> nativeStyleReferenceAddress{};
    std::unique_ptr<desktop::NativeParameterCurveProperties> nativeParameterCurveProperties;
    Timeline::Reference nativeParameterCurveView;
    std::optional<std::array<std::size_t,4>> nativeParameterCurveAddress;
    std::unique_ptr<desktop::NativeEchoCurveProperties> nativeEchoCurveProperties;
    std::unique_ptr<desktop::NativeSegmentLoopProperties> nativeSegmentLoopProperties;
    std::optional<desktop::NativeSegmentLoopProperties::Labels> nativeSegmentLoopLabels;
    std::weak_ptr<ProducerDocument> nativeSegmentLoopDocument;
    std::unique_ptr<desktop::NativeDocumentInfoProperties> nativeDocumentInfoProperties;
    std::optional<desktop::NativeDocumentInfoProperties::Labels> nativeDocumentInfoLabels;
    std::weak_ptr<ProducerDocument> nativeDocumentInfoDocument;
    std::unique_ptr<desktop::NativeWaveInfoProperties> nativeWaveInfoProperties;
    std::optional<desktop::NativeWaveInfoProperties::Labels> nativeWaveInfoLabels;
    std::weak_ptr<ProducerDocument> nativeWaveInfoDocument;
    std::size_t nativeWaveInfoIndex=0;
    std::unique_ptr<desktop::NativeWaveCompressionProperties> nativeWaveCompressionProperties;
    std::optional<desktop::NativeWaveCompressionProperties::Labels> nativeWaveCompressionLabels;
    std::weak_ptr<ProducerDocument> nativeWaveCompressionDocument;
    std::size_t nativeWaveCompressionIndex=0;
    std::unique_ptr<desktop::NativeWaveSampleProperties> nativeWaveSampleProperties;
    std::optional<desktop::NativeWaveSampleProperties::Labels> nativeWaveSampleLabels;
    std::weak_ptr<ProducerDocument> nativeWaveSampleDocument;
    std::size_t nativeWaveSampleIndex=0;
    std::unique_ptr<desktop::NativeDlsPlaybackProperties> nativeDlsPlaybackProperties;
    std::optional<desktop::NativeDlsPlaybackProperties::Labels> nativeDlsPlaybackLabels;
    std::weak_ptr<ProducerDocument> nativeDlsPlaybackDocument;
    std::pair<std::size_t,std::size_t> nativeDlsPlaybackAddress;
    std::unique_ptr<desktop::NativeDlsRegionProperties> nativeDlsRegionProperties;
    std::optional<desktop::NativeDlsRegionProperties::Labels> nativeDlsRegionLabels;
    std::weak_ptr<ProducerDocument> nativeDlsRegionDocument;
    std::pair<std::size_t,std::size_t> nativeDlsRegionAddress;
    std::array<std::unique_ptr<desktop::NativeMotifProperties>,2> nativeMotifProperties;
    std::array<std::optional<desktop::NativeMotifProperties::Labels>,2> nativeMotifLabels;
    std::weak_ptr<ProducerDocument> nativeMotifDocument;
    std::size_t nativeMotifIndex=0;
    std::unique_ptr<desktop::NativeSegmentBoundaryProperties> nativeMotifBoundary;
    std::optional<desktop::NativeSegmentBoundaryProperties::Labels> nativeMotifBoundaryLabels;
    std::weak_ptr<ProducerDocument> nativeMotifBoundaryDocument;
    std::size_t nativeMotifBoundaryIndex=0;
    std::unique_ptr<desktop::NativePatternTrackPatternProperties> nativePatternTrackPattern;
    std::optional<desktop::NativePatternTrackPatternProperties::Labels> nativePatternTrackPatternLabels;
    std::weak_ptr<ProducerDocument> nativePatternTrackDocument;
    std::size_t nativePatternTrackIndex=0;
    std::unique_ptr<desktop::NativePatternTrackPartProperties> nativePatternTrackPart;
    std::optional<desktop::NativePatternTrackPartProperties::Labels> nativePatternTrackPartLabels;
    std::weak_ptr<ProducerDocument> nativePatternTrackPartDocument;
    std::pair<std::size_t,std::size_t> nativePatternTrackPartAddress;
    std::unique_ptr<desktop::NativeSegmentBoundaryProperties> nativeSegmentBoundaryProperties;
    std::optional<desktop::NativeSegmentBoundaryProperties::Labels> nativeSegmentBoundaryLabels;
    std::weak_ptr<ProducerDocument> nativeSegmentBoundaryDocument;
    std::unique_ptr<desktop::NativeSegmentOverviewProperties> nativeSegmentOverviewProperties;
    std::optional<desktop::NativeSegmentOverviewProperties::Labels> nativeSegmentOverviewLabels;
    std::weak_ptr<ProducerDocument> nativeSegmentOverviewDocument;
    static constexpr auto nativePropertyRowsCount=static_cast<std::size_t>(ProducerProperties::NativeRowsPage::count);
    std::array<std::unique_ptr<desktop::NativePropertyRows>,nativePropertyRowsCount> nativePropertyRows;
    std::array<std::optional<desktop::NativePropertyRows::Labels>,nativePropertyRowsCount> nativePropertyRowsLabels;
    std::array<std::weak_ptr<ProducerDocument>,nativePropertyRowsCount> nativePropertyRowsDocuments;
    std::optional<dm::BandAddress> nativeRowsBandAddress;
    Timeline::Reference nativeEchoCurveView;
    std::optional<std::array<std::size_t,4>> nativeEchoCurveAddress;
    std::weak_ptr<ProducerDocument> nativeScriptDocument;
    Timeline::Reference nativeGrooveView;
    std::optional<std::pair<std::size_t,producer::music::Tick>> nativeGrooveAddress;
    Timeline::Reference nativeMarkerView;
    std::optional<std::pair<std::size_t,std::size_t>> nativeMarkerAddress;
    std::unique_ptr<PropertiesWindow> propertiesWindow;
    bool openContainerReferenceCache=false;
    std::unique_ptr<WaveTrackEditor> waveItemSheet;
    std::unique_ptr<WaveTrackProperties> waveTrackSheet;
    int waveItemPage=0;
    std::optional<dm::WaveAddress> wavePropertiesEvent;
    std::optional<dm::WavePartAddress> wavePropertiesPart;
    std::unique_ptr<WaveItemPropertiesWindow> waveItemWindow;
    using WaveLoopItem = std::tuple<std::size_t,std::size_t,std::size_t,std::optional<producer::formats::Guid>,std::string>;
    std::map<const ProducerDocument*,std::map<WaveLoopItem,dm::WaveLoopRange>> sessionLoopRanges;
    std::unique_ptr<desktop::AddWavePartWindow> addWavePartDialog;
    EditorClipboard clipboard;
    bool restoreMotifTreeFocus=false;
    bool defaultWaveSnapToZero=true;
    std::shared_ptr<desktop::ContainerFilesSession> containerFilesDialog_;
    std::unique_ptr<desktop::ScriptRoutineWindow> scriptRoutineWindow;
    std::unique_ptr<desktop::SegmentTriggerWindow> segmentTriggerWindow;
    std::shared_ptr<desktop::StylePlayerDialog> stylePlayerDialog_;
    desktop::AppKitTextEntrySheet textEntrySheet_;
    desktop::AppKitTextChoiceSheet projectChoiceSheet_;
    desktop::AppKitContentSheet<desktop::ExportRangeContent, desktop::ExportRangeContent::Range> exportRangeSheet_;
    std::unique_ptr<desktop::AddParameterWindow> addParameterDialog;
    std::unique_ptr<desktop::DlsInstrumentWindow> dlsInstrumentDialog;
    std::unique_ptr<desktop::HalionProgramBrowser> halionProgramBrowser;
    std::unique_ptr<desktop::HalionMixerWindow> halionMixer;
    struct HalionMixerContext {
        std::shared_ptr<ProducerDocument> document;
        std::optional<dm::BandAddress> band;
        std::uint64_t documentRevision=0,rackRevision=0;
        producer::music::Tick cursor=0;
        std::uint32_t groups=1;
        bool editor=false,automation=false,outputs=false;
        bool operator==(const HalionMixerContext&) const=default;
    };
    std::optional<HalionMixerContext> halionMixerContext;
    std::array<std::optional<dm::BandAddress>,desktop::HalionMixerWindow::channelCount> halionMixerBands;
    std::uint64_t halionMixerRevision=0;
    std::unique_ptr<desktop::ApplicationWarningWindow> applicationWarning;
    std::unique_ptr<desktop::AlternateTempoWindow> alternateTempoWindow;
    std::unique_ptr<desktop::MetronomeOptionsDialog> metronomeOptionsWindow;
    std::unique_ptr<desktop::PerformanceOptionsDialog> performanceOptionsWindow;
    std::unique_ptr<desktop::NewFileDialog> newFileWindow;
    std::unique_ptr<desktop::SegmentLengthDialogWindow> newSegmentLengthDialog;
    std::unique_ptr<desktop::SegmentTracksWindow> addTracksDialog;
    std::vector<std::shared_ptr<ProducerDocument>> documents;
    std::vector<const ProducerDocument*> importedToolGraphsAwaitingGroup;
    std::weak_ptr<ProducerDocument> propertyTarget;
    std::optional<std::pair<std::size_t,std::string>> propertyContainerMember;
    std::weak_ptr<ProducerDocument> fileProperties;
    std::optional<dm::BandAddress> propertyBand;std::size_t propertyInstrument=0;
    std::optional<std::size_t> propertyMotif;
    std::optional<std::pair<std::size_t,std::size_t>> propertyDlsRegion;
    std::shared_ptr<producer::project::Session> projectSession=std::make_shared<producer::project::Session>();
    bool projectOpen=false;
    bool pendingGmStart=false;
    std::uint64_t gmStartRequest=0;
    struct InstrumentPlay {
        std::shared_ptr<ProducerDocument> document;
        std::uint64_t revision;
        producer::music::Tick position;
        bool report,beginning;
    };
    struct HalionPreload {
        std::weak_ptr<ProducerDocument> document;
        std::uint64_t revision,rack;
        producer::music::Tick position;
    };
    std::optional<InstrumentPlay> queuedInstrumentPlay;
    std::optional<HalionPreload> lastHalionPreload;
    juce::String halionPreloadError;
    bool halionPreloading=false;
    bool projectWasClosed=false;
    bool showClosedProjectStop=false;
    juce::String closedProjectTempo;
    bool projectTreeFocusPending=false;
    int transportAudioPathPreset=stereoReverbAudioPath;
    std::weak_ptr<ProducerDocument> transportAudioPathDocument;
    std::vector<std::shared_ptr<ProducerDocument>> transportAudioPathChoices;
    std::optional<producer::formats::Chunk> standardTransportAudioPath;
    std::optional<producer::formats::Chunk> activeTransportAudioPath;
    std::unique_ptr<desktop::AppKitFilePanel> filePanel, scriptPasteChooser;
    std::unique_ptr<desktop::AppKitOpenFileSheet> midiImportPanel;
    desktop::NativeRangeExportToolbar rangeExportToolbar{[this] { if (exportJob) exportJob->cancel(); }};
    juce::String exportName, exportResult;
    juce::File waveCaptureFile;
    std::vector<std::filesystem::path> rangeExportDestinations;
    std::unique_ptr<desktop::ClassicContextMenu> waveCaptureMenu_;
    enum class WaveCaptureSource {automatic=1,mix,fileOutput};
    WaveCaptureSource waveCaptureSource=WaveCaptureSource::automatic;
    juce::String waveCaptureResult;
    bool fileOutputStartFailed=false;
    std::unique_ptr<desktop::FileOutputWarningWindow> fileOutputWarning;
    double waveCaptureRate=0;
    juce::File midiCaptureFile;
    juce::String midiCaptureResult;
    std::unique_ptr<desktop::MidiExportStartWindow> midiExportStartWindow;
    std::uint64_t midiCaptureInitialRun=0;
    bool midiCaptureLeadIn=false;
    bool midiCaptureManualFinish=false;
    std::function<void()> quitAfterExport;
    std::unique_ptr<desktop::AudioExportJob> exportJob;
    std::unique_ptr<desktop::WaveCapture> waveCapture;
    std::unique_ptr<desktop::MidiPerformanceCapture> midiCapture;
    std::function<void()> dismissConfirmation_;
    std::unique_ptr<desktop::SaveConfirmationWindow> documentSaveConfirmation;
    using Completion=std::function<void(bool)>;
    bool confirmationPending=false;
    bool updating=false,logicalProperties=false,projectPropertiesSelected=false,embeddedAudioPathProperties=false;
    bool embeddedContainerProperties=false;
    std::shared_ptr<ProducerDocument> active() const { if(auto* view=dynamic_cast<DocumentEditor*>(workspace.getActiveDocument()))return view->document;return {}; }
    std::shared_ptr<ProducerDocument> target() const {
        if(projectPropertiesSelected)return {};
        if(auto selected=propertyTarget.lock())return selected;
        return active();
    }
    std::shared_ptr<ProducerDocument> saveTarget() const {
        // Selecting a pool Wave for audition leaves the foreground Band as the file-save target.
        if(waveTransport.poolWave)
            if(auto document=active();document&&document->kind()==dm::Kind::band)return document;
        if(auto document=active();document&&document->kind()==dm::Kind::segment)return document;
        auto document=target();
        if(document&&document->kind()==dm::Kind::script&&document!=active()&&!rootEditor(document))return {};
        return document;
    }
    void setPropertyDocument(const std::shared_ptr<ProducerDocument>& document,bool logical=false) {
        propertyTarget=document;propertyBand.reset();propertyMotif.reset();logicalProperties=logical;projectPropertiesSelected=false;
        embeddedAudioPathProperties=false;
        embeddedContainerProperties=false;
        propertyContainerMember.reset();
        propertyDlsRegion.reset();
        fileProperties.reset();
    }
    void setEmbeddedAudioPathProperties(const std::shared_ptr<ProducerDocument>& document) {
        setPropertyDocument(document,true);
        embeddedAudioPathProperties=true;
    }
    void setStylePatternProperties(const std::shared_ptr<ProducerDocument>& document,std::size_t index) {
        setPropertyDocument(document);
        const auto style=dm::inspectStyle(document->root());
        if(index<style.patterns.size()&&style.patterns[index].isMotif())propertyMotif=index;
    }
    Timeline* currentView() const { return dynamic_cast<Timeline*>(workspace.getActiveDocument()); }
    Timeline* viewFor(const std::shared_ptr<ProducerDocument>& document) const {for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<Timeline*>(workspace.getDocument(i));view&&view->document==document)return view;return nullptr;}
    std::shared_ptr<ProducerDocument> referencedDocument(const engine::ReferencedPrimary& reference) const {
        if(reference.key.empty())return {};
        constexpr std::string_view prefix="guid:";
        if(reference.key.starts_with(prefix)&&reference.key.size()==prefix.size()+producer::formats::Guid{}.size()){
            producer::formats::Guid id{};
            std::copy_n(reference.key.begin()+prefix.size(),id.size(),id.begin());
            if(auto document=projectSession->segmentForGuid(id))return document;
        }
        const auto found=std::find_if(documents.begin(),documents.end(),[&](const auto& doc){
            if(doc->kind()!=dm::Kind::segment)return false;
            if(reference.key.starts_with("path:"))
                return doc->path().lexically_normal().generic_string()==reference.key.substr(5);
            return desktop::playbackDocumentKey(doc->root(),doc->path())==reference.key;
        });
        return found==documents.end()?nullptr:*found;
    }
    std::shared_ptr<ProducerDocument> transportDocument() const {
        if(!audio.playing())return primaryDocument;
        if(const auto ref=audio.referencedPrimary())return referencedDocument(*ref);
        return audioDocument.lock();
    }
    producer::music::Tick cursorFor(const std::shared_ptr<ProducerDocument>& document) const {if(auto* view=viewFor(document))return view->cursor;const auto found=cursors.find(document.get());return found==cursors.end()?0:found->second;}
    void rememberCursor(const std::shared_ptr<ProducerDocument>& document,producer::music::Tick tick){if(!document)return;cursors[document.get()]=tick;if(auto* view=viewFor(document))view->cursor=tick;}
    const producer::music::TempoMap& scoreTempo(const std::shared_ptr<ProducerDocument>& source){
        if(scoreTempoSource.lock()!=source||scoreTempoRevision!=source->revision()){
            scoreTempoMap=producer::music::TempoMap(source->segment().tempos);
            scoreTempoSource=source;
            scoreTempoRevision=source->revision();
        }
        return scoreTempoMap;
    }
    void selectPrimaryFromToolbar(int id) {
        if(updating)return;
        waveTransport={};
        const auto index=id-2;
        setPrimary(juce::isPositiveAndBelow(index,static_cast<int>(documents.size()))?documents[static_cast<std::size_t>(index)]:nullptr);
    }
    void setPrimaryToolbarTooltip(const juce::String& tooltip) {
        transportControls.setPrimaryTooltip(tooltip.toStdString());
    }
    void setPrimary(std::shared_ptr<ProducerDocument> document) {
        primaryStyle.reset();
        chordMapTransport.reset();
        unresolvedBookmarkPrimary.reset();
        setPrimaryToolbarTooltip("Select Transport");
        primaryDocument=std::move(document);
        if(!audio.playing()&&transitionRequests.empty())updateAudio(true);
        updatePrimaryCaption();
        commands.commandStatusChanged();
    }
    bool waitingForInstrumentPlay() const noexcept {return pendingGmStart||queuedInstrumentPlay.has_value();}
    bool halionPrimary() const {
        return pluginInstruments&&pluginInstruments->defaultHalion()&&primaryDocument&&!primaryStyle&&
            waveTransport.document.expired()&&chordMapTransport.expired();
    }
    producer::music::Tick halionStartPosition(const std::shared_ptr<ProducerDocument>& document,bool beginning) const {
        if(!beginning)return cursorFor(document);
        const auto& segment=document->segment();
        if(!segment.clockLoop&&segment.referenceLength.value_or(0)>0)return 0;
        return segmentStart(segment);
    }
    void pollHalionPreload() {
        if(queuedInstrumentPlay){
            const auto& request=*queuedInstrumentPlay;
            const bool current=halionPrimary()&&primaryDocument==request.document&&
                request.document->revision()==request.revision&&
                halionStartPosition(request.document,request.beginning)==request.position;
            if(current&&!projectInstrumentsReady())return;
            const auto next=std::move(*queuedInstrumentPlay);
            queuedInstrumentPlay.reset();
            commands.commandStatusChanged();
            if(current&&!audio.primaryClockRunning())playMusic(next.report,next.beginning);
            return;
        }
        if((halionProgramBrowser&&halionProgramBrowser->active())||!halionPrimary()||!projectInstrumentsReady()||!canChangePerformanceAudio()||audio.primaryClockRunning()||
            !pluginInstruments->defaultError().empty())return;
        const auto source=primaryDocument;
        const auto revision=source->revision();
        const auto rack=pluginInstruments->rackRevision();
        const auto position=halionStartPosition(source,false);
        if(lastHalionPreload&&lastHalionPreload->document.lock()==source&&lastHalionPreload->revision==revision&&
            lastHalionPreload->rack==rack&&lastHalionPreload->position==position)return;
        lastHalionPreload=HalionPreload{source,revision,rack,position};
        halionPreloadError.clear();
        try{
            const auto& tempo=scoreTempo(source);
            halionPreloading=pluginInstruments->prepareBandPrograms(source->segment(),tempo,tempo.seconds(position),
                desktop::playbackDocumentKey(source->root(),source->path()),
                [safe=Reference(this)](std::string problem){
                    if(!safe)return;
                    safe->halionPreloading=false;
                    safe->halionPreloadError=std::move(problem);
                });
            if(pluginInstruments->defaultHalion()==desktop::HalionProduct::sonic)
                pluginInstruments->primeGmSounds(source->segment().bands,position);
        }catch(const std::exception& e){halionPreloadError=e.what();}
    }
    bool hasPlayableTransportTarget() const {
        return primaryStyle||!waveTransport.document.expired()||(primaryDocument&&chordMapTransport.expired());
    }
    bool workspaceIsIdle() const {
        return workspace.getNumDocuments() == 0 && !primaryDocument && !primaryStyle && !audio.primaryClockRunning();
    }
    void updatePrimaryCaption(){
        const bool blankSelection = projectWasClosed || workspaceIsIdle();
        const auto placeholder=unresolvedBookmarkPrimary ? missingBookmarkLabel(*unresolvedBookmarkPrimary)
            : blankSelection ? juce::String{} : ui("No primary");
        const auto showUnlisted=[this](const juce::String& caption){
            transportControls.setPrimarySelection(0,caption.toStdString());
        };
        if(primaryStyle){
            showUnlisted(documentFileName(*primaryStyle->owner)+": "+primaryStyle->name);
            return;
        }
        if(const auto wave=waveTransport.document.lock()){
            if(!waveTransport.poolWave){
                showUnlisted(juce::String(wave->name()));
                return;
            }
            try{
                const auto index=*waveTransport.poolWave;
                const auto name=dm::sampleName(dm::dlsWaveAt(wave->root(),index));
                showUnlisted(name.empty()?"Wave "+juce::String(static_cast<juce::int64>(index)+1):juce::String(name));
                return;
            }catch(const std::runtime_error&){
                // Undo or discard can remove the selected Wave from the collection.
                if(waveTransportAuditioning())stopWaveAudition();
                waveTransport={};
            }
        }
        if(const auto chordMap=chordMapTransport.lock()){
            showUnlisted(documentFileName(*chordMap)+": "+chordMap->name());
            return;
        }
        const auto selected=std::find(documents.begin(),documents.end(),primaryDocument);
        const auto id=selected==documents.end()?(blankSelection||unresolvedBookmarkPrimary?0:1):
            static_cast<int>(selected-documents.begin())+2;
        transportControls.setPrimarySelection(id,placeholder.toStdString());
    }
    void stopMusic(bool panic=false,bool followers=true) {
        if(halionProgramBrowser&&halionProgramBrowser->active())halionProgramBrowser->stopAudition();
        if(waitingForInstrumentPlay()){
            queuedInstrumentPlay.reset();
            ++gmStartRequest;
            pendingGmStart=false;
            performanceNotice.clear();
            commands.commandStatusChanged();
        }
        waveAudition.reset();
        pollTransition();
        audio.stop(panic,followers);
    }
    void activateTransportToolbarCommand(Command id,bool ctrl) {
        if(audio.primaryClockRunning()){
            if(id==fromStart){stopMusic(false,!ctrl);return;}
            if(id==play){audio.stopAt(engine::StopMode::configured,!ctrl);return;}
        }
        perform(InvocationInfo(id));
    }
    bool applyTempoModifier(double factor,bool enabled) {
        const auto oldSpeed=playback.speed;
        bool applied=false;
        if(!engine::PlaybackSettings::validSpeed(factor)){
            error("Playback speed must be between "+std::to_string(minimumTempoPercent)+"% and "+
                std::to_string(maximumTempoPercent)+"%.");
        }else{
            playback.speed=enabled?factor:1.0;
            applied=oldSpeed==playback.speed||updateAudio(true,false,nullptr,true);
            if(applied){
                tempoModifier={factor,enabled};
                desktop::saveTempoModifierOptions(*viewSettings,tempoModifier);
            }else playback.speed=oldSpeed;
        }
        updateTempoModifierButton();
        updateTransportDisplay(true);
        return applied;
    }
    void updateTempoModifierButton() {
        const auto caption="x"+juce::String(tempoModifier.factor*100,2).trimCharactersAtEnd("0").trimCharactersAtEnd(".")+"%";
        transportControls.setControl(TransportControl::modifier,{ui("Tempo Modifier").toStdString(),caption.toStdString(),
            ui("Tempo Modifier. Right-click to change.").toStdString(),nullptr,transitionRequests.empty(),true,tempoModifier.enabled});
    }
    void showAlternateTempo() {
        if(!transitionRequests.empty())return;
        auto safe=Reference(this);
        auto apply=[safe](double percent){
            return safe&&safe->applyTempoModifier(percent/100,safe->tempoModifier.enabled);
        };
        if(alternateTempoWindow&&alternateTempoWindow->active())return;
        alternateTempoWindow=std::make_unique<desktop::AlternateTempoWindow>(
            tempoModifier.factor*100,minimumTempoPercent,maximumTempoPercent,std::move(apply));
        if(!alternateTempoWindow->show(mainContentView(),[safe]{
            if(safe)safe->transportControls.focus(TransportControl::modifier);
        })) alternateTempoWindow.reset();
    }
    std::optional<TempoEditTarget> currentTempoTarget() const {
        if(!projectOpen||audio.primaryClockRunning()||!transitionRequests.empty())return {};
        if(primaryStyle){
            const auto& target=*primaryStyle;
            return TempoEditTarget{target.owner,target.owner->revision(),target.tempo,{}};
        }
        if(!primaryDocument||!waveTransport.document.expired()||!chordMapTransport.expired())return {};
        const auto& owner=primaryDocument;
        if(const auto* marker=owner->segment().primaryTempoAt(cursorFor(owner)))
            return TempoEditTarget{owner,owner->revision(),marker->tempo.bpm,
                std::pair(marker->track,marker->index),marker->tempo.time};
        return {};
    }
    juce::String currentTempoText() const {
        return juce::String::fromUTF8(transportControls.tempoText().c_str());
    }
    void commitCurrentTempo(int step=0) {
        const auto target=currentTempoTarget();
        if(!target||target!=tempoEditTarget)return;
        const auto text=currentTempoText();
        const bool valid=text.containsOnly("0123456789.")&&text.containsAnyOf("0123456789")&&
            text.indexOfChar('.')==text.lastIndexOfChar('.');
        if(step==0&&text==juce::String(target->bpm,2))return;
        if(valid||step!=0){
            const auto typed=valid?text.getDoubleValue():target->bpm;
            const auto bpm=std::clamp(step==0?std::round(typed*100.0)/100.0:std::floor(typed)+step,1.0,1000.0);
            try{
                if(bpm!=target->bpm&&target->owner->apply("Current Tempo",[&](auto& root){
                    if(target->marker){
                        const auto [track,index]=*target->marker;
                        dm::setTempoEvent(root,track,index,{target->time,bpm});
                    }else{
                        auto settings=dm::inspectStyle(root).settings;
                        settings.tempo=bpm;
                        dm::changeStyleTiming(root,settings);
                    }
                }))refresh();
            }catch(const std::exception& e){error(e.what());}
        }
        updateTransportDisplay(true);
    }
    void updateTransportDisplay(bool force=false) {
        const bool playing=audio.primaryClockRunning();
        const auto source=playing?transportDocument():primaryDocument;
        const bool hasPrimary=playing||primaryStyle||(source&&waveTransport.document.expired()&&chordMapTransport.expired());
        const auto target=currentTempoTarget();
        const bool targetChanged=tempoEditTarget!=target;
        tempoEditTarget=target;
        const std::uint32_t colour=(hasPrimary||projectWasClosed)?0xff000000u:0xff707070u;
        transportControls.setTempoAppearance(target.has_value(),colour);
        if(force||targetChanged||!target){
            juce::String value;
            const bool hasScoreTempo=source&&!source->segment().tempos.empty();
            if(projectWasClosed)value=closedProjectTempo;
            else if(target)value=juce::String(target->bpm,2);
            else if(playing){
                if(!source||hasScoreTempo||audio.controlSecondary())value=juce::String(audio.unmodifiedTempo(),2);
            }else if(primaryStyle)value=juce::String(primaryStyle->tempo,2);
            else if(hasScoreTempo&&(hasPrimary||!chordMapTransport.expired()))
                value=juce::String(scoreTempo(source).bpmAt(cursorFor(source)),2);
            else if(!source)value=juce::String(producer::music::Tempo{}.bpm,0);
            if(currentTempoText()!=value){
                transportControls.setTempoText(value.toStdString());
            }
        }
    }
    using NoticeAnchor = void*;
    void showNotice(desktop::MessageBoxIcon icon,const juce::String& title,const juce::String& message,
                    NoticeAnchor anchor=nullptr) {
        desktop::showProducerNotice(icon,title,message,anchor);
    }
    void showMainNotice(desktop::MessageBoxIcon icon, const juce::String& title, const juce::String& message) {
        showNotice(icon,title,message,mainContentView());
    }
    void error(const std::string& message,NoticeAnchor anchor=nullptr) {
        showNotice(desktop::MessageBoxIcon::warning,"DirectMusic Producer",juce::String(message),anchor);
    }
    void propertyError(const std::string& message) {
        desktop::showProducerNotice(desktop::MessageBoxIcon::warning,"DirectMusic Producer",juce::String(message),
            propertiesWindow?propertiesWindow->contentView():nullptr);
    }
    static auto styleOwnership(const ProducerDocument& document){
        const auto& root=document.root();
        const auto patterns=std::count_if(root.children.begin(),root.children.end(),[](const auto& c){return c.id=="LIST"&&c.type=="pttn";});
        std::vector<dm::BandAddress> bands;for(const auto& band:dm::inspectStyleBands(root))bands.push_back(band.address);
        return std::pair{patterns,bands};
    }
    template<class Edit>void edit(Edit operation){
        try{
            if(auto document=target()){
                const bool style=document->kind()==dm::Kind::style;
                const auto ownership=style?std::optional(styleOwnership(*document)):std::nullopt;
                operation(*document);
                if(ownership&&*ownership!=styleOwnership(*document))closeStyleChildren(document);
                refresh();
            }
        }catch(const std::exception& e){error(e.what());refresh();}
    }
    bool flushScripts() {
        for(int i=0;i<workspace.getNumDocuments();++i)
            if(auto* view=dynamic_cast<ScriptEditor*>(workspace.getDocument(i));view&&!view->flushSource())return false;
        return true;
    }
    bool showMainMessage(desktop::ClassicMessageOptions options, std::function<void(int)> choose,
                         std::function<void()>* dismiss = nullptr) {
        if(options.preferred>=options.buttons.size())return false;
        const auto preferred=options.buttons.begin()+static_cast<std::ptrdiff_t>(options.preferred);
        std::rotate(options.buttons.begin(),preferred,preferred+1);
        options.preferred=0;
        return desktop::showMessageWindow(mainContentView(),std::move(options),std::move(choose),dismiss);
    }
    void showConfirmation(desktop::ClassicMessageOptions options,std::function<void(int)> choose) {
        if (auto dismiss = std::exchange(dismissConfirmation_, {})) dismiss();
        if (!showMainMessage(std::move(options), choose, &dismissConfirmation_)) choose(0);
    }
    void showProjectActionConfirmation(const juce::String& title, const juce::String& message,
                                       std::vector<desktop::ClassicMessageOptions::Button> buttons,
                                       std::size_t preferred, std::function<void(int)> choose) {
        if(confirmationPending)return;
        confirmationPending=true;
        auto complete=[safe=Reference(this),choose=std::move(choose)](int result){
            if(!safe)return;
            safe->confirmationPending=false;
            choose(result);
        };
        if (auto dismiss = std::exchange(dismissConfirmation_, {})) dismiss();
        desktop::ClassicMessageOptions options{.title=title.toStdString(),.message=message.toStdString(),
            .icon=desktop::MessageBoxIcon::warning,.buttons=std::move(buttons),.preferred=preferred,
            .cancelled=0,.compactButtons=true};
        if (!desktop::showMessageWindow(mainContentView(),std::move(options),complete,&dismissConfirmation_)) complete(0);
    }
    void askToSave(const juce::String& message,std::function<void(CloseChoice)> choose) {
        confirmationPending=true;
        const auto cancel=static_cast<int>(CloseChoice::cancel);
        showConfirmation({"Unsaved changes",message.toStdString(),desktop::MessageBoxIcon::warning,
            {{"Save",static_cast<int>(CloseChoice::save)},{"Discard",static_cast<int>(CloseChoice::discard),true},{"Cancel",cancel}},2,cancel},
            [choose=std::move(choose)](int result){choose(static_cast<CloseChoice>(result));});
    }
    void askToSaveChanges(const juce::String& message,bool batch,std::function<void(DocumentCloseChoice)> choose) {
        confirmationPending=true;
        documentSaveConfirmation=std::make_unique<desktop::SaveConfirmationWindow>(message.toStdString(),batch);
        auto complete=[safe=Reference(this),choose=std::move(choose)](DocumentCloseChoice choice) {
            if(safe)choose(choice);
        };
        if(!documentSaveConfirmation->show(mainContentView(),complete)) {
            documentSaveConfirmation.reset();
            complete(DocumentCloseChoice::cancel);
        }
    }
    std::vector<const ProducerDocument*> documentsToConfirmForProjectSave() const {
        if(!projectSession->canSaveSelectedDocuments())return {};
        std::vector<const ProducerDocument*> dirty;
        for(const auto& entry:projectSession->entries())
            if(entry.document&&(entry.document->dirty()||entry.waveSavePending))
                dirty.push_back(entry.document.get());
        return dirty;
    }
    using SelectedDocuments=std::span<const ProducerDocument* const>;
    struct ProjectSaveDecisions {
        std::vector<const ProducerDocument*> pending,save;
        std::size_t next=0;
        ProjectAction action=ProjectAction::save;
        std::function<void(SelectedDocuments)> commit;
    };
    void confirmDocumentSaves(std::vector<const ProducerDocument*> pending,ProjectAction action,
        std::function<void(SelectedDocuments)> commit) {
        confirmationPending=true;
        auto decisions=std::make_shared<ProjectSaveDecisions>();
        decisions->pending=std::move(pending);
        decisions->commit=std::move(commit);
        decisions->action=action;
        confirmNextDocument(decisions);
    }
    void saveSelectedProjectDocuments(SelectedDocuments selected,bool synchronizeWaveLoops) {
        for(const auto& document:documents){
            if(std::ranges::find(selected,document.get())==selected.end())continue;
            migrateWavePartVisibility(document);
            if(synchronizeWaveLoops&&document->dirty())synchronizeWaveLoopDesign(*document);
        }
        projectSession->saveSelectedDocuments(selected);
    }
    void confirmNextDocument(const std::shared_ptr<ProjectSaveDecisions>& decisions) {
        if(decisions->next==decisions->pending.size()){
            confirmationPending=false;
            try{
                decisions->commit(decisions->save);
            }catch(const std::exception& e){error(e.what());refresh();}
            return;
        }
        const auto& document=*decisions->pending[decisions->next];
        const auto kind=document.kind()==dm::Kind::audioPath?"Audiopath":dm::kindName(document.kind());
        const auto message=ui("The %s '%s' has been modified. Save changes?",ui(juce::String(kind)))
            .replaceFirstOccurrenceOf("%s",documentFileName(document));
        askToSaveChanges(message,true,
            [safe=Reference(this),decisions](DocumentCloseChoice choice){
                if(!safe)return;
                if(choice==DocumentCloseChoice::cancel){safe->confirmationPending=false;return;}
                const auto first=decisions->pending.begin()+decisions->next;
                const bool all=choice==DocumentCloseChoice::saveAll||choice==DocumentCloseChoice::discardAll;
                const auto last=all?decisions->pending.end():first+1;
                if(choice==DocumentCloseChoice::save&&decisions->action!=ProjectAction::save){
                    try{
                        const std::array<const ProducerDocument*,1> selected{*first};
                        safe->saveSelectedProjectDocuments(selected,decisions->action==ProjectAction::quit);
                        safe->refresh();
                    }catch(const std::exception& e){
                        safe->confirmationPending=false;
                        safe->error(e.what());
                        safe->refresh();
                        return;
                    }
                }else if(choice==DocumentCloseChoice::save||choice==DocumentCloseChoice::saveAll)
                    decisions->save.insert(decisions->save.end(),first,last);
                decisions->next=static_cast<std::size_t>(last-decisions->pending.begin());
                safe->confirmNextDocument(decisions);
            });
    }
    void confirmProjectClose(std::function<void()> action,ProjectAction reason=ProjectAction::replace) {
        if(confirmationPending||afterTake||!flushScripts())return;
        const auto safe=Reference(this);
        if(recordTake){
            afterTake=[safe,action=std::move(action),reason](bool ok){if(safe&&ok)safe->confirmProjectClose(action,reason);};
            stopMusic();return;
        }
        if(!storePluginInstruments())return;
        if(!projectSession->dirty()){action();return;}
        if(reason!=ProjectAction::replace)if(auto dirty=documentsToConfirmForProjectSave();!dirty.empty()){
            confirmDocumentSaves(std::move(dirty),reason,[this,action=std::move(action),reason](SelectedDocuments selected){
                saveSelectedProjectDocuments(selected,reason==ProjectAction::quit);
                action();
            });
            return;
        }
        if(projectSession->canSaveSelectedDocuments()&&projectSession->hasCommittedFileChanges()&&
            documentsToConfirmForProjectSave().empty()){
            try{saveSelectedProjectDocuments({},false);action();}
            catch(const std::exception& e){error(e.what());}
            return;
        }
        auto finish=[safe,action=std::move(action)](bool close){
            if(!safe)return;
            safe->confirmationPending=false;
            if(close)action();
        };
        auto choose=[safe,finish=std::move(finish)](CloseChoice choice){
            if(safe&&choice==CloseChoice::save)safe->saveProjectToFile(finish);
            else if(safe&&choice==CloseChoice::discard){
                try{safe->projectSession->saveFileChangesOnDiscard();finish(true);}
                catch(const std::exception& e){finish(false);safe->error(e.what());}
            }else finish(false);
        };
        const auto message="Save Project \""+juce::String(projectSession->name())+"\" and its changed documents?";
        if(reason==ProjectAction::replace)askToSave(message,std::move(choose));
        else askToSaveChanges(message,false,[choose=std::move(choose)](DocumentCloseChoice choice){
            choose(choice==DocumentCloseChoice::save?CloseChoice::save:
                choice==DocumentCloseChoice::discard?CloseChoice::discard:CloseChoice::cancel);
        });
    }
    void confirmEditorClose(desktop::Workspace::Document* component,Completion done) {
        const auto safe=Reference(this);
        const auto view=desktop::Workspace::DocumentReference(component);
        if(confirmationPending||afterTake){done(false);return;}
        if(auto* script=dynamic_cast<ScriptEditor*>(component);script&&!script->flushSource()){done(false);return;}
        auto* editor=dynamic_cast<DocumentEditor*>(component);
        const auto document=editor?editor->document:nullptr;
        if(document&&dynamic_cast<WaveEditor*>(component)){
            done=[safe,document,complete=std::move(done)](bool close){
                if(close&&safe&&safe->waveAudition&&safe->waveAudition->document.lock()==document)
                    safe->stopWaveAudition();
                complete(close);
            };
        }
        if(document)for(int i=0;i<workspace.getNumDocuments();++i){
            auto* other=dynamic_cast<DocumentEditor*>(workspace.getDocument(i));
            if(other&&other!=editor&&other->document==document){rememberClosedEditorView(component);done(true);return;}
        }
        if(recordTake&&recordDocument==document){
            afterTake=[safe,view,done=std::move(done)](bool ok){
                if(safe&&view&&ok)safe->confirmEditorClose(view,done);
                else done(false);
            };
            stopMusic();return;
        }
        if(!document||(!document->dirty()&&!document->path().empty())){rememberClosedEditorView(component);done(true);return;}
        auto finish=[safe,view,done=std::move(done)](bool close){
            if(!safe)return;
            safe->confirmationPending=false;
            if(close&&view)safe->rememberClosedEditorView(view);
            done(close&&view!=nullptr);
        };
        const bool draft=document->path().empty();
        auto message="Save \""+juce::String(document->name())+"\" before closing its editor?";
        if(draft)message+=" Discard removes this unsaved document from the Project.";
        if(projectSession->needsCoordinatedSave(*document))message+=" Save also writes the Project and its changed documents to keep references consistent.";
        askToSave(message,[safe,document,draft,finish=std::move(finish)](CloseChoice choice){
            if(!safe)return;
            if(choice==CloseChoice::save){safe->saveDocument(document,false,finish);return;}
            if(choice==CloseChoice::cancel){finish(false);return;}
            try {
                safe->projectSession->discardDocumentChanges(*document);
                if(draft)safe->forgetDraft(document);
                safe->refresh();
                finish(true);
            }catch(const std::exception& e){safe->error(e.what());finish(false);}
        });
    }
    void forgetDraft(const std::shared_ptr<ProducerDocument>& document) {
        if(primaryStyle&&primaryStyle->owner==document)primaryStyle.reset();
        if(playingStyle&&playingStyle->owner==document)stopMusic();
        if(chordMapTransport.lock()==document)chordMapTransport.reset();
        if(waveTransport.document.lock()==document){
            if(waveTransportAuditioning())stopWaveAudition();
            waveTransport={};
        }
        if(transportAudioPathDocument.lock()==document){
            transportAudioPathDocument.reset();
            resetLatencyAfterAudioPathChange();
            rememberTransportAudioPath();
        }
        const bool queued=std::any_of(transitionRequests.begin(),transitionRequests.end(),[&](const auto& request){
            return request.target==document||request.bridge==document;
        });
        if((audio.playing()&&transportDocument()==document)||queued||
           (scriptPrimary&&scriptPrimary->document==document)||(pendingScriptPrimary&&pendingScriptPrimary->document==document)){
            audio.stop(false,false);
            transitionRequests.clear();scriptPrimary.reset();pendingScriptPrimary.reset();
        }
        for(std::size_t i=0;i<secondarySlots.size();++i)if(secondarySlots[i].document==document)audio.stopSecondary(i);
        if(primaryDocument==document)primaryDocument.reset();
        if(propertyTarget.lock()==document)useProjectProperties();
        if(fileProperties.lock()==document)fileProperties.reset();
        cursors.erase(document.get());segmentElapsed.erase(document.get());closedTimelines.erase(document.get());waveStates.erase(document.get());
        patternAuditionHistory.erase(document.get());
        appliedStyleSeeds.erase(document.get());
        sessionLoopRanges.erase(document.get());
        secondaryOpenedDocuments.erase(document.get());
        std::erase(importedToolGraphsAwaitingGroup,document.get());
        std::erase_if(styleVariations,[&](const auto& item){return item.first.first==document.get();});
        std::erase(documents,document);
    }
    void replaceProject(std::shared_ptr<producer::project::Session> next,ProjectOpenView view=ProjectOpenView::firstDocument) {
        halionProgramBrowser.reset();
        if(waitingForInstrumentPlay())stopMusic(false,false);
        lastHalionPreload.reset();
        halionPreloadError.clear();
        halionPreloading=false;
        cancelProjectFilePaste();
        midiImportPanel.reset();
        const bool openEditor=view==ProjectOpenView::firstDocument;
        auto replacement=next?next:std::make_shared<project::Session>();
        for(const auto& reference:projectSession->referenceProjects())replacement->attachReferenceProject(reference);
        showClosedProjectStop=!next&&projectOpen&&audio.primaryClockRunning();
        if (!next && projectOpen) {
            updateTransportDisplay(true);
            closedProjectTempo = currentTempoText();
            if(viewVisible(showPropertySheet))setViewVisible(showPropertySheet,false);
        }
        projectTreeFocusPending=false;
        closeWaveItemProperties();
        sessionLoopRanges.clear();
        const auto previousPath=transportAudioPathDocument.lock();
        const auto previousPreset=transportAudioPathPreset;
        rememberEditorViews();
        handledTransportEnd=audio.transportPosition().run;displayedElapsed=0;
        exportResult.clear();
        waveCaptureResult.clear();
        midiCaptureResult.clear();
        cancelledCountInSource.reset();
        if(!std::holds_alternative<CopiedScriptRoutines>(clipboard))clipboard=std::monostate{};
        transitionBridge.reset();
        transitionPosition.reset();
        transportAudioPathDocument.reset();activeTransportAudioPath.reset();
        setTransportAudioPathPreset(stereoReverbAudioPath);
        scriptTracks.clear();scriptTrackStatus.clear();lastScriptCall.reset();scriptCallCount=scriptErrorCount=0;
        if(messageWindow)messageWindow->clear();
        unresolvedBookmarkPrimary.reset();unresolvedBookmarkRows={};secondaryTools.resetOptions();
        secondaryOpenedDocuments.clear();
        importedToolGraphsAwaitingGroup.clear();
        secondaryTools.setRowCount(viewSettings->getIntValue("secondary-rows",4));
        if(halionMixer)halionMixer->setShown(false);
        halionMixerContext.reset();
        clearHalionTake();
        halionTakeStatus.clear();
        audio.stop(true);primaryDocument.reset();secondaryTargets={};secondarySlots={};selectedSecondaryRow=0;transitionRequests.clear();scriptPrimary.reset();pendingScriptPrimary.reset();audioDocument.reset();audioRevision=UINT64_MAX;cursors.clear();segmentElapsed.clear();wasPlaying=false;workspace.activeChanged={};
        if(projectSession->referenceProjects().empty())workspace.closeProjectDocuments();
        else workspace.closeProjectDocuments([&](const desktop::Workspace::Document& component){
            const auto* preview=dynamic_cast<const ReferenceSegmentPreview*>(&component);
            const auto& references=replacement->referenceProjects();
            return preview&&std::ranges::find(references,preview->project)!=references.end();
        });
        waveStates.clear();activeWaveSelection.reset();activePatternAudition.reset();styleVariations.clear();documents.clear();
        closedTimelines.clear();
        patternAuditionHistory.clear();
        appliedStyleSeeds.clear();
        primaryStyle.reset();
        playingStyle.reset();
        waveTransport={};
        chordMapTransport.reset();
        waveAudition.reset();
        sequenceAuditionNotices.clear();
        projectOpen=next!=nullptr;
        projectWasClosed=!projectOpen;
        projectSession=std::move(replacement);
        preparingPluginExport=false;
        restoreProjectInstruments(true);
        useProjectProperties();
        for(const auto& entry:projectSession->entries())if(entry.document)documents.push_back(entry.document);
        refreshBookmarks({});
        if(const auto key=transportAudioPathKey();key.isNotEmpty()){
            const auto saved=viewSettings->getValue(key);
            if(saved.startsWith("preset:")){
                const auto id=saved.fromFirstOccurrenceOf(":",false,false).getIntValue();
                if(id>=noAudioPath&&id<firstProjectAudioPath)setTransportAudioPathPreset(id);
            }else if(saved.isNotEmpty())for(const auto& document:documents)
                if(document->kind()==dm::Kind::audioPath&&audioPathIdentifier(document->root())==saved){
                    transportAudioPathDocument=document;break;
                }
        }
        if(view!=ProjectOpenView::collapsedTree){
            const auto currentPath=transportAudioPathDocument.lock();
            if(previousPath||currentPath||previousPreset!=transportAudioPathPreset)
                resetLatencyAfterAudioPathChange();
        }
        workspace.activeChanged=[this]{activeChanged();};
        rememberProjectPath();
        if(openEditor)for(const auto& document:documents)if(document->kind()==dm::Kind::segment){primaryDocument=document;break;}
        updateAudio(true,true);
        if(view==ProjectOpenView::tree)tree.setRootItem(nullptr);
        refreshTree();
        if(openEditor&&!documents.empty())openDocument(documents.front());
        else if(rootItem){
            rootItem->setOpen(false);
            tree.selectItem(*rootItem);
            projectTreeFocusPending=!openEditor&&tree.presentationVisible();
        }
        activeChanged();
        focusOpenedProjectTree();
    }
    void addDocument(std::shared_ptr<ProducerDocument> document,bool openEditor=true,const juce::File& folder={}){
        projectSession->add(document,folder.getFullPathName().toStdString());
        projectOpen=true;projectWasClosed=false;
        showClosedProjectStop=false;
        documents.push_back(document);
        refreshTree();
        if(openEditor)openDocument(document);
    }
    void openProjectReference(std::size_t reference){
        try{
            if(auto document=projectSession->retryReference(reference)){
                if(std::ranges::find(documents,document)==documents.end())documents.push_back(document);
                refreshTree();
                openTreeDocument(document);
                return;
            }
            const auto& entries=projectSession->entries();
            const auto entry=std::ranges::find(entries,std::optional(reference),&project::ProjectEntry::reference);
            if(entry!=entries.end()){
                refreshTree();
                error(entry->storedReference+"\n"+entry->problem);
            }
        }catch(const std::exception& e){error(e.what());}
    }
    void openTreeDocument(const std::shared_ptr<ProducerDocument>& document) {
        const bool opening=rootEditor(document)==nullptr;
        openDocument(document);
        if(!opening||document->path().empty()||document->kind()!=dm::Kind::segment)return;
        const auto& segment=document->segment();
        constexpr std::uint32_t bandTrackClass=0xd2ac2894;
        if(segment.bands.empty()&&std::ranges::all_of(segment.tracks,[](const auto& track){
            return track.classId==dm::meterTrackClass||track.classId==bandTrackClass;
        }))showAddTracks(document,true);
    }
    void openDocument(const std::shared_ptr<ProducerDocument>& document) {
        try{
            if(!rootEditor(document))projectSession->reopenSegmentLinks(*document);
            const bool reloaded=!rootEditor(document)&&projectSession->reloadReplacedSegment(*document);
            if(projectSession->openSegmentIdentity(*document)||reloaded)refreshTree();
        }
        catch(const std::exception& e){error(e.what());return;}
        selectTreeDocument(document);
        if(auto* editor=rootEditor(document)){workspace.setActiveDocument(editor);activeChanged();return;}
        if(document->kind()==dm::Kind::band){openBand(document,{});return;}
        if(document->kind()==dm::Kind::style){openStyle(document);return;}
        if(document->kind()==dm::Kind::dls){openDls(document);return;}
        if(document->kind()==dm::Kind::wave){openWave(document);return;}
        if(document->kind()==dm::Kind::audioPath){openAudioPath(document,false);return;}
        if(document->kind()==dm::Kind::script){
            auto* view=new ScriptEditor(document,[this,document](const auto& line,bool selectMessage){
                scriptMessages().append(("Script Designer / "+juce::String(document->name())+" — "+
                    juce::String(line)).toStdString(),selectMessage);
            },[this](const juce::StringArray& lines){
                auto& window=scriptMessages();
                for(int row=0;row<lines.size();++row)
                    window.append(lines[row].toStdString(),row==lines.size()-1);
            });
            view->changed=[this]{refresh();};
            view->changeSourceHistory=[this](bool forward){commands.invokeDirectly(forward?redo:undo,false);};
            view->openContainer=[this,document]{openObjectGraph(document,ObjectGraphEditor::Location::scriptContainer);};
            view->openMessages=[this]{openScriptMessages();};
            view->openProperties=[this,document]{
                setPropertyDocument(document,true);
                setViewVisible(showPropertySheet,true);
            };
            view->refreshReferences=[this,document]{
                const auto snapshot=document->snapshot();
                const auto* content=dm::embeddedContainer(snapshot.root());
                if(!content)return;
                const auto catalog=desktop::snapshotCatalog(documents);
                project::ContainerResolver resolver(catalog);
                const auto items=dm::inspectContainer(*content).objects;
                for(std::size_t i=0;i<items.size();++i)try{
                    (void)resolver.entry(snapshot,i);
                }catch(const std::exception& e){
                    scriptMessages().append(("Script Designer / "+juce::String(document->name())+
                        " / Refresh / "+juce::String(items[i].alias)+" — "+juce::String(e.what())).toStdString());
                }
                const auto recovered=projectSession->recoverReferences(resolver.externalFiles());
                if(!recovered.empty()){
                    documents.insert(documents.end(),recovered.begin(),recovered.end());
                    refreshTree();
                }
            };
            view->performActions=[this,document](const auto& actions){
                const auto catalog=desktop::snapshotCatalog(documents);
                return performScriptActions(document,document->snapshot(),catalog,actions);
            };
            view->isPlaying=[this,document](auto instance){return scriptIsPlaying(document,instance);};
            workspace.addDocument(view,editorWindowColour,true);
            if(const auto found=treeDocuments.find(document.get());found!=treeDocuments.end())found->second->setOpen(true);
            workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();return;
        }
        if(document->kind()==dm::Kind::toolGraph){
            auto* view=openToolGraph(document,ToolGraphEditor::Location::standalone);
            if(std::erase(importedToolGraphsAwaitingGroup,document.get())!=0)view->promptInitialGroup();
            return;
        }
        if(document->kind()==dm::Kind::container){
            openObjectGraph(document,ObjectGraphEditor::Location::standalone);return;
        }
        if(document->kind()==dm::Kind::chordMap){
            auto* view=new ChordMapEditor(document);
            view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
            view->nativeInputFocusChanged=[this]{commands.commandStatusChanged();};
            view->propertySelectionChanged=[this,document](bool open){
                setPropertyDocument(document);
                if(open)setViewVisible(showPropertySheet,true);
                else refreshProperties();
                commands.commandStatusChanged();
            };
            view->showMapProperties=[this,document]{
                setPropertyDocument(document,true);
                setViewVisible(showPropertySheet,true);
            };
            workspace.addDocument(view,editorWindowColour,true);
            workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();return;
        }
        document->normalizeScriptTrackGroupsForEditing();
        const auto at=cursorFor(document);auto* view=new Timeline(document);view->cursor=at;
        view->nativeEditorCommand=[this](desktop::NativeAppKitWindow::KeyStroke key){
            if (const auto action = desktop::NativeAppKitWindow::actionForKey(key); action && mainWindowKey(*action))
                return true;
            return commands.keyPressed(key, true);
        };
        view->sequenceToolbarAvailabilityChanged=[safe=Reference(this)]{
            juce::MessageManager::callAsync([safe]{if(safe)safe->bindSequenceToolbar();});
        };
        view->setNoteBatchSettings(*viewSettings);
        view->pchannelName=[this](auto channel){return projectChannelName(channel);};
        if(projectOpen)view->renamePChannel=[this](auto channel,const auto& name){
            if(projectOpen&&projectSession->setPChannelName(channel,name.toStdString()))refresh();
        };
        view->dlsPatchDisplay=[this,document](const auto& instrument){return bandDlsPatchDisplay(*document,instrument);};
        view->bandGmSounds=[this](auto pchannel){return bandGmSounds(pchannel);};
        view->canChooseHalionProgram=[this](auto pchannel){return canChooseHalionProgram(pchannel);};
        view->chooseHalionProgram=[this](const auto& instrument,auto selected){
            chooseHalionProgram(instrument,std::move(selected));
        };
        view->refreshPChannelNames();
        view->changed=[this]{refresh();};view->selectionChanged=[this,document,view]{
            if(cancelledCountInSource.lock()==document)cancelledCountInSource.reset();
            if(!followsTransportCursor()){
                const auto timing=audio.transportPosition();
                if(timing.active()&&transportDocument()==document)displayedElapsed=timing.elapsed;
            }
            setPropertyDocument(document);
            if(const auto band=view->selectedBand()){propertyBand=band;propertyInstrument=SIZE_MAX;}
            refreshProperties();commands.commandStatusChanged();
        };
        view->failure=[this](const auto& message){error(message);};
        view->selectSegmentTransport=[this,document,view](bool triggerRowClick){
            if(currentView()!=view)return;
            if(!triggerRowClick&&!primaryStyle&&waveTransport.document.expired()&&chordMapTransport.expired())return;
            waveTransport={};
            chordMapTransport.reset();
            if(primaryDocument!=document||primaryStyle)setPrimary(document);
            else {
                updatePrimaryCaption();
                commands.commandStatusChanged();
            }
        };
        view->requestProperties=[this,view]{
            if(!showSelectedWaveProperties(view,true))
                setViewVisible(showPropertySheet,true,view->selectedPatternPart().has_value()||
                    view->selectedCommand()||view->selectedMarker()||view->selectedLyric());
        };
        view->openBand=[this,document,view](dm::BandAddress address,std::optional<std::uint32_t> channel){openBand(document,address,view,channel);};
        view->chooseDlsInstrument=[this](auto patch,auto selected){chooseDlsInstrument(patch,std::move(selected));};
        view->auditionKey=[this,document](auto channel,auto groups,auto pitch,auto cursor){
            try{auditionSegmentPitches(*document,channel,groups,std::array{pitch},cursor);}
            catch(const std::exception& e){error(e.what());}
        };
        view->auditionEditedNote=[this,document](const auto& note,auto groups){
            if(audio.playing())return false;
            try{
                auditionSegmentPitches(*document,note.channel,groups,std::array{note.pitch},note.time,
                    std::clamp<std::uint8_t>(note.velocity,1,127));
                return true;
            }catch(const std::exception& e){error(e.what());return false;}
        };
        view->stopEditedNoteAudition=[this]{audio.stopAudition();};
        view->openWaveTrack=[this,document](std::size_t track,std::optional<dm::WaveAddress> selected){openWaveTrack(document,track,selected);};
        view->openWaveSource=[this,document](const auto& item){openWaveSource(document,item);};
        view->insertEmptyWave=[this,document](dm::WavePartAddress part,std::uint32_t layer,std::uint32_t mask,producer::music::Tick tick){
            insertEmptyWave(document,part,layer,mask,tick);
        };
        view->dropWaveSource=[this,document](const auto& wave,dm::WavePartAddress part,std::uint32_t layer,std::uint32_t mask,producer::music::Tick tick){
            if(std::find(documents.begin(),documents.end(),wave)==documents.end()
                ||std::find(documents.begin(),documents.end(),document)==documents.end())return;
            try{insertWave(document,wave,part,0,dm::inspectPcm(wave->root()).frames,layer,mask,tick);}
            catch(const std::exception& e){error(e.what());}
        };
        view->addWavePart=[this,document](std::size_t track){showAddWavePart(document,track);};
        view->waveThumbnail=[this](const auto& reference){return waveThumbnail(reference);};
        view->assignSegmentRef=[this,document,safe=Timeline::Reference(view)](std::size_t track,std::optional<std::size_t> index){
            if(safe)showSegmentRef(document,safe,track,index);
        };
        view->segmentRefName=[this,document](const auto& event){
            if(const auto target=projectSession->segmentTriggerTarget(*document,event))return juce::String(target->name());
            const auto& ref=*event.reference;
            if(document->projectFileId()&&ref.projectFileId())return juce::String("Empty");
            return juce::String(ref.name.empty()?ref.filename:ref.name);
        };
        view->addParameter=[this,document,safe=Timeline::Reference(view)](std::size_t track){
            if(safe)showAddParameter(document,safe,track);
        };
        view->knobRecordingArmed=[this,document](dm::ParamAddress address){
            return halionTake&&halionTake->document==document&&halionTake->address==address;
        };
        view->toggleKnobRecording=[this,document](dm::ParamAddress address){setHalionRecording(document,address);};
        view->assignScriptCall=[this,document,safe=Timeline::Reference(view)](std::size_t track,std::optional<std::size_t> index){
            if(safe)showScriptCall(document,safe,track,index);
        };
        view->callScriptRoutine=[this,document](const auto& event){
            callScriptTrackRoutine(document->snapshot(),event);
        };
        view->scriptPasteProject=[this]{return projectSession->project().path().lexically_normal();};
        view->resolveScriptPaste=[this,document](CopiedScriptRoutines copy,Timeline::ScriptPasteCompletion complete){
            beginScriptPaste(document,std::move(copy),std::move(complete));
        };
        view->composeChords=[this,view](std::size_t track){
            if(workspace.getActiveDocument()!=view){
                workspace.setActiveDocument(view);
                activeChanged();
            }
            showComposeChords(track);
        };
        view->openPatternTrack=[this,document,view](std::size_t track,std::size_t part,PatternEditorPage page){
            const bool choices=page==PatternEditorPage::variations;
            auto* editor=openPattern(document,0,track,choices);
            if(choices)editor->returnTo=view;
            editor->showPartPage(part,page);
        };
        view->deletePatternTrack=[this,document,view](std::size_t track){
            if(!document->apply("Delete Pattern Track",[&](auto& root){dm::deletePatternTrack(root,track);}))return;
            closeStyleChildren(document);
            view->clearSelection(false);
            refresh();
        };
        view->invokeCommand=[this](int id){commands.invokeDirectly(id,true);};
        view->clipboard=[this]() -> const EditorClipboard& {return clipboard;};
        view->validateWaveEdit=[this,document](const auto& root){validateWaveEdit(root,document->path());};
        view->refreshDocument();
        workspace.addDocument(view,editorWindowColour,true);
        const auto closed=closedTimelines.extract(document.get());
        if(!closed.empty()&&closed.mapped().bounds)
            workspace.setFloatingDocumentBounds(view,*closed.mapped().bounds);
        workspace.fitWindows();
        const auto scriptCall=!closed.empty()&&closed.mapped().revision==document->revision()
            ?closed.mapped().scriptCall:std::nullopt;
        view->setVerticalAvailable(applicationSettings.verticalEnabled);
        if(const auto state=readTimelineView(*document))view->restoreViewState(*state,scriptCall);
        workspace.setActiveDocument(view);activeChanged();
        recoverSegmentTriggers(document,view);
    }
    void recoverSegmentTriggers(const std::shared_ptr<ProducerDocument>& document,Timeline* view) {
        if(!document->projectFileId())return;
        for(const auto& track:document->segment().triggers){
            const auto missing=std::ranges::find_if(track.events,[&](const auto& event){
                return event.reference&&event.issue.empty()&&event.reference->projectFileId()&&
                    !(event.itemFlags&dm::triggerMotif)&&!projectSession->declinedSegmentReference(*document,*event.reference)&&
                    !projectSession->segmentTriggerTarget(*document,event);
            });
            if(missing==track.events.end())continue;
            const auto index=static_cast<std::size_t>(missing-track.events.begin());
            chooseReplacementTriggerFile(document,view,track.index,index,*missing->reference);
            break;
        }
    }
    desktop::Workspace::Document* rootEditor(const std::shared_ptr<ProducerDocument>& document) const {
        for(int i=0;i<workspace.getNumDocuments();++i){
            auto* component=workspace.getDocument(i);
            if(auto* editor=dynamic_cast<DocumentEditor*>(component);editor&&editor->document==document&&editor->isRootEditor())return component;
        }
        return nullptr;
    }
    ObjectGraphEditor* openObjectGraph(const std::shared_ptr<ProducerDocument>& owner,ObjectGraphEditor::Location location){
        for(int i=0;i<workspace.getNumDocuments();++i) {
            auto* component = workspace.getDocument(i);
            if(auto* view=dynamic_cast<ObjectGraphEditor*>(component);view&&view->document==owner&&view->location==location){
                workspace.setActiveDocument(component);activeChanged();return view;
            }
        }
        auto* view=new ObjectGraphEditor(owner,location);
        view->changed=[this]{refresh();};
        view->failure=[this](const auto& message){error(message);};
        view->projectDocuments=[this]{return documents;};
        view->playAlias=[this,owner](const std::string& name){startAliasAudition(owner,name);};
        view->locateObject=[this,owner](auto index){locateContainerObject(owner,index);};
        if(owner->kind()==dm::Kind::container)view->exportContainer=[this,owner]{exportRuntimeContainer(owner);};
        if(location==ObjectGraphEditor::Location::standalone){
            view->containerFilesApplied=[this,owner](auto index){revealContainerMembership(owner,index);};
            view->assignToPrimary=[this,owner]{
                if(!primaryDocument){error("Choose a Primary Segment first.");return;}
                try{
                    auto copy=owner->root();
                    if(!owner->path().empty())ProducerDocument::rewriteReferenceFiles(copy,[&](const auto&,const auto& stored){
                        if(!primaryDocument->path().empty())return project::rebaseRelativeReference(
                            owner->path().parent_path(),primaryDocument->path().parent_path(),stored);
                        const auto resolved=project::resolveReference(owner->path(),stored);
                        return resolved.path?resolved.path->generic_string():stored;
                    });
                    primaryDocument->apply("Assign Container",[&](auto& root){dm::setEmbeddedContainer(root,copy);});
                    refresh();
                }catch(const std::exception& e){error(e.what());}
            };
        }
        view->refreshDocument();
        workspace.addDocument(view,editorWindowColour,true);
        workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        return view;
    }
    ToolGraphEditor* openToolGraph(const std::shared_ptr<ProducerDocument>& owner,ToolGraphEditor::Location location){
        for(int i=0;i<workspace.getNumDocuments();++i)
            if(auto* view=dynamic_cast<ToolGraphEditor*>(workspace.getDocument(i));view&&view->document==owner&&view->location==location){
                workspace.setActiveDocument(view);activeChanged();return view;
            }
        auto* view=new ToolGraphEditor(owner,location);
        view->pchannelName=[this](auto channel){return projectChannelName(channel);};
        view->changed=[this]{refresh();};
        view->failure=[this](const auto& message){error(message);};
        if(location==ToolGraphEditor::Location::standalone){
            view->assignToPrimary=[this,owner]{
                if(!primaryDocument){error("Choose a Primary Segment first.");return;}
                try{
                    primaryDocument->apply("Assign ToolGraph",[&](auto& root){dm::setEmbeddedToolGraph(root,owner->root());});
                    refresh();
                }catch(const std::exception& e){error(e.what());}
            };
            view->assignToAudioPath=[this,owner]{showGraphAudioPathAssignment(owner);};
        }
        view->refreshDocument();
        workspace.addDocument(view,editorWindowColour,true);
        workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        const auto key=toolGraphViewKey(*view);
        if(key.isNotEmpty())if(const auto xml=viewSettings->getXmlValue(key);xml&&xml->hasTagName("ToolGraph")){
            const auto groups=xml->getIntAttribute("groups"),palette=xml->getIntAttribute("palette");
            if(groups>0&&palette>0)view->setPaneWidths({groups,palette});
        }
        return view;
    }
    void newToolGraph(const std::shared_ptr<ProducerDocument>& owner,ToolGraphEditor::Location location){
        try{
            const auto created=owner->apply("New ToolGraph",[&](auto& root){
                auto* target=location==ToolGraphEditor::Location::segmentAudioPath?root.find("RIFF","DMAP"):&root;
                if(!target)throw std::runtime_error("The embedded AudioPath has been removed");
                if(!dm::embeddedToolGraph(*target))dm::setEmbeddedToolGraph(*target,dm::newToolGraph("ToolGraph"));
            });
            if(created){
                refresh();
                if(const auto node=treeDocuments.find(owner.get());node!=treeDocuments.end())
                    node->second->setOpen(true);
            }
            auto* view=openToolGraph(owner,location);
            if(created)view->promptInitialGroup();
        }catch(const std::exception& e){error(e.what());}
    }
    auto projectMenuAction(auto action) {
        return [safe=Reference(this),session=std::weak_ptr(projectSession),action]{
            if(safe&&session.lock()==safe->projectSession)action(*safe);
        };
    }
    auto documentMenuAction(const std::shared_ptr<ProducerDocument>& document,auto action,
            std::optional<std::uint64_t> revision={}) {
        return projectMenuAction([document,action,revision](Main& main){
            if(std::ranges::find(main.documents,document)!=main.documents.end()&&
                (!revision||document->revision()==*revision))action(main);
        });
    }
    void locateContainerObject(const std::shared_ptr<ProducerDocument>& owner,std::size_t index){
        try{
            const auto catalog=desktop::snapshotCatalog(documents);
            project::ContainerResolver resolver(catalog);
            const auto& found=resolver.entry(owner->snapshot(),index);
            const auto identity=dm::objectIdentity(found.root());
            const std::shared_ptr<ProducerDocument>* match=nullptr;
            for(const auto& document:documents){
                if(document->kind()!=found.kind())continue;
                const bool same=found.isEmbedded()?identity&&dm::objectIdentity(document->root())==identity:
                    &document->root()==&found.root()||
                    (!document->path().empty()&&sameOutputPath(document->path(),found.path()));
                if(!same)continue;
                if(match)throw std::runtime_error("More than one Project file matches this Container object");
                match=&document;
            }
            if(!match)throw std::runtime_error("The Container object has no source file in this Project Tree");
            setViewVisible(treeToggle,true);
            selectTreeDocument(*match,juce::sendNotificationSync);
        }catch(const std::exception& e){error(e.what());}
    }
    void confirmRemoveContainerReference(const std::shared_ptr<ProducerDocument>& owner,std::size_t index,
                                         std::uint64_t revision,const juce::String& name) {
        if(owner->revision()!=revision||std::ranges::find(documents,owner)==documents.end())return;
        confirmTreeAction("Delete Reference","Delete the reference to '"+name+"' from '"+owner->name()+"'?","Delete",
            [owner,index,revision](Main& main){
                if(owner->revision()!=revision||std::ranges::find(main.documents,owner)==main.documents.end())return;
                const bool standalone=owner->kind()==dm::Kind::container;
                const auto* container=standalone?&owner->root():dm::embeddedContainer(owner->root());
                if(!container)return;
                const auto view=dm::inspectContainer(*container);
                const auto reference=view.objects.at(index).referenceAtRuntime;
                std::optional<std::size_t> sibling;
                if(standalone)for(std::size_t i=0;i<view.objects.size();++i){
                    if(i==index||view.objects[i].referenceAtRuntime!=reference)continue;
                    if(i<index)sibling=i;
                    else{
                        if(!sibling)sibling=i-1;
                        break;
                    }
                }
                if(!owner->apply("Delete Container Reference",[index,standalone](auto& root){
                    auto* target=standalone?&root:root.find("RIFF","DMCN");
                    if(target)dm::removeContainedObject(*target,index);
                }))return;
                main.refresh();
                if(sibling)main.revealContainerMembership(owner,*sibling,false);
                else main.selectTreeDocument(owner,juce::sendNotificationSync);
            });
    }
    void exportRuntimeContainer(const std::shared_ptr<ProducerDocument>& owner){
        exportRuntimeDocument(owner);
    }
    bool canExportRuntime(const std::shared_ptr<ProducerDocument>& owner) const {
        return owner&&(owner->kind()==dm::Kind::segment||owner->kind()==dm::Kind::container||
            owner->kind()==dm::Kind::toolGraph||(owner->kind()==dm::Kind::script&&rootEditor(owner)));
    }
    void writeRuntimeExport(const std::shared_ptr<ProducerDocument>& owner,const std::filesystem::path& output,
                            bool changeDefault=false) {
        try{
            protectCaptureSource(output,projectSession->project().path());
            const auto catalog=desktop::snapshotCatalog(documents);
            for(const auto& source:catalog)protectCaptureSource(output,source.path());
            const auto snapshot=owner->snapshot();
            const auto kind=snapshot.kind();
            const auto content=kind==dm::Kind::script?project::runtimeScript(snapshot,catalog,output):
                kind==dm::Kind::segment?project::runtimeSegment(snapshot,catalog,output):
                kind==dm::Kind::toolGraph?dm::runtimeToolGraph(snapshot.root()):
                project::runtimeContainer(snapshot,catalog,output);
            producer::formats::writeFileAtomic(output,content.encode());
            if(changeDefault&&projectSession->setRuntimeDestination(*owner,output))refresh(false);
        }catch(const std::exception& e){error(e.what());}
    }
    void confirmRuntimeDestination(const std::shared_ptr<ProducerDocument>& owner,
                                   const juce::File& initial,const juce::File& selected) {
        enum class Choice { cancel=0, change, keep };
        const auto message="Would you like to change the runtime default destination of '"+documentFileName(*owner)+
            "'?\n\nFrom: "+initial.getFullPathName()+"\n\nTo: "+selected.getFullPathName();
        confirmationPending=true;
        const auto cancel=static_cast<int>(Choice::cancel);
        showConfirmation({"Confirm Runtime Default Destination",message.toStdString(),desktop::MessageBoxIcon::none,
            {{"Yes",static_cast<int>(Choice::change)},{"No",static_cast<int>(Choice::keep)},{"Cancel",cancel}},0,cancel},
            [safe=Reference(this),session=projectSession,owner,selected](int result){
                if(!safe)return;
                safe->confirmationPending=false;
                const auto choice=static_cast<Choice>(result);
                if(safe->projectSession!=session||(choice!=Choice::change&&choice!=Choice::keep))return;
                safe->writeRuntimeExport(owner,selected.getFullPathName().toStdString(),choice==Choice::change);
            });
    }
    juce::File runtimeDestination(const ProducerDocument& owner,const std::optional<std::string>& runtimeName) const {
        const auto kind=owner.kind();
        const auto extension=juce::String(dm::runtimeExtension(kind));
        auto directory=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
        if(!owner.path().empty())directory=juce::File(owner.path().parent_path().string());
        juce::String name=owner.name();
        const bool useProjectRuntimeDirectory=kind==dm::Kind::container||kind==dm::Kind::toolGraph;
        if(kind==dm::Kind::script||useProjectRuntimeDirectory){
            if(!owner.path().empty())name=juce::File(owner.path().string()).getFileNameWithoutExtension();
            const auto& project=projectSession->project();
            if(!project.path().empty()){
                auto stored=dm::inspectProject(project.root()).runtimeDirectory;
                std::replace(stored.begin(),stored.end(),'\\','/');
                if(stored.empty())stored="../RuntimeFiles";
                if((stored.size()<2||stored[1]!=':')&&!stored.starts_with("//")){
                    const auto folder=juce::File(project.path().string()).getSiblingFile(stored);
                    if(useProjectRuntimeDirectory||folder.isDirectory())directory=folder;
                }
            }
        }
        if(runtimeName&&!runtimeName->empty()){
            auto native=*runtimeName;
            std::replace(native.begin(),native.end(),'\\','/');
            if((native.size()<2||native[1]!=':')&&!native.starts_with("//")){
                const auto candidate=directory.getChildFile(native);
                if(candidate.hasFileExtension(extension)&&(useProjectRuntimeDirectory||candidate.getParentDirectory().isDirectory()))
                    return candidate;
            }
        }
        return directory.getChildFile(name+extension);
    }
    void exportRuntimeDocument(const std::shared_ptr<ProducerDocument>& owner){
        if(confirmationPending||!canExportRuntime(owner))return;
        const auto kind=owner->kind();
        if(kind==dm::Kind::script&&!flushScripts())return;
        const auto extension=juce::String(dm::runtimeExtension(kind));
        const auto runtimeName=projectSession->runtimeName(*owner);
        const auto initial=runtimeDestination(*owner,runtimeName);
        chooseSaveFile("Runtime Save As",initial,"*"+extension,true,
            [safe=Reference(this),session=projectSession,owner,extension,
             initial,confirmDefault=runtimeName.has_value()](const juce::File& file){
                if(!safe||safe->projectSession!=session||file==juce::File{})return;
                try{
                    if(!file.hasFileExtension(extension))throw std::runtime_error("Choose a "+extension.toStdString()+" file for Runtime export");
                    const std::filesystem::path output=file.getFullPathName().toStdString();
                    if(confirmDefault&&!sameOutputPath(output,initial.getFullPathName().toStdString()))
                        safe->confirmRuntimeDestination(owner,initial,file);
                    else safe->writeRuntimeExport(owner,output);
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void addContainerTreeItems(ProjectItem& parent,const std::shared_ptr<ProducerDocument>& owner,
            ObjectGraphEditor::Location location){
        const Reference safe(this);
        const auto open=[safe,owner,location]{
            if(!safe||std::ranges::find(safe->documents,owner)==safe->documents.end())return static_cast<ObjectGraphEditor*>(nullptr);
            return safe->openObjectGraph(owner,location);
        };
        const auto inspect=[owner]()->const producer::formats::Chunk*{
            return owner->kind()==dm::Kind::container?&owner->root():dm::embeddedContainer(owner->root());
        };
        const auto addFiles=[open]{if(auto* editor=open())editor->addObject();};
        const bool standalone=location==ObjectGraphEditor::Location::standalone;
        const auto properties=documentMenuAction(owner,[owner,standalone](Main& main){
            main.setPropertyDocument(owner,true);
            main.embeddedContainerProperties=!standalone;
            main.setViewVisible(showPropertySheet,true);
            main.refreshProperties();
        });
        parent.showProperties=properties;
        parent.populateMenu=[addFiles,safe,owner,rename=parent.rename](auto& menu){
            menu.addItem(TRANS("Add/Remove Files..."),addFiles);
            if(owner->kind()==dm::Kind::container)menu.addItem(TRANS("Export Runtime..."),[safe,owner]{
                if(safe)safe->exportRuntimeContainer(owner);
            });
            if(rename){
                menu.addSeparator();
                menu.addItem(TRANS("Rename..."),rename);
            }
            menu.addSeparator();
        };
        std::array<ProjectItem*,2> folders{};
        for(const bool reference:{false,true}){
            const auto* key=reference?"Reference Runtime":"Embed Runtime";
            const auto folderName=japaneseUI?ui(reference?"External References":"Embedded Files"):
                juce::String(key);
            auto* folder=new ProjectItem(folderName,{},{},key);
            folder->setGlyph(ProjectItem::Glyph::objectFolder);
            parent.addSubItem(folder);
            folders[reference]=folder;
            folder->unavailable=reference&&location==ObjectGraphEditor::Location::segmentContainer;
            if(folder->unavailable)continue;
            folder->populateMenu=[addFiles](auto& menu){
                menu.addItem(TRANS("Add/Remove Files..."),addFiles);
                menu.addSeparator();
                menu.addItem(TRANS("Paste"),false,false,{});
                menu.addSeparator();
            };
            folder->showProperties=properties;
            folder->acceptDocument=[owner,inspect,reference](const auto& source){
                if(owner.get()==&source||source.kind()==dm::Kind::project||source.kind()==dm::Kind::unknown)return false;
                try{
                    const auto* content=inspect();
                    return content&&!project::containsContainerDocument(*content,source,reference,owner->kind()==dm::Kind::script);
                }catch(const std::exception&){return false;}
            };
            folder->dropDocument=[safe,owner,reference,standalone](const auto& source){
                if(!safe||std::ranges::find(safe->documents,owner)==safe->documents.end()||
                    std::ranges::find(safe->documents,source)==safe->documents.end())return;
                try{
                    std::size_t added=0;
                    if(!owner->apply("Add Container File",[&](auto& root){
                        auto* target=owner->kind()==dm::Kind::container?&root:root.find("RIFF","DMCN");
                        if(!target)throw std::runtime_error("The embedded Container has been removed");
                        added=project::addContainerDesignLink(*target,*owner,*source,reference);
                    }))return;
                    safe->refresh();
                    if(standalone)safe->revealContainerMembership(owner,added,false);
                }catch(const std::exception& e){safe->error(e.what());}
            };
            if(!standalone)continue;
            folder->acceptContainerMember=[owner,reference](const ContainerMemberDrag& member){
                if(member.owner.lock()!=owner||member.revision!=owner->revision())return false;
                const auto view=dm::inspectContainer(owner->root());
                return member.index<view.objects.size()&&view.objects[member.index].referenceAtRuntime!=reference;
            };
            folder->dropContainerMember=[safe,owner,reference,accept=folder->acceptContainerMember](const ContainerMemberDrag& member){
                if(!safe||std::ranges::find(safe->documents,owner)==safe->documents.end())return;
                try{
                    if(!accept(member))return;
                    std::size_t moved=member.index;
                    if(!owner->apply("Move Container File",[&](auto& root){
                        moved=dm::moveContainedObject(root,member.index,reference);
                    }))return;
                    safe->refresh();
                    safe->revealContainerMembership(owner,moved,false);
                }catch(const std::exception& e){safe->error(e.what());}
            };
        }
        try{
            const auto data=dm::inspectContainer(*inspect());
            for(std::size_t i=0;i<data.objects.size();++i){
                const auto& object=data.objects[i];
                auto name=object.payload?dm::documentName(*object.payload):object.reference->name;
                if(name.empty()&&object.reference)name=object.reference->filename;
                if(name.empty())name=dm::kindName(object.type);
                if(!object.alias.empty()&&object.alias!=name)name=object.alias+" — "+name;
                const auto edit=[open,i](bool properties){if(auto* editor=open())editor->selectContainerObject(i,properties);};
                const auto select=[safe,owner,i,alias=object.alias]{
                    if(!safe||safe->updating)return;
                    safe->setPropertyDocument(owner,true);
                    safe->propertyContainerMember=std::pair{i,alias};
                    safe->refreshProperties();
                    safe->commands.commandStatusChanged();
                };
                auto* item=new ProjectItem(juce::String(name),[edit]{edit(false);},
                    standalone?std::function<void()>(select):std::function<void()>{},"entry-"+juce::String(i));
                item->setGlyph(ProjectItem::glyphFor(object.type));
                item->linkedObject=object.reference.has_value();
                folders[object.referenceAtRuntime]->addSubItem(item);
                const auto revision=owner->revision();
                if(standalone){
                    item->producerPopupWidth=168;
                    item->dragDescription=juce::var(new ContainerMemberDrag(owner,i));
                }
                item->deleteReference=[safe,owner,i,revision,name=juce::String(name)]{
                    if(safe)safe->confirmRemoveContainerReference(owner,i,revision,name);
                };
                item->showProperties=[edit,standalone,select,safe]{
                    if(standalone&&safe){select();safe->setViewVisible(showPropertySheet,true);}
                    else edit(true);
                };
                item->populateMenu=[safe,owner,open,i,revision,remove=item->deleteReference](auto& menu){
                    menu.addItem(TRANS("Locate in Tree"),[safe,owner,i,revision]{
                        if(safe&&owner->revision()==revision)safe->locateContainerObject(owner,i);
                    });
                    menu.addSeparator();
                    if(remove)menu.addItem(TRANS("Delete"),remove);
                    if(owner->kind()==dm::Kind::script)menu.addItem(TRANS("Change Content Identifier..."),[open,i,revision,owner]{
                        if(owner->revision()!=revision)return;
                        if(auto* editor=open()){
                            editor->selectContainerObject(i);
                            editor->changeContentIdentifier();
                        }
                    });
                    menu.addSeparator();
                };
            }
        }catch(const std::exception&){
            // Leave the editor accessible so it can display the format diagnostic.
        }
    }
    void revealContainerMembership(const std::shared_ptr<ProducerDocument>& owner,std::size_t index,bool openCache=true) {
        const auto found=treeDocuments.find(owner.get());
        if(found==treeDocuments.end())return;
        const auto objects=dm::inspectContainer(owner->root());
        const auto& object=objects.objects.at(index);
        selectTreeDocument(owner);
        auto* document=found->second;
        document->setOpen(true);
        for(int i=0;i<document->getNumSubItems();++i)document->getSubItem(i)->setOpen(true);
        auto* folder=document->getSubItem(object.referenceAtRuntime?1:0);
        const auto key="entry-"+juce::String(index);
        for(int i=0;i<folder->getNumSubItems();++i){
            auto* entry=folder->getSubItem(i);
            if(entry->getUniqueName()!=key)continue;
            tree.selectItem(*entry);
            tree.scrollToKeepItemVisible(entry);
            break;
        }
        setPropertyDocument(owner,true);
        propertyContainerMember=std::pair{index,object.alias};
        if(openCache&&viewVisible(showPropertySheet)){
            const juce::ScopedValueSetter showCache(openContainerReferenceCache,true);
            setViewVisible(showPropertySheet,true);
        }else{
            refreshProperties();
            if(!openCache&&tree.presentationVisible())tree.focusTree();
            commands.commandStatusChanged();
        }
    }
    void showGraphAudioPathAssignment(const std::shared_ptr<ProducerDocument>& graph){
        std::vector<std::shared_ptr<ProducerDocument>> paths;
        juce::StringArray names;
        for(const auto& document:documents)if(document->kind()==dm::Kind::audioPath){
            paths.push_back(document);names.add(document->name());
        }
        const auto primary=primaryDocument;
        if(primary&&dm::embeddedAudioPath(primary->root()))names.add(primary->name()+" / AudioPath");
        if(names.isEmpty()){error("Create an AudioPath or assign one to the Primary Segment.");return;}
        showProjectChoice({"Assign ToolGraph to AudioPath", "Select the AudioPath that will own the embedded copy.",
                "AudioPath", "Assign", 62, "ToolGraph assignment display unavailable",
                "PRODUCER_TOOLGRAPH_AUDIOPATH_ASSIGNMENT_SURFACE_FAILURE", false, 379}, names,
            [safe=Reference(this),graph,paths=std::move(paths),primary](int id){
                if(!safe)return;
                try{
                    const auto index=static_cast<std::size_t>(id-1);
                    if(index<paths.size())
                        paths[index]->apply("Assign ToolGraph",[&](auto& root){dm::setEmbeddedToolGraph(root,graph->root());});
                    else if(primary&&index==paths.size()){
                        primary->apply("Assign AudioPath ToolGraph",[&](auto& root){
                            auto* path=root.find("RIFF","DMAP");
                            if(!path)throw std::runtime_error("The Primary Segment has no embedded AudioPath.");
                            dm::setEmbeddedToolGraph(*path,graph->root());
                        });
                    }else return;
                    safe->refresh();
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void openAudioPath(const std::shared_ptr<ProducerDocument>& owner,bool embedded){
        for(int i=0;i<workspace.getNumDocuments();++i)
            if(auto* view=dynamic_cast<AudioPathEditor*>(workspace.getDocument(i));view&&view->document==owner&&view->isRootEditor()!=embedded){
                workspace.setActiveDocument(view);activeChanged();return;
            }
        auto* view=new AudioPathEditor(owner,embedded);
        view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
        if(!embedded)view->assignToPrimary=[this,owner]{
            if(!primaryDocument){error("Choose a Primary Segment first.");return;}
            try{
                primaryDocument->apply("Assign AudioPath",[&](auto& root){dm::setEmbeddedAudioPath(root,&owner->root());});
                refresh();
            }catch(const std::exception& e){error(e.what());}
        };
        view->refreshDocument();
        workspace.addDocument(view,editorWindowColour,true);
        workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
    }
    void showAudioPathAssignment(const std::shared_ptr<ProducerDocument>& segment){
        if(!segment)return;
        try{
            const auto* current=dm::embeddedAudioPath(segment->root());
            juce::StringArray names{"Use Transport Default"};
            std::vector<std::shared_ptr<ProducerDocument>> choices;
            int selected=1;
            for(const auto& document:documents)if(document->kind()==dm::Kind::audioPath){
                choices.push_back(document);names.add(document->name());
                const auto* guid=document->root().find("guid");const auto* old=current?current->find("guid"):nullptr;
                if(guid&&old&&guid->data==old->data)selected=names.size();
            }
            showProjectChoice({"Assign AudioPath", "Copy a Project AudioPath into this Segment, or use the Transport default.",
                    "AudioPath", "Apply", 57, "AudioPath assignment display unavailable",
                    "PRODUCER_SEGMENT_AUDIOPATH_ASSIGNMENT_SURFACE_FAILURE", false, 494}, names,
                [safe=Reference(this),segment,choices=std::move(choices)](int id){
                    if(!safe)return;
                    try{
                        const auto* path=id>1?&choices.at(static_cast<std::size_t>(id-2))->root():nullptr;
                        segment->apply("Assign AudioPath",[&](auto& root){dm::setEmbeddedAudioPath(root,path);});
                        safe->refresh();
                    }catch(const std::exception& e){safe->error(e.what());}
                }, selected);
        }catch(const std::exception& e){error(e.what());}
    }
    void closeStyleChildren(const std::shared_ptr<ProducerDocument>& owner,bool includePatterns=true){
        if(includePatterns){
            if(primaryStyle&&primaryStyle->owner==owner)primaryStyle.reset();
            if(playingStyle&&playingStyle->owner==owner)stopMusic();
            for(auto& target:secondaryTargets)if(target&&target->document==owner&&target->motif)target.reset();
            for(std::size_t i=0;i<secondarySlots.size();++i)if(secondarySlots[i].document==owner&&secondarySlots[i].stylePattern)
                audio.stopSecondary(i);
            std::erase_if(styleVariations,[&](const auto& item){return item.first.first==owner.get();});
        }
        for(int i=workspace.getNumDocuments();i-->0;)if(auto* child=dynamic_cast<DocumentEditor*>(workspace.getDocument(i));
            child&&child->document==owner&&!child->isRootEditor()&&(includePatterns||dynamic_cast<BandEditor*>(child)))
            workspace.closeDocumentAsync(workspace.getDocument(i),false,[](bool){});
        setPropertyDocument(owner);
    }
    const ProjectItem* selectedMotifTreeItem() const {
        if(!treeHasEditFocus())return nullptr;
        const auto* item=selectedProjectTreeItem();
        return item&&item->motifOwner?item:nullptr;
    }
    bool canEditTreeMotif(int command,std::optional<std::size_t> index) const {
        if(command==editPaste)return std::holds_alternative<CopiedMotif>(clipboard);
        return index&&(command==editCut||command==editCopy||command==editDelete);
    }
    void focusTreeMotif(const std::shared_ptr<ProducerDocument>& owner,std::size_t index){
        selectStylePatternTree(owner,index);
        if(auto* view=dynamic_cast<StyleEditor*>(rootEditor(owner)))view->selectPattern(index);
        setStylePatternProperties(owner,index);
        refreshProperties();
        tree.focusTree();
        commands.commandStatusChanged();
    }
    void editTreeMotif(int command,std::shared_ptr<ProducerDocument> owner,std::optional<std::size_t> index){
        if(!canEditTreeMotif(command,index))return;
        if(command==editPaste){
            const auto& copied=std::get<CopiedMotif>(clipboard).style;
            const auto base=juce::String(dm::documentName(dm::stylePatternAt(copied,0)));
            const auto view=dm::inspectStyle(owner->root());
            juce::StringArray names;
            for(const auto& pattern:view.patterns)names.add(juce::String(pattern.name));
            auto name=base;
            for(int suffix=1;names.contains(name,true);++suffix){
                const auto ending=suffix==1?juce::String(" Copy"):" Copy "+juce::String(suffix);
                auto prefix=base;
                while(producer::formats::utf16le((prefix+ending).toStdString()).size()>512)
                    prefix=prefix.dropLastCharacters(1);
                name=prefix+ending;
            }
            std::size_t pasted=0;
            if(owner->apply("Paste Motif",[&](auto& root){pasted=dm::pasteStyleMotif(root,copied,name.toStdString());})){
                refresh();
                focusTreeMotif(owner,pasted);
            }
            return;
        }
        std::optional<CopiedMotif> copied;
        if(command==editCopy||command==editCut)copied=CopiedMotif{dm::copyStyleMotif(owner->root(),*index)};
        if(command!=editCopy){
            if(!owner->apply(command==editCut?"Cut Motif":"Delete Motif",
                             [&](auto& root){dm::deleteStylePattern(root,*index);}))return;
            closeStyleChildren(owner);
            refresh();
            if(const auto item=treeDocuments.find(owner.get());item!=treeDocuments.end()){
                auto* folder=item->second->getSubItem(1);
                folder->setSelected(true,true);
                tree.scrollToKeepItemVisible(folder);
            }
            tree.focusTree();
        }
        if(copied){
            cancelProjectFilePaste();
            treeClipboard.reset();
            clipboard=std::move(*copied);
        }
        commands.commandStatusChanged();
    }
    void renameTreeMotif(const std::shared_ptr<ProducerDocument>& owner,std::size_t index){
        const auto pattern=dm::inspectStyle(owner->root()).patterns.at(index);
        const auto revision=owner->revision();
        showTextEntry(renameMotifName, juce::String(pattern.name),
            [safe=Reference(this), owner, revision, index, settings=pattern.settings]
            (std::optional<juce::String> entered){
                if(!safe||owner->revision()!=revision||std::ranges::find(safe->documents,owner)==safe->documents.end())return;
                try{
                    if(entered&&owner->apply("Rename Motif",[&](auto& root){
                        dm::changeStylePattern(root,index,entered->trim().toStdString(),settings);
                    }))safe->refresh();
                    safe->focusTreeMotif(owner,index);
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void populateMotifMenu(desktop::MenuModel& menu,const std::shared_ptr<ProducerDocument>& owner,std::size_t index,bool hasBand){
        const auto safe=Reference(this);
        const auto revision=owner->revision();
        const auto current=[safe,owner,revision]{
            return safe&&owner->revision()==revision&&std::ranges::find(safe->documents,owner)!=safe->documents.end();
        };
        if(!hasBand){
            menu.addItem(TRANS("New Band"),[safe,owner,index,current]{
                if(!current())return;
                try{
                    const auto address=dm::BandAddress::motifBand(index);
                    if(owner->apply("New Motif Band",[&](auto& root){
                        dm::setStyleMotifBand(root,index,dm::newBand("Band1",true));
                    }))safe->refresh();
                    safe->openBand(owner,address);
                }catch(const std::exception& e){safe->error(e.what());}
            });
            menu.addSeparator();
        }
        const auto addEdit=[&](const char* title,int command){
            menu.addItem(title,canEditTreeMotif(command,index),false,[safe,owner,index,current,command]{
                if(!current())return;
                try{safe->editTreeMotif(command,owner,index);}
                catch(const std::exception& e){safe->error(e.what());}
            });
        };
        addEdit("Cut",editCut);
        addEdit("Copy",editCopy);
        addEdit("Paste",editPaste);
        menu.addSeparator();
        addEdit("Delete",editDelete);
        menu.addItem(TRANS("Rename..."),[safe,owner,index,current]{
            if(!current())return;
            try{safe->renameTreeMotif(owner,index);}
            catch(const std::exception& e){safe->error(e.what());}
        });
        menu.addSeparator();
    }
    juce::String styleDisplayName(const ProducerDocument& target) const {
        const auto storedName=[](const ProducerDocument& document){
            const auto* info=document.root().find("LIST","UNFO");
            return info&&info->find("UNAM")?juce::String(dm::documentName(document.root())):juce::String{};
        };
        if(const auto name=storedName(target);name.isNotEmpty())return name;
        juce::StringArray named;
        for(const auto& document:documents)if(document->kind()==dm::Kind::style)
            if(const auto name=storedName(*document);name.isNotEmpty())named.add(name);
        unsigned number=1;
        for(const auto& document:documents)if(document->kind()==dm::Kind::style&&storedName(*document).isEmpty()){
            juce::String name;
            do name="Style"+juce::String(number++);
            while(named.contains(name,true));
            if(document.get()==&target)return name;
        }
        return juce::String(target.name());
    }
    void openStyle(const std::shared_ptr<ProducerDocument>& owner){
        auto* view=new StyleEditor(owner,[this,owner]{return styleDisplayName(*owner);});
        view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
        view->nativeInputFocusChanged=[this]{commands.commandStatusChanged();};
        view->openPattern=[this,owner](std::size_t pattern){openPattern(owner,pattern);};
        view->locatePattern=[this,owner](std::size_t pattern){
            selectStylePatternTree(owner,pattern);
            setStylePatternProperties(owner,pattern);refreshProperties();commands.commandStatusChanged();
        };
        view->openBand=[this,owner,view](dm::BandAddress address){openBand(owner,address,view);};
        view->ownershipChanged=[this,owner]{closeStyleChildren(owner);};
        if(const auto found=treeDocuments.find(owner.get());found!=treeDocuments.end()){
            found->second->setOpen(true);
            tree.scrollToKeepItemVisible(found->second->getSubItem(2));
        }
        workspace.addDocument(view,editorWindowColour,true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
    }
    PatternEditor* openPattern(const std::shared_ptr<ProducerDocument>& owner,std::size_t index,std::optional<std::size_t> track={},
                               bool choicesWindow=false){
        if(!track){
            if(auto* designer=dynamic_cast<StyleEditor*>(rootEditor(owner)))designer->selectPattern(index);
            selectStylePatternTree(owner,index);
        }
        for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<PatternEditor*>(workspace.getDocument(i));
            view&&view->document==owner&&view->pattern==index&&view->embeddedTrack==track&&view->isVariationChoices()==choicesWindow){
            workspace.setActiveDocument(view);activeChanged();return view;
        }
        auto* view=new PatternEditor(owner,index,track,choicesWindow,[this](auto channel){return projectChannelName(channel);});
        view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
        view->nativeInputFocusChanged=[this]{commands.commandStatusChanged();};
        view->selectionChanged=[this,view,owner,index]{
            if(!updating&&!view->embeddedTrack&&workspace.getActiveDocument()==view){
                if(view->hasPatternKeyboardFocus()&&view->selectedPatternNote())setStylePatternProperties(owner,index);
                if(viewVisible(showPropertySheet))refreshProperties();
            }
            commands.commandStatusChanged();
        };
        if(track){
            if(choicesWindow)view->variationClipboard=[this]() -> EditorClipboard& {return clipboard;};
            view->audition=[this,owner](const auto&,unsigned){setPrimary(owner);playMusic(true,true);};
            view->stopAudition=[this,owner]{if(transportDocument()==owner)stopMusic();};
            view->setAuditionActive(audio.playing()&&transportDocument()==owner);
        }else{
            view->requestNoteProperties=[this,owner,index]{
                setStylePatternProperties(owner,index);
                setViewVisible(showPropertySheet,true);
            };
            view->requestMotifProperties=[this,owner,index]{
                setStylePatternProperties(owner,index);setViewVisible(showPropertySheet,true);
            };
            view->openBand=[this,owner,view](dm::BandAddress address){openBand(owner,address,view);};
            view->chooseMotifBand=[this,owner,index]{showMotifBand(owner,index);};
            view->selectPatternTransport=[this,owner,index,view]{
                if(workspace.getActiveDocument()==view)selectPrimaryStyle(owner,index);
            };
            view->audition=[this,owner,index](const auto& options,unsigned boundary){startStyleAudition(owner,index,options,boundary);};
            view->stopAudition=[this,owner,index]{
                if(playingStyle&&playingStyle->owner==owner&&playingStyle->pattern==index)stopMusic();
                else if(const auto slot=slotFor(owner,index))audio.stopSecondary(*slot);
            };
            view->setAuditionActive(slotFor(owner,index).has_value());
        }
        workspace.addDocument(view,editorWindowColour,true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        return view;
    }
    void showAddParameter(const std::shared_ptr<ProducerDocument>& owner,Timeline* view,std::size_t track){
        try{
            if(addParameterDialog&&addParameterDialog->active())return;
            using Stage=ParameterDialogStage;
            std::array stages{Stage{"from toolgraph in this segment",dm::paramSegmentTool,{},{}},
                Stage{"from the Segment's audiopath",dm::paramAudioPathTool,{},{}},
                Stage{"from the Performance's active audiopath",dm::paramAudioPathTool,{},{}}};
            const auto loadTools=[](Stage& stage,const producer::formats::Chunk& root){
                if(const auto* graph=dm::embeddedToolGraph(root)){
                    const auto tools=dm::inspectToolGraph(*graph);
                    for(std::size_t i=0;i<tools.size();++i){
                        const auto& tool=tools[i];
                        if(tool.classId!=dm::velocityToolClass||!tool.enabled)continue;
                        try{(void)dm::velocityToolGain(tool);}
                        catch(const std::runtime_error&){continue;}
                        juce::StringArray numbers;
                        for(const auto channel:tool.channels)numbers.add(juce::String(static_cast<juce::int64>(channel)+1));
                        const auto name=tool.name.empty()?juce::String("Velocity Tool"):juce::String(tool.name);
                        stage.tools.push_back({name+" ("+juce::String(i+1)+")",
                            numbers.isEmpty()?juce::String("All"):numbers.joinIntoString(", "),{"Velocity Gain"},i,
                            tool.channels.size()==1?tool.channels.front():dm::paramAllChannels,true,{}});
                    }
                }
            };
            const auto loadEffects=[](Stage& stage,const producer::formats::Chunk& root,bool segmentPath){
                const auto path=dm::inspectAudioPath(root);
                if(!segmentPath){
                    if(const auto target=dm::standardWavesReverbTarget(path)){
                        stage.effects.push_back({"WavesReverb",{},{"InGain"},0,0,true,target});
                        return;
                    }
                }
                for(std::size_t i=0;i<path.buffers.size();++i){
                    const auto& buffer=path.buffers[i];
                    juce::StringArray routes;
                    std::optional<dm::ParamTarget> echoTarget;
                    for(const auto& port:path.ports)for(const auto& route:port.routes){
                        const auto found=std::ranges::find(route.buffers,i);
                        if(found==route.buffers.end())continue;
                        const auto first=juce::String(static_cast<juce::int64>(route.base)+1);
                        routes.add(route.count>1?first+"-"+juce::String(static_cast<juce::int64>(route.base)+route.count):first);
                        if(segmentPath&&!echoTarget){
                            echoTarget.emplace();
                            echoTarget->stage=dm::paramBufferDmo;
                            echoTarget->channel=route.base;
                            echoTarget->buffer=static_cast<std::uint32_t>(found-route.buffers.begin());
                            echoTarget->objectClass=dm::echoEffectClass;
                        }
                    }
                    const auto bufferName=buffer.name.empty()?"Buffer "+juce::String(i+1):juce::String(buffer.name);
                    std::uint32_t echoIndex=0;
                    for(const auto& effect:buffer.effects){
                        const bool reverb=effect.classId==dm::wavesReverbClass;
                        const bool echo=effect.classId==dm::echoEffectClass;
                        if(!echo&&!reverb)continue;
                        const auto type=echo?juce::String("Echo"):juce::String("Waves Reverb");
                        auto target=echo?echoTarget:std::nullopt;
                        if(target)target->index=echoIndex++;
                        stage.effects.push_back({effect.name.empty()?type+" / "+bufferName:juce::String(effect.name),
                            routes.isEmpty()&&buffer.mixIn()?juce::String("Mix-in"):routes.joinIntoString(", "),
                            echo?juce::StringArray{"WetDryMix","Feedback"}:juce::StringArray{"InGain"},
                            0,0,target.has_value(),std::move(target)});
                    }
                }
            };
            loadTools(stages[0],owner->root());
            const auto* ownPath=dm::enabledEmbeddedAudioPath(owner->root());
            const auto externalPath=transportAudioPathDocument.lock();
            if(ownPath){
                loadTools(stages[1],*ownPath);
                loadEffects(stages[1],*ownPath,true);
            }else if(externalPath)loadTools(stages[2],externalPath->root());
            if(const auto* activePath=playbackDefaultAudioPath())loadEffects(stages[2],*activePath,false);
            const bool startWithTools=addParameterDialog&&addParameterDialog->usesTools();
            auto apply=[safe=Reference(this),timeline=Timeline::Reference(view),
                owner,track,revision=owner->revision()](std::uint32_t stage,const ParameterDialogObject* object,std::uint32_t parameter){
                if(!safe||!timeline)return;
                if(timeline->isShowing())timeline->focusEditor();
                if(!object||owner->revision()!=revision)return;
                try{
                    const bool segmentEcho=object->effect&&object->effect->objectClass==dm::echoEffectClass;
                    dm::ParamAddress selected{track};
                    const auto* fallback=safe->transportAudioPath();
                    const bool edited=owner->apply("Add Parameter",[&](auto& root){
                        if(object->effect&&object->effect->objectClass==dm::wavesReverbClass)
                            selected=dm::addPerformanceWavesInGain(root,track,*object->effect,safe->playbackDefaultAudioPath());
                        else if(object->effect)selected=dm::addEchoParameter(root,track,*object->effect,parameter);
                        else selected=dm::addVelocityParameter(root,track,stage,object->tool,object->channel,fallback);
                    });
                    if(edited)safe->refresh();
                    timeline->selectParamLane(selected,!segmentEcho);
                    if(segmentEcho&&timeline->isShowing())timeline->focusEditor();
                }catch(const std::exception& e){safe->error(e.what());}
            };
            const auto presentation=[](const auto& entries){
                std::vector<desktop::AddParameterWindow::Object> objects;
                objects.reserve(entries.size());
                for(const auto& entry:entries){
                    desktop::AddParameterWindow::Object object{entry.name.toStdString(),entry.channels.toStdString(),{},entry.canAdd};
                    for(const auto& parameter:entry.parameters)object.parameters.push_back(parameter.toStdString());
                    objects.push_back(std::move(object));
                }
                return objects;
            };
            std::array<desktop::AddParameterWindow::Stage,3> form;
            for(std::size_t index=0;index<stages.size();++index){
                const auto& stage=stages[index];
                form[index]={stage.name.toStdString(),presentation(stage.tools),presentation(stage.effects)};
            }
            addParameterDialog=std::make_unique<desktop::AddParameterWindow>(std::move(form),startWithTools);
            if(!addParameterDialog->show(mainContentView(),[apply=std::move(apply),stages=std::move(stages)](auto choice){
                if(!choice){apply(0,nullptr,0);return;}
                const auto& stage=stages[choice->stage];
                const auto& objects=choice->tools?stage.tools:stage.effects;
                apply(stage.id,&objects[choice->object],static_cast<std::uint32_t>(choice->parameter));
            }))addParameterDialog.reset();
        }catch(const std::exception& e){error(e.what());}
    }
    std::pair<std::vector<desktop::TriggerSource>,std::vector<desktop::TriggerSource>>
    segmentTriggerSources(const ProducerDocument& owner,bool modeless) const {
        std::vector<desktop::TriggerSource> segments,styles;
        for(const auto& document:documents){
            if(!modeless&&document.get()==&owner)continue;
            const auto kind=document->kind();
            if(kind!=dm::Kind::segment&&kind!=dm::Kind::style)continue;
            desktop::TriggerSource source;
            source.label=segmentChoiceName(*document);
            source.reference.identity=dm::objectIdentity(document->root());
            source.reference.name=document->name();
            source.projectFileId=document->projectFileId();
            source.duplicateSegmentGuid=document->snapshot().duplicateSegmentGuid();
            if(!owner.path().empty()&&!document->path().empty())
                source.reference.filename=document->path().lexically_relative(owner.path().parent_path()).generic_string();
            const bool projectMember=modeless&&projectOpen&&std::ranges::any_of(projectSession->entries(),[&](const auto& entry){
                return entry.document==document;
            });
            if(projectMember)source.label=juce::String(projectSession->name())+": "+document->name();
            if(kind==dm::Kind::segment){
                if(owner.projectFileId()&&document->projectFileId())
                    source.reference=projectSession->segmentTriggerReferenceFor(owner,*document);
                segments.push_back(std::move(source));
            }
            else {
                try{
                    const auto style=dm::inspectStyle(document->root());
                    if(projectMember){
                        const auto meter=style.settings.meter;
                        source.label+=" "+juce::String(meter.beats)+"/"+juce::String(meter.denominator);
                    }
                    for(const auto& pattern:style.patterns)
                        if(pattern.isMotif())source.motifs.add(pattern.name);
                }catch(const std::exception&){continue;}
                if(modeless||!source.motifs.isEmpty())styles.push_back(std::move(source));
            }
        }
        if(owner.projectFileId())for(const auto& reference:projectSession->referenceProjects())
            for(const auto& entry:reference->entries()){
                if(!entry.document||entry.document->kind()!=dm::Kind::segment||!entry.document->projectFileId())continue;
                desktop::TriggerSource source;
                source.label=juce::String(reference->name())+": "+entry.document->name();
                source.reference=projectSession->segmentTriggerReferenceFor(owner,*entry.document);
                source.projectFileId=entry.document->projectFileId();
                segments.push_back(std::move(source));
            }
        if(modeless)std::stable_sort(segments.begin(),segments.end(),[](const auto& a,const auto& b){
            return a.label.compareIgnoreCase(b.label)<0;
        });
        return {std::move(segments),std::move(styles)};
    }
    void chooseReplacementTriggerFile(const std::shared_ptr<ProducerDocument>& owner,Timeline* view,
        std::size_t track,std::size_t index,dm::SegmentTriggerReference reference) {
        const auto revision=owner->revision();
        const auto title="Open '"+juce::String(reference.name.empty()?reference.filename:reference.name)+"' Segment";
        chooseOpenFiles(title,juce::File(projectSession->project().path().parent_path().string()),
            "*.sgp;*.sgt",OpenSelection::one,
            [safe=Reference(this),session=std::weak_ptr(projectSession),
                timeline=Timeline::Reference(view),owner,track,index,revision,
                reference=std::move(reference)](const auto& files) {
                if(!safe||!timeline||session.lock()!=safe->projectSession||revision!=owner->revision())return;
                try{
                    const auto selected=files.getFirst();
                    if(selected==juce::File{})safe->projectSession->declineSegmentReference(*owner,reference);
                    else{
                        safe->documents.reserve(safe->documents.size()+1);
                        const auto target=safe->projectSession->recoverSegmentFile(selected.getFullPathName().toStdString());
                        if(std::ranges::find(safe->documents,target)==safe->documents.end())safe->documents.push_back(target);
                        const auto replacement=safe->projectSession->segmentTriggerReferenceFor(*owner,*target,reference);
                        std::size_t updated=index;
                        if(owner->apply("Resolve Segment Reference",[&](auto& root){
                            for(const auto& lane:owner->segment().triggers)
                                for(std::size_t i=0;i<lane.events.size();++i){
                                    auto event=lane.events[i];
                                    if(event.reference!=reference||!event.issue.empty()||(event.itemFlags&dm::triggerMotif))continue;
                                    event.reference=replacement;
                                    const auto position=dm::setSegmentTrigger(root,lane.index,i,event);
                                    if(lane.index==track&&i==index)updated=position;
                                }
                        }))safe->refresh();
                        if(const auto node=safe->treeDocuments.find(target.get());node!=safe->treeDocuments.end())
                            node->second->getParentItem()->setOpen(true);
                        if(timeline)timeline->selectSegmentRef(track,updated);
                    }
                    juce::MessageManager::callAsync([safe,session,timeline,owner]{
                        if(safe&&timeline&&session.lock()==safe->projectSession)
                            safe->recoverSegmentTriggers(owner,timeline);
                    });
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void showSegmentRef(const std::shared_ptr<ProducerDocument>& owner,Timeline* view,std::size_t track,
        std::optional<std::size_t> index,juce::String title="Segment/Motif Trigger Properties"){
        dm::SegmentTrigger original;
        const auto meter=dm::trackMeter(owner->segment(),track);
        original.time=view->segmentTriggerInsertionTime(track);
        original.logical=meter.boundaryAtOrBefore(original.time,producer::music::Pulse::beat);
        if(index){
            const auto& tracks=owner->segment().triggers;
            const auto strip=std::ranges::find(tracks,track,&dm::SegmentTriggerTrack::index);
            if(strip==tracks.end()||*index>=strip->events.size())return;
            original=strip->events[*index];
        }
        auto [segments,styles]=segmentTriggerSources(*owner,false);
        const auto apply=[safe=Reference(this),timeline=Timeline::Reference(view),
            owner,track,index](const dm::SegmentTrigger& event){
            if(!safe||!timeline)return;
            std::size_t selected=0;
            if(owner->apply(index?"Segment Trigger Properties":"Insert Segment Trigger",[&](auto& root){
                selected=dm::setSegmentTrigger(root,track,index,event);
            }))safe->refresh();
            timeline->selectSegmentRef(track,selected);
        };
        const auto failure=[safe=Reference(this)](const std::string& message){
            if(safe)safe->error(message);
        };
        segmentTriggerWindow=desktop::showSegmentTriggerWindow(mainContentView(),std::move(original),meter,std::move(segments),
            std::move(styles),std::move(title),apply,failure);
    }
    dm::ObjectDescriptor scriptReferenceFor(const ProducerDocument& owner,const ProducerDocument& script) const {
        dm::ObjectDescriptor reference{dm::objectIdentity(script.root()),{},script.name()};
        if(!owner.path().empty()&&!script.path().empty())
            reference.filename=script.path().lexically_relative(owner.path().parent_path()).generic_string();
        return reference;
    }
    std::vector<desktop::ScriptSource> scriptRoutineSources(const ProducerDocument& owner,bool modeless) const {
        std::vector<desktop::ScriptSource> sources;
        for(const auto& document:documents)if(document->kind()==dm::Kind::script){
            desktop::ScriptSource source{segmentChoiceName(*document),scriptReferenceFor(owner,*document),{}};
            const auto& entries=projectSession->entries();
            if(modeless&&projectOpen&&std::ranges::any_of(entries,[&](const auto& entry){return entry.document==document;})){
                source.label=juce::String(projectSession->name())+": "+juce::String(document->name());
            }
            try{
                const auto info=dm::inspectScript(document->root());
                if(info.source){
                    project::ScriptSession script(info.language,*info.source);
                    if(!script.firstSyntaxError())
                        for(const auto& routine:script.routines())source.routines.add(routine.name);
                }
            }catch(const std::exception&){/* Keep the Script reference and the stored routine name. */}
            sources.push_back(std::move(source));
        }
        return sources;
    }
    struct PendingScriptPaste {
        struct Reference {
            dm::ObjectDescriptor source;
            std::vector<std::size_t> events;
        };
        std::shared_ptr<ProducerDocument> owner;
        std::weak_ptr<project::Session> session;
        CopiedScriptRoutines copy;
        Timeline::ScriptPasteCompletion complete;
        std::vector<Reference> references;
        std::shared_ptr<ProducerDocument> imported;
        std::size_t next=0;
        bool showTrackProperties=false;

        void assign(const std::optional<dm::ObjectDescriptor>& target) {
            for(const auto index:references[next].events)copy.events[index].reference=target;
            ++next;
        }
    };
    void beginScriptPaste(const std::shared_ptr<ProducerDocument>& owner,CopiedScriptRoutines copy,
                          Timeline::ScriptPasteCompletion complete) {
        if(scriptPasteChooser)return;
        auto paste=std::make_shared<PendingScriptPaste>();
        paste->owner=owner;paste->session=projectSession;paste->copy=std::move(copy);paste->complete=std::move(complete);
        for(std::size_t index=0;index<paste->copy.events.size();++index){
            const auto& ref=paste->copy.events[index].reference;
            if(!ref)continue;
            const auto group=std::ranges::find(paste->references,*ref,&PendingScriptPaste::Reference::source);
            if(group==paste->references.end())paste->references.push_back({*ref,{index}});
            else group->events.push_back(index);
        }
        continueScriptPaste(paste);
    }
    const ProducerDocument* findPastedScript(const dm::ObjectDescriptor& source) const {
        if(source.name.empty())return nullptr;
        for(const auto& entry:projectSession->entries()){
            const auto& document=entry.document;
            if(document&&document->kind()==dm::Kind::script&&
                juce::String(document->name()).equalsIgnoreCase(juce::String(source.name)))
                return document.get();
        }
        return nullptr;
    }
    void continueScriptPaste(const std::shared_ptr<PendingScriptPaste>& paste) {
        if(paste->session.lock()!=projectSession||!currentView()||currentView()->document!=paste->owner)return;
        while(paste->next<paste->references.size()){
            const auto& ref=paste->references[paste->next].source;
            if(const auto* local=findPastedScript(ref)){
                paste->assign(scriptReferenceFor(*paste->owner,*local));
                continue;
            }
            const auto name=ref.name.empty()?juce::File::createFileWithoutCheckingPath(ref.filename).getFileNameWithoutExtension()
                                            :juce::String(ref.name);
            const auto directory=juce::File(projectSession->project().path().parent_path().string());
            const auto title="Open '"+name+"' Script";
            const auto chosen=[safe=Reference(this),paste](const juce::File& file){
                juce::MessageManager::callAsync([safe,paste,file]{
                    if(!safe)return;
                    safe->scriptPasteChooser.reset();
                    const auto* view=safe->currentView();
                    if(paste->session.lock()!=safe->projectSession||!view||view->document!=paste->owner)return;
                    try {
                        std::optional<dm::ObjectDescriptor> reference;
                        paste->showTrackProperties=true;
                        if(file!=juce::File{}){
                            safe->documents.reserve(safe->documents.size()+1);
                            const auto& source=paste->references[paste->next].source;
                            const std::filesystem::path selected=file.getFullPathName().toStdString();
                            auto copiedIdentity=source.identity;
                            if(copiedIdentity&&!paste->copy.owner.empty()){
                                const auto original=project::resolveReference(paste->copy.owner,source.filename);
                                // A separately supplied Script keeps its GUID when available in the receiving Project.
                                if(original.path&&!sameOutputPath(*original.path,selected))copiedIdentity.reset();
                            }
                            paste->imported=safe->projectSession->importScript(selected,copiedIdentity);
                            if(std::ranges::find(safe->documents,paste->imported)==safe->documents.end())
                                safe->documents.push_back(paste->imported);
                            reference=safe->scriptReferenceFor(*paste->owner,*paste->imported);
                        }
                        paste->assign(reference);
                        safe->continueScriptPaste(paste);
                    }catch(const std::exception& e){safe->refreshTree();safe->error(e.what());}
                });
            };
            const desktop::AppKitFilePanel::Options options{title.toStdString(),directory.getFullPathName().toStdString(),
                {"spt","spp"},ui("Choose a file with an allowed extension.").toStdString()};
            scriptPasteChooser=std::make_unique<desktop::AppKitFilePanel>(desktop::AppKitFilePanel::Mode::open,options,
                [chosen](const auto& selection){
                    chosen(selection.paths.empty()?juce::File{}:juce::File(selection.paths.front().string()));
                });
            return;
        }
        paste->complete(std::move(paste->copy),paste->showTrackProperties);
        if(paste->imported){
            if(!treeDocuments.contains(paste->imported.get()))refreshTree();
            selectTreeDocument(paste->imported);
            treeDocuments.at(paste->imported.get())->setOpen(true);
        }
        commands.commandStatusChanged();
    }
    void showScriptCall(const std::shared_ptr<ProducerDocument>& owner,Timeline* view,std::size_t track,std::optional<std::size_t> index){
        dm::ScriptTrackEvent original;
        original.timing=dm::scriptQueue;
        const auto meter=dm::trackMeter(owner->segment(),track);
        original.time=view->scriptEditTime();
        original.logical=meter.boundaryAtOrBefore(original.time,producer::music::Pulse::beat);
        if(index){
            const auto* selected=view->selectedScriptCall();
            if(!selected)return;
            original=*selected;
        }
        const auto apply=[safe=Reference(this),timeline=Timeline::Reference(view),
            owner,track,index,meter](const dm::ScriptTrackEvent& event){
            if(!safe||!timeline)return;
            std::size_t selected=0;
            if(owner->apply("Script Routine Properties",[&](auto& root){
                selected=dm::setScriptTrackEvent(root,track,index,event,&meter);
            }))safe->refresh();
            timeline->selectScriptCall(track,selected,!index);
        };
        const auto failure=[safe=Reference(this)](const std::string& message){
            if(safe)safe->error(message);
        };
        scriptRoutineWindow=desktop::showScriptRoutineWindow(mainContentView(),std::move(original),meter,owner->segment().length,
            scriptRoutineSources(*owner,false),apply,failure);
    }
    static dm::StylePlayerSource authoringSource(const ProducerDocument& owner,const ProducerDocument& target){
        auto source=dm::stylePlayerSource(target.root(),target.path().filename().string());
        if(!target.path().empty()){
            const auto path=std::filesystem::weakly_canonical(target.path());
            source.filename=(owner.path().empty()?path:path.lexically_relative(
                std::filesystem::weakly_canonical(owner.path().parent_path()))).generic_string();
        }
        return source;
    }
    void assignStyleToTimeline(Timeline& view,const dm::StylePlayerSource& source){
        const auto owner=view.document;
        const auto* ref=view.selectedStyleRef();
        if(!ref||ref->source==source)return;
        const auto candidate=std::ranges::find_if(documents,[&](const auto& document){
            return document->kind()==dm::Kind::style&&authoringSource(*owner,*document)==source;
        });
        if(candidate==documents.end())throw std::runtime_error("The selected Style is no longer in the Project.");
        const auto& style=*candidate;
        const auto track=ref->track,index=ref->index;
        const auto at=ref->time;
        std::optional<producer::formats::Chunk> band;
        for(const auto& entry:dm::inspectStyleBands(style->root()))if(entry.address.scope==dm::BandScope::style){
            band=dm::bandAt(style->root(),entry.address);
            break;
        }
        if(band&&!style->path().empty()){
            const auto from=std::filesystem::weakly_canonical(style->path().parent_path());
            project::Document::rewriteReferenceFiles(*band,[&](const auto&,const auto& stored){
                if(!owner->path().empty())return project::rebaseRelativeReference(from,
                    std::filesystem::weakly_canonical(owner->path().parent_path()),stored);
                const auto target=project::resolveReference(style->path(),stored);
                return target.path?target.path->generic_string():stored;
            });
        }
        const auto tempo=dm::inspectStyle(style->root()).settings.tempo;
        std::size_t placed=0;
        owner->apply("Assign Style reference",[&](auto& root){
            placed=dm::assignStyleReference(root,track,source,at,index,tempo,std::move(band));
        });
        refresh();view.selectStyleRef(track,placed);
    }
    void showMotifBand(const std::shared_ptr<ProducerDocument>& owner,std::size_t pattern){
        juce::StringArray names;std::vector<dm::BandAddress> addresses;
        for(const auto& band:dm::inspectStyleBands(owner->root()))if(band.address.scope==dm::BandScope::style){
            names.add(band.name);addresses.push_back(band.address);
        }
        if(names.isEmpty()){error("Add a Band to this Style first.");return;}
        showProjectChoice({"Motif Band", "Copy a Band from this Style into the Motif.", "Band", "Copy", 54,
                "Motif Band display unavailable", "PRODUCER_MOTIF_BAND_SURFACE_FAILURE"}, names,
            [safe=Reference(this),owner,pattern,addresses=std::move(addresses)](int selected){
            if(!safe)return;
            try{
                const auto source=addresses.at(static_cast<std::size_t>(selected-1));
                dm::BandAddress address;
                owner->apply("Copy Motif Band",[&](auto& root){address=dm::setStyleMotifBand(root,pattern,dm::bandAt(root,source));});
                safe->closeStyleChildren(owner,false);safe->refresh();safe->openBand(owner,address);
            }catch(const std::exception& e){safe->error(e.what());}
        });
    }
    void openBand(const std::shared_ptr<ProducerDocument>& document,dm::BandAddress address,desktop::Workspace::Document* source=nullptr,
        std::optional<std::uint32_t> channel={}) {
        try{
            for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<BandEditor*>(workspace.getDocument(i));view&&view->document==document&&view->address==address&&view->available()){
                view->returnTo=source;
                if(channel)view->selectPChannel(*channel);
                workspace.setActiveDocument(view);activeChanged();return;
            }
            auto* view=new BandEditor(document,address);
            view->pchannelName=[this](auto pchannel){return outputTools.channelName(pchannel);};
            view->dlsPatchName=[this,document](const auto& instrument){return bandDlsPatchDisplay(*document,instrument).name;};
            view->gmPatchName=[this](const auto& instrument){return desktop::bandGmSoundName(instrument,bandGmSounds(instrument.pchannel));};
            view->canChooseHalionProgram=[this](auto pchannel){return canChooseHalionProgram(pchannel);};
            view->refreshDocument();
            view->returnTo=source;
            if(channel)view->selectPChannel(*channel);
            view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
            view->selectionChanged=[this,document,safe=BandEditor::Reference(view)]{if(!safe)return;setPropertyDocument(document);propertyBand=safe->address;propertyInstrument=safe->selectedInstrument();refreshProperties();commands.commandStatusChanged();};
            view->assignDls=[this,document,safe=BandEditor::Reference(view)]{if(safe)showAssignDls(document,safe->address,safe->selectedInstrument());};
            view->assignHalion=[this,document,safe=BandEditor::Reference(view)]{
                if(safe)showAssignHalion(document,safe->address,safe->selectedInstrument());
            };
            view->requestProperties=[this,view]{
                if(view->selectionChanged)view->selectionChanged();
                propertySheet.showPChannelPage();
                setViewVisible(showPropertySheet,true);
            };
            view->insertInPrimary=[this](const auto& band){if(!primaryDocument){error("Choose a Primary Segment first.");return;}const auto at=std::clamp<producer::music::Tick>(cursorFor(primaryDocument),0,INT32_MAX);primaryDocument->apply("Insert Band",[&](auto& root){const auto s=dm::inspectSegment(root);std::size_t track=SIZE_MAX;for(const auto& t:s.tracks)if(t.classId==0xd2ac2894){track=t.index;break;}if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::bands);auto copy=band;const auto id=dm::newGuid();if(auto* guid=copy.find("guid"))guid->data.assign(id.begin(),id.end());else copy.children.push_back(producer::formats::leaf("guid",producer::formats::Bytes(id.begin(),id.end())));dm::setBandEvent(root,track,{},at,at,copy);});refresh();};
            workspace.addDocument(view,editorWindowColour,true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        }catch(const std::exception& e){error(e.what());}
    }
    desktop::BandSoundNames bandGmSounds(std::uint32_t pchannel) const {
        return pluginInstruments?pluginInstruments->gmSounds(pchannel):desktop::BandSoundNames{};
    }
    bool canChooseHalionProgram(std::uint32_t pchannel) const {
        return pluginInstruments&&pluginInstruments->canChooseHalionProgram(pchannel);
    }
    HalionMixerContext currentHalionMixerContext() const {
        HalionMixerContext result;
        result.rackRevision=pluginInstruments->rackRevision();
        result.editor=pluginInstruments->canToggleDefaultEditor();
        result.automation=pluginInstruments->canShowHalionAutomation();
        result.outputs=pluginInstruments->canSetHalionOutputs();
        if(const auto* band=dynamic_cast<const BandEditor*>(workspace.getActiveDocument());band&&band->available()){
            result.document=band->document;
            result.band=band->address;
        }else{
            result.document=active();
            if(!result.document||result.document->kind()!=dm::Kind::segment)result.document=primaryDocument;
            if(result.document){
                result.cursor=cursorFor(result.document);
                if(const auto* view=viewFor(result.document)){
                    const auto& tracks=result.document->segment().tracks;
                    const auto track=std::ranges::find(tracks,view->selectedTrackHeader().value_or(view->activeTrack()),&dm::TrackInfo::index);
                    if(track!=tracks.end())result.groups=track->groups;
                }
            }
        }
        if(result.document)result.documentRevision=result.document->revision();
        return result;
    }
    void updateHalionMixer(){
        if(!halionMixer||!halionMixer->shown())return;
        if(!projectOpen||!pluginInstruments||!pluginInstruments->defaultHalion()){
            halionMixer->setShown(false);
            halionMixerContext.reset();
            return;
        }
        auto context=currentHalionMixerContext();
        if(halionMixerContext!=context){
            halionMixerContext=context;
            try{updateHalionMixerRows(context);}
            catch(const std::exception& e){
                halionMixerBands.fill({});
                desktop::HalionMixerWindow::State unavailable;
                unavailable.revision=++halionMixerRevision;
                unavailable.position=e.what();
                halionMixer->update(std::move(unavailable));
            }
        }
        for(std::uint32_t channel=0;channel<desktop::HalionMixerWindow::channelCount;++channel){
            const auto status=outputTools.channelStatus(channel);
            halionMixer->setOutput(channel,status.muted,status.solo);
        }
    }
    void updateHalionMixerRows(const HalionMixerContext& context){
        desktop::HalionMixerWindow::State state;
        state.revision=++halionMixerRevision;
        state.editor=context.editor;
        state.automation=context.automation;
        state.outputs=context.outputs;
        halionMixerBands.fill({});
        std::optional<dm::BandView> selectedBand;
        const dm::SegmentView* segment=nullptr;
        std::vector<dm::SequencePart> parts;
        if(context.band){
            selectedBand=dm::inspectBand(dm::bandAt(context.document->root(),*context.band));
            state.position=ui("Band").toStdString()+"  "+selectedBand->name;
        }else if(context.document){
            segment=&context.document->segment();
            parts=dm::inspectSequenceParts(context.document->root(),*segment);
            state.position=context.document->name()+"  •  "+std::to_string(context.cursor)+" tick  •  "+
                (japaneseUI?"トラック グループ ":"Track groups ")+juce::String::toHexString(context.groups).toStdString();
        }else{
            state.position=japaneseUI?"セグメントまたはバンドを開いてください。":"Open a Segment or Band to edit mix values.";
        }
        const auto instrumentAt=[](const dm::BandView& band,std::uint32_t channel)->const dm::BandInstrument*{
            const auto found=std::ranges::find(band.instruments,channel,&dm::BandInstrument::pchannel);
            return found==band.instruments.end()?nullptr:&*found;
        };
        const auto seconds=segment?scoreTempo(context.document).seconds(context.cursor):0.0;
        for(std::uint32_t channel=0;channel<state.rows.size();++channel){
            auto& row=state.rows[channel];
            const dm::BandInstrument* mix=nullptr;
            const dm::BandInstrument* sound=nullptr;
            if(selectedBand){
                mix=sound=instrumentAt(*selectedBand,channel);
                if(mix){
                    halionMixerBands[channel]=context.band;
                    row.band=selectedBand->name;
                }
            }else if(segment){
                const dm::BandEvent* latest=nullptr;
                double mixTime=-std::numeric_limits<double>::infinity();
                double soundTime=mixTime;
                const auto& tempo=scoreTempo(context.document);
                for(const auto& event:segment->bands){
                    if(!(event.groups&context.groups))continue;
                    const auto physical=event.milliseconds?event.physical/1000.0:tempo.seconds(event.physical);
                    if(physical>seconds)continue;
                    const auto* value=instrumentAt(event.band,channel);
                    if(!value)continue;
                    if(physical>=mixTime){mixTime=physical;latest=&event;mix=value;}
                    if(physical>=soundTime&&((value->flags&1u)||value->collection)){
                        soundTime=physical;sound=value;
                    }
                }
                if(latest){
                    halionMixerBands[channel]=latest->address;
                    row.band=latest->band.name;
                }
            }
            const auto assigned=canChooseHalionProgram(channel);
            const bool dls=(sound&&sound->collection)||(mix&&mix->collection);
            row.routed=assigned&&!dls;
            if(!assigned)row.instrument=japaneseUI?"個別プラグイン":"Other plug-in";
            else if(dls)row.instrument=desktop::bandPatchName(sound&&sound->collection?*sound:*mix).toStdString();
            else if(sound){
                auto name=desktop::bandGmSoundName(*sound,bandGmSounds(channel));
                if(name.isEmpty())name=desktop::bandPatchName(*sound);
                row.instrument=name.toStdString();
            }else row.instrument="—";
            if(mix&&row.routed){
                row.editable=true;
                if(mix->flags&0x40u)row.volume=mix->volume;
                if(mix->flags&0x20u)row.pan=mix->pan;
            }
            if(row.routed)for(const auto& part:parts)
                if(part.channel==channel&&(part.groups&context.groups))
                    row.parts.push_back({part.track,part.name+"  ["+std::to_string(part.track+1)+"]"});
        }
        halionMixer->update(std::move(state));
    }
    bool validHalionMixerEdit(std::uint64_t revision,std::uint32_t channel) const {
        if(revision!=halionMixerRevision||!halionMixerContext||!pluginInstruments||
            channel>=halionMixerBands.size()||!canChooseHalionProgram(channel))return false;
        auto current=currentHalionMixerContext();
        current.editor=halionMixerContext->editor;
        current.automation=halionMixerContext->automation;
        current.outputs=halionMixerContext->outputs;
        return current==*halionMixerContext;
    }
    std::string setHalionBandMix(std::uint64_t revision,std::uint32_t channel,bool volume,int value){
        if(!validHalionMixerEdit(revision,channel)||!halionMixerBands[channel])
            return "The Band selection changed. Check the current row and enter the value again.";
        try{
            const auto document=halionMixerContext->document;
            const auto address=*halionMixerBands[channel];
            if(document->apply(volume?"Set Band Volume":"Set Band Pan",[&](auto& root){
                auto& band=dm::bandAt(root,address);
                auto instruments=dm::inspectBand(band).instruments;
                const auto found=std::ranges::find(instruments,channel,&dm::BandInstrument::pchannel);
                if(found==instruments.end()||found->collection)throw std::runtime_error("The PChannel no longer uses HALion.");
                if(volume){found->volume=static_cast<std::uint8_t>(value);found->flags|=0x40u;}
                else {found->pan=static_cast<std::uint8_t>(value);found->flags|=0x20u;}
                dm::changeBandInstrument(band,static_cast<std::size_t>(found-instruments.begin()),*found);
            }))refresh();
            updateHalionMixer();
            return {};
        }catch(const std::exception& e){return e.what();}
    }
    std::string setHalionSequenceMix(std::uint64_t revision,std::uint32_t channel,std::size_t track,
            std::uint8_t cc,int value,bool replace){
        if(!validHalionMixerEdit(revision,channel)||!halionMixerContext->document||halionMixerContext->band)
            return "The Segment or position changed. Check the Sequence Part and enter the value again.";
        try{
            const auto context=*halionMixerContext;
            const auto document=context.document;
            const auto& segment=document->segment();
            if(context.cursor>=segment.length)return "Place the cursor inside the Segment.";
            const auto parts=dm::inspectSequenceParts(document->root(),segment);
            const auto part=std::ranges::find_if(parts,[&](const auto& item){
                return item.track==track&&item.channel==channel&&(item.groups&context.groups);
            });
            if(part==parts.end())return "Select a Sequence Part using this PChannel.";
            const auto& tempo=scoreTempo(document);
            const auto seconds=tempo.seconds(context.cursor);
            const auto clocked=(dm::trackFlags(document->root(),track)&dm::trackClockTime)!=0;
            const auto time=clocked?static_cast<producer::music::Tick>(std::llround(seconds*1000.0)):context.cursor;
            producer::music::Curve curve{.time=time,.duration=0,.channel=channel,
                .start=static_cast<std::int16_t>(value),.end=static_cast<std::int16_t>(value),
                .reset=static_cast<std::int16_t>(value),.controller={4,cc,0},.shape=1};
            const auto toTick=[&](auto at,bool milliseconds){return milliseconds?tempo.ticks(at/1000.0):at;};
            for(const auto& event:segment.midi)
                if(event.priority!=0&&(event.groups&part->groups)&&event.message.channel==channel&&
                    (event.message.status&0xf0)==0xb0&&event.message.data1==cc&&
                    toTick(event.time,event.milliseconds)==context.cursor)
                    return "A MIDI CC already exists at this time. Edit it in the Sequence.";
            const dm::CurveRef* previous=nullptr;
            for(const auto& entry:segment.curves){
                const auto& other=entry.curve;
                if(!(other.groups&part->groups)||other.channel!=channel||other.controller!=curve.controller)continue;
                const auto at=toTick(other.time,other.milliseconds);
                const auto end=toTick(other.time+other.duration+((other.flags&1u)?other.resetDuration:0),other.milliseconds);
                if(context.cursor<at||context.cursor>end)continue;
                if(entry.track!=track||other.duration!=0||!entry.supported||previous)
                    return "An overlapping controller curve exists. Edit it in the Sequence.";
                previous=&entry;
            }
            if(previous&&!replace)return "A CC point already exists here. Choose Replace point to change it.";
            if(document->apply("Set Mixer Controller",[&](auto& root){
                if(previous){
                    auto changed=previous->curve;
                    changed.start=changed.end=static_cast<std::int16_t>(value);
                    dm::changeCurve(root,track,previous->index,changed);
                }else{
                    dm::insertCurve(root,track,curve);
                    dm::addSequenceControllerLane(root,track,channel,curve.controller);
                }
            }))refresh();
            updateHalionMixer();
            return {};
        }catch(const std::exception& e){return e.what();}
    }
    bool toggleHalionMixerWindow(){
        if(!projectOpen||!pluginInstruments||!pluginInstruments->defaultHalion())return false;
        if(!halionMixer){
            halionMixer=std::make_unique<desktop::HalionMixerWindow>(mainContentView(),japaneseUI,
                desktop::HalionMixerWindow::Actions{
                    .setBandValue=[this](auto revision,auto channel,auto volume,auto value){
                        return setHalionBandMix(revision,channel,volume,value);
                    },
                    .setController=[this](auto revision,auto channel,auto track,auto cc,auto value,auto replace){
                        return setHalionSequenceMix(revision,channel,track,cc,value,replace);
                    },
                    .toggleOutput=[this](auto channel,bool solo){
                        if(!canChooseHalionProgram(channel))return;
                        if(solo)audio.toggleOutputSolo(channel);
                        else audio.toggleOutputMute(channel);
                        outputTools.update();
                        updateHalionMixer();
                    },
                    .showEditor=[this]{pluginInstruments->toggleDefaultEditor();},
                    .showAutomation=[this]{pluginInstruments->showHalionAutomation(halionMixer->contentView());},
                    .showOutputs=[this]{
                        if(!pluginInstruments||!pluginInstruments->canSetHalionOutputs())return;
                        const auto revision=pluginInstruments->rackRevision();
                        halionMixer->showOutputs(pluginInstruments->halionOutputs(),
                            [safe=Reference(this),session=std::weak_ptr(projectSession),revision](auto routes){
                                if(!safe||session.lock()!=safe->projectSession||!safe->pluginInstruments)
                                    return std::string("The Project changed. Open Audio Outputs again.");
                                return safe->pluginInstruments->setHalionOutputs(revision,std::move(routes));
                            });
                    },
                    .visibilityChanged=[this]{commands.commandStatusChanged();}
                });
        }
        halionMixerContext.reset();
        halionMixer->setShown(!halionMixer->shown());
        if(halionMixer->shown())outputTools.update();
        updateHalionMixer();
        return true;
    }
    desktop::BandDlsPatchDisplay bandDlsPatchDisplay(const ProducerDocument& owner,const dm::BandInstrument& instrument) const {
        desktop::BandDlsPatchDisplay display;
        if(!instrument.collection)return display;
        try{
            const auto ref=dm::bandCollection(*instrument.collection);
            const auto catalog=desktop::snapshotCatalog(documents);
            project::ContainerResolver resolver(catalog);
            const auto* source=resolver.dependency(owner.snapshot(),dm::Kind::dls,
                {ref.identity,ref.filename,{}},owner.path());
            if(!source&&ref.identity){
                for(const auto& item:catalog)if(item.kind()==dm::Kind::dls&&dm::objectIdentity(item.root())==ref.identity){
                    if(source)return {};
                    source=&item;
                }
            }
            std::optional<ProducerDocument> external;
            if(!source&&!owner.path().empty()&&!ref.filename.empty()){
                if(const auto resolved=project::resolveReference(owner.path(),ref.filename);resolved.path)
                    external=ProducerDocument::load(*resolved.path);
            }
            if(!source&&!external)return display;
            const auto& root=source?source->root():external->root();
            if(dm::kind(root)!=dm::Kind::dls||(ref.identity&&dm::objectIdentity(root)!=ref.identity))return display;
            const auto info=dm::inspectDlsCatalog(root);
            const auto patch=std::find_if(info.instruments.begin(),info.instruments.end(),[&](const auto& entry){
                return entry.bank==((instrument.patch&0x80000000u)|((instrument.patch>>8)&0x7f7fu))
                    &&entry.program==(instrument.patch&127u);
            });
            if(patch==info.instruments.end())return display;
            display.name=juce::String::fromUTF8(patch->name.c_str());
            for(const auto& [low,high]:dm::dlsRegionKeyRanges(dm::dlsInstrumentAt(root,patch->index)))
                for(unsigned key=low;key<=high;++key)display.keys[key/32]|=std::uint32_t{1}<<(key%32);
            return display;
        }catch(const std::exception&){return {};}
    }
    static std::uint32_t dlsOutputRate(const engine::AudioStats& stats){
        return stats.outputReady&&stats.sampleRate>=1&&stats.sampleRate<=UINT32_MAX?
            static_cast<std::uint32_t>(std::lround(stats.sampleRate)):0;
    }
    dm::DlsQueries dlsAuditionQueries() const {return dlsConditionTools.queries(dlsOutputRate(audio.stats()));}
    engine::SegmentPlayback segmentAuditionMaterial(const ProducerDocument& document,std::uint32_t channel,
        std::uint32_t groups,std::span<const std::uint8_t> pitches,producer::music::Tick cursor,std::uint8_t velocity) {
        const auto queries=dlsAuditionQueries();
        sequenceAuditionNotices.clear();
        auto material=desktop::sequenceAudition(document,desktop::snapshotCatalog(documents),channel,groups,
            pitches,cursor,&queries,&sequenceAuditionNotices,velocity);
        material.settings.soundFont=playback.soundFont;
        return material;
    }
    void auditionSegmentPitches(const ProducerDocument& document,std::uint32_t channel,std::uint32_t groups,
                                std::span<const std::uint8_t> pitches,producer::music::Tick cursor,std::uint8_t velocity=96) {
        auto material=segmentAuditionMaterial(document,channel,groups,pitches,cursor,velocity);
        material.settings.voiceLimit=playback.voiceLimit;
        audio.audition(std::move(material));
    }
    void setDlsRegionProperties(const std::shared_ptr<ProducerDocument>& document,std::size_t instrument,std::size_t region){
        setPropertyDocument(document,true);
        propertyDlsRegion=std::pair{instrument,region};
        refreshProperties();commands.commandStatusChanged();
    }
    void refreshDlsAuditionNotices(){
        for(int i=0;i<workspace.getNumDocuments();++i)
            if(auto* editor=dynamic_cast<DlsEditor*>(workspace.getDocument(i)))editor->refreshAuditionNotice();
    }
    DlsEditor* openDls(const std::shared_ptr<ProducerDocument>& document){
        if(auto* editor=dynamic_cast<DlsEditor*>(rootEditor(document))){
            workspace.setActiveDocument(editor);activeChanged();return editor;
        }
        if(const auto item=treeDocuments.find(document.get());item!=treeDocuments.end())item->second->setOpen(true);
        auto* view=new DlsEditor(document);view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
        view->requestRegionProperties=[this,document](std::size_t instrument,std::size_t region){
            setDlsRegionProperties(document,instrument,region);
            setViewVisible(showPropertySheet,true);
        };
        view->poolWaveViewChanged=[this,document](std::optional<std::size_t> index){
            if(index){
                setPropertyDocument(document);
                selectDlsTreeItem(document,1,*index);
                selectDlsWaveTransport(document,*index);
            }else if(waveTransport.document.lock()==document){
                if(waveTransportAuditioning())stopWaveAudition();
                waveTransport={};
                updatePrimaryCaption();
            }
            updateWindowTitle();
            resized();
            refreshProperties();
            commands.commandStatusChanged();
        };
        view->waveZoomChanged=[this]{commands.commandStatusChanged();};
        view->auditionQueries=[this]{return dlsAuditionQueries();};
        view->refreshAuditionNotice();
        view->bindPcmCommands(commands);
        view->chooseWaveFile=[this,safe=DlsEditor::Reference(view)]{
            chooseDlsWaveFile([safe](const auto& root,const auto& name){if(safe)safe->addWave(root,name);});
        };
        view->chooseProjectWave=[this,view]{showProjectWaveImport(*view);};
        view->createWaveDocument=[this](auto wave){addDocument(std::make_shared<ProducerDocument>(std::move(wave),true));};
        view->audition=[this](std::vector<producer::engine::Sample> samples,int key){try{audio.audition({{0,768,0,static_cast<std::uint8_t>(key),96}},std::move(samples),1536,{},playback.voiceLimit);}catch(const std::exception& e){error(e.what());}};
        view->stopAudition=[this]{audio.stopAudition();};workspace.addDocument(view,editorWindowColour,true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        return view;
    }
    void chooseDlsWaveFile(std::function<void(const producer::formats::Chunk&,const std::string&)> imported){
        chooseOpenFiles("Insert Wave",{},"*.wav;*.wvp",OpenSelection::one,
            [safe=Reference(this),imported=std::move(imported)](const auto& files){
                const auto path=files.getFirst();
                if(!safe||path==juce::File{})return;
                try{
                    const auto wave=producer::formats::Chunk::parse(producer::formats::readFile(path.getFullPathName().toStdString()));
                    imported(wave,path.getFileNameWithoutExtension().toStdString());
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void revealTreeItemHorizontally(const ProjectTreeItem& item){
        if(item.getItemWidth()<=0)return;
        // Opening or restoring folders queues a layout before the scrollbar can reach the row.
        const auto key=item.getItemIdentifierString();
        juce::MessageManager::callAsync([tree=ProjectTree::Reference(&tree),key]{
            auto* selected=tree?tree->getSelectedItem(0):nullptr;
            if(!selected||selected->getItemIdentifierString()!=key)return;
            tree->scrollToKeepItemVisible(selected);
            tree->revealHorizontally(*static_cast<ProjectItem*>(selected));
        });
    }
    void selectDlsTreeItem(const std::shared_ptr<ProducerDocument>& document,int folder,std::size_t index){
        selectTreeDocument(document);
        const auto found=treeDocuments.find(document.get());
        if(found==treeDocuments.end())return;
        auto* collection=found->second;
        collection->setOpen(true);
        auto* parent=collection->getSubItem(folder);
        if(!parent||index>=static_cast<std::size_t>(parent->getNumSubItems()))return;
        parent->setOpen(true);
        auto* child=parent->getSubItem(static_cast<int>(index));
        tree.selectItem(*child);
        tree.scrollToKeepItemVisible(child);
        revealTreeItemHorizontally(*child);
    }
    void selectDlsWaveTransport(const std::shared_ptr<ProducerDocument>& document,std::size_t index){
        if(waveTransportAuditioning()&&(waveTransport.document.lock()!=document||waveTransport.poolWave!=index))
            stopWaveAudition();
        chordMapTransport.reset();
        primaryStyle.reset();
        waveTransport={document,index};
        updatePrimaryCaption();
        updateTransportButtons(audio.primaryClockRunning());
        commands.commandStatusChanged();
    }
    void saveTreeDlsWave(const std::shared_ptr<ProducerDocument>& document,std::size_t index,const juce::String& name){
        try{
            const auto wave=dm::extractDlsWave(document->root(),index);
            const auto initial=projectDirectory().getChildFile(juce::File::createLegalFileName(name)+".wvp");
            chooseSaveFile("Save Wave As",initial,"*.wvp;*.wav",true,
                [safe=Reference(this),wave](const juce::File& file){
                    if(!safe||file==juce::File{})return;
                    try{
                        const auto path=file.getFullPathName().toStdString();
                        safe->protectCaptureSource(path,safe->projectSession->project().path());
                        for(const auto& owner:safe->documents)safe->protectCaptureSource(path,owner->path());
                        producer::formats::writeFileAtomic(path,wave.encode());
                    }catch(const std::exception& e){safe->error(e.what());}
                });
        }catch(const std::exception& e){error(e.what());}
    }
    void addDlsTreeItems(ProjectItem& item,const std::shared_ptr<ProducerDocument>& document){
        auto* instruments=new ProjectItem(ui("Instruments"),{},{},"Instruments");
        auto* waves=new ProjectItem(ui("Waves"),{},{},"Waves");
        instruments->setGlyph(ProjectItem::Glyph::folder);
        waves->setGlyph(ProjectItem::Glyph::folder);
        instruments->producerPopupWidth=187;
        waves->producerPopupWidth=168;
        item.addSubItem(instruments);
        item.addSubItem(waves);
        item.populateMenu=[rename=item.rename](auto& menu){
            menu.addItem(TRANS("Rename..."),rename);
            menu.addItem(TRANS("Verify DLS1 Compatibility"),false,false,{});
            menu.addSeparator();
            menu.addItem(TRANS("Export Configurations"),false,false,{});
            menu.addItem(TRANS("Import Configurations"),false,false,{});
            menu.addSeparator();
        };
        const Reference safe(this);
        instruments->populateMenu=[safe,document](auto& menu){
            menu.addItem(TRANS("Insert Instrument"),[safe,document]{
                if(!safe||std::ranges::find(safe->documents,document)==safe->documents.end())return;
                try{
                    if(dm::inspectDlsCatalog(document->root()).waves.empty()){
                        safe->showApplicationWarning("DLS Designer",
                            "Cannot create an instrument without any waves in the collection.\n"
                            "You can insert a wave into the collection by right clicking on the Waves folder\n"
                            "in the project tree or by dragging a wave into the Waves folder.",
                            {410,140,{62,14,336,70},{23,25}},[safe]{
                                if(safe&&safe->tree.presentationVisible())safe->tree.focusTree();
                            });
                        return;
                    }
                    std::size_t index=0;
                    document->apply("Add DLS Instrument",[&](auto& root){
                        index=dm::appendDefaultDlsInstrument(root,0,dm::DlsInstrumentDefaults::projectTree);
                    });
                    safe->refresh();safe->selectDlsTreeItem(document,0,index);
                    if(safe->tree.presentationVisible())safe->tree.focusTree();
                }catch(const std::exception& e){
                    safe->showMainNotice(desktop::MessageBoxIcon::warning,"DLS Designer",e.what());
                }
            });
            menu.addSeparator();
            menu.addItem(TRANS("Paste"),false,false,{});
        };
        const auto insertWave=[safe,document](const auto& source,const auto& name){
            if(!safe||std::ranges::find(safe->documents,document)==safe->documents.end())return;
            try{
                std::size_t index=0;
                document->apply("Add DLS Wave",[&](auto& root){index=dm::appendDlsWave(root,source,name);});
                safe->refresh();
                safe->selectDlsTreeItem(document,1,index);
                safe->selectDlsWaveTransport(document,index);
                if(safe->tree.presentationVisible())safe->tree.focusTree();
            }catch(const std::exception& e){safe->error(e.what());}
        };
        waves->populateMenu=[safe,insertWave](auto& menu){
            menu.addItem(TRANS("Insert Wave..."),[safe,insertWave]{
                if(!safe)return;
                safe->chooseDlsWaveFile(insertWave);
            });
        };
        waves->acceptDocument=[](const ProducerDocument& source){return source.kind()==dm::Kind::wave;};
        waves->dropDocument=[safe,insertWave](const auto& source){
            if(safe&&std::ranges::find(safe->documents,source)!=safe->documents.end())
                insertWave(source->root(),source->name());
        };
        try{
            const auto entries=dm::inspectDlsCatalog(document->root());
            for(const auto& instrument:entries.instruments){
                const auto index=instrument.index;
                const auto name=instrument.name.empty()?juce::String("Instrument"):juce::String(instrument.name);
                const auto label=name+": "+juce::String((instrument.bank>>8)&127u)+", "+juce::String(instrument.bank&127u)+", "+juce::String(instrument.program);
                auto* instrumentItem=new ProjectItem(label,[this,document,index]{
                    openDls(document)->openInstrument(index);
                    activeChanged();
                    if(tree.presentationVisible())tree.focusTree();
                },[this,document]{
                    if(updating)return;
                    setPropertyDocument(document,true);
                    refreshProperties();commands.commandStatusChanged();
                },"instrument-"+juce::String(index));
                instrumentItem->allowHorizontalScroll=true;
                instrumentItem->setGlyph(ProjectItem::Glyph::instrument);
                instruments->addSubItem(instrumentItem);
                const auto instrumentProperties=documentMenuAction(document,[document,index](Main& main){
                    main.openDls(document)->openInstrument(index);
                },document->revision());
                addTreeOpenAndRename(*instrumentItem,document,name,
                    [index,bank=instrument.bank,program=instrument.program](auto& root,const auto& value){
                        dm::changeDlsInstrument(root,index,bank,program,value);
                    },false);
                instrumentItem->showProperties=instrumentProperties;
                const auto removeInstrument=documentMenuAction(document,[document,index,name](Main& main){
                    main.confirmTreeAction("Delete DLS Instrument","Delete \""+name+"\" from the collection?","Delete",
                        [document,index,revision=document->revision()](Main& owner){
                            if(document->revision()!=revision||
                                std::ranges::find(owner.documents,document)==owner.documents.end())return;
                            if(document->apply("Delete DLS Instrument",[index](auto& root){dm::removeDlsInstrument(root,index);}))
                                owner.refresh();
                        });
                },document->revision());
                instrumentItem->populateMenu=[instrumentProperties,removeInstrument,rename=instrumentItem->rename](auto& menu){
                    menu.addItem(TRANS("Open"),instrumentProperties);
                    menu.addItem(TRANS("Insert Articulation List"),false,false,{});
                    menu.addSeparator();
                    menu.addItem(TRANS("Cut"),false,false,{});
                    menu.addItem(TRANS("Copy"),false,false,{});
                    menu.addSeparator();
                    menu.addItem(TRANS("Delete"),removeInstrument);
                    menu.addItem(TRANS("Rename..."),rename);
                    menu.addSeparator();
                };
                auto* articulation=new ProjectItem(ui("Articulation"),{},{},"Articulation");
                articulation->setGlyph(ProjectItem::Glyph::objectFolder);
                articulation->allowHorizontalScroll=true;
                articulation->populateMenu=[](auto& menu){
                    menu.addItem(TRANS("Insert Articulation"),false,false,{});
                    menu.addSeparator();
                };
                articulation->showProperties=instrumentProperties;
                instrumentItem->addSubItem(articulation);
                auto* regions=new ProjectItem(ui("Regions"),{},{},"Regions");
                regions->setGlyph(ProjectItem::Glyph::objectFolder);
                regions->allowHorizontalScroll=true;
                regions->populateMenu=[this,document,index,canInsert=!entries.waves.empty()](auto& menu){
                    menu.addItem(TRANS("Insert Region"),canInsert,false,documentMenuAction(document,[document,index](Main& main){
                        try{
                            std::size_t region=0;
                            if(document->apply("Add DLS Region",[&](auto& root){region=dm::appendDlsRegion(root,index,0);}))
                                main.refresh();
                            main.openDls(document)->openInstrument(index,region);
                        }catch(const std::exception& e){main.error(e.what());}
                    },document->revision()));
                };
                instrumentItem->addSubItem(regions);
                const auto ranges=dm::dlsRegionKeyRanges(dm::dlsInstrumentAt(document->root(),index));
                for(std::size_t region=0;region<ranges.size();++region){
                    const auto [low,high]=ranges[region];
                    const auto note=[](int pitch){return juce::MidiMessage::getMidiNoteName(pitch,true,true,5);};
                    auto select=[this,document,index,region]{
                        if(updating)return;
                        if(auto* editor=dynamic_cast<DlsEditor*>(rootEditor(document)))editor->openInstrument(index,region);
                        setDlsRegionProperties(document,index,region);
                    };
                    auto* child=new ProjectItem(note(low)+" to "+note(high),
                        [this,document,index,region,select]{openDls(document)->openInstrument(index,region);select();},
                        select,"region-"+juce::String(region));
                    child->setGlyph(ProjectItem::Glyph::region);
                    child->allowHorizontalScroll=true;
                    child->showProperties=documentMenuAction(document,[document,index,region](Main& main){
                        main.setDlsRegionProperties(document,index,region);
                        main.setViewVisible(showPropertySheet,true);
                    },document->revision());
                    child->populateMenu=[this,child,document,index,region](auto& menu){
                        child->addOpenItem(menu);
                        menu.addItem(TRANS("Insert Articulation List"),false,false,{});
                        menu.addSeparator();
                        menu.addItem(TRANS("Delete"),documentMenuAction(document,[document,index,region](Main& main){
                            try{
                                if(document->apply("Delete DLS Region",[&](auto& root){dm::removeDlsRegion(root,index,region);}))
                                    main.refresh();
                            }catch(const std::exception& e){main.error(e.what());}
                        },document->revision()));
                        menu.addSeparator();
                    };
                    regions->addSubItem(child);
                }
            }
            for(std::size_t index=0;index<entries.waves.size();++index){
                const auto label=entries.waves[index].empty()?"Wave "+std::to_string(index+1):entries.waves[index];
                auto* wave=new ProjectItem(label,[this,document,index]{
                    openDls(document)->openPoolWave(index);
                    if(tree.presentationVisible())tree.focusTree();
                },
                    [this,document,index]{if(!updating)selectDlsWaveTransport(document,index);},
                    "wave-"+juce::String(index));
                wave->setGlyph(ProjectItem::Glyph::wave);
                addTreeOpenAndRename(*wave,document,label,[index](auto& root,const auto& value){
                    dm::setDlsWaveName(root,index,value);
                },false);
                wave->populateMenu=[this,wave,document,index,name=juce::String(label),rename=wave->rename](auto& menu){
                    wave->addOpenItem(menu);
                    menu.addItem(TRANS("Save As..."),documentMenuAction(document,[document,index,name](Main& main){
                        main.saveTreeDlsWave(document,index,name);
                    },document->revision()));
                    menu.addSeparator();
                    menu.addItem(TRANS("Delete"),false,false,{});
                    menu.addItem(TRANS("Rename..."),rename);
                    menu.addItem(TRANS("Replace..."),false,false,{});
                    menu.addSeparator();
                };
                wave->showProperties=documentMenuAction(document,[document,index](Main& main){
                    main.openDls(document)->openPoolWave(index);
                    main.setViewVisible(showPropertySheet,true);
                    main.refreshProperties();
                },document->revision());
                waves->addSubItem(wave);
            }
        }catch(const std::exception& e){item.addSubItem(new ProjectItem(e.what()));}
    }
    void showProjectWaveImport(DlsEditor& editor){
        std::vector<std::shared_ptr<ProducerDocument>> sources;
        juce::StringArray names;
        for(const auto& document:documents)if(document->kind()==dm::Kind::wave){
            sources.push_back(document);
            const auto name=juce::String(document->name());
            names.add(document->path().empty()?name:name+" ("+juce::String(document->path().filename().string())+")");
        }
        if(sources.empty()){error("Open or create a Wave document in this Project first.");return;}
        showProjectChoice({"Add Project Wave", "Choose a Wave to copy into the DLS collection.", "Wave", "Add", 48,
                "Add Project Wave display unavailable", "PRODUCER_PROJECT_WAVE_SURFACE_FAILURE", true}, names,
            [view=DlsEditor::Reference(&editor),sources=std::move(sources)](int selected){
                if(!view)return;
                const int at=selected-1;
                if(at>=0&&static_cast<std::size_t>(at)<sources.size())view->addWave(sources[static_cast<std::size_t>(at)]->root());
            });
    }
    void openWave(const std::shared_ptr<ProducerDocument>& document){
        auto* view=new WaveEditor(document,defaultWaveSnapToZero);view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
        view->snapToZeroChanged=[this](bool enabled){defaultWaveSnapToZero=enabled;};
        view->sourceEdited=[this,document](auto loopBeforeDrag){updateWaveReferenceLoops(document,loopBeforeDrag);};
        view->bindPcmCommands(commands);
        view->selectionChanged=[this]{
            resized();
            if(viewVisible(showPropertySheet))propertySheet.refreshWaveSelection();
            commands.commandStatusChanged();
        };
        view->loopPreviewChanged=[this,view](const dm::Region& range){
            if(viewVisible(showPropertySheet))propertySheet.previewWaveLoop(*view,range);
        };
        view->showProperties=[this]{setViewVisible(showPropertySheet,true);};
        view->audition=[this,document](engine::WaveClip clip){auditionWaveClip(document,std::move(clip));};
        view->validateEdit=[this,document](const auto& root){std::vector<dm::WaveItem> referring;const auto* id=root.find("guid");for(const auto& owner:documents)if(owner->kind()==dm::Kind::segment)for(const auto& item:dm::inspectWaveItems(owner->root())){bool matches=item.reference.identity&&id&&id->data.size()==16&&*item.reference.identity==producer::formats::readGuid(id->data,0);if(!item.reference.identity&&!item.reference.filename.empty()&&!owner->path().empty()&&!document->path().empty()){const auto resolved=producer::project::resolveReference(owner->path(),item.reference.filename);matches=resolved.path&&*resolved.path==document->path();}if(matches)referring.push_back(item);}desktop::validateWavePlacements(root,referring);};
        view->stopAudition=[this]{stopWaveAudition();};view->insertInPrimary=[this,document](std::size_t begin,std::size_t end){if(!primaryDocument){error("Choose a Primary Segment first.");return;}auto* view=viewFor(primaryDocument);insertWave(primaryDocument,document,view?view->selectedWavePart():std::nullopt,begin,end);};
        workspace.addDocument(view,editorWindowColour,true);
        workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
    }
    bool auditionWaveClip(const std::shared_ptr<ProducerDocument>& document,engine::WaveClip clip,
            std::optional<std::size_t> poolWave={}){
        try{
            if(!audio.stats().outputReady)throw std::runtime_error("No audio output device");
            const WaveAudition next{document,poolWave,audio.auditionPosition().run+1,clip.sampleRate,clip.offset/10000000.0};
            engine::SegmentPlayback preview;
            preview.settings.voiceLimit=playback.voiceLimit;
            preview.settings.clockTime=true;
            preview.settings.referenceLength=static_cast<std::uint64_t>(clip.duration);
            if(clip.loopLength){
                const auto loopBegin=std::llround(clip.loopStart*10000000.0/clip.sampleRate);
                const auto loopEnd=std::llround((std::uint64_t(clip.loopStart)+clip.loopLength)*10000000.0/clip.sampleRate);
                preview.settings.referenceLoopStart=static_cast<std::uint64_t>(loopBegin);
                preview.settings.referenceLoopEnd=static_cast<std::uint64_t>(loopEnd);
                preview.settings.repeats=UINT32_MAX;
            }
            preview.waves.push_back(std::move(clip));
            audio.audition(std::move(preview));
            waveAudition=next;
            return true;
        }catch(const std::exception& e){error(e.what());return false;}
    }
    bool auditionWaveFromStart(const std::shared_ptr<ProducerDocument>& wave,std::optional<std::size_t> poolWave={}){
        if(!transitionRequests.empty()||recordTake)return false;
        try{
            const auto& root=poolWave?dm::dlsWaveAt(wave->root(),*poolWave):wave->root();
            return auditionWaveClip(wave,desktop::auditionWave(root,0,dm::inspectPcm(root).frames,true),poolWave);
        }catch(const std::exception& e){error(e.what());return false;}
    }
    void stopWaveAudition(){
        waveAudition.reset();
        audio.stopAudition();
    }
    bool waveTransportAuditioning() const{
        const auto wave=waveTransport.document.lock();
        return wave&&waveAudition&&waveAudition->document.lock()==wave&&waveAudition->poolWave==waveTransport.poolWave;
    }
    void updateWaveAudition(){
        const auto position=audio.auditionPosition();
        if(waveAudition&&(waveAudition->document.expired()||position.run>waveAudition->run||
           (position.run==waveAudition->run&&!position.active())))waveAudition.reset();
        const auto owner=waveAudition?waveAudition->document.lock():nullptr;
        std::optional<std::size_t> frame;
        if(owner&&position.run==waveAudition->run&&position.active())
            frame=static_cast<std::size_t>((waveAudition->sourceOffset+position.offset)*waveAudition->sampleRate);
        for(int i=0;i<workspace.getNumDocuments();++i)
            if(auto* wave=dynamic_cast<WaveEditor*>(workspace.getDocument(i)))
                wave->setPlaybackFrame(wave->document==owner?frame:std::nullopt);
    }
    struct WaveSource {
        project::DocumentSnapshot snapshot;
        std::shared_ptr<ProducerDocument> document;
        bool inProject;
    };
    WaveSource resolveWaveSource(const ProducerDocument& owner,const dm::CollectionReference& ref) const {
        const auto catalog=desktop::snapshotCatalog(documents);
        project::ContainerResolver container(catalog);
        std::filesystem::path path;
        if(const auto* local=container.dependency(owner.snapshot(),dm::Kind::wave,{ref.identity,ref.filename,{}},owner.path())){
            if(local->isEmbedded())return {*local,{},false};
            path=local->path();
        }
        std::shared_ptr<ProducerDocument> source;
        if(ref.identity)for(const auto& document:documents)
            if(document->kind()==dm::Kind::wave&&dm::objectIdentity(document->root())==ref.identity){
                if(source)throw std::runtime_error("Ambiguous Wave identity in this Project");
                source=document;
            }
        if(source)return {source->snapshot(),source,true};
        if(path.empty()){
            if(ref.filename.empty()||owner.path().empty())throw std::runtime_error("Referenced Wave is not owned by this Project");
            const auto resolved=project::resolveReference(owner.path(),ref.filename);
            if(!resolved.path)throw std::runtime_error("Wave reference: "+resolved.problem);
            path=*resolved.path;
        }
        for(const auto& document:documents)if(!document->path().empty()&&std::filesystem::weakly_canonical(document->path())==path){source=document;break;}
        const bool inProject=bool(source);
        if(!source)source=std::make_shared<ProducerDocument>(ProducerDocument::load(path));
        if(source->kind()!=dm::Kind::wave||(ref.identity&&dm::objectIdentity(source->root())!=ref.identity))
            throw std::runtime_error("Wave reference class or identity mismatch");
        return {source->snapshot(),source,inProject};
    }
    void updateWaveReferenceLoops(const std::shared_ptr<ProducerDocument>& source,
                                  std::optional<dm::WaveLoopRange> loopBeforeDrag={}){
        const auto identity=dm::objectIdentity(source->root());
        for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<Timeline*>(workspace.getDocument(i))){
            auto& cached=view->waveReferenceLoops;
            if(!loopBeforeDrag){
                cached.erase(source);
                continue;
            }
            if(cached.find(source)!=cached.end())continue;
            try{
                const auto items=dm::inspectWaveItems(view->document->root());
                if(std::ranges::any_of(items,[&](const auto& item){
                    if(item.reference.identity&&item.reference.identity!=identity)return false;
                    try{return resolveWaveSource(*view->document,item.reference).document==source;}
                    catch(const std::exception&){return false;}
                }))cached.emplace(source,*loopBeforeDrag);
            }catch(const std::exception&){}
        }
    }
    void openWaveSource(const std::shared_ptr<ProducerDocument>& owner,const dm::WaveItem& item){
        try{
            const auto source=resolveWaveSource(*owner,item.reference);
            if(source.snapshot.isEmbedded())throw std::runtime_error("This Wave is stored inside the Segment Container.");
            if(source.inProject)openDocument(source.document);
            else if(dm::objectIdentity(source.snapshot.root()))addDocument(source.document);
            else throw std::runtime_error("This reference points to raw PCM. Import it as a Wave document before editing.");
        }catch(const std::exception& e){error(e.what());}
    }
    const Timeline::WaveThumbnail* waveThumbnail(const dm::CollectionReference& reference){
        if(!reference.identity)return nullptr;
        std::shared_ptr<ProducerDocument> source;
        for(const auto& candidate:documents)if(candidate->kind()==dm::Kind::wave&&dm::objectIdentity(candidate->root())==reference.identity){
            if(source)return nullptr;
            source=candidate;
        }
        if(!source)return nullptr;
        auto& cached=waveThumbnails[source.get()];
        if(cached.owner.lock()==source&&cached.revision==source->revision())return &cached.data;
        std::erase_if(waveThumbnails,[&](const auto& entry){return entry.first!=source.get()&&entry.second.owner.expired();});
        cached={source,source->revision(),{juce::String(source->name()),{},0,0}};
        try{
            const auto info=dm::inspectPcm(source->root());
            cached.data.frames=info.frames;cached.data.rate=info.sampleRate;
            const auto& pcm=source->root().find("data")->data;
            auto& peaks=cached.data.peaks;
            peaks.resize(std::min<std::size_t>(128,info.frames));
            for(std::size_t i=0;i<peaks.size();++i){
                const auto begin=i*info.frames/peaks.size(),end=(i+1)*info.frames/peaks.size();
                const auto stride=std::max<std::size_t>(1,(end-begin)/256);
                float lo=1,hi=-1;
                for(auto frame=begin;frame<end;frame+=stride)for(unsigned channel=0;channel<info.channels;++channel){
                    const auto at=frame*info.blockAlign+channel*(info.bits/8);
                    const auto sample=info.bits==8?(static_cast<int>(pcm[at])-128)/128.0f:producer::formats::readSigned16(pcm,at)/32768.0f;
                    lo=std::min(lo,sample);hi=std::max(hi,sample);
                }
                peaks[i]={lo,hi};
            }
        }catch(const std::exception&){cached.data.peaks.clear();}
        return &cached.data;
    }
    juce::String projectChannelName(std::uint32_t channel) const {
        if(projectOpen)if(const auto name=dm::findProjectPChannelName(projectSession->project().root(),channel))
            return *name;
        return outputTools.channelName(channel);
    }
    bool showSelectedWaveProperties(Timeline* view,bool focus){
        if(!view||view->selectionKind()!=Timeline::Selection::wave)return false;
        const auto part=view->selectedWavePart();
        if(!part)return false;
        if(view->selectedWaveCount()>1)showWaveItemProperties(view->document,*part,std::nullopt,focus);
        else if(const auto item=view->selectedWave())showWaveItemProperties(view->document,*part,item->address,focus);
        else showWaveTrackProperties(view->document,*part,focus);
        return true;
    }
    void closeWaveItemProperties(){
        if(waveItemSheet)waveItemPage=waveItemSheet->selectedPage();
        if(waveItemWindow)waveItemWindow->clearContentComponent();
        waveItemWindow.reset();
        waveItemSheet.reset();
        waveTrackSheet.reset();
        wavePropertiesEvent.reset();
        wavePropertiesPart.reset();
    }
    template <typename Content>
    void attachWaveProperties(Content& content,const juce::String& caption,bool focus){
        if(propertiesWindow&&propertiesWindow->isVisible())setViewVisible(showPropertySheet,false);
        const bool initial=!waveItemWindow;
        if(initial){
            waveItemWindow=std::make_unique<WaveItemPropertiesWindow>(mainContentView());
            waveItemWindow->closeRequested=[this]{setViewVisible(showPropertySheet,false);};
        }
        waveItemWindow->display(content,ui(caption),mainScreenBounds(),focus);
        commands.commandStatusChanged();
    }
    void showWaveItemProperties(const std::shared_ptr<ProducerDocument>& document,dm::WavePartAddress part,
        std::optional<dm::WaveAddress> event,bool focus=true){
        if(waveItemSheet&&waveItemSheet->document==document&&wavePropertiesPart==part&&wavePropertiesEvent==event){
            if(waveItemWindow->showsNoProperties()){
                waveItemSheet->refreshDocument();
                attachWaveProperties(*waveItemSheet,"Wave Properties",focus);
                return;
            }
            if(focus){
                if(!waveItemWindow->isVisible())waveItemSheet->refreshDocument();
                waveItemWindow->showForSelection(true);
                commands.commandStatusChanged();
            }
            return;
        }
        if(waveItemSheet)waveItemPage=waveItemSheet->selectedPage();
        if(waveItemWindow)waveItemWindow->clearContentComponent();
        waveTrackSheet.reset();
        waveItemSheet=std::make_unique<WaveTrackEditor>(document,part.track,true);
        wavePropertiesPart=part;
        wavePropertiesEvent=event;
        configureWaveTrack(*waveItemSheet,document);
        if(event){
            waveItemSheet->refreshDocument();
            waveItemSheet->selectEvent(*event);
        }else waveItemSheet->showMultipleSelection(part);
        waveItemSheet->selectPage(waveItemPage);
        attachWaveProperties(*waveItemSheet,"Wave Properties",focus);
    }
    void showWaveTrackProperties(const std::shared_ptr<ProducerDocument>& document,dm::WavePartAddress address,bool focus){
        if(waveTrackSheet&&waveTrackSheet->document==document){
            waveTrackSheet->selectPart(address);
            if(waveItemWindow->showsNoProperties()){
                waveTrackSheet->refreshDocument();
                attachWaveProperties(*waveTrackSheet,"Wave Track Properties",focus);
                return;
            }
            if(focus){
                if(!waveItemWindow->isVisible())waveTrackSheet->refreshDocument();
                waveItemWindow->showForSelection(true);
                commands.commandStatusChanged();
            }
            return;
        }
        if(waveItemSheet)waveItemPage=waveItemSheet->selectedPage();
        if(waveItemWindow)waveItemWindow->clearContentComponent();
        waveItemSheet.reset();
        wavePropertiesEvent.reset();
        wavePropertiesPart.reset();
        waveTrackSheet=std::make_unique<WaveTrackProperties>(document,address);
        waveTrackSheet->pchannelName=[this](auto channel){return projectChannelName(channel);};
        if(projectOpen)waveTrackSheet->renamePChannel=[this](auto channel,const auto& name){
            if(projectSession->setPChannelName(channel,name.toStdString()))refresh();
        };
        waveTrackSheet->changed=[this]{refresh();};
        waveTrackSheet->failure=[this](const auto& message){error(message);};
        waveTrackSheet->nativeInputFocusChanged=[this]{commands.commandStatusChanged();};
        waveTrackSheet->closeRequested=[this]{setViewVisible(showPropertySheet,false);};
        waveTrackSheet->commandKey=[this](auto key){return propertiesCommandKey(key);};
        waveTrackSheet->refreshDocument();
        attachWaveProperties(*waveTrackSheet,"Wave Track Properties",focus);
    }
    void openWaveTrack(const std::shared_ptr<ProducerDocument>& document,std::size_t track,std::optional<dm::WaveAddress> selected={}){
        for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<WaveTrackEditor*>(workspace.getDocument(i));view&&view->document==document&&view->track==track){if(selected)view->selectEvent(*selected);workspace.setActiveDocument(view);activeChanged();return;}
        auto* view=new WaveTrackEditor(document,track);
        configureWaveTrack(*view,document);
        view->refreshDocument();
        if(selected)view->selectEvent(*selected);workspace.addDocument(view,editorWindowColour,true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
    }
    void configureWaveTrack(WaveTrackEditor& editor,const std::shared_ptr<ProducerDocument>& document){
        auto* view=&editor;
        view->nativeInputFocusChanged=[this]{commands.commandStatusChanged();};
        view->propertiesCommandKey=[this](auto key){
            if(key.character==0x1b){setViewVisible(showPropertySheet,false);return true;}
            return propertiesCommandKey(key);
        };
        view->catalog=[this]{return documents;};view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
        view->projectName=[this]{return projectOpen?juce::String(projectSession->name()):juce::String{};};
        view->openSource=[this,document](const auto& item){openWaveSource(document,item);};
        view->describeSource=[this,document](const auto& item)->std::optional<WaveTrackEditor::SourceInfo>{
            try{
                const auto source=resolveWaveSource(*document,item.reference);
                const auto name=source.document?source.document->name():item.reference.filename;
                const auto& root=source.snapshot.root();
                auto loop=dm::waveSourceLoop(root);
                if(source.document)if(const auto* timeline=viewFor(document)){
                    const auto found=timeline->waveReferenceLoops.find(source.document);
                    if(found!=timeline->waveReferenceLoops.end())
                        loop=found->second.start==found->second.end?std::nullopt:std::optional(found->second);
                }
                return WaveTrackEditor::SourceInfo{name.empty()?"Embedded Wave":name,dm::inspectPcm(root),loop};
            }catch(const std::exception&){return std::nullopt;}
        };
        view->partStructureChanged=[this,document]{if(auto* timeline=viewFor(document))timeline->clearSelection();};
        const auto loopItem=[](const dm::WaveItem& item){
            return WaveLoopItem{item.address.track,item.address.part,item.address.item,item.reference.identity,item.reference.filename};
        };
        view->hasSessionLoopRange=[this,document,loopItem](const dm::WaveItem& item){
            const auto ranges=sessionLoopRanges.find(document.get());
            if(ranges==sessionLoopRanges.end())return false;
            const auto range=ranges->second.find(loopItem(item));
            return range!=ranges->second.end()&&item.designLoop==range->second;
        };
        view->rememberSessionLoopRange=[this,document,loopItem](const dm::WaveItem& item){
            sessionLoopRanges[document.get()].insert_or_assign(loopItem(item),dm::WaveLoopRange{item.loopStart,item.loopEnd});
        };
        view->validateEdit=[this,document](const auto& root){validateWaveEdit(root,document->path());};
        view->insertWave=[this,document](const auto& wave,dm::WavePartAddress at){try{insertWave(document,wave,at,0,dm::inspectPcm(wave->root()).frames);}catch(const std::exception& e){error(e.what());}};
    }
    void validateWaveEdit(const producer::formats::Chunk& root,const std::filesystem::path& path) const {
        auto waves=desktop::segmentWaves(root,path,documents,UINT32_MAX);
        const auto segment=dm::inspectSegment(root);
        (void)producer::engine::RenderPlan::compile({},producer::music::TempoMap(segment.tempos),segment.length,48000,{}, {},{}, {},std::move(waves.clips));
    }
    void insertEmptyWave(const std::shared_ptr<ProducerDocument>& owner,dm::WavePartAddress part,
        std::uint32_t layer,std::uint32_t mask,producer::music::Tick tick){
        dm::WaveAddress address{part.track,part.part,0};
        owner->apply("Insert Empty Wave",[&](auto& root){
            address.item=dm::insertEmptyWaveItem(root,part,tick,mask);
            if(layer)dm::setWaveItemLayer(root,address,layer);
        });
        refresh();
        if(auto* view=viewFor(owner))view->selectWave(address);
        showWaveItemProperties(owner,part,address);
    }
    void showAddWavePart(const std::shared_ptr<ProducerDocument>& owner,std::size_t track){
        if(addWavePartDialog&&addWavePartDialog->active())return;
        std::set<std::uint32_t> occupied;
        for(const auto& part:dm::inspectWaveParts(owner->root()))if(part.address.track==track)occupied.insert(part.settings.pchannel);
        auto create=[this,owner,track](auto channel){
            dm::WavePartAddress inserted;
            owner->apply("Add Wave Part",[&](auto& root){
                inserted=dm::addWavePart(root,track,{channel});
            });
            refresh();
            if(auto* view=viewFor(owner))view->revealWavePart(inserted);
        };
        auto focusEditor=[safe=Reference(this),owner]{
            if(safe)if(auto* view=safe->viewFor(owner))view->focusEditor();
        };
        addWavePartDialog=std::make_unique<desktop::AddWavePartWindow>(std::move(occupied),
            [this](auto channel){return projectChannelName(channel).toStdString();},std::move(create));
        if(!addWavePartDialog->show(mainContentView(),std::move(focusEditor)))addWavePartDialog.reset();
    }
    void insertWave(const std::shared_ptr<ProducerDocument>& owner,const std::shared_ptr<ProducerDocument>& wave,std::optional<dm::WavePartAddress> target,
        std::size_t begin,std::size_t end,std::uint32_t layer=0,std::optional<std::uint32_t> selectedMask={},
        std::optional<producer::music::Tick> dropTick={}){
        try{
            const auto info=dm::inspectPcm(wave->root());if(begin>=end||end>info.frames)throw std::runtime_error("Select a nonempty Wave frame range");
            const auto loop=begin==0&&end==info.frames?dm::waveSourceLoop(wave->root()):std::nullopt;
            const auto& segment=owner->segment();
            const producer::music::TempoMap tempo(segment.tempos);
            const auto tick=std::clamp<producer::music::Tick>(dropTick.value_or(cursorFor(owner)),0,segment.length);
            dm::WaveAddress inserted;
            bool musicTimeDrop=false;
            owner->apply("Insert Wave",[&](auto& root){
                if(!target){
                    std::size_t track=SIZE_MAX;
                    for(const auto& t:segment.tracks)if(t.classId==dm::waveTrackClass){track=t.index;break;}
                    if(track==SIZE_MAX)track=dm::addWaveTrack(root);
                    const auto parts=dm::inspectWaveParts(root);
                    const auto first=std::find_if(parts.begin(),parts.end(),[&](const auto& part){return part.address.track==track;});
                    target=first==parts.end()?dm::addWavePart(root,track):first->address;
                }
                const auto parts=dm::inspectWaveParts(root);
                const auto part=std::find_if(parts.begin(),parts.end(),[&](const auto& value){return value.address==*target;});
                if(part==parts.end())throw std::runtime_error("Choose a Wave Part before inserting an event");
                const auto clock=part->clockTime;
                musicTimeDrop=dropTick.has_value()&&!clock;
                const auto secondsEnd=tempo.seconds(tick)+(end-begin)/double(info.sampleRate);
                dm::WavePlacement p;
                p.time=clock?tempo.sample(tick,10000000):tick;
                p.offset=static_cast<std::int64_t>(std::llround(begin*10000000.0/info.sampleRate));
                p.duration=clock?static_cast<std::int64_t>(std::llround((end-begin)*10000000.0/info.sampleRate)):std::max<producer::music::Tick>(1,tempo.ticks(secondsEnd)-tick);
                const auto mask=part->settings.variations;
                const auto variation=mask&manualWaveMask(selectedWaveVariation);
                const auto memberships=selectedMask.value_or(variation?variation:mask&(0u-mask));
                std::optional<std::int32_t> logical;
                if(musicTimeDrop){
                    const auto meter=dm::trackMeter(segment,target->track);
                    const auto beat=meter.boundaryAtOrBefore(tick,producer::music::Pulse::beat);
                    logical=static_cast<std::int32_t>(std::clamp<producer::music::Tick>(beat,0,INT32_MAX));
                }
                inserted={target->track,target->part,
                    dm::insertWaveItem(root,target->track,target->part,wave->root(),p,memberships,loop,logical)};
                if(layer)dm::setWaveItemLayer(root,inserted,layer);
                auto length=tempo.ticks(secondsEnd);if(tempo.seconds(length)<secondsEnd)++length;
                if(length>segment.length)dm::setSegmentSettings(root,{length,segment.start,segment.loopStart,segment.loopEnd,segment.repeats});
                validateWaveEdit(root,owner->path());
            });
            refresh();
            if(selectedMask){
                if(auto* view=viewFor(owner)){
                    if(dropTick){
                        if(!musicTimeDrop)view->cursor=tick;
                        workspace.setActiveDocument(view);
                    }
                    view->selectWave(inserted);
                    if(musicTimeDrop){
                        waveTransport={};
                        if(primaryDocument!=owner||primaryStyle)setPrimary(owner);
                        else updatePrimaryCaption();
                        selectTreeDocument(owner);
                        setPropertyDocument(owner,true);
                        refreshProperties();
                        commands.commandStatusChanged();
                    }
                }
            }
            else openWaveTrack(owner,inserted.track,inserted);
        }catch(const std::exception& e){error(e.what());}
    }
    void chooseHalionProgram(const dm::BandInstrument& instrument,desktop::HalionProgramSelected selected){
        if(!canChooseHalionProgram(instrument.pchannel)||(halionProgramBrowser&&halionProgramBrowser->active()))return;
        try{
            std::vector<dm::HalionProgramReference> used;
            std::bitset<16> usedChannels;
            const auto use=[&](std::uint32_t channel){if(channel<usedChannels.size())usedChannels.set(channel);};
            const auto collect=[&](auto&& visit,const producer::formats::Chunk& node)->void{
                if(dm::kind(node)==dm::Kind::band){
                    for(const auto& entry:dm::inspectBand(node).instruments){
                        if((entry.flags&1u)&&!entry.collection)use(entry.pchannel);
                        if(entry.halionProgram&&std::ranges::find(used,*entry.halionProgram)==used.end())
                            used.push_back(*entry.halionProgram);
                    }
                    return;
                }
                for(const auto& child:node.children)if(!child.children.empty())visit(visit,child);
            };
            for(const auto& document:documents){
                collect(collect,document->root());
                if(document->kind()!=dm::Kind::segment)continue;
                const auto& segment=document->segment();
                for(const auto& note:segment.notes)use(note.note.channel);
                for(const auto& event:segment.midi)use(event.message.channel);
                for(const auto& curve:segment.curves)use(curve.curve.channel);
            }
            auto* owner=propertiesHasFocus()?propertiesWindow->contentView():mainContentView();
            halionProgramBrowser=std::make_unique<desktop::HalionProgramBrowser>();
            const auto product=*pluginInstruments->defaultHalion();
            if(!halionProgramBrowser->show(owner,instrument.pchannel,product,pluginInstruments->gmSounds(instrument.pchannel),
                instrument.halionProgram,std::move(used),*viewSettings,
                [safe=Reference(this),session=std::weak_ptr(projectSession),channel=instrument.pchannel,usedChannels](
                    const auto& reference,int gmNumber,auto result){
                    if(!safe||session.lock()!=safe->projectSession||!safe->pluginInstruments)return;
                    const auto* segment=safe->primaryDocument?&safe->primaryDocument->segment():nullptr;
                    safe->pluginInstruments->auditionHalionProgram(channel,usedChannels,segment,reference,gmNumber,std::move(result));
                },[safe=Reference(this)](bool close){
                    if(safe&&safe->pluginInstruments)safe->pluginInstruments->stopHalionAudition(close);
                },
                [safe=Reference(this),session=std::weak_ptr(projectSession),selected=std::move(selected)](const auto& reference,int gmNumber){
                    if(!safe||session.lock()!=safe->projectSession)return false;
                    try{selected(reference,gmNumber);return true;}
                    catch(const std::exception& e){safe->error(e.what());return false;}
                }))halionProgramBrowser.reset();
        }catch(const std::exception& e){error(e.what());}
    }
    void showAssignHalion(const std::shared_ptr<ProducerDocument>& owner,dm::BandAddress address,std::size_t row){
        try{
            const auto current=dm::inspectBand(dm::bandAt(owner->root(),address)).instruments.at(row);
            chooseHalionProgram(current,[this,owner,address,row,revision=owner->revision()](auto reference,int gmNumber){
                if(owner->revision()!=revision)throw std::runtime_error("The Band changed. Reopen the instrument menu.");
                owner->apply("Choose HALion Program",[&](auto& root){
                    auto& band=dm::bandAt(root,address);
                    auto value=dm::inspectBand(band).instruments.at(row);
                    desktop::setHalionBandProgram(value,std::move(reference),gmNumber);
                    dm::changeBandInstrument(band,row,value);
                });
                refresh();
            });
        }catch(const std::exception& e){error(e.what());}
    }
    void showAssignDls(const std::shared_ptr<ProducerDocument>& owner,dm::BandAddress address,std::size_t row){
        try {
            const auto& band=dm::bandAt(owner->root(),address);
            const auto current=dm::inspectBand(band).instruments.at(row);
            const auto identity=dm::objectIdentity(band);
            chooseDlsInstrument(current.patch,[this,owner,address,row,identity,channel=current.pchannel](
                    const auto& collection,std::size_t instrument){
                owner->apply("Assign DLS Instrument",[&](auto& root){
                    auto& target=dm::bandAt(root,address);
                    if(dm::objectIdentity(target)!=identity||dm::inspectBand(target).instruments.at(row).pchannel!=channel)
                        throw std::runtime_error("The selected PChannel changed. Reopen Choose DLS Instrument.");
                    dm::assignBandCollection(target,row,collection,instrument);
                });
                refresh();
            });
        }catch(const std::exception& e){error(e.what());}
    }
    void chooseDlsInstrument(std::uint32_t patch,Timeline::DlsInstrumentSelected selected){
        if(dlsInstrumentDialog&&dlsInstrumentDialog->active())return;
        std::vector<std::shared_ptr<ProducerDocument>> collections;
        std::vector<std::string> names;
        for(const auto& document:documents)if(document->kind()==dm::Kind::dls){
            collections.push_back(document);
            names.push_back(document->name());
        }
        const bool ownProperties=propertiesHasFocus();
        auto* owner=ownProperties?propertiesWindow->contentView():mainContentView();
        const auto parentBounds=ownProperties?propertiesWindow->screenContentBounds():mainScreenBounds();
        const auto monitor = windowWorkArea(owner);
        const auto bounds=IntRect{desktop::DlsInstrumentWindow::width,desktop::DlsInstrumentWindow::height}
            .withCentre(parentBounds.getCentre()).constrainedWithin(monitor.reduced(12));
        const desktop::sequence::Rect placement{static_cast<float>(bounds.getX()),static_cast<float>(bounds.getY()),
            static_cast<float>(bounds.getWidth()),static_cast<float>(bounds.getHeight())};
        dlsInstrumentDialog=std::make_unique<desktop::DlsInstrumentWindow>(std::move(names),patch,[collections](std::size_t index){
            std::vector<desktop::DlsInstrumentWindow::Instrument> choices;
            for(auto& instrument:dm::inspectDls(collections.at(index)->root()).instruments){
                const auto height=producerJapaneseTextHeight(juce::String(instrument.name),11,13);
                choices.push_back({instrument.index,instrument.bank,instrument.program,std::move(instrument.name),height});
            }
            return choices;
        });
        if(!dlsInstrumentDialog->show(owner,placement,
            [safe=Reference(this),selected=std::move(selected),collections=std::move(collections)]
            (std::optional<desktop::DlsInstrumentWindow::Selection> choice){
                if(!safe||!choice)return;
                try{selected(collections.at(choice->collection)->root(),choice->instrument);}
                catch(const std::exception& e){safe->error(e.what());}
            })){
            dlsInstrumentDialog.reset();
        }
    }
    void beginTreeRename(const std::shared_ptr<ProducerDocument>& document,bool physical){
        const auto found=treeDocuments.find(document.get());
        if(found==treeDocuments.end())return;
        auto* row=physical?static_cast<ProjectItem*>(found->second->getParentItem()):found->second;
        tree.scrollToKeepItemVisible(row);
        const auto session=std::weak_ptr(projectSession);
        tree.beginRename(row->renameBounds(),physical?documentFileName(*document):juce::String(document->name()),
            [safe=Reference(this),session,document,physical](const juce::String& name){
                if(!safe||safe->projectSession!=session.lock()||
                    std::ranges::find(safe->documents,document)==safe->documents.end())return;
                try{
                    if(physical&&document->kind()==dm::Kind::segment)
                        safe->projectSession->renameSegmentFile(*document,name.toStdString());
                    else if(physical){
                        if(name.isEmpty()||name.startsWithChar('.')||name.containsAnyOf("/\\:<>|?*\""))
                            throw std::runtime_error("Enter a valid file name");
                        const juce::File file(document->path().string());
                        const auto extension=file.getFileExtension();
                        const auto requested=juce::File::createFileWithoutCheckingPath(name).getFileExtension();
                        if(requested.isNotEmpty()&&!requested.equalsIgnoreCase(extension))
                            throw std::runtime_error(("Keep the "+extension+" extension").toStdString());
                        const auto filename=requested.isEmpty()?name+extension:name;
                        safe->projectSession->moveProjectPath(document->path(),file.getSiblingFile(filename).getFullPathName().toStdString());
                    }else if(document->kind()==dm::Kind::segment){
                        if(!document->renameSegment(name.toStdString()))return;
                    }else{
                        if(name.isEmpty())throw std::runtime_error("Enter a document name");
                        if(name.toStdString()==document->name()||!document->apply("Rename Document",[&](auto& root){
                            dm::setDocumentName(root,name.toStdString());
                        }))return;
                    }
                    safe->refresh();
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    bool referencedByFrontSegment(const std::shared_ptr<ProducerDocument>& candidate) const {
        const auto source=active();
        if(!source||source==candidate||source->kind()!=dm::Kind::segment)return false;
        return std::ranges::any_of(source->segment().triggers,[&](const auto& track){
            return std::ranges::any_of(track.events,[&](const auto& event){
                return projectSession->segmentTriggerTarget(*source,event)==candidate;
            });
        });
    }
    ProjectTreeSort projectTreeSort() const {
        const auto value=viewSettings->getValue("project-tree-sort");
        if(value=="type")return ProjectTreeSort::fileType;
        if(value=="size")return ProjectTreeSort::fileSize;
        return ProjectTreeSort::filename;
    }
    void showTreeElementRename(const std::shared_ptr<ProducerDocument>& document,const juce::String& name,
            std::function<void(producer::formats::Chunk&,const std::string&)> edit) {
        showTextEntry(renameTreeItemName,name,
            [safe=Reference(this),session=std::weak_ptr(projectSession),
                document,revision=document->revision(),edit=std::move(edit)](std::optional<juce::String> entered){
                if(!entered||!safe||session.lock()!=safe->projectSession||document->revision()!=revision||
                   std::ranges::find(safe->documents,document)==safe->documents.end())return;
                const auto value=entered->trim();
                if(value.isEmpty()){safe->error("Enter a name");return;}
                try{
                    if(document->apply("Rename Tree Item",[&](auto& root){edit(root,value.toStdString());}))safe->refresh();
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void addTreeOpenAndRename(ProjectItem& item,const std::shared_ptr<ProducerDocument>& document,
            const juce::String& name,std::function<void(producer::formats::Chunk&,const std::string&)> edit,
            bool showOpen=true) {
        item.rename=documentMenuAction(document,[document,name,edit=std::move(edit)](Main& main){
            main.showTreeElementRename(document,name,edit);
        },document->revision());
        if(showOpen)item.useOpenMenu();
        const auto populate=std::move(item.populateMenu);
        item.populateMenu=[populate,rename=item.rename](auto& menu){
            if(populate)populate(menu);
            menu.addItem(TRANS("Rename..."),rename);
            menu.addSeparator();
        };
    }
    void addTreeBandMenu(ProjectItem& item,const std::shared_ptr<ProducerDocument>& document,
            dm::BandAddress address,const juce::String& name) {
        addTreeOpenAndRename(item,document,name,[address](auto& root,const auto& value){
            dm::setDocumentName(dm::bandAt(root,address),value);
        });
        item.showProperties=documentMenuAction(document,[document,address](Main& main){
            main.setPropertyDocument(document,true);
            main.propertyBand=address;
            main.propertyInstrument=0;
            main.setViewVisible(showPropertySheet,true);
            main.refreshProperties();
        },document->revision());
    }
    void populateTreeFileMenu(desktop::MenuModel& menu,const std::shared_ptr<ProducerDocument>& document,
            bool copyPending,bool canRename) {
        const bool loaded=copyPending||document->dirty()||rootEditor(document)||
            (document->kind()==dm::Kind::segment&&referencedByFrontSegment(document));
        const bool coordinated=projectSession->needsCoordinatedSave(*document);
        const auto path=document->path().empty()?juce::File{}:juce::File(document->path().string());
        const auto folder=treeDocumentFolder(*document);
        const auto source=juce::var(new ProjectTreeDrag(document,true));
        const bool canCut=canCutTreePath(source);
        const auto save=[this,document](bool as){
            return documentMenuAction(document,[document,as](Main& main){
                if(main.flushScripts())main.saveDocumentFromCommand(document,as);
            });
        };
        menu.addItem(loaded?ui("Save %s",documentFileName(*document)):TRANS("Save"),loaded,false,save(false));
        menu.addItem(TRANS("Save As..."),loaded&&!coordinated,false,save(true));
        menu.addItem(TRANS("Revert to Saved"),loaded&&path!=juce::File{}&&!coordinated,false,
            documentMenuAction(document,[document](Main& main){
                if(main.flushScripts())main.confirmTreeRevert(document);
            }));
        menu.addSeparator();
        menu.addItem(TRANS("Runtime Save As..."),loaded&&canExportRuntime(document),false,
            documentMenuAction(document,[document](Main& main){main.exportRuntimeDocument(document);}));
        menu.addSeparator();
        menu.addItem(TRANS("Cut"),canCut,false,documentMenuAction(document,[source](Main& main){main.copyTreePath(source,true);}));
        menu.addItem(TRANS("Copy"),documentMenuAction(document,[source](Main& main){main.copyTreePath(source,false);}));
        addTreePasteItem(menu,folder);
        menu.addSeparator();
        menu.addItem(TRANS("Delete"),path!=juce::File{},false,documentMenuAction(document,[path](Main& main){main.confirmTreeDelete(path);}));
        menu.addItem(TRANS("Rename..."),canRename,false,
            documentMenuAction(document,[document](Main& main){main.beginTreeRename(document,true);}));
        menu.addSeparator();
    }
    void addProjectCreationItems(desktop::MenuModel& menu,const juce::File& folder) {
        menu.addItem(TRANS("New..."),projectMenuAction([folder](Main& main){main.showNewFiles(folder);}));
        menu.addItem(TRANS("Insert Files..."),projectMenuAction([folder](Main& main){main.chooseInsertProjectFiles(folder);}));
        menu.addSeparator();
        menu.addItem(TRANS("New Folder"),projectMenuAction([folder](Main& main){main.createProjectFolder(folder);}));
        menu.addSeparator();
        desktop::MenuModel imports;
        imports.addItem(TRANS("MIDI File(s) as Segment(s)..."),projectMenuAction([folder](Main& main){main.chooseProjectImport(ProjectImport::midi,folder);}));
        imports.addItem(TRANS("Wave File(s) as Segment(s)..."),projectMenuAction([folder](Main& main){main.chooseProjectImport(ProjectImport::wave,folder);}));
        imports.addItem(TRANS("Wave File(s) as Segment Variation(s)..."),projectMenuAction([folder](Main& main){main.chooseProjectImport(ProjectImport::variations,folder);}));
        imports.addItem(TRANS("IMA Section File as Segment..."),false,false,{});
        menu.addSubMenu(TRANS("Import"),imports);
    }
    void addProjectSortAndProperties(desktop::MenuModel& menu) {
        desktop::MenuModel sort;
        const auto addSort=[&,current=projectTreeSort()](const char* label,ProjectTreeSort order,const char* key){
            sort.addItem(TRANS(label),true,current==order,projectMenuAction([key](Main& main){
                main.viewSettings->setValue("project-tree-sort",key);
                main.refreshTree();
            }));
        };
        addSort("by Filename",ProjectTreeSort::filename,"name");
        addSort("by File Type",ProjectTreeSort::fileType,"type");
        addSort("by File Size",ProjectTreeSort::fileSize,"size");
        menu.addSubMenu(TRANS("Sort Tree"),sort);
        menu.addSeparator();
        menu.addItem(TRANS("Properties"),projectMenuAction([](Main& main){
            main.useProjectProperties();
            main.setViewVisible(showPropertySheet,true);
        }));
    }
    void populateProjectMenu(desktop::MenuModel& menu) {
        const auto name=juce::String(projectSession->name());
        addProjectCreationItems(menu,{});
        menu.addSeparator();
        menu.addItem(ui("Save %s",name),projectMenuAction([](Main& main){main.saveProjectFromCommand();}));
        menu.addItem(ui("Duplicate %s...",name),projectMenuAction([](Main& main){main.chooseDuplicateProject();}));
        menu.addItem(ui("Close %s",name),projectMenuAction([](Main& main){main.confirmProjectClose([&main]{main.replaceProject(nullptr);},ProjectAction::close);}));
        menu.addSeparator();
        addTreePasteItem(menu,{});
        menu.addSeparator();
        menu.addItem(TRANS("Delete"),projectMenuAction([](Main& main){main.confirmProjectDelete();}));
        menu.addItem(TRANS("Rename..."),projectMenuAction([](Main& main){main.beginProjectRename();}));
        menu.addSeparator();
        addProjectSortAndProperties(menu);
    }
    void populateFolderMenu(desktop::MenuModel& menu,const juce::File& folder) {
        addProjectCreationItems(menu,folder);
        menu.addSeparator();
        const auto source=juce::var(new ProjectFolderDrag(folder));
        menu.addItem(TRANS("Cut"),canCutTreePath(source),false,
            projectMenuAction([source](Main& main){main.copyTreePath(source,true);}));
        menu.addItem(TRANS("Copy"),projectMenuAction([source](Main& main){main.copyTreePath(source,false);}));
        addTreePasteItem(menu,folder);
        menu.addSeparator();
        menu.addItem(TRANS("Delete"),projectMenuAction([folder](Main& main){main.confirmTreeDelete(folder);}));
        menu.addItem(TRANS("Rename..."),projectMenuAction([folder](Main& main){main.beginFolderRename(folder);}));
        menu.addSeparator();
        addProjectSortAndProperties(menu);
    }
    void addProjectFoldersBelow(const juce::File& folder) {
        const auto base=projectDirectory();
        for(const auto& child:folder.findChildFiles(juce::File::findDirectories|juce::File::ignoreHiddenFiles,false))
            if(!child.isSymbolicLink())projectFolderRow(child.getRelativePathFrom(base).toStdString());
    }
    ProjectItem* projectFolderRow(const std::filesystem::path& relative) {
        if(relative.empty()||relative=="."||*relative.begin()=="..")return rootItem;
        if(const auto found=treeFolders.find(relative);found!=treeFolders.end())return found->second;
        auto* parent=projectFolderRow(relative.parent_path());
        const auto path=projectDirectory().getChildFile(relative.generic_string());
        auto* row=new ProjectItem(relative.filename().string(),{},[this]{
            if(updating)return;
            useProjectProperties();refreshProperties();commands.commandStatusChanged();
        },"folder-"+juce::String(relative.generic_string()));
        row->setGlyph(ProjectItem::Glyph::folder);
        row->projectFolder=path;
        row->dragDescription=juce::var(new ProjectFolderDrag(path));
        row->producerPopupWidth=110;
        row->populateMenu=[this,path](auto& menu){populateFolderMenu(menu,path);};
        row->rename=[this,path]{beginFolderRename(path);};
        if(path.getNumberOfChildFiles(juce::File::findDirectories|juce::File::ignoreHiddenFiles)>0)
            row->loadChildren=[this,path,row]{addProjectFoldersBelow(path);row->sortChildren(projectTreeSort());};
        treeFolders.emplace(relative,row);
        parent->addSubItem(row);
        return row;
    }
    void refreshTree(){
        tree.cancelRename();
        ++triggerChoicesRevision;
        refreshTransportAudioPathChoices();
        const auto openness=tree.getOpennessState(true);const bool wasUpdating=updating;updating=true;
        treeDocuments.clear();treeStylePatterns.clear();treeFolders.clear();
        secondaryCandidates.clear();
        tree.setRootItem(nullptr);
        projectTreeRoot=std::make_unique<ProjectItem>(juce::String(projectSession->name())+(projectSession->dirty()?" *":""),
            std::function<void()>{},[this]{
                if(updating)return;
                useProjectProperties();refreshProperties();commands.commandStatusChanged();
            },"project");
        rootItem=projectTreeRoot.get();
        rootItem->setGlyph(ProjectItem::Glyph::project);
        rootItem->projectFolder=projectDirectory();
        rootItem->populateMenu=[this](auto& menu){populateProjectMenu(menu);};
        rootItem->rename=[this]{beginProjectRename();};
        const auto sort=projectTreeSort();
        const auto directory=projectDirectory();
        if(directory!=juce::File{}&&projectOpen)addProjectFoldersBelow(directory);
        for(const auto& entry:projectSession->entries()){
            const auto& document=entry.document;
            if(!document){
                const auto detail=entry.storedReference+"\n"+entry.problem;
                const auto key="unavailable-"+juce::String(static_cast<juce::int64>(entry.reference.value_or(0)));
                auto* item=new ProjectItem(juce::String(entry.storedReference)+" (Unavailable)",
                    [this,reference=entry.reference,detail]{
                        if(!reference){error(detail);return;}
                        // Retry after the item callback unwinds because recovery can rebuild the Tree.
                        juce::MessageManager::callAsync([safe=Reference(this),
                            session=std::weak_ptr(projectSession),reference=*reference]{
                            if(safe&&session.lock()==safe->projectSession)safe->openProjectReference(reference);
                        });
                    },{},key);
                item->tooltip=detail;
                item->useOpenMenu();
                const auto reference=juce::File::createFileWithoutCheckingPath(juce::String(entry.storedReference).replaceCharacter('\\','/'));
                item->fileExtension=reference.getFileExtension();
                rootItem->addSubItem(item);
                continue;
            }
            const auto key=juce::String::toHexString(static_cast<juce::int64>(reinterpret_cast<std::uintptr_t>(document.get())));
            const auto fileName=documentFileName(*document)+(document->dirty()?" *":"");
            const bool isSegment=document->kind()==dm::Kind::segment;
            const bool isDls=document->kind()==dm::Kind::dls;
            const bool isWave=document->kind()==dm::Kind::wave;
            const bool isStyle=document->kind()==dm::Kind::style;
            const bool isChordMap=document->kind()==dm::Kind::chordMap;
            const bool isScript=document->kind()==dm::Kind::script;
            auto selectFile=[this,document,isSegment]{
                if(updating)return;
                if(!isSegment)setPropertyDocument(document,true);
                fileProperties=document;
                refreshProperties();commands.commandStatusChanged();
            };
            auto* file=new ProjectItem(fileName,[this,document,isDls,isWave,isChordMap,isSegment]{
                if(isWave){openTreeDocument(document);return;}
                if(isDls||isChordMap){
                    if(const auto found=treeDocuments.find(document.get());found!=treeDocuments.end()){
                        auto* child=found->second;
                        child->getParentItem()->setOpen(true);
                        if(isDls)child->setOpen(true);
                        child->setSelected(true,true);
                        tree.scrollToKeepItemVisible(child);
                    }
                    return;
                }
                if(!rootEditor(document)){
                    if(isSegment&&referencedByFrontSegment(document)){
                        selectTreeDocument(document,juce::sendNotificationSync);
                        return;
                    }
                    openTreeDocument(document);
                    return;
                }
                if(const auto found=treeDocuments.find(document.get());found!=treeDocuments.end()){
                    auto* parent=found->second->getParentItem();
                    parent->setOpen(!parent->isOpen());
                }
            },std::move(selectFile),"file-"+key);
            file->fileExtension=juce::File::createFileWithoutCheckingPath(documentFileName(*document)).getFileExtension();
            auto* parent=rootItem;
            if(!document->path().empty())file->fileSize=juce::File(document->path().string()).getSize();
            if(const auto containing=treeDocumentFolder(*document);containing!=juce::File{}&&containing!=directory)
                parent=projectFolderRow(containing.getRelativePathFrom(directory).toStdString());
            parent->addSubItem(file);
            auto* item=new ProjectItem(isStyle?styleDisplayName(*document):juce::String(document->name()),
                [this,document,isDls,isChordMap]{
                    if(isDls){openDls(document)->openCollection();activeChanged();}
                    else {
                        openTreeDocument(document);
                        if(isChordMap&&tree.presentationVisible())tree.focusTree();
                    }
                },[this,document]{
                    if(updating)return;
                    setPropertyDocument(document,true);
                    propertyBand=document->kind()==dm::Kind::band?std::optional(dm::BandAddress{}):std::nullopt;
                    propertyInstrument=0;
                    if(document->kind()==dm::Kind::segment){
                        chordMapTransport.reset();
                        waveTransport={};
                        if(primaryDocument!=document||primaryStyle)setPrimary(document);
                        else updatePrimaryCaption();
                    }else if(document->kind()==dm::Kind::wave){
                        chordMapTransport.reset();
                        primaryStyle.reset();
                        waveTransport={document,{}};
                        updatePrimaryCaption();
                        if(waveItemWindow&&waveItemWindow->isVisible()){
                            waveItemWindow->hide();
                            setViewVisible(showPropertySheet,true,false);
                        }
                    }else if(document->kind()==dm::Kind::chordMap){
                        primaryStyle.reset();
                        waveTransport={};
                        chordMapTransport=document;
                        updatePrimaryCaption();
                    }
                    refreshProperties();commands.commandStatusChanged();
                },"document");
            item->showProperties=[safe=Reference(this)]{
                if(safe){safe->setViewVisible(showPropertySheet,true);safe->refreshProperties();}
            };
            const auto glyph=ProjectItem::glyphFor(document->kind());
            file->setGlyph(glyph);
            item->setGlyph(glyph);
            if(isSegment)file->openWithReturn=[this,document]{openTreeDocument(document);};
            const auto path=document->path().empty()?juce::File{}:juce::File(document->path().string());
            const bool canRename=entry.reference&&path!=juce::File{}&&
                (isSegment||path.isAChildOf(directory));
            if(canRename)file->rename=documentMenuAction(document,[document](Main& main){main.beginTreeRename(document,true);});
            item->rename=documentMenuAction(document,[document](Main& main){main.beginTreeRename(document,false);});
            item->populateMenu=[rename=item->rename](auto& menu){menu.addItem(TRANS("Rename..."),rename);};
            file->showProperties=documentMenuAction(document,[document](Main& main){
                main.setPropertyDocument(document,true);
                main.fileProperties=document;
                main.setViewVisible(showPropertySheet,true);
                main.refreshProperties();
            });
            file->producerPopupWidth=135;
            file->populateMenu=[this,document,copy=entry.segmentCopyPending,canRename](auto& menu){
                populateTreeFileMenu(menu,document,copy,canRename);
            };
            file->addSubItem(item);
            file->dragDescription=juce::var(new ProjectTreeDrag(document,true));
            item->dragDescription=juce::var(new ProjectTreeDrag(document,false));
            treeDocuments.emplace(document.get(),item);
            if(document->kind()==dm::Kind::dls)addDlsTreeItems(*item,document);
            if(document->kind()==dm::Kind::segment){
                secondaryCandidates.push_back({{document,{}},segmentChoiceName(*document)});
            }
            if(isSegment){
                for(const auto& event:document->segment().bands){
                    const auto address=event.address;
                    auto* band=new ProjectItem(event.band.name,[this,document,address]{openBand(document,address);},
                        [this,document,address]{
                            if(updating)return;
                            setPropertyDocument(document);propertyBand=address;propertyInstrument=0;
                            refreshProperties();commands.commandStatusChanged();
                        },"band-"+juce::String(address.track)+"-"+juce::String(address.event));
                    band->setGlyph(ProjectItem::Glyph::band);
                    addTreeBandMenu(*band,document,address,event.band.name);
                    item->addSubItem(band);
                }
                for(const auto& track:document->segment().tracks)if(track.classId==dm::waveTrackClass){
                    const auto at=track.index;
                    auto* wave=new ProjectItem(ui("Wave Track")+" "+juce::String(at+1),
                        [this,document,at]{openWaveTrack(document,at);},{},"wave-track-"+juce::String(at));
                    wave->setGlyph(ProjectItem::Glyph::wave);
                    wave->useOpenMenu();
                    wave->showProperties=documentMenuAction(document,[document,at](Main& main){
                        main.showWaveTrackProperties(document,{at,0},true);
                    },document->revision());
                    item->addSubItem(wave);
                }
            }
            using ContainerLocation=ObjectGraphEditor::Location;
            using GraphLocation=ToolGraphEditor::Location;
            const auto addContainer=[&](ProjectItem* parent,const juce::String& label,ContainerLocation place,
                                        juce::String key={}){
                auto* child=new ProjectItem(label,[this,document,place]{openObjectGraph(document,place);},
                    [this,document]{
                        if(updating)return;
                        setPropertyDocument(document,true);
                        embeddedContainerProperties=true;
                        refreshProperties();commands.commandStatusChanged();
                    },key.isEmpty()?label:key);
                child->rename=documentMenuAction(document,[document,label](Main& main){
                    main.showTreeElementRename(document,label,[](auto& root,const auto& value){
                        if(auto* content=root.find("RIFF","DMCN"))dm::setDocumentName(*content,value);
                    });
                },document->revision());
                child->setGlyph(ProjectItem::Glyph::container);
                parent->addSubItem(child);
                return child;
            };
            const auto addToolGraph=[&](ProjectItem* parent,const producer::formats::Chunk& owner,GraphLocation place){
                if(const auto* graph=owner.find("RIFF","DMTG")){
                    juce::String name="ToolGraph",label=name;
                    try{
                        name=dm::documentName(*graph);
                        if(name!="ToolGraph")label+=": "+name;
                    }catch(const std::exception&){}
                    auto* child=new ProjectItem(label,[this,document,place]{openToolGraph(document,place);},{},"tool-graph");
                    child->setGlyph(ProjectItem::Glyph::toolGraph);
                    const auto target=[place](auto& root){
                        auto* graphOwner=place==GraphLocation::segmentAudioPath?root.find("RIFF","DMAP"):&root;
                        return graphOwner?graphOwner->find("RIFF","DMTG"):nullptr;
                    };
                    addTreeOpenAndRename(*child,document,name,[target](auto& root,const auto& value){
                        if(auto* embedded=target(root))dm::setDocumentName(*embedded,value);
                    },false);
                    child->showProperties=documentMenuAction(document,[document,target](Main& main){
                        if(const auto* embedded=target(document->root()))
                            main.showMainNotice(desktop::MessageBoxIcon::none,
                                "ToolGraph Properties",dm::documentName(*embedded));
                    },document->revision());
                    parent->addSubItem(child);
                }
            };
            const auto newToolItem=[safe=Reference(this),document](auto& menu,GraphLocation place,juce::String label="New ToolGraph",bool enabled=true){
                menu.addItem(label,enabled,false,[safe,document,place]{
                    if(safe&&std::ranges::find(safe->documents,document)!=safe->documents.end())safe->newToolGraph(document,place);
                });
            };
            if(document->kind()==dm::Kind::container)addContainerTreeItems(*item,document,ContainerLocation::standalone);
            if(document->kind()==dm::Kind::segment){
                for(const auto& track:document->segment().tracks)if(track.classId==dm::patternTrackClass){
                    juce::String label="Pattern Track";
                    try{label+=": "+juce::String(dm::documentName(dm::stylePatternAt(dm::patternTrackAt(document->root(),track.index),0)));}
                    catch(const std::exception&){}
                    auto* child=new ProjectItem(label,[this,document,index=track.index]{openPattern(document,0,index);},
                        {},"pattern-track-"+juce::String(track.index));
                    child->setGlyph(ProjectItem::Glyph::pattern);
                    child->useOpenMenu();
                    child->showProperties=documentMenuAction(document,[document,index=track.index](Main& main){
                        auto* editor=main.openPattern(document,0,index);
                        editor->showPartPage(0,PatternEditorPage::part);
                    },document->revision());
                    item->addSubItem(child);
                }
                const auto hasContainer=document->root().find("RIFF","DMCN")!=nullptr;
                const auto hasGraph=document->root().find("RIFF","DMTG")!=nullptr;
                const auto hasAudioPath=dm::embeddedAudioPath(document->root())!=nullptr;
                if(hasContainer){
                    const auto name=dm::documentName(*dm::embeddedContainer(document->root()));
                    auto* child=addContainer(item,name.empty()?"Container":juce::String(name),
                        ContainerLocation::segmentContainer,"segment-container");
                    addContainerTreeItems(*child,document,ContainerLocation::segmentContainer);
                }
                item->producerPopupWidth=156;
                item->populateMenu=[safe=Reference(this),document,
                        hasContainer,hasGraph,hasAudioPath,newToolItem](auto& menu){
                    const auto available=[safe,document]{
                        return safe&&std::ranges::find(safe->documents,document)!=safe->documents.end();
                    };
                    desktop::MenuModel create;
                    create.addItem("AudioPath",!hasAudioPath,false,[safe,document,available]{
                        if(!available())return;
                        try{
                            if(document->apply("New AudioPath",[](auto& root){
                                if(dm::embeddedAudioPath(root))return;
                                const auto path=dm::newAudioPath("AudioPath");
                                dm::setEmbeddedAudioPath(root,&path);
                            }))safe->refresh();
                        }catch(const std::exception& e){safe->error(e.what());}
                    });
                    create.addItem("Container",!hasContainer,false,[safe,document,available]{
                        if(!available())return;
                        try{
                            if(!document->apply("New Container",[](auto& root){
                                if(!dm::embeddedContainer(root))dm::setEmbeddedContainer(root,dm::newContainer("Container"));
                            }))return;
                            safe->refresh();
                            safe->selectTreeDocument(document);
                            const auto parent=safe->treeDocuments.find(document.get());
                            if(parent==safe->treeDocuments.end())return;
                            parent->second->setOpen(true);
                            for(int i=0;i<parent->second->getNumSubItems();++i){
                                auto* child=parent->second->getSubItem(i);
                                if(child->getUniqueName()!="segment-container")continue;
                                child->setSelected(true,true,juce::sendNotificationSync);
                                safe->tree.scrollToKeepItemVisible(child);
                                safe->setViewVisible(showPropertySheet,true);
                                break;
                            }
                        }catch(const std::exception& e){safe->error(e.what());}
                    });
                    newToolItem(create,GraphLocation::segment,"ToolGraph",!hasGraph);
                    menu.addSubMenu(TRANS("New"),create,!hasAudioPath||!hasContainer||!hasGraph);
                    menu.addSeparator();
                    menu.addItem(TRANS("Rename..."),[safe,document]{if(safe)safe->beginTreeRename(document,false);});
                    menu.addSeparator();
                };
                if(const auto* path=document->root().find("RIFF","DMAP")){
                    auto* pathItem=new ProjectItem(ui("AudioPath"),[this,document]{openAudioPath(document,true);},[this,document]{
                        if(updating)return;
                        setEmbeddedAudioPathProperties(document);
                        refreshProperties();commands.commandStatusChanged();
                    },"audio-path");
                    pathItem->showProperties=item->showProperties;
                    pathItem->setGlyph(ProjectItem::Glyph::audioPath);
                    item->addSubItem(pathItem);
                    const auto hasToolGraph=path->find("RIFF","DMTG")!=nullptr;
                    if(hasToolGraph)addToolGraph(pathItem,*path,GraphLocation::segmentAudioPath);
                    pathItem->populateMenu=[newToolItem,hasToolGraph](auto& menu){
                        newToolItem(menu,GraphLocation::segmentAudioPath,"New ToolGraph",!hasToolGraph);
                        menu.addSeparator();
                    };
                    addTreeOpenAndRename(*pathItem,document,dm::documentName(*path),[](auto& root,const auto& value){
                        if(auto* embedded=root.find("RIFF","DMAP"))dm::setDocumentName(*embedded,value);
                    },false);
                }
                addToolGraph(item,document->root(),GraphLocation::segment);
            }
            if(document->kind()==dm::Kind::audioPath){
                const auto hasGraph=dm::embeddedToolGraph(document->root())!=nullptr;
                if(hasGraph)addToolGraph(item,document->root(),GraphLocation::audioPath);
                item->producerPopupWidth=178;
                item->populateMenu=[newToolItem,hasGraph,rename=item->rename](auto& menu){
                    newToolItem(menu,GraphLocation::audioPath,"New ToolGraph",!hasGraph);
                    menu.addSeparator();
                    menu.addItem(TRANS("Rename..."),rename);
                    menu.addSeparator();
                };
            }
            if(const auto* content=isScript?document->root().find("RIFF","DMCN"):nullptr){
                juce::String label;
                try{label=juce::String(dm::documentName(*content)).trim();}
                catch(const std::exception&){}
                auto* child=addContainer(item,label.isEmpty()?"Script Container":label,
                    ContainerLocation::scriptContainer,"Script Container");
                addContainerTreeItems(*child,document,ContainerLocation::scriptContainer);
            }
            if(isStyle){
                const auto view=dm::inspectStyle(document->root());
                if(primaryStyle&&primaryStyle->owner==document){
                    const auto index=primaryStyle->pattern;
                    if(index<view.patterns.size()&&view.patterns[index].isMotif()==primaryStyle->motif){
                        primaryStyle->name=view.patterns[index].name;
                        primaryStyle->tempo=view.settings.tempo;
                    }else primaryStyle.reset();
                }
                auto* bands=new ProjectItem(ui("Bands"),{},{},"Bands");
                auto* motifs=new ProjectItem(ui("Motifs"),{},{},"Motifs");
                motifs->motifOwner=document;
                auto* patterns=new ProjectItem(ui("Patterns"),{},{},"Patterns");
                for(auto* folder:{bands,motifs,patterns}){
                    folder->setGlyph(ProjectItem::Glyph::folder);
                    item->addSubItem(folder);
                }
                const auto newBand=documentMenuAction(document,[document](Main& main){
                    main.openStyle(document);
                    if(auto* editor=dynamic_cast<StyleEditor*>(main.rootEditor(document)))editor->addBand();
                });
                const auto newPattern=[this,document](bool motif){
                    return documentMenuAction(document,[document,motif](Main& main){
                        main.openStyle(document);
                        if(auto* editor=dynamic_cast<StyleEditor*>(main.rootEditor(document)))editor->addPattern(motif);
                    });
                };
                bands->populateMenu=[newBand](auto& menu){
                    menu.addItem(TRANS("New Band"),newBand);
                    menu.addSeparator();
                    menu.addItem(TRANS("Paste"),false,false,{});
                    menu.addSeparator();
                };
                motifs->populateMenu=[this,document,add=newPattern(true)](auto& menu){
                    menu.addItem(TRANS("New Motif..."),add);
                    menu.addItem(TRANS("Import MIDI File as Motif..."),false,false,{});
                    menu.addSeparator();
                    menu.addItem(TRANS("Paste"),canEditTreeMotif(editPaste,{}),false,
                        documentMenuAction(document,[document](Main& main){
                            try{main.editTreeMotif(editPaste,document,{});}
                            catch(const std::exception& e){main.error(e.what());}
                        }));
                    menu.addSeparator();
                };
                patterns->populateMenu=[add=newPattern(false)](auto& menu){
                    menu.addItem(TRANS("New Pattern..."),add);
                    menu.addItem(TRANS("Import MIDI File as Pattern..."),false,false,{});
                    menu.addSeparator();
                    menu.addItem(TRANS("Paste"),false,false,{});
                    menu.addSeparator();
                };
                const auto renameStyle=item->rename;
                item->populateMenu=[newBand,motif=newPattern(true),pattern=newPattern(false),renameStyle](auto& menu){
                    desktop::MenuModel create;
                    create.addItem("Band",newBand);
                    create.addItem("Motif...",motif);
                    create.addItem("Pattern...",pattern);
                    create.addItem(TRANS("Import MIDI File as Motif..."),false,false,{});
                    create.addItem(TRANS("Import MIDI File as Pattern..."),false,false,{});
                    menu.addSubMenu(TRANS("New"),create);
                    menu.addSeparator();
                    menu.addItem(TRANS("Rename..."),renameStyle);
                    menu.addSeparator();
                };
                for(auto* folder:{bands,motifs,patterns})
                    folder->showProperties=documentMenuAction(document,[document](Main& main){
                        main.setPropertyDocument(document,true);
                        main.setViewVisible(showPropertySheet,true);
                        main.refreshProperties();
                    });
                auto& patternItems=treeStylePatterns[document.get()];
                for(std::size_t i=0;i<view.patterns.size();++i){
                    const auto& pattern=view.patterns[i];
                    auto* child=new ProjectItem(pattern.name,[this,document,i]{openPattern(document,i);},
                        [this,document,i,isMotif=pattern.isMotif()]{
                            if(updating)return;
                            if(auto* designer=dynamic_cast<StyleEditor*>(rootEditor(document)))designer->selectPattern(i);
                            if(const auto* selected=tree.getSelectedItem(0))revealTreeItemHorizontally(*selected);
                            if(isMotif)selectPrimaryStyle(document,i);
                            setStylePatternProperties(document,i);refreshProperties();commands.commandStatusChanged();
                        },
                        "pattern-"+juce::String(i));
                    (pattern.isMotif()?motifs:patterns)->addSubItem(child);patternItems.push_back(child);
                    child->setGlyph(pattern.isMotif()?ProjectItem::Glyph::motif:ProjectItem::Glyph::pattern);
                    if(pattern.isMotif()){
                        child->allowHorizontalScroll=true;
                        child->producerPopupWidth=152;
                        child->motifOwner=document;
                        child->motifIndex=i;
                        child->showProperties=[safe=Reference(this),document,i]{
                            if(!safe)return;
                            safe->restoreMotifTreeFocus=true;
                            safe->setStylePatternProperties(document,i);safe->setViewVisible(showPropertySheet,true);
                        };
                        child->populateMenu=[this,document,i,hasBand=pattern.hasBand](auto& menu){
                            populateMotifMenu(menu,document,i,hasBand);
                        };
                        secondaryCandidates.push_back({{document,i},juce::String(document->name())+" / "+juce::String(pattern.name)});
                    }else{
                        addTreeOpenAndRename(*child,document,pattern.name,[i](auto& root,const auto& value){
                            dm::changeStylePattern(root,i,value,dm::inspectStyle(root).patterns.at(i).settings);
                        });
                        child->showProperties=documentMenuAction(document,[document](Main& main){
                            main.setPropertyDocument(document,true);
                            main.setViewVisible(showPropertySheet,true);
                            main.refreshProperties();
                        },document->revision());
                    }
                }
                for(const auto& band:dm::inspectStyleBands(document->root())){
                    const auto address=band.address;
                    auto* parent=address.scope==dm::BandScope::motif?patternItems.at(address.track):bands;
                    auto* child=new ProjectItem(band.name,[this,document,address]{openBand(document,address);},
                        [this,document,address]{if(updating)return;setPropertyDocument(document);propertyBand=address;propertyInstrument=0;refreshProperties();commands.commandStatusChanged();},
                        "style-band-"+juce::String(address.event));
                    child->setGlyph(ProjectItem::Glyph::band);
                    addTreeBandMenu(*child,document,address,band.name);
                    parent->addSubItem(child);
                }
            }
        }
        for(const auto& entry:treeFolders)entry.second->sortChildren(sort);
        const auto& referenceProjects=projectSession->referenceProjects();
        if(!referenceProjects.empty()){
            auto workspaceRoot=std::make_unique<ProjectItem>("Projects");
            if(projectOpen){rootItem->sortChildren(sort);workspaceRoot->addSubItem(projectTreeRoot.release());}
            else rootItem=nullptr;
            for(const auto& reference:referenceProjects){
                const auto key=juce::String(reference->project().path().string());
                auto* branch=new ProjectItem(juce::String(reference->name()),{},{},key);
                branch->setGlyph(ProjectItem::Glyph::project);
                branch->tooltip="Reference Project "+key;
                branch->populateMenu=[safe=Reference(this),reference](auto& menu){
                    menu.addItem(TRANS("Close Reference Project"),[safe,reference]{if(safe)safe->confirmReferenceProjectClose(reference);});
                };
                for(const auto& entry:reference->entries())if(entry.document&&entry.document->kind()==dm::Kind::segment){
                    auto open=[safe=Reference(this),reference,document=entry.document]{
                        if(safe)safe->previewReferenceSegment(reference,*document);
                    };
                    auto* file=new ProjectItem(documentFileName(*entry.document),open);
                    file->useOpenMenu();
                    file->setGlyph(ProjectItem::Glyph::segment);
                    auto* logical=new ProjectItem(juce::String(entry.document->name()),std::move(open));
                    logical->useOpenMenu();
                    logical->setGlyph(ProjectItem::Glyph::segment);
                    file->addSubItem(logical);
                    branch->addSubItem(file);
                }
                branch->sortChildren();
                workspaceRoot->addSubItem(branch);
                branch->setOpen(true);
            }
            projectTreeRoot=std::move(workspaceRoot);
            tree.setRootItemVisible(false);
            tree.setRootItem(projectTreeRoot.get());
            projectTreeRoot->setOpen(true);
            if(rootItem)rootItem->setOpen(true);
            if(openness)tree.restoreOpennessState(*openness,true);
        }else if(projectOpen){
            rootItem->sortChildren(sort);
            tree.setRootItemVisible(true);
            tree.setRootItem(rootItem);
            if(openness)tree.restoreOpennessState(*openness,true);
            else rootItem->setOpen(true);
        }else {rootItem=nullptr;projectTreeRoot.reset();tree.setRootItemVisible(true);}
        if(projectOpen&&embeddedAudioPathProperties)
            if(const auto selected=treeDocuments.find(propertyTarget.lock().get());selected!=treeDocuments.end())
                for(int i=0;i<selected->second->getNumSubItems();++i){
                    auto* child=selected->second->getSubItem(i);
                    if(child->getUniqueName()!="audio-path")continue;
                    selected->second->setOpen(true);
                    tree.selectItem(*child);
                    tree.scrollToKeepItemVisible(child);
                    break;
                }
        setPrimaryToolbarTooltip(unresolvedBookmarkPrimary?missingBookmarkLabel(*unresolvedBookmarkPrimary):juce::String("Select Transport"));
        std::vector<desktop::NativeToolbarChoice::Item> choices;
        if(!projectWasClosed)choices.push_back({1,TRANS("No primary").toStdString()});
        for(std::size_t i=0;i<documents.size();++i)if(documents[i]->kind()==dm::Kind::segment)
            choices.push_back({static_cast<int>(i)+2,segmentChoiceName(*documents[i]).toStdString()});
        transportControls.setPrimaryChoices(std::move(choices));
        updatePrimaryCaption();
        updateSecondaryChoices();
        updating=wasUpdating;
    }
    void updateSecondaryChoices(){
        secondaryChoices.clear();
        juce::StringArray names;
        for(const auto& candidate:secondaryCandidates){
            // A recalled bookmark can already assign a document whose editor has never been opened.
            const auto& target=candidate.target;
            if(secondaryOpenedDocuments.contains(target.document.get())||
               std::ranges::find(secondaryTargets,std::optional(target))!=secondaryTargets.end()){
                secondaryChoices.push_back(target);
                names.add(candidate.label);
            }
        }
        std::array<int,desktop::SecondaryToolbar::maximumRows> selectedIds;
        std::array<juce::String,desktop::SecondaryToolbar::maximumRows> missing;
        for(std::size_t i=0;i<selectedIds.size();++i){
            const auto candidate=std::ranges::find(secondaryChoices,secondaryTargets[i]);
            if(candidate==secondaryChoices.end())secondaryTargets[i].reset();
            selectedIds[i]=candidate==secondaryChoices.end()?0:static_cast<int>(candidate-secondaryChoices.begin())+1;
            if(unresolvedBookmarkRows[i]){
                missing[i]=missingBookmarkLabel(*unresolvedBookmarkRows[i]);
            }
        }
        secondaryTools.setChoices(names,selectedIds,missing);
    }
    void selectTreeDocument(const std::shared_ptr<ProducerDocument>& document,
            juce::NotificationType notification=juce::dontSendNotification) {
        if(const auto it=treeDocuments.find(document.get());it!=treeDocuments.end()){
            auto* item=it->second;
            rootItem->setOpen(true);
            for(auto* parent=item->getParentItem();parent;parent=parent->getParentItem())parent->setOpen(true);
            tree.scrollToKeepItemVisible(item);
            tree.selectItem(*item, notification);
        }
    }
    void selectStylePatternTree(const std::shared_ptr<ProducerDocument>& document,std::size_t index){
        const auto found=treeStylePatterns.find(document.get());
        if(found==treeStylePatterns.end()||index>=found->second.size())return;
        auto* item=found->second[index];
        for(auto* parent=item->getParentItem();parent;parent=parent->getParentItem())parent->setOpen(true);
        tree.selectItem(*item);
        tree.scrollToKeepItemVisible(item);
        revealTreeItemHorizontally(*item);
    }
    void useProjectProperties() {
        setPropertyDocument({});
        projectPropertiesSelected=projectOpen;
    }
    void useEditorProperties() {
        if(auto document=active()){
            if(propertyDlsRegion&&propertyTarget.lock()==document&&tree.treeHasFocus())return;
            setPropertyDocument(document);
        }
        else {useProjectProperties();return;}
        if(auto* graph=dynamic_cast<ObjectGraphEditor*>(workspace.getActiveDocument()))
            embeddedContainerProperties=graph->location!=ObjectGraphEditor::Location::standalone;
        else if(auto* band=dynamic_cast<BandEditor*>(workspace.getActiveDocument())){propertyBand=band->address;propertyInstrument=band->selectedInstrument();}
        else if(auto* pattern=dynamic_cast<PatternEditor*>(workspace.getActiveDocument());pattern&&!pattern->embeddedTrack)
            setStylePatternProperties(pattern->document,pattern->pattern);
        else if(auto* style=dynamic_cast<StyleEditor*>(workspace.getActiveDocument());style&&style->selectedPattern())
            setStylePatternProperties(style->document,*style->selectedPattern());
        else if(auto* view=currentView();view&&view->selectedBand()){propertyBand=view->selectedBand();propertyInstrument=SIZE_MAX;}
    }
    void bindSequenceToolbar(){
        auto* view=currentView();
        auto* next=view&&view->hasSequenceToolbar()?view:nullptr;
        if(sequenceToolbarView!=next){
            if(sequenceToolbarView)sequenceToolbarView->attachSequenceToolbar(nullptr,{},{},false);
            sequenceToolbarView=next;
            if(auto* window=toolbarWindows[sequenceDockIndex].get())window->refreshNativeContent();
            else sequenceDock.refreshNativeContent();
        }
        if(sequenceDock.isVisible()!=toolbarVisible(sequenceDockIndex))resized();
    }
    void toggleVerticalSegment(){
        if(!applicationSettings.verticalEnabled)return;
        if(auto* view=currentView();view&&view->document->kind()==dm::Kind::segment){
            if(!view->hasVerticalLayout())
                view->setVerticalPages(applicationSettings.verticalPlayback==desktop::VerticalPlaybackDisplay::pageTurn);
            view->setVertical(!view->isVertical());
            updateVerticalSegmentToolbar();
            view->focusEditor();
        }
    }
    void updateVerticalSegmentToolbar(){
        const auto* view=currentView();
        const bool isSegment=applicationSettings.verticalEnabled&&view&&view->document->kind()==dm::Kind::segment;
        standardTools.update({.projectOpen=projectOpen,.canSave=saveTarget()!=nullptr,
            .hasChildren=workspace.getNumDocuments()>0,.treeVisible=viewVisible(treeToggle),
            .verticalEnabled=applicationSettings.verticalEnabled,.segmentActive=isSegment,
            .vertical=isSegment&&view->isVertical(),.pages=isSegment&&view->verticalPages()});
        standardDock.setContentWidth(standardTools.contentWidth());
    }
    void activeChanged(){
        const auto* activeEditor = workspace.getActiveDocument();
        for (int index = 0; index < workspace.getNumDocuments(); ++index) {
            auto* editor = workspace.getDocument(index);
            if (auto* path = dynamic_cast<AudioPathEditor*>(editor))
                path->setDocumentActive(path == activeEditor);
            else if (auto* graph = dynamic_cast<ToolGraphEditor*>(editor))
                graph->setDocumentActive(graph == activeEditor);
            else if (auto* container = dynamic_cast<ObjectGraphEditor*>(editor))
                container->setDocumentActive(editor == activeEditor);
        }
        updateVerticalSegmentToolbar();
        bindSequenceToolbar();
        updateChildWindowMenuGlyph();
        if(updating)return;
        primaryStyle.reset();
        if(auto document=active();document&&(document->kind()==dm::Kind::segment||document->kind()==dm::Kind::style)&&
           secondaryOpenedDocuments.insert(document.get()).second)updateSecondaryChoices();
        useEditorProperties();
        if(const auto* map=dynamic_cast<ChordMapEditor*>(workspace.getActiveDocument()))chordMapTransport=map->document;
        else chordMapTransport.reset();
        if(const auto* wave=dynamic_cast<WaveEditor*>(workspace.getActiveDocument()))waveTransport={wave->document,{}};
        else if(const auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument());dls&&dls->openedPoolWave())
            waveTransport={dls->document,dls->openedPoolWave()};
        else waveTransport={};
        if(const auto* pattern=dynamic_cast<PatternEditor*>(workspace.getActiveDocument());pattern&&!pattern->embeddedTrack)
            selectPrimaryStyle(pattern->document,pattern->pattern);
        else updatePrimaryCaption();
        if(auto* view=currentView();view&&view->document->kind()==dm::Kind::segment){
            if(primaryDocument!=view->document)setPrimary(view->document);
            selectTreeDocument(view->document);
        }
        updateWindowTitle();refreshProperties();refreshApplicationMenus();commands.commandStatusChanged();
    }
    WaveStart prepareWaveStart(const ProducerDocument& source,int choice,const desktop::WaveVariationState* prior=nullptr,
            std::optional<desktop::WavePartAudition> audition={}) const {
        const auto saved=waveStates.find(&source);
        auto state=prior?*prior:saved==waveStates.end()?desktop::WaveVariationState(waveRandomSeed):saved->second;
        const auto manual=choice==autoWaveVariation?std::nullopt:std::optional(manualWaveMask(choice));
        auto selection=state.advance(source.root(),manual,audition);
        return {std::move(selection),std::move(state)};
    }
    void rememberWaveStart(const ProducerDocument& source,WaveStart& wave){
        if(wave.next)waveStates.insert_or_assign(&source,std::move(*wave.next));
    }
    void keepActiveWaveSelection(const desktop::WaveVariations& selection){
        activeWaveSelection=selection;
    }
    desktop::WaveVariations waveSelectionFor(const ProducerDocument& source) const {
        if(activeWaveSelection&&audio.playing()&&audioDocument.lock().get()==&source){
            if(selectedWaveVariation==autoWaveVariation)return *activeWaveSelection;
            return {manualWaveMask(selectedWaveVariation),activeWaveSelection->randomizationSeed};
        }
        return prepareWaveStart(source,selectedWaveVariation).selection;
    }
    void changeWaveVariation(int choice){
        try {
            if(choice>=1&&choice<=autoWaveVariation&&transitionRequests.empty()){
                const auto source=transportDocument();
                if(!source){selectedWaveVariation=choice;return;}
                const bool running=audio.playing();
                const bool continuing=running&&activeWaveSelection&&audioDocument.lock()==source;
                auto wave=choice==autoWaveVariation&&continuing&&activeWaveSelection->automatic
                    ?WaveStart{*activeWaveSelection,{}}:prepareWaveStart(*source,choice);
                if(continuing)wave.selection.randomizationSeed=activeWaveSelection->randomizationSeed;
                if(updateAudio(true,false,&wave.selection,true)){
                    selectedWaveVariation=choice;
                    if(running&&wave.selection.automatic){
                        rememberWaveStart(*source,wave);
                        keepActiveWaveSelection(wave.selection);
                    }else if(running&&!continuing)keepActiveWaveSelection(wave.selection);
                    return;
                }
            }
        }catch(const std::exception& e){error(e.what());}
    }
    desktop::ReferencePlaybackCatalogs referencePlaybackCatalogs() const {
        desktop::ReferencePlaybackCatalogs catalogs;
        for(const auto& project:projectSession->referenceProjects()){
            auto& catalog=catalogs.emplace_back();
            catalog.reserve(project->entries().size()+1);
            for(const auto& entry:project->entries())if(entry.document)catalog.push_back(entry.document->snapshot());
            catalog.push_back(project->project().snapshot());
        }
        return catalogs;
    }
    engine::SegmentPlayback buildPlayback(const ProducerDocument& source,std::string& notice,const desktop::WaveVariations& variation,
            std::uint32_t sampleRate,bool useActivePath=false,bool transitionPickups=false,
            desktop::PreparedPatternAudition* patternAudition=nullptr,const project::DocumentSnapshot* recomposed=nullptr,
            const desktop::PreparedPatternAudition* loopPatternAudition=nullptr) const {
        const auto* path=useActivePath?(activeTransportAudioPath?&*activeTransportAudioPath:nullptr):transportAudioPath();
        auto settings=playback;
        settings.countInBars=settings.metronome&&(!metronomeOptions.recordOnly||recordTake)?metronomeOptions.bars:0;
        settings.captureCountIn=!metronomeOptions.recordOnly;
        desktop::PatternAuditionContext context;
        if(patternAudition){
            if(loopPatternAudition)context={&loopPatternAudition->history,true,loopPatternAudition->seed,1};
            else if(useActivePath&&activePatternAudition)
                context={&activePatternAudition->history,true,activePatternAudition->seed,audio.transportPosition().loops};
            else if(const auto saved=patternAuditionHistory.find(&source);saved!=patternAuditionHistory.end())
                context.previous=&saved->second;
            if(!context.continuing)context.seed=static_cast<std::uint32_t>(juce::Random::getSystemRandom().nextInt());
            const auto* timeline=currentView();
            context.partFocused=timeline&&timeline->document.get()==&source&&timeline->selectedPatternPart().has_value();
        }
        auto catalog=desktop::snapshotCatalog(documents);
        if(recomposed)for(auto& snapshot:catalog)
            if(&snapshot.root()==&source.root())snapshot=*recomposed;
        const auto seeds=appliedStyleSeeds.find(&source);
        const desktop::AppliedStyleSeeds unapplied;
        auto prepared=desktop::prepareSegment(recomposed?*recomposed:source.snapshot(),catalog,settings,variation,
            path,sampleRate,transitionPickups,patternAudition!=nullptr,context,true,referencePlaybackCatalogs(),
            seeds==appliedStyleSeeds.end()?&unapplied:&seeds->second);
        if(patternAudition)*patternAudition={std::move(prepared.patternVariations),std::move(prepared.patternAuditionHistory),
            std::move(prepared.patternLoopDisplays),context.seed};
        notice.clear();
        for(const auto& text:prepared.notices)notice+=text+"\n";
        return std::move(prepared.playback);
    }
    bool updateAudio(bool force=false,bool switchPrimary=false,const desktop::WaveVariations* variation=nullptr,
            bool preserveOnFailure=false,bool startPatternAudition=false,const project::DocumentSnapshot* recomposed=nullptr,
            const project::DocumentSnapshot* afterLoop=nullptr){
        if(!switchPrimary&&(!transitionRequests.empty()||pendingScriptPrimary||(scriptPrimary&&audio.playing())))return true;
        if(switchPrimary){
            scriptPrimary.reset();
            pendingScriptPrimary.reset();
        }
        try {
            if(!switchPrimary&&playingStyle){
                const auto& current=playingStyle->music.settings;
                if(current.speed!=playback.speed||current.voiceLimit!=playback.voiceLimit||current.soundFont!=playback.soundFont){
                    auto updated=playingStyle->music;
                    updated.settings.speed=playback.speed;
                    updated.settings.voiceLimit=playback.voiceLimit;
                    updated.settings.soundFont=playback.soundFont;
                    audio.setMusic(updated,true);
                    playingStyle->music=std::move(updated);
                }
                return true;
            }
            const auto previous=audioDocument.lock();const auto source=!switchPrimary&&audio.playing()?previous:primaryDocument;
            if(source){
                const auto selectedPath=transportAudioPathDocument.lock();
                std::vector<std::pair<const ProducerDocument*,std::uint64_t>> dependencies;for(const auto& d:documents)if(d->kind()==dm::Kind::dls||d->kind()==dm::Kind::wave||d->kind()==dm::Kind::segment||d->kind()==dm::Kind::style||d->kind()==dm::Kind::script||
                    d->kind()==dm::Kind::container||d==selectedPath)dependencies.emplace_back(d.get(),d->playbackRevision());
                const auto sampleRate=dlsOutputRate(audio.stats());
                const bool preservePath=!switchPrimary&&audio.playing()&&previous==source;
                const bool auditionPatterns=startPatternAudition||(preservePath&&activePatternAudition.has_value());
                if(!force&&previous==source&&audioRevision==source->playbackRevision()&&dependencies==audioDependencies&&
                    audioPreparedRate==sampleRate&&auditionPatterns==activePatternAudition.has_value())return true;
                std::string notice;
                std::optional<desktop::PreparedPatternAudition> patternAudition;
                if(auditionPatterns)patternAudition.emplace();
                const auto waves=variation?*variation:waveSelectionFor(*source);
                auto material=buildPlayback(*source,notice,waves,sampleRate,preservePath,
                    false,patternAudition?&*patternAudition:nullptr,recomposed);
                // Keep the default score clock for Offset while using the last
                // tempo actually played, with its modifier already applied.
                if(material.tempos.empty())
                    material.settings.inheritedTempo=audio.lastPrimaryTempo();
                std::optional<engine::SegmentPlayback> loopMusic;
                if(afterLoop){
                    std::string loopNotice;
                    desktop::PreparedPatternAudition continuing;
                    loopMusic=buildPlayback(*source,loopNotice,waves,sampleRate,preservePath,false,
                        patternAudition?&continuing:nullptr,afterLoop,patternAudition?&*patternAudition:nullptr);
                    loopMusic->settings=material.settings;
                }
                auto used=audio.setMusic(std::move(material),previous==source,std::move(loopMusic));
                playingStyle.reset();
                pendingLoopComposition.reset();
                if(used)pendingLoopComposition.emplace(PendingLoopComposition{source,source->revision(),*afterLoop,std::move(used)});
                activePatternAudition=std::move(patternAudition);
                if(!preservePath)rememberActiveAudioPath();
                audioNotice=std::move(notice);
                audioDocument=source;audioRevision=source->playbackRevision();audioDependencies=std::move(dependencies);
                audioPreparedRate=sampleRate;
            } else if(previous||force){
                engine::SegmentPlayback silence;
                silence.settings=playback;
                audio.setMusic(std::move(silence),false);
                pendingLoopComposition.reset();
                audioDocument.reset();
                audioRevision=UINT64_MAX;
                activePatternAudition.reset();
                audioNotice.clear();
            }
            return true;
        }catch(const std::exception& e){
            if(!preserveOnFailure){audio.stop(true);audioDocument.reset();audioRevision=UINT64_MAX;activePatternAudition.reset();}
            error(e.what());return false;
        }
    }
    bool hasSecondaries() const {
        return std::any_of(secondarySlots.begin(),secondarySlots.end(),[](const auto& slot){return slot.occupied();});
    }
    static juce::String missingBookmarkLabel(const dm::BookmarkTarget& target){
        auto name=juce::String(target.name);
        if(target.motif)name+=" / "+juce::String(*target.motif);
        return "Unavailable: "+name;
    }
    dm::BookmarkTarget bookmarkTarget(const SecondaryTarget& target) const {
        const auto id=dm::objectIdentity(target.document->root());
        if(!id)throw std::runtime_error("A bookmarked document needs a GUID");
        dm::BookmarkTarget result{*id,target.document->name(),{}};
        if(target.motif)result.motif=dm::inspectStyle(target.document->root()).patterns.at(*target.motif).name;
        return result;
    }
    std::optional<SecondaryTarget> resolveBookmarkTarget(const dm::BookmarkTarget& target) const {
        if(!target.motif){
            if(auto document=projectSession->segmentForGuid(target.document))return SecondaryTarget{std::move(document),{}};
            return {};
        }
        for(const auto& document:documents)if(document->kind()==dm::Kind::style&&dm::objectIdentity(document->root())==target.document){
            const auto style=dm::inspectStyle(document->root());
            std::optional<std::size_t> index;
            for(std::size_t i=0;i<style.patterns.size();++i)
                if(style.patterns[i].isMotif()&&style.patterns[i].name==*target.motif){
                    if(index)return {}; // A name must select one Motif.
                    index=i;
                }
            if(index)return SecondaryTarget{document,index};
        }
        return {};
    }
    dm::PlaybackBookmark captureBookmark(std::string name) const {
        dm::PlaybackBookmark bookmark{std::move(name),unresolvedBookmarkPrimary,
            static_cast<unsigned>(secondaryTools.rowCount()),{}};
        if(primaryDocument)bookmark.primary=bookmarkTarget({primaryDocument,{}});
        for(unsigned i=0;i<bookmark.rowCount;++i){
            const auto options=secondaryTools.options(i);
            dm::BookmarkSecondary row{i,unresolvedBookmarkRows[i],options.boundary,
                static_cast<dm::BookmarkSecondary::Entry>(options.validStart),options.marker,options.prepare,
                options.controlling,options.cutOff};
            if(secondaryTargets[i])row.target=bookmarkTarget(*secondaryTargets[i]);
            if(row.target||row.boundary!=desktop::SecondaryAuditionOptions{}.boundary||
                row.entry!=dm::BookmarkSecondary::Entry::boundary||row.marker||row.prepare||row.controlling||
                row.cutOff!=dm::BookmarkSecondary::CutOff::regenerate)
                bookmark.secondary.push_back(std::move(row));
        }
        return bookmark;
    }
    std::optional<std::size_t> selectedBookmark() const {
        const auto index=bookmarkTools.selected()-1;
        return index>=0&&static_cast<std::size_t>(index)<playbackBookmarks.size()?std::optional<std::size_t>(index):std::nullopt;
    }
    juce::String selectedBookmarkName() const {
        return juce::String(bookmarkTools.caption());
    }
    bool canRecallBookmark() const {
        return !audio.primaryClockRunning()&&!hasSecondaries()&&!recordTake&&transitionRequests.empty();
    }
    void updateBookmarkControls(){
        const bool available=bookmarkProblem.isEmpty();
        const bool hasBookmarks=available&&!playbackBookmarks.empty();
        const bool canRecall=canRecallBookmark();
        const juce::String tip=!available?bookmarkProblem:canRecall?"Go To Bookmark"
            :"Stop playback or recording to recall a bookmark";
        const juce::String addTip=available?"Create Bookmark":bookmarkProblem;
        bookmarkTools.setControlState(hasBookmarks,available&&projectOpen,selectedBookmark().has_value(),
            tip.toStdString(),addTip.toStdString());
    }
    void refreshBookmarks(const juce::String& selected){
        bookmarkProblem.clear();
        try{playbackBookmarks=dm::inspectPlaybackBookmarks(projectSession->project().root());}
        catch(const std::exception& failure){playbackBookmarks.clear();bookmarkProblem=failure.what();}
        std::vector<desktop::NativeToolbarChoice::Item> items;
        items.reserve(playbackBookmarks.size());
        int selectedId=0;
        for(std::size_t i=0;i<playbackBookmarks.size();++i){
            const auto& name=playbackBookmarks[i].name;
            const auto id=static_cast<int>(i+1);
            items.push_back({id,name});
            if(juce::String(name)==selected)selectedId=id;
        }
        bookmarkTools.setItems(std::move(items),selectedId);
        updateBookmarkControls();
    }
    void recallBookmark(int id){
        if(id<=0||static_cast<std::size_t>(id)>playbackBookmarks.size()||!canRecallBookmark())return;
        try{
            const auto saved=playbackBookmarks[static_cast<std::size_t>(id-1)];
            std::array<std::optional<SecondaryTarget>,desktop::SecondaryToolbar::maximumRows> targets;
            decltype(unresolvedBookmarkRows) unresolved;
            const auto host=saved.primary?resolveBookmarkTarget(*saved.primary):std::nullopt;
            for(const auto& row:saved.secondary)if(row.target){
                targets[row.row]=resolveBookmarkTarget(*row.target);
                if(!targets[row.row])unresolved[row.row]=row.target;
            }
            if(host)openDocument(host->document);
            setPrimary(host?host->document:nullptr);
            if(!host)unresolvedBookmarkPrimary=saved.primary;
            secondaryTargets=std::move(targets);
            unresolvedBookmarkRows=std::move(unresolved);
            secondaryTools.resetOptions();
            secondaryTools.setRowCount(static_cast<int>(saved.rowCount));
            for(const auto& row:saved.secondary)
                secondaryTools.setOptions(row.row,{row.boundary,static_cast<engine::ValidStart>(row.entry),row.marker,row.prepare,
                    row.controlling,row.cutOff});
            selectedSecondaryRow=0;
            bookmarkTools.setSelected(id);
            updateBookmarkControls();
            refreshTree();resized();commands.commandStatusChanged();
        }catch(const std::exception& failure){error(failure.what());}
    }
    void saveBookmarks(std::vector<dm::PlaybackBookmark> next,const juce::String& selected){
        projectSession->setPlaybackBookmarks(next);
        refreshBookmarks(selected);
        updateWindowTitle();commands.commandStatusChanged();
    }
    void showBookmarkMenu(){
        const auto selection=selectedBookmark();
        const auto name=selectedBookmarkName();
        const auto update=[safe=Reference(this),session=projectSession,name]{
            if(safe&&safe->projectSession==session&&safe->selectedBookmarkName()==name)
                safe->changeSelectedBookmark(false);
        };
        bookmarkTools.showUpdateAction(ui("Update Bookmark with Current Settings").toStdString(),selection.has_value(),update);
    }
    void confirmRemoveAllBookmarks(){
        if(playbackBookmarks.empty())return;
        showProjectActionConfirmation("Remove All Bookmarks","Remove all bookmarks in this Project?",
            {{"Cancel",0},{"Remove All",1}},0,
            [safe=Reference(this),session=projectSession](int result){
                if(result!=1||!safe||safe->projectSession!=session||safe->playbackBookmarks.empty())return;
                try{safe->saveBookmarks({},{});}
                catch(const std::exception& failure){safe->error(failure.what());}
            });
    }
    void showNewBookmark(){
        auto name=primaryDocument?juce::String(primaryDocument->name()):juce::String("Bookmark");
        const auto base=name;
        for(int suffix=2;std::any_of(playbackBookmarks.begin(),playbackBookmarks.end(),[&](const auto& item){return item.name==name.toStdString();});++suffix)
            name=base+" "+juce::String(suffix);
        const auto finish = [safe=Reference(this),session=projectSession](std::optional<juce::String> entered){
            if(!safe||!entered||safe->projectSession!=session)return;
            try{
                const auto chosen=entered->trim();
                auto next=safe->playbackBookmarks;
                next.push_back(safe->captureBookmark(chosen.toStdString()));
                safe->saveBookmarks(std::move(next),chosen);
            }catch(const std::exception& failure){safe->error(failure.what());}
        };
        showTextEntry(newBookmarkName, name, finish);
    }
    void changeSelectedBookmark(bool remove){
        const auto index=selectedBookmark();
        if(!index)return;
        try{
            auto next=playbackBookmarks;
            const auto name=juce::String(next[*index].name);
            if(remove)next.erase(next.begin()+static_cast<std::ptrdiff_t>(*index));
            else next[*index]=captureBookmark(next[*index].name);
            saveBookmarks(std::move(next),remove?juce::String{}:name);
        }catch(const std::exception& failure){error(failure.what());}
    }
    std::optional<std::size_t> secondaryEngineSlot(std::size_t row) const {
        for(std::size_t i=0;i<secondarySlots.size();++i)if(secondarySlots[i].toolbarRow==row)return i;
        return {};
    }
    std::optional<std::size_t> freeSecondarySlot() const {
        const auto free=std::find_if(secondarySlots.begin(),secondarySlots.end(),[](const auto& slot){return !slot.occupied();});
        return free==secondarySlots.end()?std::nullopt:std::optional(static_cast<std::size_t>(free-secondarySlots.begin()));
    }
    bool canStartSecondary(std::size_t row) const {
        return row<static_cast<std::size_t>(secondaryTools.rowCount())&&secondaryTargets[row]&&
            !secondaryEngineSlot(row)&&freeSecondarySlot();
    }
    void toggleSecondaryRow(std::size_t row,bool immediate){
        selectedSecondaryRow=row;
        if(secondaryEngineSlot(row))stopSecondaryRow(row,immediate);
        else startSecondary(row);
    }
    void stopSecondaryRow(std::size_t row,bool immediate) {
        const auto index=secondaryEngineSlot(row);
        if(!index)return;
        auto& slot=secondarySlots[*index];
        if(slot.stopping&&!immediate)return;
        const auto state=audio.secondaryStatus(*index);
        const auto mode=state.launch.token==slot.token&&state.active&&!immediate?slot.stopMode:engine::StopMode::immediate;
        slot.stopping=true;
        audio.stopSecondaryAt(*index,mode);
    }
    std::optional<std::size_t> slotFor(const std::shared_ptr<ProducerDocument>& document,std::optional<std::size_t> pattern={}) const {
        if(!document)return {};
        for(std::size_t i=0;i<secondarySlots.size();++i)if(secondarySlots[i].document==document&&secondarySlots[i].stylePattern==pattern&&
            (pattern?!secondarySlots[i].toolbarRow:secondarySlots[i].previewName.empty()))return i;
        return {};
    }
    bool pollScriptPrimary() {
        bool ended=false;
        const auto generation=audio.outputGeneration();
        if(pendingScriptPrimary){
            const auto launch=audio.transitionStatus();
            if(pendingScriptPrimary->outputGeneration!=generation||
                (launch.token==pendingScriptPrimary->token&&launch.phase==engine::LaunchPhase::cancelled)){
                pendingScriptPrimary.reset();
            }else if(launch.token==pendingScriptPrimary->token&&launch.phase==engine::LaunchPhase::started){
                scriptPrimary=std::move(pendingScriptPrimary);
                pendingScriptPrimary.reset();
                playingStyle.reset();
                audioDocument.reset();
                audioRevision=UINT64_MAX;
                activePatternAudition.reset();
                audioNotice=scriptPrimary->notice;
            }
        }
        if(scriptPrimary&&(scriptPrimary->outputGeneration!=generation||!audio.playing())){
            scriptPrimary.reset();
            ended=true;
        }
        return ended;
    }
    bool scriptIsPlaying(const std::shared_ptr<ProducerDocument>& owner,project::PlayingSegment instance,std::uint64_t context=0) const {
        if(!instance.id)return false;
        const auto matches=[&](const auto& slot){return slot&&slot->document==owner&&slot->context==context&&slot->instance==instance;};
        if(matches(scriptPrimary))return audio.primaryClockRunning()&&!audio.referencedPrimary()&&
            scriptPrimary->outputGeneration==audio.outputGeneration();
        if(matches(pendingScriptPrimary)){
            const auto state=audio.transitionStatus();
            return state.token==pendingScriptPrimary->token&&state.phase==engine::LaunchPhase::started&&audio.primaryClockRunning();
        }
        for(std::size_t i=0;i<secondarySlots.size();++i){
            const auto& slot=secondarySlots[i];
            if(slot.document!=owner||slot.scriptContext!=context||slot.scriptInstance!=instance||
                slot.outputGeneration!=audio.outputGeneration())continue;
            const auto state=audio.secondaryStatus(i);
            return state.launch.token==slot.token&&state.playing;
        }
        return false;
    }
    std::vector<std::string> performScriptActions(const std::shared_ptr<ProducerDocument>& owner,
        const project::DocumentSnapshot& ownerSnapshot,desktop::PlaybackCatalog catalog,
        const std::vector<project::ScriptAction>& actions,std::uint64_t context=0,
        std::optional<engine::ScriptLaunchPosition> scriptPosition={}) {
        if(pollScriptPrimary()&&!audio.playing()&&!pendingScriptPrimary)updateAudio(true);
        const auto generation=audio.outputGeneration();
        project::ContainerResolver resolver(catalog);
        struct Instance {
            project::PlayingSegment id;
            std::string alias;
            std::size_t slot;
            std::uint64_t token;
        };
        struct Dispatch {
            std::size_t line;
            Instance target;
            engine::LaunchBoundary boundary=engine::LaunchBoundary::immediate;
            std::optional<desktop::PreparedScriptSegment> prepared={};
            std::optional<engine::ScriptLaunchPosition> position={};
            bool ending=false;
        };
        std::vector<Instance> instances;
        std::array<bool,engine::SecondaryBank::capacity> reserved{};
        for(std::size_t i=0;i<secondarySlots.size();++i){
            const auto& slot=secondarySlots[i];
            const auto status=audio.secondaryStatus(i);
            const bool finished=status.launch.token==slot.token&&(status.launch.phase==engine::LaunchPhase::cancelled||
                (status.launch.phase==engine::LaunchPhase::started&&!status.playing));
            reserved[i]=slot.occupied()&&slot.outputGeneration==generation&&!finished;
            if(reserved[i]&&slot.document==owner&&slot.scriptContext==context&&slot.scriptInstance.id)
                instances.push_back({slot.scriptInstance,slot.scriptAlias,i,slot.token});
        }
        for(const auto* primary:{&scriptPrimary,&pendingScriptPrimary})if(*primary&&(*primary)->instance.id&&
            (*primary)->document==owner&&(*primary)->context==context)
            instances.push_back({(*primary)->instance,(*primary)->alias,SIZE_MAX,(*primary)->token});
        std::vector<Dispatch> dispatch;
        std::vector<std::string> messages;
        auto token=nextLaunchToken;
        bool primaryPlanned=false;
        for(auto remaining=std::span(actions);!remaining.empty();remaining=remaining.subspan(1))try{
            const auto& action=remaining.front();
            switch(action.kind){
                case project::ScriptActionKind::trace:
                    messages.push_back(action.text);break;
                case project::ScriptActionKind::load:
                    (void)resolver.alias(ownerSnapshot,action.text);
                    messages.push_back("Loaded "+action.text);break;
                case project::ScriptActionKind::play:{
                    const auto stats=audio.stats();
                    if(!generation||!stats.error.empty())
                        throw std::runtime_error(stats.error.empty()?"No audio output device":stats.error);
                    auto boundary=desktop::scriptLaunchBoundary(action.boundary);
                    if(!audio.primaryClockRunning()&&!primaryPlanned)boundary=engine::LaunchBoundary::immediate;
                    auto slot=SIZE_MAX;
                    if(action.secondary){
                        const auto free=std::find(reserved.begin(),reserved.end(),false);
                        if(free==reserved.end())throw std::runtime_error("No free Secondary slot for Script playback");
                        *free=true;
                        slot=static_cast<std::size_t>(free-reserved.begin());
                    }else{
                        if(recordTake||!transitionRequests.empty()||pendingScriptPrimary||primaryPlanned)
                            throw std::runtime_error("A recording or pending Primary launch must finish before another Script Primary can start");
                    }
                    const auto material=action.ending?audio.activePrimaryMaterial():std::nullopt;
                    const auto sourcePosition=material?audio.transportPosition():engine::TransportPosition{};
                    const auto reference=material?audio.referencedPrimary():std::nullopt;
                    const auto source=material?std::optional(desktop::ScriptTransitionSource{*material,sourcePosition.tick,sourcePosition.loops,
                        reference?std::string_view(reference->key):std::string_view{}}):std::nullopt;
                    auto prepared=desktop::prepareScriptSegment(ownerSnapshot,action,catalog,playback,playbackDefaultAudioPath(),
                        {1,waveRandomSeed^static_cast<std::uint32_t>(token)},dlsOutputRate(stats),source,remaining.subspan(1));
                    if(prepared.content==desktop::ScriptLaunchContent::cancelled){
                        messages.push_back("Play "+action.text+" (cancelled by Stop)");
                        break;
                    }
                    if(!action.secondary)primaryPlanned=true;
                    const bool endingOnly=prepared.content==desktop::ScriptLaunchContent::endingOnly;
                    Instance instance{action.instance,action.text,slot,token++};
                    if(endingOnly){instance.id={};instance.alias.clear();}
                    else instances.push_back(instance);
                    const auto position=action.secondary&&action.boundary==project::ScriptBoundary::immediate
                        ?scriptPosition:std::nullopt;
                    messages.push_back("Play "+(endingOnly?prepared.target.playback.name:action.text)+
                        (action.secondary?" (Secondary)":" (Primary)"));
                    dispatch.push_back({action.line,std::move(instance),boundary,std::move(prepared),position,action.ending});
                    break;
                }
                case project::ScriptActionKind::stop:{
                    if(!action.instance.id&&resolver.alias(ownerSnapshot,action.text).kind()!=dm::Kind::segment)
                        throw std::runtime_error("Stop requires a Segment alias");
                    std::erase_if(instances,[&](const auto& instance){
                        const bool match=action.instance.id?instance.id==action.instance:dm::sameContainerAlias(instance.alias,action.text);
                        if(match)dispatch.push_back({action.line,instance});
                        return match;
                    });
                    messages.push_back("Stop "+(action.instance.id?project::scriptValueText(action.instance):action.text));
                    break;
                }
            }
        }catch(const std::exception& e){throw project::ScriptError(remaining.front().line,e.what());}
        nextLaunchToken=token;
        for(auto& work:dispatch)try{
            const auto& target=work.target;
            if(!work.prepared){
                if(target.slot==SIZE_MAX)audio.stopPrimaryLaunch(target.token);
                else audio.stopSecondary(target.slot);
                continue;
            }
            auto& prepared=work.prepared->target;
            std::string notice;
            for(const auto& message:prepared.notices)notice+=message+"\n";
            if(target.slot==SIZE_MAX){
                auto name=prepared.playback.name;
                auto sourceKey=prepared.playback.sourceKey;
                const bool retainMarker=work.boundary==engine::LaunchBoundary::playMarker&&
                    work.prepared->content==desktop::ScriptLaunchContent::endingOnly;
                audio.queueTransition(std::move(prepared.playback),std::nullopt,work.boundary,target.token,
                    std::move(work.prepared->transition),{},work.prepared->invalidation,false,false,retainMarker);
                pendingScriptPrimary=ScriptPrimary{owner,target.alias,std::move(name),std::move(notice),std::move(sourceKey),
                    target.id,target.token,generation,context,work.ending};
                if(!audio.primaryClockRunning())rememberActiveAudioPath();
            }else{
                audio.launchSecondary(target.slot,std::move(prepared.playback),std::nullopt,work.boundary,target.token,
                    {},false,{},work.position);
                secondarySlots[target.slot]={owner,target.token,generation,std::move(notice),{},"Script: "+target.alias,
                    target.id,target.alias,context};
            }
        }catch(const std::exception& e){throw project::ScriptError(work.line,e.what());}
        commands.commandStatusChanged();
        return messages;
    }
    std::vector<std::string> performScriptTrackActions(const project::DocumentSnapshot& source,
        const desktop::PlaybackCatalog& catalog,const std::vector<project::ScriptAction>& actions,
        std::uint64_t context,std::optional<engine::ScriptLaunchPosition> position={}) {
        auto actionMessages=performScriptActions({},source,catalog,actions,context,position);
        std::vector<std::string> traces;
        for(const auto& action:actions)
            if(action.kind==project::ScriptActionKind::trace)traces.push_back(action.text);
        if(!traces.empty())return traces;
        return actionMessages;
    }
    void callScriptTrackRoutine(const project::DocumentSnapshot& owner,const dm::ScriptTrackEvent& event){
        juce::String prefix="Script Track / "+juce::String(event.routine)+" — ";
        try{
            const auto catalog=desktop::snapshotCatalog(documents);
            const auto source=desktop::resolveScriptTrackSource(owner,*event.reference,catalog);
            prefix="Script Track / "+juce::String(dm::documentName(source.root()))+" / "+
                juce::String(event.routine)+" — ";
            const auto messages=scriptTracks.callManually(source,event.routine,
                [&](auto context,const auto& actions){return performScriptTrackActions(source,catalog,actions,context);},
                [this](auto context,auto instance){return scriptIsPlaying({},instance,context);});
            auto& window=scriptMessages();
            if(messages.empty())window.append((prefix+"Called").toStdString(),true);
            else for(std::size_t index=0;index<messages.size();++index)
                window.append((prefix+juce::String(messages[index])).toStdString(),index+1==messages.size());
        }catch(const project::ScriptSyntaxError&){
            auto& window=scriptMessages();
            window.append("Script error in , line 0.");
            window.append("Error Code: 0x00000000",true);
        }catch(const std::exception& e){scriptMessages().append((prefix+juce::String(e.what())).toStdString(),true);}
    }
    void dispatchScriptTracks(){
        const auto pending=audio.takeScriptCalls();
        const auto reports=scriptTracks.dispatch(pending,
            [this](const auto& target,auto context,const auto& actions,auto position){
                return performScriptTrackActions(target.source,*target.catalog,actions,context,position);
            },
            [this](auto context,auto instance){return scriptIsPlaying({},instance,context);});
        for(const auto& report:reports){
            ++scriptCallCount;
            if(!report.error.empty())++scriptErrorCount;
            const auto summary=report.error.empty()?(report.messages.empty()?"Called":report.messages.back()):report.error;
            scriptTrackStatus="Script Track: "+report.routine+" @ "+std::to_string(report.time)+" · "+summary;
            lastScriptCall=report;
            juce::String prefix="Script Track";
            if(!report.sourceName.empty())prefix+=" / "+juce::String(report.sourceName);
            prefix+=" / "+juce::String(report.routine)+" @ tick "+juce::String(static_cast<juce::int64>(report.time))+" — ";
            auto& window=scriptMessages();
            if(!report.error.empty()||report.messages.empty()){
                window.append((prefix+juce::String(summary)).toStdString());
            }else{
                const bool selectTrace=window.isVisible();
                for(std::size_t index=0;index<report.messages.size();++index)
                    window.append((prefix+juce::String(report.messages[index])).toStdString(),
                                  selectTrace&&index+1==report.messages.size());
            }
        }
    }
    void startAliasAudition(const std::shared_ptr<ProducerDocument>& owner,const std::string& alias){
        try{
            const auto device=audio.stats();
            if(!device.error.empty()||!device.outputGeneration)
                throw std::runtime_error(device.error.empty()?"No audio output device":device.error);
            auto free=std::find_if(secondarySlots.begin(),secondarySlots.end(),[&](const auto& entry){
                return entry.document==owner&&!entry.stylePattern&&!entry.scriptInstance.id&&!entry.previewName.empty();
            });
            if(free==secondarySlots.end())
                free=std::find_if(secondarySlots.begin(),secondarySlots.end(),[](const auto& entry){return !entry.occupied();});
            if(free==secondarySlots.end())throw std::runtime_error("Stop an audition or Secondary before starting another");
            auto settings=playback;
            applyStandaloneAuditionSettings(settings);
            auto prepared=desktop::prepareContainerAlias(owner->snapshot(),alias,desktop::snapshotCatalog(documents),
                settings,playbackDefaultAudioPath(),{1,waveRandomSeed^static_cast<std::uint32_t>(nextLaunchToken)},
                dlsOutputRate(device),true,referencePlaybackCatalogs());
            std::string notices;
            for(const auto& message:prepared.notices)notices+=message+"\n";
            const auto token=nextLaunchToken++;
            audio.launchSecondary(static_cast<std::size_t>(free-secondarySlots.begin()),std::move(prepared.playback),
                std::nullopt,engine::LaunchBoundary::immediate,token);
            *free={owner,token,device.outputGeneration,std::move(notices),{},"Alias: "+alias};
            commands.commandStatusChanged();
        }catch(const std::exception& e){error(e.what());}
    }
    void selectPrimaryStyle(const std::shared_ptr<ProducerDocument>& owner,std::size_t index){
        const auto style=dm::inspectStyle(owner->root());
        if(index>=style.patterns.size()){updatePrimaryCaption();return;}
        if(waveTransportAuditioning())stopWaveAudition();
        waveTransport={};
        chordMapTransport.reset();
        unresolvedBookmarkPrimary.reset();
        setPrimaryToolbarTooltip("Select Transport");
        const auto& pattern=style.patterns[index];
        primaryStyle=PrimaryStyle{owner,index,juce::String(pattern.name),style.settings.tempo,pattern.isMotif()};
        updatePrimaryCaption();
        updateTransportDisplay(true);
    }
    desktop::StyleVariationState styleVariationFor(const ProducerDocument& owner,std::size_t pattern) const {
        const auto saved=styleVariations.find({&owner,pattern});
        return saved!=styleVariations.end()?saved->second
            :desktop::StyleVariationState(waveRandomSeed^static_cast<std::uint32_t>(pattern));
    }
    bool playPrimaryStyle(bool report){
        if(!primaryStyle||noDefaultAudioPath()||recordTake)return false;
        try{
            const auto& target=*primaryStyle;
            const auto style=dm::inspectStyle(target.owner->root());
            const auto& pattern=style.patterns.at(target.pattern);
            if(pattern.isMotif()!=target.motif)return false;
            const auto device=audio.stats();
            if(!device.outputReady)throw std::runtime_error(device.error.empty()?"No audio output device":device.error);
            auto next=styleVariationFor(*target.owner,target.pattern);
            const auto queries=desktop::softwareDlsQueries(dlsOutputRate(device));
            const auto catalog=desktop::snapshotCatalog(documents);
            desktop::StylePreviewOptions options;
            if(!target.motif){
                options.harmony=dm::stylePatternCompositionHarmony();
                options.loopPattern=true;
                if(const auto* view=dynamic_cast<PatternEditor*>(workspace.getActiveDocument());
                    view&&view->document==target.owner&&view->pattern==target.pattern)
                    options=view->auditionOptions();
            }
            auto preview=desktop::previewStylePattern(target.owner->snapshot(),style,target.pattern,catalog,options,next,{},&queries);
            auto& material=preview.playback;
            material.name=preview.name;
            applyStandaloneAuditionSettings(material.settings);
            material.settings.speed=playback.speed;
            if(target.motif){
                desktop::SecondaryAuditionOptions boundary;
                boundary.boundary=desktop::SecondaryAuditionOptions::Boundary::saved;
                const auto resolution=dm::motifPlaybackResolution(pattern.motif.value_or(dm::StyleMotifSettings{}).resolution,0);
                if(desktop::segmentLaunchBoundary(resolution)!=engine::LaunchBoundary::queue)
                    material.settings.boundaryStop=secondaryLaunchChoice(boundary,resolution,false,false).stop;
            }else material.settings.boundaryStop=engine::StopMode::measure;
            if(const auto* path=transportAudioPath())material.audioPath=desktop::prepareAudioPath(*path,preview.notices);
            audio.setMusic(material,false);
            audioDocument.reset();
            audioRevision=UINT64_MAX;
            pendingLoopComposition.reset();
            scriptPrimary.reset();
            pendingScriptPrimary.reset();
            transitionRequests.clear();
            transitionPosition.reset();
            activePatternAudition.reset();
            activeWaveSelection.reset();
            if(!audio.start(std::nullopt,{},true)){
                updateAudio(true);
                throw std::runtime_error("No audio output device");
            }
            playingStyle=PlayingStyle{target.owner,target.pattern,std::move(material),std::move(preview.variations)};
            styleVariations.insert_or_assign({target.owner.get(),target.pattern},std::move(next));
            rememberActiveAudioPath();
            audioNotice.clear();
            for(const auto& message:preview.notices)audioNotice+=message+"\n";
            return true;
        }catch(const std::exception& e){if(report)error(e.what());return false;}
    }
    void startStyleAudition(const std::shared_ptr<ProducerDocument>& owner,std::size_t pattern,
            desktop::StylePreviewOptions options,unsigned requestedBoundary,std::optional<std::size_t> toolbarRow={}){
        try{
            const auto device=audio.stats();
            if(!device.error.empty()||!device.outputGeneration)throw std::runtime_error(device.error.empty()?"No audio output device":device.error);
            auto slot=toolbarRow?freeSecondarySlot():slotFor(owner,pattern);
            if(!slot){
                slot=freeSecondarySlot();
                if(!slot)throw std::runtime_error("Stop an audition or Secondary before starting another");
            }
            pollTransition();
            SecondaryLaunchChoice launch;
            auto settings=toolbarRow?secondaryTools.options(*toolbarRow):desktop::SecondaryAuditionOptions{};
            if(!toolbarRow)settings.boundary=desktop::SecondaryAuditionOptions::Boundary::saved;
            options.followPerformanceHarmony=audio.primaryClockRunning();
            const auto host=transportDocument();
            const bool running=host&&audio.primaryClockRunning();
            if(toolbarRow||!requestedBoundary){
                const auto style=dm::inspectStyle(owner->root());
                const auto& motif=style.patterns.at(pattern);
                if(!motif.isMotif())throw std::runtime_error("The selected Motif is no longer available");
                const auto resolution=dm::motifPlaybackResolution(motif.motif.value_or(dm::StyleMotifSettings{}).resolution,
                    running?host->segment().resolution:0);
                launch=secondaryLaunchChoice(settings,resolution,running,
                    running&&!dm::markerTimes(host->segment(),dm::MarkerKind::play).empty());
            }else if(running)launch.boundary=auditionBoundaries.at(requestedBoundary-1);
            if(host){
                const auto& segment=host->segment();
                auto origin=running?audio.position():cursorFor(host);
                if(running){
                    const auto boundary=launch.alignment?launch.alignment->anchor:launch.boundary;
                    origin=desktop::styleHarmonyOrigin(segment,origin,boundary,device.loops);
                }
                options.harmony=dm::segmentHarmony(segment,origin);
            }
            const auto key=std::pair<const ProducerDocument*,std::size_t>{owner.get(),pattern};
            auto next=styleVariationFor(*owner,pattern);
            const auto queries=desktop::softwareDlsQueries(dlsOutputRate(device));
            auto preview=desktop::previewStylePattern(*owner,pattern,desktop::snapshotCatalog(documents),options,next,&queries);
            applyStandaloneAuditionSettings(preview.playback.settings);
            const auto* path=host?dm::enabledEmbeddedAudioPath(host->root()):nullptr;
            if(!path)path=playbackDefaultAudioPath();
            if(path)preview.playback.audioPath=desktop::prepareAudioPath(*path,preview.notices);
            std::string notice;
            for(const auto& message:preview.notices)notice+=message+"\n";
            const auto token=nextLaunchToken++;
            audio.launchSecondary(*slot,std::move(preview.playback),preview.start,launch.boundary,token,launch.alignment,
                settings.prepare,settings.invalidation());
            styleVariations.insert_or_assign(key,std::move(next));
            secondarySlots[*slot]={owner,token,device.outputGeneration,std::move(notice),pattern,(preview.motif?"Motif: ":"Pattern: ")+preview.name};
            secondarySlots[*slot].toolbarRow=toolbarRow;
            secondarySlots[*slot].stopMode=launch.stop;
            commands.commandStatusChanged();
        }catch(const std::exception& e){error(e.what());}
    }
    void startSecondary(std::size_t row){
        if(!canStartSecondary(row))return;
        const auto [document,motif]=*secondaryTargets[row];
        if(motif){startStyleAudition(document,*motif,{},0,row);return;}
        const auto index=*freeSecondarySlot();
        try{
            const auto device=audio.stats();
            if(!device.error.empty()||!device.outputGeneration)throw std::runtime_error(device.error.empty()?"No audio output device":device.error);
            pollTransition();
            std::string notice;
            auto wave=prepareWaveStart(*document,selectedWaveVariation);
            auto material=buildPlayback(*document,notice,wave.selection,dlsOutputRate(device));
            applyStandaloneAuditionSettings(material.settings);
            const auto host=transportDocument();
            const bool align=host&&audio.primaryClockRunning();
            const auto& destination=document->segment();
            const auto settings=secondaryTools.options(row);
            const auto launch=secondaryLaunchChoice(settings,destination.resolution,align,
                align&&!dm::markerTimes(host->segment(),dm::MarkerKind::play).empty());
            const auto start=launch.boundary==engine::LaunchBoundary::playMarker?markerEntry(destination):std::nullopt;
            const auto token=nextLaunchToken++;
            audio.launchSecondary(index,std::move(material),start,launch.boundary,token,launch.alignment,settings.prepare,settings.invalidation());
            rememberWaveStart(*document,wave);
            auto& slot=secondarySlots[index];
            slot={document,token,device.outputGeneration,std::move(notice)};
            slot.toolbarRow=row;slot.stopMode=launch.stop;
        }catch(const std::exception& e){error(e.what());}
    }
    bool canConfigureTransition() const {
        return projectOpen&&std::any_of(documents.begin(),documents.end(),[](const auto& document){
            return document->kind()==dm::Kind::segment;
        });
    }
    bool canTransition() const {
        const auto source=transportDocument();
        return source&&audio.primaryClockRunning()&&!recordTake&&!pendingScriptPrimary&&
            canConfigureTransition();
    }
    void showTransportTransitionOptions() {
        if(!canConfigureTransition()||(transitionOptionsWindow&&transitionOptionsWindow->isVisible()))return;
        juce::StringArray names;
        std::vector<std::weak_ptr<ProducerDocument>> bridges;
        const auto selected=transitionBridge.lock();
        int bridgeId=1;
        for(const auto& document:documents)if(document->kind()==dm::Kind::segment){
            if(document==selected)bridgeId=names.size()+2;
            names.add(segmentChoiceName(*document));
            bridges.push_back(document);
        }
        auto* owner = mainContentView();
        transitionOptionsWindow=desktop::transitionOptionsDialog(owner,transitionOptions,names,bridgeId,
            [safe=Reference(this),bridges=std::move(bridges)](auto options,int id){
                if(!safe)return;
                safe->transitionOptions=options;
                safe->transitionBridge=id>1?bridges.at(static_cast<std::size_t>(id-2)):std::weak_ptr<ProducerDocument>{};
            });
    }
    void transitionToSelectedSegment() {
        pollTransition();
        const auto source=transportDocument();
        const auto destination=primaryDocument;
        if(!canTransition()||!destination||destination==source)return;
        using Launch=engine::LaunchBoundary;
        constexpr std::array boundaries{Launch::immediate,Launch::grid,Launch::beat,Launch::measure,
                                       Launch::beat,Launch::measure,Launch::end,Launch::end,Launch::queue};
        const auto& options=transitionOptions;
        const auto flags=destination->segment().resolution;
        try {
            auto boundary=boundaries[static_cast<std::size_t>(options.boundary)];
            std::optional<engine::LaunchAlignment> alignment;
            auto cut=options.cut;
            if(options.useDefault){
                std::tie(boundary,alignment)=segmentLaunchChoice(launchBoundaries.size(),source->segment(),destination->segment());
                cut=desktop::segmentLaunchInvalidation(flags);
            }else if(desktop::TransitionOptions::isAligned(options.boundary)){
                alignment=engine::LaunchAlignment{boundary,options.validStart};
                boundary=Launch::immediate;
            }
            if(alignment)alignment->preferEnter=true;
            const bool preferSourceMarker=options.marker&&!alignment;
            if(preferSourceMarker&&boundary==Launch::playMarker)
                boundary=desktop::segmentLaunchBoundary(flags);
            if(preferSourceMarker&&boundary==Launch::queue)boundary=Launch::end;
            const bool afterPrepareTime=options.useDefault?(flags&dm::triggerAfterPrepare)!=0:options.prepare;
            if(afterPrepareTime&&(alignment||(boundary!=Launch::immediate&&boundary!=Launch::grid&&
                boundary!=Launch::beat&&boundary!=Launch::measure)))
                throw std::runtime_error("After Prepare Time currently requires Immediate, Grid, Beat, or Barline for Transport transitions.");
            queueTransition(destination,boundary,alignment?nullptr:transitionBridge.lock(),alignment,cut,source,
                afterPrepareTime,preferSourceMarker);
        }catch(const std::exception& e){error(e.what());}
    }
    void showTransition(){
        pollTransition();
        if(!canTransition())return;
        const auto source=transportDocument();
        const auto name=diagnosticPrimaryName();
        std::vector<std::shared_ptr<ProducerDocument>> targets,bridges;
        juce::StringArray targetNames,bridgeNames{ui("Direct")};
        int targetId=0;
        for(const auto& document:documents)if(document->kind()==dm::Kind::segment){
            bridges.push_back(document);bridgeNames.add(document->name());
            targets.push_back(document);targetNames.add(document->name());
            if(document!=source&&(targetId==0||document==primaryDocument))targetId=targetNames.size();
        }
        juce::StringArray boundaryNames;
        for(const auto& label:launchChoices)boundaryNames.add(ui(label));
        juce::StringArray invalidationNames;
        for(const auto& label:invalidationChoices)invalidationNames.add(ui(label));
        const auto defaultBoundary=targetId&&transitionRequests.empty()?3:primaryQueueChoice;
        const auto title = ui("Transition");
        const auto description = ui("Switch at a musical boundary or append to the Primary Queue. An optional bridge Segment plays once before the destination.");
        const auto queueLabel = ui("Queue");
        const auto cancelLabel = ui("Cancel");
        auto queue = [safe = Reference(this), source, name,
            targets = std::move(targets), bridges = std::move(bridges)](int destination, int boundary, int bridge, int mode) {
            if (!safe) return;
            if (!safe->canTransition() || safe->transportDocument() != source || safe->diagnosticPrimaryName() != name) {
                safe->error("The source Segment has stopped or changed.");
                return;
            }
            try {
                const auto target = targets.at(static_cast<std::size_t>(destination - 1));
                const auto [choice, alignment] = segmentLaunchChoice(static_cast<std::size_t>(boundary - 1), source->segment(), target->segment());
                const auto bridgeSegment = bridge > 1 ? bridges.at(static_cast<std::size_t>(bridge - 2)) : nullptr;
                const auto flags = mode == 1 ? target->segment().resolution : mode == 2 ? dm::triggerNoInvalidate :
                    mode == 3 ? dm::triggerInvalidatePrimary : 0;
                safe->queueTransition(target, choice, bridgeSegment, alignment, desktop::segmentLaunchInvalidation(flags));
            } catch (const std::exception& error) {
                safe->error(error.what());
            }
        };
        const auto japanese = queueLabel != "Queue";
        using Content = desktop::TextChoiceContent;
        Content::Form form{japanese ? 429 : 350, 364,
            japanese ? desktop::sequence::Rect{147, 318, 46, 28} : desktop::sequence::Rect{106, 318, 60, 28},
            japanese ? desktop::sequence::Rect{209, 318, 73, 28} : desktop::sequence::Rect{182, 318, 61, 28},
            title.toStdString(), description.toStdString(), queueLabel.toStdString(), cancelLabel.toStdString(),
            "Transition display unavailable", "PRODUCER_TRANSITION_FORM_SURFACE_FAILURE", "Transition", false, true};
        if (japanese) {
            const auto secondLine = description.indexOf(juce::String::fromUTF8("追加できます。"));
            const auto thirdLine = description.indexOf(juce::String::fromUTF8("え先の前に"));
            if (secondLine > 0 && thirdLine > secondLine) {
                form.descriptionLines = {description.substring(0, secondLine).toStdString(),
                    description.substring(secondLine, thirdLine).toStdString(), description.substring(thirdLine).toStdString()};
            }
        }
        const auto left = japanese ? 43.0f : 35.0f;
        const auto width = japanese ? 343.0f : 280.0f;
        std::vector<Content::Field> fields{
            {{left, 134, width, 22}, ui("Destination").toStdString(), projectChoices(targetNames, std::max(1, targetId), 12.9f, 12.9f)},
            {{left, 184, width, 22}, ui("Start").toStdString(), projectChoices(boundaryNames, defaultBoundary, 12.9f, 12.9f)},
            {{left, 234, width, 22}, ui("Bridge").toStdString(), projectChoices(bridgeNames, 1, 12.9f, 12.9f)},
            {{left, 284, width, 22}, ui("Invalidation").toStdString(), projectChoices(invalidationNames, 1, 12.9f, 12.9f)}};
        showNativeProjectChoice(std::move(form), std::move(fields),
            [queue = std::move(queue)](const Content::Value& values) {
                queue(std::get<int>(values[0]), std::get<int>(values[1]), std::get<int>(values[2]), std::get<int>(values[3]));
            });
    }
    void inheritTransitionBand(engine::SegmentPlayback& target,const dm::SegmentView& destination){
        const auto source=audio.activePrimaryMaterial();
        if(!source||source->routes.empty()||audio.referencedPrimary())return;
        const auto tick=audio.transportPosition().tick;
        const auto active=[tick](const auto& begin,const auto& end){
            return (!begin||*begin<=tick)&&(!end||tick<*end);
        };
        for(const auto& route:source->routes){
            if(!active(route.begin,route.end))continue;
            const auto channel=route.pchannel;
            if(std::ranges::none_of(target.notes,[channel](const auto& note){return note.channel==channel;}))continue;
            std::optional<producer::music::Tick> end;
            for(const auto& event:destination.bands){
                if(std::ranges::any_of(event.band.instruments,[channel](const auto& part){return part.pchannel==channel;})&&
                    (!end||event.physical<*end))end=event.physical;
            }
            if(end&&*end<=0)continue;
            target.routes.push_back({channel,{},end});
            for(const auto& sample:source->samples)if(sample.pchannel==channel&&active(sample.routeBegin,sample.routeEnd)){
                auto& inherited=target.samples.emplace_back(sample);
                inherited.routeBegin.reset();
                inherited.routeEnd=end;
            }
            // Replay the latest bank, program, pan and volume assignments at
            // the new score's origin. The callback supplies live Bend and CC11.
            std::map<std::pair<unsigned,unsigned>,producer::music::TimedMidi> initial;
            for(const auto& event:source->midi){
                const auto& m=event.message;
                if(event.priority!=0||m.channel!=channel||event.time>tick||
                    (m.status!=0xc0&&(m.status!=0xb0||(m.data1!=0&&m.data1!=32&&m.data1!=7&&m.data1!=10))))continue;
                const auto key=std::pair<unsigned,unsigned>{m.status,m.status==0xc0?0u:m.data1};
                const auto prior=initial.find(key);
                if(prior==initial.end()||prior->second.time<=event.time)initial.insert_or_assign(key,event);
            }
            for(const auto& [key,saved]:initial){
                auto event=saved;
                event.time=0;
                target.midi.push_back(event);
            }
        }
    }
    void queueTransition(const std::shared_ptr<ProducerDocument>& target,engine::LaunchBoundary boundary,
            const std::shared_ptr<ProducerDocument>& bridge,std::optional<engine::LaunchAlignment> alignment,
            engine::LaunchInvalidation invalidation,std::weak_ptr<ProducerDocument> visibleSource={},bool afterPrepareTime=false,
            bool preferSourceMarker=false){
        const bool append=boundary==engine::LaunchBoundary::queue;
        const bool transitionPickups=!visibleSource.expired()&&!bridge&&!alignment&&
            (boundary==engine::LaunchBoundary::measure||boundary==engine::LaunchBoundary::beat||
             boundary==engine::LaunchBoundary::grid||(boundary==engine::LaunchBoundary::immediate&&afterPrepareTime));
        if(boundary==engine::LaunchBoundary::playMarker){
            const auto source=transportDocument();
            if(!source||dm::markerTimes(source->segment(),dm::MarkerKind::play).empty())
                throw std::runtime_error("The playing Segment has no Play Marker in Group 1");
        }
        TransitionRequest request{target,bridge,{},{},{},{},nextLaunchToken++,audio.outputGeneration(),{},std::move(visibleSource)};
        auto bridgeWave=bridge?prepareWaveStart(*bridge,selectedWaveVariation):WaveStart{};
        auto targetWave=prepareWaveStart(*target,selectedWaveVariation,bridge==target&&bridgeWave.next?&*bridgeWave.next:nullptr);
        const auto sampleRate=dlsOutputRate(audio.stats());
        auto material=buildPlayback(*target,request.targetNotice,targetWave.selection,sampleRate,false,transitionPickups);
        if(boundary==engine::LaunchBoundary::immediate&&!bridge&&!alignment&&!afterPrepareTime&&
            !request.visibleSource.expired()&&material.playbackStart({},sampleRate)==0){
            material.settings.inheritBendAndExpression=true;
            inheritTransitionBand(material,target->segment());
        }
        std::optional<engine::SegmentPlayback> through;
        if(bridge)through=buildPlayback(*bridge,request.bridgeNotice,bridgeWave.selection,sampleRate);
        const auto& destination=target->segment();
        const auto start=boundary==engine::LaunchBoundary::playMarker?markerEntry(destination):std::nullopt;
        if(append)request.cue=audio.queuePrimary(std::move(material),request.token,std::move(through),invalidation);
        else audio.queueTransition(std::move(material),start,boundary,request.token,std::move(through),alignment,invalidation,
            transitionPickups,afterPrepareTime,false,preferSourceMarker);
        if(bridge)rememberWaveStart(*bridge,bridgeWave);
        rememberWaveStart(*target,targetWave);
        request.bridgeWave=std::move(bridgeWave.selection);
        request.targetWave=std::move(targetWave.selection);
        transitionRequests.push_back(std::move(request));
        if(!append)setPrimary(target);
    }
    void pollTransition(){
        if(transitionRequests.empty())return;
        const auto direct=audio.transitionStatus();
        const auto output=audio.outputGeneration();
        auto next=transitionRequests.begin();
        for(;next!=transitionRequests.end();++next){
            auto& request=*next;
            if(request.outputGeneration!=output)continue;
            const auto state=request.cue?request.cue->status():direct;
            if(state.token!=request.token)break;
            if(state.phase==engine::LaunchPhase::cancelled)continue;
            if(state.sourceTick&&followsTransportCursor())if(auto source=request.visibleSource.lock())
                transitionPosition=TransitionPosition{source,*state.sourceTick,cursorFor(source)};
            if(state.phase==engine::LaunchPhase::bridge||state.phase==engine::LaunchPhase::started)
                activePatternAudition.reset();
            if(state.phase==engine::LaunchPhase::bridge&&audioDocument.lock()!=request.bridge){
                scriptPrimary.reset();
                audioDocument=request.bridge;audioRevision=UINT64_MAX;audioNotice=request.bridgeNotice;
                keepActiveWaveSelection(request.bridgeWave);
            }
            if(state.phase!=engine::LaunchPhase::started)break;
            scriptPrimary.reset();
            audioDocument=request.target;audioRevision=UINT64_MAX;audioNotice=request.targetNotice;
            keepActiveWaveSelection(request.targetWave);
        }
        transitionRequests.erase(transitionRequests.begin(),next);
    }
    void refresh(bool refreshPlayback=true){
        refreshBookmarks(selectedBookmarkName());
        refreshTree();for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<DocumentEditor*>(workspace.getDocument(i))) {
            view->refreshDocument();workspace.setDocumentTitle(*workspace.getDocument(i), view->title());
        }
        if(selectedWaveVariation==autoWaveVariation&&audio.playing()&&activeWaveSelection&&activeWaveSelection->auditionedPart)
            if(auto* view=viewFor(audioDocument.lock()))
                if(const auto audition=view->wavePartAudition(activeWaveSelection->auditionedPart))
                    audio.setWaveAuditionVisibility(audition->visibleVariations);
        if(waveItemWindow&&waveItemWindow->isVisible()){
            if(waveItemSheet)waveItemSheet->refreshDocument();
            if(waveTrackSheet)waveTrackSheet->refreshDocument();
        }
        updateWindowTitle();
        if(refreshPlayback)updateAudio();
        refreshProperties();commands.commandStatusChanged();
    }
    void refreshComposedPlayback(const ProducerDocument& document){
        if(audioDocument.lock().get()==&document){
            audioRevision=document.playbackRevision();
            for(auto& [dependency,revision]:audioDependencies)
                if(dependency==&document)revision=audioRevision;
        }
        refresh(false);
    }
    void commitLoopComposition(){
        if(!pendingLoopComposition||!pendingLoopComposition->used->load(std::memory_order_acquire))return;
        auto pending=std::move(*pendingLoopComposition);
        pendingLoopComposition.reset();
        const auto source=pending.source.lock();
        if(!source||source->revision()!=pending.revision)return;
        try{
            if(source->apply("Recompose on Loop",[&](auto& root){root=pending.snapshot.root();}))
                refreshComposedPlayback(*source);
        }catch(const std::exception& e){error(e.what());}
    }
    void bindProjectProperties() {
        const auto name=projectSession->name();
        const auto path=projectSession->project().path().string();
        propertySheet.bind(nullptr,nullptr);
        if(!nativeProjectProperties){
            nativeProjectProperties=std::make_unique<desktop::NativeProjectProperties>(
                std::array{TRANS("Name").toStdString(),TRANS("Project File").toStdString()});
            nativeProjectProperties->commandKey=[this](auto key){return propertiesCommandKey(key);};
        }
        nativeProjectProperties->update({name,path.empty()?"Unsaved":path});
    }
    void bindFilePropertyDetails(const juce::String& title,const juce::File& design,const juce::String& runtimePath,
                                 const juce::File& runtime){
        propertySheet.bind(nullptr,nullptr);
        desktop::NativeFileProperties::State state;
        state.title=title.toStdString();
        state.tabs={TRANS("Design").toStdString(),TRANS("Runtime").toStdString(),{}};
        state.files={producer::desktop::nativeFilePropertyDetails(design.getFullPathName(),design),
            producer::desktop::nativeFilePropertyDetails(runtimePath,runtime)};
        if(nativeFileProperties&&nativeFileProperties->matches(state))return;
        const auto sameFile=nativeFileProperties&&nativeFileProperties->title()==state.title;
        auto panel=std::make_unique<desktop::NativeFileProperties>(std::move(state),
            sameFile?nativeFileProperties->selectedPage():0);
        panel->commandKey=[this](auto event){return propertiesCommandKey(event);};
        if(nativeFileProperties&&propertiesWindow&&propertiesWindow->shows(*nativeFileProperties))
            propertiesWindow->display(*panel);
        nativeFileProperties=std::move(panel);
    }
    void bindFileProperties(const ProducerDocument& document){
        const auto& project=projectSession->project();
        juce::File design,runtime;
        juce::String runtimePath;
        if(!document.path().empty())design=juce::File(document.path().string());
        if(document.kind()==dm::Kind::container){
            runtime=runtimeDestination(document,projectSession->runtimeName(document));
            bindFilePropertyDetails(ui("%s Container File Properties",documentFileName(document)),design,
                                    runtime.getFullPathName(),runtime);
            return;
        }
        const auto& entries=projectSession->entries();
        const auto entry=std::find_if(entries.begin(),entries.end(),[&](const auto& value){return value.document.get()==&document;});
        if(entry!=entries.end()&&entry->reference){
            const auto stored=dm::inspectProject(project.root());
            const auto reference=std::find_if(stored.references.begin(),stored.references.end(),[&](const auto& value){return value.child==*entry->reference;});
            if(reference!=stored.references.end()&&!reference->runtimeName.empty()){
                auto path=reference->runtimeName;
                std::replace(path.begin(),path.end(),'\\','/');
                const bool absolute=path.starts_with('/')||(path.size()>1&&path[1]==':');
                if(!absolute&&!stored.runtimeDirectory.empty()){
                    auto directory=stored.runtimeDirectory;
                    std::replace(directory.begin(),directory.end(),'\\','/');
                    if(!directory.ends_with('/'))directory+='/';
                    path=directory+path;
                }
                runtimePath=path;
                if(!project.path().empty()){
                    if(const auto resolved=producer::project::resolveReference(project.path(),path);resolved.path){
                        runtime=juce::File(resolved.path->string());
                        runtimePath=runtime.getFullPathName();
                    }
                }
            }
        }
        const auto kind=ui(juce::String(dm::kindName(document.kind())));
        const auto label=documentFileName(document)+(japaneseUI?TRANS("(%s)").replaceFirstOccurrenceOf("%s",kind):" "+kind);
        bindFilePropertyDetails(ui("%s File Properties",label),design,runtimePath,runtime);
    }
    void refreshProperties(){
        const auto document=target();
        const auto* embeddedPath=embeddedAudioPathProperties&&document?dm::embeddedAudioPath(document->root()):nullptr;
        if(waveItemWindow&&waveItemWindow->isVisible()){
            if(!logicalProperties&&document==active()){
                auto* view=currentView();
                if(showSelectedWaveProperties(view,false))return;
                if(view&&view->selectionKind()==Timeline::Selection::segment&&waveItemWindow->showsNoProperties()
                    &&waveItemSheet&&waveItemSheet->document==document)return;
            }
            waveItemWindow->hide();
            viewSettings->setValue(findViewCommand(showPropertySheet)->preference,true);
        }
        if(propertyContainerMember&&document&&document->kind()==dm::Kind::container&&viewVisible(showPropertySheet)){
            const auto view=dm::inspectContainer(document->root());
            const auto& [index,alias]=*propertyContainerMember;
            if(index<view.objects.size()&&view.objects[index].alias==alias){
                showPropertiesWindow(false,nullptr,{},nullptr,&view.objects[index]);
                return;
            }
        }
        if(const auto file=fileProperties.lock())bindFileProperties(*file);
        else if(projectPropertiesSelected)bindProjectProperties();
        else if(embeddedPath){
            showPropertiesWindow(false,nullptr,{},embeddedPath);
            return;
        }
        else if(!document){
            propertySheet.bind(nullptr,nullptr);
            showPropertiesWindow(true);
            return;
        }
        else if(propertyDlsRegion&&document)propertySheet.bindDlsRegion(document,propertyDlsRegion->first,propertyDlsRegion->second);
        else if(document&&document->kind()==dm::Kind::wave)
            propertySheet.bindWave(document,dynamic_cast<WaveEditor*>(rootEditor(document)));
        else if(auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument());dls&&dls->document==document&&dls->openedPoolWave())
            propertySheet.bindDlsWave(*dls,*dls->openedPoolWave());
        else if(auto* pattern=dynamic_cast<PatternEditor*>(workspace.getActiveDocument());
                pattern&&pattern->document==document&&!logicalProperties&&!tree.treeHasFocus()&&
                !propertyBand&&pattern->selectedPatternNote())
            propertySheet.bind(document,nullptr,pattern);
        else if(auto* chordMap=dynamic_cast<ChordMapEditor*>(workspace.getActiveDocument());
                chordMap&&chordMap->document==document&&!logicalProperties){
            if(chordMap->selectedPathConnection()){
                showPropertiesWindow(false,chordMap);
                return;
            }
            const auto chord=chordMap->selectedChordForProperties();
            const bool group=chordMap->hasSelectedSignpostGroup();
            if(chord||group){
                propertySheet.bind(document,nullptr,nullptr,chord);
                showPropertiesWindow(group);
            }else showPropertiesWindow(false,nullptr,document);
            return;
        }
        else if(document&&document->kind()==dm::Kind::chordMap){
            showPropertiesWindow(false,nullptr,document);
            return;
        }
        else if(propertyMotif&&document)propertySheet.bindMotif(document,*propertyMotif);
        else if(propertyBand&&document){
            if(auto* band=dynamic_cast<BandEditor*>(workspace.getActiveDocument());band&&band->document==document&&band->address==*propertyBand){
                if(!band->available()){propertySheet.bind(nullptr,nullptr);showPropertiesWindow();return;}
                propertyInstrument=band->selectedInstrument();
            }
            propertySheet.bindBand(document,*propertyBand,propertyInstrument);
        } else {
            auto* timeline=logicalProperties?nullptr:currentView();
            if(timeline&&timeline->document==document&&timeline->showsEmptyPropertiesAfterSegmentTriggerUndo()){
                showPropertiesWindow(true);
                return;
            }
            const bool content=embeddedContainerProperties&&dm::embeddedContainer(document->root());
            const bool segmentTimingEditable=!logicalProperties||document==active();
            propertySheet.bind(document,timeline,nullptr,{},content,segmentTimingEditable);
        }
        showPropertiesWindow();
    }
    static bool isPatternTrackPropertyEdit(std::string_view label){
        return label=="Pattern Track Group Assignment"||label=="Pattern Track Flags"||
               label=="Pattern Track Name"||label=="Pattern Track Length"||
               label=="Pattern Track Time Signature and Grid"||label=="Pattern Track Reset Variation Order"||
               label=="Pattern Track Part Name"||label=="Pattern Track Part PChannel"||
               label=="Pattern Track Variation Lock"||label=="Pattern Track Variation Play Order"||
               label=="Pattern Track Default Play Mode"||label=="Pattern Track Chord Level"||
               label=="Pattern Track Selected Note Color"||label=="Pattern Track Unselected Note Color"||
               label=="Pattern Track Inversion Boundaries"||label=="Change Part Variation Compatibility";
    }
    bool scriptHistoryShowsAudioPath(const ProducerDocument* document,std::string_view label) const {
        const auto* view=currentView();
        const bool scriptEdit=label==Timeline::editScriptCallLabel||label==Timeline::pasteScriptRoutinesLabel;
        return scriptEdit&&view&&view->document.get()==document&&
            viewVisible(showPropertySheet)&&dm::embeddedAudioPath(document->root());
    }
    void clearTargetSelection(bool keepPatternTrack=false,bool notifyTimeline=true){
        const auto document=target();const auto oldBand=propertyBand;const auto oldInstrument=propertyInstrument;const auto oldTarget=propertyTarget;
        const auto oldMotif=propertyMotif;
        const auto oldDlsRegion=propertyDlsRegion;
        const auto oldLogical=logicalProperties,oldProject=projectPropertiesSelected,oldAudioPath=embeddedAudioPathProperties;
        const auto oldEmbeddedContainer=embeddedContainerProperties;
        const auto oldContainerMember=propertyContainerMember;
        const auto oldFile=fileProperties;
        for(int i=0;i<workspace.getNumDocuments();++i){
            auto* editor=dynamic_cast<DocumentEditor*>(workspace.getDocument(i));
            if(!editor||editor->document!=document)continue;
            if(auto* view=dynamic_cast<Timeline*>(editor)){
                if(keepPatternTrack&&view->selectedPatternPart())continue;
                if(view==currentView()&&waveItemWindow&&waveItemWindow->isVisible()&&waveTrackSheet
                    &&waveTrackSheet->document==document)
                    continue;
                if(view==currentView()&&waveItemWindow&&waveItemWindow->isVisible()
                    &&waveItemSheet&&waveItemSheet->document==document)
                    waveItemWindow->showNoProperties();
                view->clearSelectionForHistory(notifyTimeline);
            }
            else if(auto* pattern=dynamic_cast<PatternEditor*>(editor))pattern->clearSelection();
        }
        propertyBand=oldBand;propertyInstrument=oldInstrument;propertyTarget=oldTarget;propertyMotif=oldMotif;
        propertyDlsRegion=oldDlsRegion;
        logicalProperties=oldLogical;projectPropertiesSelected=oldProject;embeddedAudioPathProperties=oldAudioPath;fileProperties=oldFile;
        embeddedContainerProperties=oldEmbeddedContainer;
        propertyContainerMember=oldContainerMember;
    }
    void toggleRecording() {
        if(recordTake){stopMusic();return;}
        if(primaryStyle||!transitionRequests.empty())return;
        const auto source=transportDocument();if(!source||source->kind()!=dm::Kind::segment)return;
        if(!midiRecordingInputReady()){error("Enable MIDI and choose a connected MIDI input in MIDI/Performance Options.");return;}
        auto* editor=viewFor(source);std::optional<std::size_t> track;
        for(const auto& t:source->segment().tracks)if(t.classId==0xd2ac2886&&(!track||(editor&&t.index==editor->activeTrack())))track=t.index;
        if(!track){error("Add a Sequence track before recording MIDI.");return;}
        const auto midi=audio.midi().status();
        recordDocument=source;recordTrack=*track;
        recordDropStart=midi.captureDrops+midi.inputDrops+midi.outputDrops;
        const auto session=nextTake++;
        recordTake=std::make_unique<producer::engine::MidiTake>(session);
        if(audio.primaryClockRunning())audio.midi().beginTake(session);
        else if(!playMusic(true,false,session)){recordTake.reset();recordDocument.reset();}
        commands.commandStatusChanged();
    }
    void drainRecording() {
        const auto captured=audio.midi().drainCapture();if(!recordTake)return;
        try{for(const auto& item:captured)recordTake->add(item);const auto midi=audio.midi().status();
            if(midi.activeTake||midi.requestedTake)return;
            recordTake->finish(audio.position());const auto& passes=recordTake->passes();
            recordDocument->apply("Record MIDI",[&](auto& root){std::size_t destination=recordTrack;const auto view=dm::inspectSegment(root);if(std::none_of(view.tracks.begin(),view.tracks.end(),[&](const auto& t){return t.index==destination&&t.classId==0xd2ac2886;}))destination=dm::addTrack(root,dm::TrackType::sequence);for(const auto& pass:passes)producer::formats::appendMidiTake(root,destination,pass);});
            if(midi.captureDrops+midi.inputDrops+midi.outputDrops!=recordDropStart)error("MIDI capacity interrupted recording. The retained portion is available; Undo removes the take.");
            recordTake.reset();recordDocument.reset();refresh();
            if(auto done=std::exchange(afterTake,{}))done(true);
        }catch(const std::exception& e){
            audio.stop(true);std::string reason=e.what();
            try{if(recordTake){recordTake->finish(audio.position());auto root=dm::newSegment("Recovered MIDI Take");producer::music::Tick end=1;for(const auto& pass:recordTake->passes()){producer::formats::appendMidiTake(root,2,pass);for(const auto& event:pass)end=std::max(end,event.time);}dm::setSegmentSettings(root,{std::min<producer::music::Tick>(INT32_MAX,end+1),0,0,0,0});addDocument(std::make_shared<ProducerDocument>(std::move(root),true));reason+="\nThe take is available in Recovered MIDI Take.";}}
            catch(const std::exception& recovery){reason+="\nTake recovery failed: ";reason+=recovery.what();}
            recordTake.reset();recordDocument.reset();error(reason);
            if(auto done=std::exchange(afterTake,{}))done(false);
        }
    }
    void restoreTransportOptions(){
        tempoModifier=desktop::loadTempoModifierOptions(*viewSettings);
        playback.speed=tempoModifier.enabled?tempoModifier.factor:1.0;
        metronomeOptions=desktop::loadMetronomeOptions(*viewSettings);
        performanceOptions=desktop::loadPerformanceOptions(*viewSettings);
        playback.metronome=metronomeOptions.enabled;
        playback.metronomeSound=metronomeOptions.sound;
        playback.voiceLimit=performanceOptions.voices;
        try{
            playback.soundFont=loadPerformanceSoundFont(performanceOptions);
        }catch(const std::exception& e){
            performanceNotice="Saved SoundFont could not be loaded. "+juce::String(e.what());
            using Synth=desktop::PerformanceOptions::Synthesizer;
            if(performanceOptions.synthesizer==Synth::custom){
                performanceOptions.synthesizer=Synth::generalUser;
                try{playback.soundFont=loadPerformanceSoundFont(performanceOptions);}
                catch(const std::exception& fallback){performanceNotice+=" "+juce::String(fallback.what());}
            }
            if(!playback.soundFont&&!halionProduct(performanceOptions.synthesizer))
                performanceOptions.synthesizer=Synth::builtIn;
        }
        if(performanceOptions.rate||performanceOptions.buffer||!performanceOptions.audioDevice.empty()){
            const auto prior=audio.stats();
            if(const auto why=configurePerformanceAudio(performanceOptions);why.isNotEmpty()){
                performanceNotice+=" Saved audio settings could not be applied. "+why;
                restoreAudioDevice(prior);
            }
        }
        audio.midi().configure(performanceOptions.midi,true);
        if(playback.soundFont){
            engine::SegmentPlayback silence;
            silence.settings=playback;
            audio.setMusic(std::move(silence),false);
        }
    }
    void applyMetronomeOptions(const desktop::MetronomeOptions& next){
        const auto old=metronomeOptions;
        metronomeOptions=next;
        playback.metronome=next.enabled;
        playback.metronomeSound=next.sound;
        if(updateAudio(true,false,nullptr,true))desktop::saveMetronomeOptions(*viewSettings,next);
        else {
            metronomeOptions=old;
            playback.metronome=old.enabled;
            playback.metronomeSound=old.sound;
        }
        transportTools.setToggle(TransportOptionsToolbar::Control::metronome,metronomeOptions.enabled);
    }
    void showMetronomeOptions(){
        auto* owner=transportTools.ownerView();
        if(!owner)owner=mainContentView();
        metronomeOptionsWindow=desktop::metronomeOptionsDialog(owner,metronomeOptions,
            [safe=Reference(this)](const auto& next){if(safe)safe->applyMetronomeOptions(next);});
    }
    bool followsTransportCursor() const {
        return transportTools.toggle(TransportOptionsToolbar::Control::playCursor);
    }
    juce::String transportOptionsHoverHelp() {
        return juce::String(transportTools.hoverHelp());
    }
    void applyStandaloneAuditionSettings(engine::PlaybackSettings& settings) const {
        const bool standalone=!audio.primaryClockRunning()&&!hasSecondaries();
        settings.metronome=standalone&&playback.metronome;
        settings.metronomeSound=playback.metronomeSound;
        settings.voiceLimit=playback.voiceLimit;
        settings.soundFont=playback.soundFont;
        settings.countInBars=settings.metronome&&!metronomeOptions.recordOnly?metronomeOptions.bars:0;
        settings.captureCountIn=!metronomeOptions.recordOnly;
    }
    bool midiRecordingInputReady() {
        const auto midi=audio.midi().status();
        return midi.enabled&&midi.inputConnected;
    }
    bool canChangePerformanceAudio() const {
        return !pendingGmStart&&!audio.playing()&&!audio.auditioning()&&!audio.motifAuditionPosition().active()&&
            !hasSecondaries()&&transitionRequests.empty()&&
            !pendingScriptPrimary&&!recordTake&&!waveCapture&&!midiCapture;
    }
    juce::String configurePerformanceAudio(const desktop::PerformanceOptions& options){
        if(const auto why=audio.configureOutput(options.rate,options.buffer,options.audioDevice);!why.empty())return juce::String(why);
        const auto actual=audio.stats();
        if(!actual.outputReady)return actual.error.empty()?"No audio output device":juce::String(actual.error);
        if((options.rate&&std::abs(actual.sampleRate-options.rate)>0.5)||
           (options.buffer&&actual.bufferFrames!=static_cast<unsigned>(options.buffer)))
            return "The output device did not accept the requested rate or buffer size.";
        return {};
    }
    void restoreAudioDevice(const engine::AudioStats& prior){
        if(!prior.outputReady)return;
        if(const auto why=audio.configureOutput(prior.sampleRate,static_cast<int>(prior.bufferFrames),prior.device);!why.empty())
            performanceNotice+=" Could not restore the previous audio output. "+juce::String(why);
    }
    static std::shared_ptr<const engine::SoundFontBank> loadPerformanceSoundFont(const desktop::PerformanceOptions& options){
        using Synth=desktop::PerformanceOptions::Synthesizer;
        if(options.synthesizer==Synth::builtIn)return {};
        if(options.synthesizer==Synth::custom)return desktop::loadSoundFont(options.soundFontPath);
        const auto executable=juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        const auto bank=executable.getParentDirectory().getParentDirectory().getChildFile("Resources/SoundFonts/GeneralUser-GS.sf2");
        return desktop::loadSoundFont(bank.getFullPathName().toStdString());
    }
    bool commitPerformanceOptions(const desktop::PerformanceOptions& next){
        const auto old=performanceOptions;
        const bool audioChanged=old.rate!=next.rate||old.buffer!=next.buffer||old.audioDevice!=next.audioDevice;
        const bool voiceChanged=old.voices!=next.voices;
        const bool soundFontChanged=old.synthesizer!=next.synthesizer||
            (next.synthesizer==desktop::PerformanceOptions::Synthesizer::custom&&old.soundFontPath!=next.soundFontPath);
        if((audioChanged||voiceChanged||soundFontChanged)&&!canChangePerformanceAudio())
            throw std::runtime_error("Stop playback or capture before applying audio initialization settings.");
        if(recordTake)throw std::runtime_error("Stop MIDI recording before changing devices.");
        const auto previousSoundFont=playback.soundFont;
        const auto nextSoundFont=soundFontChanged?loadPerformanceSoundFont(next):previousSoundFont;
        const auto prior=audio.stats();
        if(audioChanged)if(const auto why=configurePerformanceAudio(next);why.isNotEmpty()){
            restoreAudioDevice(prior);
            throw std::runtime_error(why.toStdString());
        }
        if(!audio.midi().configure(next.midi)){
            const auto why=audio.midi().status().error;
            if(audioChanged)restoreAudioDevice(prior);
            throw std::runtime_error(why);
        }
        if(voiceChanged||soundFontChanged){
            playback.voiceLimit=next.voices;
            playback.soundFont=nextSoundFont;
            if(!updateAudio(true,false,nullptr,true)){
                playback.voiceLimit=old.voices;
                playback.soundFont=previousSoundFont;
                audio.midi().configure(old.midi,true);
                if(audioChanged)restoreAudioDevice(prior);
                return false;
            }
        }
        performanceOptions=next;
        performanceNotice.clear();
        desktop::savePerformanceOptions(*viewSettings,next);
        commands.commandStatusChanged();
        return true;
    }
    static std::optional<desktop::HalionProduct> halionProduct(desktop::PerformanceOptions::Synthesizer synth){
        using Synth=desktop::PerformanceOptions::Synthesizer;
        if(synth==Synth::halion7)return desktop::HalionProduct::full;
        if(synth==Synth::halionSonic)return desktop::HalionProduct::sonic;
        return {};
    }
    desktop::PerformanceOptions::Synthesizer displayedSynthesizer() const {
        using Synth=desktop::PerformanceOptions::Synthesizer;
        if(const auto product=pluginInstruments?pluginInstruments->defaultHalion():std::nullopt)
            return *product==desktop::HalionProduct::sonic?Synth::halionSonic:Synth::halion7;
        return performanceOptions.synthesizer;
    }
    void applyPerformanceOptions(desktop::PerformanceOptions next){
        const auto current=pluginInstruments?pluginInstruments->defaultHalion():std::nullopt;
        const auto selected=halionProduct(next.synthesizer);
        if(selected&&selected==current&&!pluginInstruments->defaultError().empty()){
            next.synthesizer=performanceOptions.synthesizer;
            if(commitPerformanceOptions(next))restoreProjectInstruments(true);
            return;
        }
        if(next.synthesizer!=displayedSynthesizer()&&(selected||current)){
            projectPluginInstruments().selectDefault(selected,projectOpen,
                [safe=Reference(this),next=std::move(next)]{
                    return safe&&safe->commitPerformanceOptions(next);
                });
            return;
        }
        if(current)next.synthesizer=performanceOptions.synthesizer;
        commitPerformanceOptions(next);
    }
    producer::formats::Bytes projectPluginState;
    bool preparingPluginExport=false;
    static const dm::ParamObject* halionRecordingObject(const ProducerDocument& document,dm::ParamAddress address){
        const auto& tracks=document.segment().parameters;
        const auto track=std::ranges::find(tracks,address.track,&dm::ParamTrack::index);
        if(track==tracks.end()||!track->issue.empty()||address.object>=track->objects.size())return nullptr;
        const auto& object=track->objects[address.object];
        return address.parameter<object.parameters.size()&&
            dm::instrumentParameter(object.target,object.parameters[address.parameter])?&object:nullptr;
    }
    void clearHalionTake(){
        if(desktop::vst3EditorEditListener.context==this)desktop::vst3EditorEditListener={};
        if(halionTake&&halionTake->voice)halionTake->voice->setTouchedParameter({});
        halionTake.reset();
    }
    bool halionRecordingSource(const HalionTake& take,const engine::TransportPosition& timing) const {
        return audioDocument.lock()==take.document&&!timing.replacedPrimary&&
            !playingStyle&&!scriptPrimary&&!pendingScriptPrimary;
    }
    bool currentHalionRecording(const HalionTake& take) const {
        return take.session.lock()==projectSession&&take.document->revision()==take.revision&&
            std::ranges::find(documents,take.document)!=documents.end()&&pluginInstruments&&
            pluginInstruments->defaultHalionVoice()==take.voice&&pluginInstruments->canChooseHalionProgram(take.target.channel);
    }
    void restoreHalionKnob(const HalionTake& take){
        if(take.captured.empty()||!currentHalionRecording(take))return;
        if(auto* parameter=desktop::findHalionAutomation(take.voice->processor(),take.target.name,std::to_string(take.target.id)))
            parameter->setValue(take.initial);
    }
    void receiveHalionEdit(desktop::Vst3EditorEdit change) noexcept {
        if(!halionTake||change.id!=halionTake->target.id||halionTake->failed)return;
        auto& take=*halionTake;
        using Phase=desktop::Vst3EditorEdit::Phase;
        if(change.phase==Phase::end){
            take.captured.endGesture();
            take.voice->setTouchedParameter({});
            return;
        }
        const auto timing=audio.transportPosition();
        if(timing.phase!=engine::TransportPhase::playing||!halionRecordingSource(take,timing)||
            take.document->revision()!=take.revision||take.parameterRevision!=take.voice->parameterRevision()||
            (take.run&&*take.run!=timing.run))return;
        take.run=timing.run;
        if(change.phase==Phase::begin){
            take.captured.beginGesture();
            take.voice->setTouchedParameter(change.id);
            return;
        }
        if(!std::isfinite(change.value)||change.value<0||change.value>1)return;
        const auto length=take.document->segment().length;
        try{
            if(length>0)take.failed=!take.captured.add(std::clamp<producer::music::Tick>(timing.tick,0,length-1),
                timing.loops,static_cast<float>(change.value));
        }catch(...){take.failed=true;}
    }
    void setHalionRecording(const std::shared_ptr<ProducerDocument>& document,dm::ParamAddress address){
        if(halionTake&&halionTake->document==document&&halionTake->address==address){
            restoreHalionKnob(*halionTake);
            clearHalionTake();
            halionTakeStatus=ui("Knob recording cancelled");
            return;
        }
        if(halionTake){error("A HALion knob recording is already armed. Stop playback or cancel that recording.");return;}
        const auto* object=halionRecordingObject(*document,address);
        if(!object||!pluginInstruments){error("Select a HALion Parameter Control lane.");return;}
        try{
            if(!(dm::trackFlags(document->root(),address.track)&dm::trackPlayEnabled))
                throw std::runtime_error("Enable playback for this Parameter Control track before recording.");
            const auto product=pluginInstruments->defaultHalion();
            auto voice=pluginInstruments->defaultHalionVoice();
            const auto& lane=object->parameters[address.parameter];
            producer::music::InstrumentParameter target{object->target.objectClass,lane.index,object->target.channel,lane.name};
            if(!product||!voice||desktop::halionAutomationComponent(*product)!=target.component||
                !pluginInstruments->canChooseHalionProgram(target.channel))
                throw std::runtime_error("The selected lane needs its HALion default instrument and PChannel.");
            auto* parameter=desktop::findHalionAutomation(voice->processor(),target.name,std::to_string(target.id));
            if(!parameter)throw std::runtime_error("The selected HALion parameter is unavailable. Check its published name and ID.");
            auto take=HalionTake{projectSession,document,voice,address,std::move(target),document->revision(),
                voice->parameterRevision(),std::clamp(parameter->getValue(),0.f,1.f),parameter->isDiscrete(),{},{}};
            const auto timing=audio.transportPosition();
            if(timing.active()){
                if(!halionRecordingSource(take,timing))
                    throw std::runtime_error("Stop the current Segment before arming this recording.");
                take.run=timing.run;
            }else if(primaryDocument!=document||primaryStyle)setPrimary(document);
            if(!pluginInstruments->defaultEditorVisible()&&!pluginInstruments->toggleDefaultEditor())
                throw std::runtime_error("The HALion editor could not be opened.");
            halionTake=std::move(take);
            desktop::vst3EditorEditListener={&voice->processor(),this,[](void* context,desktop::Vst3EditorEdit edit) noexcept{
                static_cast<Main*>(context)->receiveHalionEdit(edit);
            }};
            halionTakeStatus.clear();
        }catch(const std::exception& e){error(e.what());}
    }
    void finishHalionRecording(){
        auto take=std::move(*halionTake);
        take.voice->setTouchedParameter({});
        clearHalionTake();
        if(take.captured.empty()){halionTakeStatus=ui("No HALion knob changes recorded");return;}
        const auto* object=halionRecordingObject(*take.document,take.address);
        if(!object)return;
        try{
            restoreHalionKnob(take);
            const auto& old=object->parameters[take.address.parameter].curves;
            auto edit=take.captured.edit(old,take.initial,take.discrete);
            const auto replaced=edit.replace.size();
            auto first=edit.curves.front().start, last=edit.curves.back().end;
            for(const auto index:edit.replace){
                first=std::min(first,old[index].start);
                last=std::max(last,old[index].end);
            }
            const auto apply=[safe=Reference(this),take=std::move(take),edit=std::move(edit)](int choice){
                if(!safe)return;
                if(choice!=1){safe->halionTakeStatus=safe->ui("Knob recording cancelled");return;}
                try{
                    if(!safe->currentHalionRecording(take)||!desktop::findHalionAutomation(take.voice->processor(),
                        take.target.name,std::to_string(take.target.id)))
                        throw std::runtime_error("The recording target changed. The take was discarded.");
                    take.document->apply("Record HALion Knob",[&](auto& root){
                        dm::applyInstrumentParameterTake(root,take.address,edit.curves,edit.replace);
                    });
                    safe->halionTakeStatus=safe->ui("HALion knob recording applied");
                    safe->refresh();
                    if(auto* view=safe->viewFor(take.document))view->selectParamLane(take.address,false);
                }catch(const std::exception& e){safe->error(e.what());}
            };
            if(replaced==0){apply(1);return;}
            showConfirmation({"Replace Automation Curves",
                "Replace "+std::to_string(replaced)+" overlapping curves in the range "+
                    std::to_string(first)+"–"+std::to_string(last)+" ticks with the HALion recording?",
                desktop::MessageBoxIcon::warning,{{"Replace Curves",1},{"Cancel",0}},1,0},apply);
        }catch(const std::exception& e){error(e.what());}
    }
    void pollHalionRecording(const engine::TransportPosition& timing){
        if(!halionTake)return;
        auto& take=*halionTake;
        if(take.failed||!currentHalionRecording(take)){
            halionTakeStatus=take.failed?ui("HALion knob recording could not store more points"):
                ui("HALion knob recording target changed");
            clearHalionTake();
            return;
        }
        if(const auto revision=take.voice->parameterRevision();revision!=take.parameterRevision){
            if(!desktop::findHalionAutomation(take.voice->processor(),take.target.name,std::to_string(take.target.id))){
                clearHalionTake();
                halionTakeStatus=ui("HALion knob recording target changed");
                return;
            }
            take.parameterRevision=revision;
        }
        if(const auto source=halionRecordingSource(take,timing);
           take.run&&(!timing.active()||*take.run!=timing.run||!source))finishHalionRecording();
        else if(timing.active()&&source)take.run=timing.run;
    }
    void rememberPluginInstrumentEdit(producer::formats::Bytes state){
        projectPluginState=std::move(state);
        commands.commandStatusChanged();
        juce::MessageManager::callAsync([safe=Reference(this)]{if(safe)safe->refresh(false);});
    }
    desktop::PluginInstruments::AutomationContext halionAutomationContext(){
        using namespace producer::music;
        desktop::PluginInstruments::AutomationContext result;
        const auto addUsed=[&](std::uint32_t channel,std::uint8_t control){
            if(channel<16&&control>=firstAssignableController&&control<=lastAssignableController)
                result.usedControllers.emplace(channel,control);
        };
        for(const auto& document:documents)if(document->kind()==dm::Kind::segment){
            const auto& segment=document->segment();
            for(const auto& event:segment.midi)
                if((event.message.status&0xf0)==0xb0)addUsed(event.message.channel,event.message.data1);
            for(const auto& entry:segment.curves)
                if(entry.supported&&entry.curve.controller.type==4)
                    addUsed(entry.curve.channel,entry.curve.controller.data);
        }
        const auto* view=currentView();
        if(!view||view->document->kind()!=dm::Kind::segment)return result;
        const auto document=view->document;
        const auto track=view->activeTrack();
        const auto channel=view->activePartChannel();
        const auto& tracks=document->segment().tracks;
        const auto selected=std::ranges::find(tracks,view->selectedTrackHeader().value_or(track),&dm::TrackInfo::index);
        const auto groups=selected==tracks.end()?1u:selected->groups;
        const auto paramTrack=selected!=tracks.end()&&selected->classId==dm::paramTrackClass?selected->index:SIZE_MAX;
        result.addParameterLane=[safe=Reference(this),session=std::weak_ptr(projectSession),document,groups,paramTrack,
                revision=document->revision()](const producer::music::InstrumentParameter& parameter){
            const auto current=session.lock();
            if(!safe||!current||safe->projectSession!=current||document->revision()!=revision)
                throw std::runtime_error("The Segment changed. Open HALion Automation again.");
            dm::ParamAddress address{paramTrack};
            const auto edited=document->apply("Add Instrument Parameter Lane",[&](auto& root){
                if(address.track==SIZE_MAX){
                    for(const auto& track:document->segment().parameters){
                        const auto info=std::ranges::find(document->segment().tracks,track.index,&dm::TrackInfo::index);
                        if(info->groups==groups&&std::ranges::any_of(track.objects,[](const auto& item){
                            return item.target.stage==dm::paramVst3Instrument;
                        })){
                            address.track=track.index;
                            break;
                        }
                    }
                    if(address.track==SIZE_MAX)address.track=dm::addTrack(root,dm::TrackType::parameters,groups);
                }
                address=dm::addInstrumentParameter(root,address.track,parameter);
            });
            if(edited)safe->refresh();
            if(auto* view=safe->viewFor(document))view->selectParamLane(address,false);
        };
        const auto parts=dm::inspectSequenceParts(document->root(),document->segment());
        const auto part=std::ranges::find_if(parts,[&](const auto& entry){
            return entry.track==track&&entry.channel==channel;
        });
        if(part==parts.end())return result;
        result.part=desktop::PluginInstruments::AutomationSequencePart{channel,part->name+" (PChannel "+
            std::to_string(std::uint64_t(channel)+1)+")",
            [safe=Reference(this),session=std::weak_ptr(projectSession),document,track,channel,
                revision=document->revision()](auto state,std::uint8_t cc){
                const auto current=session.lock();
                if(!safe||!current||safe->projectSession!=current||document->revision()!=revision)
                    throw std::runtime_error("The Sequence Part changed. Open HALion Automation again.");
                current->setPluginInstrumentStateAndAddControllerLane(state,*document,track,channel,{4,cc,0});
                safe->rememberPluginInstrumentEdit(std::move(state));
            }};
        return result;
    }
    desktop::PluginInstruments& projectPluginInstruments(){
        auto* owner = mainContentView();
        if(!pluginInstruments)pluginInstruments=std::make_unique<desktop::PluginInstruments>(owner,audio,
            [this]{return canChangePerformanceAudio();},
            [this](auto state){
                projectSession->setPluginInstrumentState(state);
                rememberPluginInstrumentEdit(std::move(state));
            },[this](auto why){performanceNotice=juce::String(why);},[this]{commands.commandStatusChanged();},
            [this]{return halionAutomationContext();});
        return *pluginInstruments;
    }
    void restoreProjectInstruments(bool force=false){
        const auto* chunk=projectSession->project().root().find("pvst");
        const auto state=chunk?chunk->data:producer::formats::Bytes{};
        if(!force&&state==projectPluginState)return;
        projectPluginState=state;
        const auto product=projectOpen?halionProduct(performanceOptions.synthesizer):std::nullopt;
        if(pluginInstruments||!state.empty()||product)
            projectPluginInstruments().restore(projectPluginState,product);
    }
    bool storePluginInstruments(){
        try{if(pluginInstruments)pluginInstruments->store();return true;}
        catch(const std::exception& e){error(e.what());return false;}
    }
    void showMidiOptions(void* ownerView = nullptr){
        if (performanceOptionsWindow && performanceOptionsWindow->active()) return;
        auto* owner = ownerView ? ownerView : mainContentView();
        const auto source=transportDocument();
        const auto* path=source?dm::enabledEmbeddedAudioPath(source->root()):nullptr;
        if(!path)path=playbackDefaultAudioPath();
        const auto name=path?juce::String(dm::documentName(*path)):
            juce::String(noDefaultAudioPath()?transportAudioPathNames.front():"Standard Stereo");
        auto displayed=performanceOptions;
        displayed.synthesizer=displayedSynthesizer();
        performanceOptionsWindow=desktop::performanceOptionsDialog(owner,displayed,audio.midi().inputs(),audio.midi().outputs(),
            audio.audioOutputs(),audio.stats(),name,canChangePerformanceAudio(),[safe=Reference(this)](const auto& next){
                if(safe)safe->applyPerformanceOptions(next);
            },[safe=Reference(this)](const std::string& message){
                if(safe)safe->error(message);
            });
    }
    void showAddTracks(const std::shared_ptr<ProducerDocument>& document,bool initial=false,std::function<void()> finished={}) {
        if (addTracksDialog && addTracksDialog->active()) return;
        auto owner = mainContentView();
        addTracksDialog = desktop::segmentTracksDialog(owner, document->name(),
            [safe = Reference(this), document, initial, finished=std::move(finished)](auto selected) {
                if (!safe ||
                    std::find(safe->documents.begin(), safe->documents.end(), document) == safe->documents.end()) return;
                try {
                    if (selected && !selected->empty()) {
                        document->apply("Add Tracks", [&](auto& root){ desktop::addSelectedSegmentTracks(root, *selected, initial); });
                        safe->refresh();
                    }
                } catch (const std::exception& e) {
                    safe->error(e.what());
                    return;
                }
                if (finished) finished();
            });
    }
    void createSegment(const std::string& name,std::function<void()> finished,const juce::File& folder) {
        auto document = std::make_shared<ProducerDocument>(dm::newBlankSegment(name), true);
        addDocument(document,true,folder);
        if (primaryDocument != document) setPrimary(document);
        auto* owner = mainContentView();
        newSegmentLengthDialog = desktop::segmentLengthDialog(owner,document->root(),
            [safe = Reference(this), document, finished=std::move(finished)](const auto& length) {
                if (!safe || std::find(safe->documents.begin(), safe->documents.end(), document) == safe->documents.end()) return;
                try {
                    if (length) {
                        document->apply("Segment Length", [&](auto& root){ dm::setSegmentLength(root, *length); });
                        safe->refresh();
                    }
                    safe->showAddTracks(document,true,finished);
                } catch (const std::exception& e) { safe->error(e.what()); }
            });
    }
    void showNewFiles(const juce::File& folder={}) {
        auto* owner = mainContentView();
        newFileWindow = desktop::newFileDialog(owner,
            [safe = Reference(this),folder,session=std::weak_ptr(projectSession)](auto choices,bool useDefaultName) {
                if (safe&&session.lock()==safe->projectSession) safe->createNewFiles(std::move(choices),useDefaultName,folder);
            },folder==juce::File{});
    }
    void createNewFiles(std::vector<desktop::NewFileChoice> choices,bool useDefaultName,const juce::File& folder) {
        if(choices.empty())return;
        auto choice=std::move(choices.front());
        choices.erase(choices.begin());
        std::function<void()> remaining;
        if(!choices.empty())
            remaining=[safe=Reference(this),choices=std::move(choices),useDefaultName,folder]() mutable {
                if(safe)safe->createNewFiles(std::move(choices),useDefaultName,folder);
            };
        createNewFile(choice.kind,std::move(choice.name),useDefaultName,std::move(remaining),folder);
    }
    void createNewFile(dm::Kind kind, juce::String name, bool useDefaultName,std::function<void()> finished,const juce::File& folder) {
        if (kind == dm::Kind::project) {
            if (useDefaultName) name = "Project1";
            confirmProjectClose([this, name, finished=std::move(finished)]{ showNewProject(name,finished); });
            return;
        }
        try {
            if (useDefaultName) {
                const auto stem = name;
                int number = 1;
                do {
                    name = stem + juce::String(number++);
                } while (std::any_of(documents.begin(), documents.end(), [&](const auto& document) {
                    if(document->kind()!=kind)return false;
                    const auto other=kind==dm::Kind::style?styleDisplayName(*document):juce::String(document->name());
                    return name.equalsIgnoreCase(other);
                }));
            }
            const auto text = name.toStdString();
            producer::formats::Chunk root;
            switch (kind) {
                case dm::Kind::project:
                case dm::Kind::unknown: return;
                case dm::Kind::segment: createSegment(text,std::move(finished),folder); return;
                case dm::Kind::style: root = dm::newAuthoringStyle(text); break;
                case dm::Kind::band: root = dm::newBand(text); break;
                case dm::Kind::dls: root = dm::newDls(text); break;
                case dm::Kind::wave: root = dm::newPcmWave(text, 48000, std::vector<float>(48000)); break;
                case dm::Kind::chordMap: root = dm::newChordMap(text); break;
                case dm::Kind::audioPath: root = dm::newAudioPath(text); break;
                case dm::Kind::script: root = dm::newScript(text); break;
                case dm::Kind::container:
                    root = dm::newContainer(text);
                    dm::setDocumentVersion(root,dm::initialContainerVersion);
                    break;
                case dm::Kind::toolGraph: root = dm::newToolGraph(text); break;
            }
            auto document=std::make_shared<ProducerDocument>(std::move(root),true);
            const auto keepEditor=kind==dm::Kind::dls&&workspace.getActiveDocument()!=nullptr;
            addDocument(document,!keepEditor,folder);
            if(kind==dm::Kind::toolGraph)
                if(auto* view=dynamic_cast<ToolGraphEditor*>(rootEditor(document))){
                    view->promptInitialGroup(std::move(finished));
                    return;
                }
            if(kind==dm::Kind::container)
                if(const auto node=treeDocuments.find(document.get());node!=treeDocuments.end())
                    node->second->setOpen(true);
            if(keepEditor){
                auto* collection=treeDocuments.at(document.get());
                auto* file=collection->getParentItem();
                for(auto* row=file->getParentItem();row;row=row->getParentItem())row->setOpen(true);
                file->setOpen(true);
                collection->setOpen(true);
                file->setSelected(true,true);
                tree.scrollToKeepItemVisible(collection->getSubItem(1));
                if(tree.presentationVisible())tree.focusTree();
                commands.commandStatusChanged();
            }
        } catch (const std::exception& e) {
            error(e.what());
            return;
        }
        if(finished)finished();
    }
    bool canComposeChords() const {
        const auto* view=currentView();
        return view&&view->document->kind()==dm::Kind::segment&&!view->document->segment().signposts.empty();
    }
    std::shared_ptr<ProducerDocument> playerSource(dm::Kind kind,const dm::StylePlayerSource& source) const {
        std::shared_ptr<ProducerDocument> found;
        for(const auto& document:documents)if(document->kind()==kind) {
            const auto* id=document->root().find("guid");
            const bool matches=source.identity?id&&id->data.size()==16&&producer::formats::readGuid(id->data,0)==*source.identity:
                !source.filename.empty()&&document->path().filename()==source.filename;
            if(!matches)continue;
            if(found)throw std::runtime_error("More than one Project document matches "+source.name);
            found=document;
        }
        if(!found)throw std::runtime_error("Open the saved StylePlayer source in this Project: "+source.name);
        return found;
    }
    void openStylePlayer() {
        if (stylePlayerDialog_ && stylePlayerDialog_->isShowing()) return;
        try {
            const auto selected=active();
            const auto saved=selected&&selected->kind()==dm::Kind::segment?dm::stylePlayerRecipe(selected->root()):std::nullopt;
            if(saved&&saved->rule!=dm::stylePlayerRuleVersion)
                throw std::runtime_error("This StylePlayer rule version is unavailable. The saved Sequence can still be played.");
            auto settings=saved?saved->settings:dm::StylePlayerSettings{};
            if(!saved){
                settings.measures=12;
                settings.shape=dm::StyleShape::song;
                settings.intro=true;
                settings.ending=true;
            }
            const auto output=saved?selected:nullptr;
            std::vector<std::shared_ptr<ProducerDocument>> styles,maps,templates;
            for(const auto& document:documents) {
                if(document->kind()==dm::Kind::style)styles.push_back(document);
                if(document->kind()==dm::Kind::chordMap)maps.push_back(document);
                if(document->kind()==dm::Kind::segment&&document!=output)templates.push_back(document);
            }
            if(styles.empty())throw std::runtime_error("Open a Style in this Project first");
            const auto source=saved?playerSource(dm::Kind::style,saved->style):
                selected&&selected->kind()==dm::Kind::style?selected:styles.front();
            const auto chordMap=saved&&saved->chordMap?playerSource(dm::Kind::chordMap,*saved->chordMap):nullptr;
            const auto byName=[](const auto& left,const auto& right){
                return juce::String(left->name()).compareNatural(juce::String(right->name()))<0;
            };
            std::stable_sort(styles.begin(),styles.end(),byName);
            std::stable_sort(maps.begin(),maps.end(),byName);
            auto harmony=saved&&saved->segment?playerSource(dm::Kind::segment,*saved->segment):nullptr;
            if(!saved&&selected&&selected->kind()==dm::Kind::segment){
                const auto& segment=selected->segment();
                if(!segment.chords.empty()||!segment.signposts.empty())harmony=selected;
                else if(!segment.commands.empty()){
                    try{if(!dm::inspectCommands(selected->root()).empty())harmony=selected;}
                    catch(const std::runtime_error&){}
                }
            }
            const auto menuNames=[](const auto& entries,bool allowNone){
                juce::StringArray names;
                if(allowNone)names.add("None");
                for(const auto& item:entries)names.add(item->name());
                return names;
            };
            const auto menuIndex=[](const auto& entries,const auto& value,bool allowNone){
                if(!value)return 1;
                return static_cast<int>(std::find(entries.begin(),entries.end(),value)-entries.begin())+(allowNone?2:1);
            };
            auto window=std::make_shared<desktop::StylePlayerDialog>(saved.has_value());
            auto* dialog=window.get();
            dialog->segmentName.setText(output?output->name():source->name()+" Arrangement",false);
            dialog->measures.setText(juce::String(settings.measures),false);
            dialog->motifStartMeasure.setText(juce::String(settings.motifMeasure),false);
            dialog->seed.setText(juce::String(settings.seed),false);
            dialog->style.addItemList(menuNames(styles,false),1);
            dialog->chordMap.addItemList(menuNames(maps,true),1);
            dialog->harmony.addItemList(menuNames(templates,true),1);
            const auto select=[](auto& box,int index){box.setSelectedId(index,juce::dontSendNotification);};
            select(dialog->style,menuIndex(styles,source,false));
            select(dialog->chordMap,menuIndex(maps,chordMap,true));
            select(dialog->harmony,menuIndex(templates,harmony,true));
            select(dialog->shape,static_cast<int>(settings.shape)+1);
            select(dialog->activity,settings.activity+1);
            dialog->intro.setToggleState(settings.intro,juce::dontSendNotification);
            dialog->ending.setToggleState(settings.ending,juce::dontSendNotification);
            select(dialog->variation,settings.variation+1);
            const auto styleFor=[styles](int index){return styles.at(static_cast<std::size_t>(index));};
            const auto updateStyle=[dialog,styleFor](const dm::StylePlayerSettings& value){
                const auto& root=styleFor(dialog->style.getSelectedId()-1)->root();
                auto& bands=dialog->band;
                auto styleBands=dm::inspectStyleBands(root);
                std::erase_if(styleBands,[](const auto& band){return band.address.scope!=dm::BandScope::style;});
                std::stable_sort(styleBands.begin(),styleBands.end(),[](const auto& left,const auto& right){
                    return juce::String(left.name).compareNatural(juce::String(right.name))<0;
                });
                bands.clear(juce::dontSendNotification);
                if(styleBands.empty())bands.addItem(TRANS("Default Band"),1);
                // The default and an explicit selection of the first Band share a row in the menu.
                const int firstBandId=value.band==0?2:1;
                for(const auto& band:styleBands){
                    const auto event=band.address.event;
                    bands.addItem(band.name,event==0?firstBandId:static_cast<int>(event)+2);
                }
                auto& motifs=dialog->motif;
                motifs.clear(juce::dontSendNotification);
                const auto view=dm::inspectStyle(root);
                std::vector<std::pair<std::size_t,juce::String>> motifPreviews;
                for(std::size_t i=0;i<view.patterns.size();++i)if(view.patterns[i].isMotif())
                    motifPreviews.emplace_back(i,view.patterns[i].name);
                motifs.addItem(motifPreviews.empty()?"No Motif":"None",1);
                for(const auto& [index,name]:motifPreviews)motifs.addItem(name,static_cast<int>(index)+2);
                motifs.setEnabled(!motifPreviews.empty());
                dialog->setMotifPreviews(motifPreviews);
                const auto set=[](auto& box,const auto& selected){
                    const int id=selected?static_cast<int>(*selected)+2:1;
                    if(box.indexOfItemId(id)<0)throw std::runtime_error("A saved StylePlayer Band or Motif is missing");
                    box.setSelectedId(id,juce::dontSendNotification);
                };
                set(bands,value.band);set(motifs,value.motif);
            };
            updateStyle(settings);
            dialog->style.onChange=[this,dialog,updateStyle,configured=dialog->style.getSelectedId()]() mutable {
                const auto choice=dialog->style.getSelectedId();
                if(choice==configured)return;
                configured=choice;
                try{updateStyle({});}catch(const std::exception& e){error(e.what());}
            };
            const auto parseNumber=[](juce::String text,std::uint32_t limit)->std::optional<std::uint32_t>{
                const auto input=text.trim().replaceCharacters(juce::String::fromUTF8("０１２３４５６７８９"),"0123456789").toStdString();
                std::uint32_t value=0;
                const auto parsed=std::from_chars(input.data(),input.data()+input.size(),value);
                if(parsed.ec!=std::errc{}||parsed.ptr!=input.data()+input.size()||value>limit)return {};
                return value;
            };
            const auto choice=[](const auto& field){return field.getSelectedId()-1;};
            const auto readSettings=[dialog,parseNumber,choice]{
                const auto number=[parseNumber](const auto& field,std::uint32_t limit){
                    if(const auto value=parseNumber(field.getText(),limit))return *value;
                    throw std::runtime_error("Enter a valid number for the StylePlayer "+field.getTitle().toStdString());
                };
                dm::StylePlayerSettings value;
                value.seed=number(dialog->seed,UINT32_MAX);
                value.measures=static_cast<std::uint16_t>(number(dialog->measures,1024));
                value.shape=static_cast<dm::StyleShape>(choice(dialog->shape));
                value.activity=static_cast<std::uint8_t>(choice(dialog->activity));
                value.variation=static_cast<std::uint8_t>(choice(dialog->variation));
                value.intro=dialog->intro.getToggleState();
                value.ending=dialog->ending.getToggleState();
                if(const auto band=choice(dialog->band);band>0)value.band=static_cast<std::size_t>(band-1);
                if(const auto motif=choice(dialog->motif);motif>0)value.motif=static_cast<std::size_t>(motif-1);
                value.motifMeasure=static_cast<std::uint16_t>(number(dialog->motifStartMeasure,1024));
                return value;
            };
            const auto materialFor=[this](const ProducerDocument& target){
                std::string notice;
                return buildPlayback(target,notice,{},dlsOutputRate(audio.stats()));
            };
            struct PreviewInputs {
                dm::StylePlayerSettings settings;
                int style,chordMap,harmony;
                bool operator==(const PreviewInputs&) const=default;
            };
            const auto readInputs=[dialog,choice,readSettings]{
                return PreviewInputs{readSettings(),choice(dialog->style),choice(dialog->chordMap),choice(dialog->harmony)};
            };
            const auto arrange=[this,materialFor,styleFor,maps=std::move(maps),templates=std::move(templates)]
                (const std::string& name,const PreviewInputs& value,std::optional<producer::formats::Guid> id){
                    const auto style=styleFor(value.style)->snapshot();
                    const auto optionalSource=[](int index,const auto& entries)->std::optional<producer::project::DocumentSnapshot>{
                        return index>0?std::optional(entries.at(static_cast<std::size_t>(index-1))->snapshot()):std::nullopt;
                    };
                    const auto map=optionalSource(value.chordMap,maps),harmony=optionalSource(value.harmony,templates);
                    const auto catalog=desktop::snapshotCatalog(documents);
                    auto arrangement=desktop::composeStylePlayer(name,style,map?&*map:nullptr,harmony?&*harmony:nullptr,value.settings,catalog,id);
                    auto target=std::make_shared<ProducerDocument>(std::move(arrangement.segment),true);
                    auto material=materialFor(*target);
                    return std::tuple{std::move(target),std::move(material),std::move(arrangement.notices)};
                };
            struct StylePreview {
                std::shared_ptr<ProducerDocument> document;
                std::optional<std::uint32_t> lastLength;
                std::optional<PreviewInputs> inputs;
                std::uint64_t run=0;
                producer::music::Tick length=0;
            };
            auto preview=std::make_shared<StylePreview>();
            preview->document=output;
            preview->lastLength=settings.measures;
            const PreviewInputs savedInputs{settings,choice(dialog->style),choice(dialog->chordMap),choice(dialog->harmony)};
            const auto previewRunning=[this,preview]{
                if(!preview->run)return false;
                const auto position=audio.auditionPosition();
                return position.run==preview->run-1||(position.run==preview->run&&position.active());
            };
            dialog->onPlayMotif=[this,dialog,choice,styleFor,preview](std::size_t index){
                try{
                    const auto device=audio.stats();
                    if(!device.outputReady)throw std::runtime_error("No audio output device");
                    const auto sourceIndex=choice(dialog->style);
                    const auto owner=styleFor(sourceIndex);
                    const auto style=dm::inspectStyle(owner->root());
                    const auto& pattern=style.patterns.at(index);
                    if(!pattern.isMotif())return;
                    desktop::StylePreviewOptions options;
                    const auto position=audio.auditionPosition();
                    const bool following=preview->document&&position.run==preview->run&&position.active();
                    const auto band=choice(dialog->band);
                    auto selectedBand=band>0?std::optional(static_cast<std::size_t>(band-1)):std::nullopt;
                    if(following){
                        options.harmony=dm::segmentHarmony(preview->document->segment(),position.tick);
                        if(preview->inputs&&preview->inputs->style==sourceIndex)
                            selectedBand=preview->inputs->settings.band;
                    }
                    if(!pattern.hasBand&&selectedBand)options.band=dm::BandAddress::styleBand(*selectedBand);
                    auto variations=styleVariationFor(*owner,index);
                    const auto queries=desktop::softwareDlsQueries(dlsOutputRate(device));
                    auto phrase=desktop::previewStylePattern(owner->snapshot(),style,index,
                        desktop::snapshotCatalog(documents),options,variations,{},&queries);
                    auto& material=phrase.playback;
                    material.settings.voiceLimit=playback.voiceLimit;
                    material.settings.soundFont=playback.soundFont;
                    material.settings.speed=playback.speed;
                    if(const auto* path=transportAudioPath())material.audioPath=desktop::prepareAudioPath(*path,phrase.notices);
                    audio.auditionMotif(std::move(material));
                }catch(const std::exception& e){error(e.what());}
            };
            dialog->onStopMotif=[this]{audio.stopMotifAudition();};
            dialog->previewStatus=[this,preview]()->std::optional<double>{
                const auto position=audio.auditionPosition();
                if(!preview->run||position.run>preview->run||(position.run==preview->run&&!position.active()))return {};
                if(position.run<preview->run)return 0.0;
                return static_cast<double>(position.tick)/static_cast<double>(preview->length);
            };
            dialog->onStopPreview=[this,preview,previewRunning]{
                if(previewRunning())audio.stopAudition();
                preview->run=0;
            };
            const auto playPreview=[this,dialog,preview](std::shared_ptr<ProducerDocument> document,
                producer::engine::SegmentPlayback material,std::optional<PreviewInputs> inputs){
                const auto run=audio.auditionPosition().run+1;
                const auto duration=material.length;
                audio.audition(std::move(material));
                preview->document=std::move(document);
                preview->inputs=std::move(inputs);
                preview->run=run;
                preview->length=duration;
                dialog->showLengthPreview();
            };
            const auto startPreview=[this,readInputs,arrange,materialFor,preview,playPreview,initialLength=settings.measures]
                (std::uint32_t length,bool recompose){
                if(!audio.stats().outputReady)return;
                try{
                    auto document=preview->document;
                    auto inputs=preview->inputs;
                    auto material=[&]{
                        if(!length&&document)return materialFor(*document);
                        auto current=readInputs();
                        if(!length)current.settings.measures=initialLength;
                        if(!recompose&&document&&inputs==current)return materialFor(*document);
                        auto [generated,generatedPlayback,notices]=arrange("StylePlayer Preview",current,{});
                        document=std::move(generated);
                        inputs=current;
                        return std::move(generatedPlayback);
                    }();
                    playPreview(std::move(document),std::move(material),std::move(inputs));
                    preview->lastLength=length;
                }catch(const std::exception& e){error(e.what());}
            };
            const auto restartPreviewWith=[this,arrange,preview,previewRunning,playPreview,savedInputs](auto field,auto value){
                if(!previewRunning()||!audio.stats().outputReady)return;
                // Keep the running arrangement's other inputs, including when playing a saved preview at Length 0.
                auto next=preview->inputs.value_or(savedInputs);
                if(next.settings.*field==value)return;
                next.settings.*field=value;
                try{
                    auto [document,material,notices]=arrange("StylePlayer Preview",next,{});
                    if(previewRunning())playPreview(std::move(document),std::move(material),std::move(next));
                }catch(const std::exception& e){error(e.what());}
            };
            dialog->shape.onChange=[dialog,choice,restartPreviewWith]{
                restartPreviewWith(&dm::StylePlayerSettings::shape,static_cast<dm::StyleShape>(choice(dialog->shape)));
            };
            dialog->intro.onClick=[dialog,restartPreviewWith]{
                if(dialog->intro.getToggleState())
                    restartPreviewWith(&dm::StylePlayerSettings::intro,true);
                else
                    dialog->stopLengthPreview();
            };
            dialog->ending.onClick=[dialog,restartPreviewWith]{
                if(dialog->ending.getToggleState())
                    restartPreviewWith(&dm::StylePlayerSettings::ending,true);
            };
            dialog->band.onChange=[this,dialog,choice,arrange,preview,previewRunning]{
                if(!previewRunning()||!preview->inputs||preview->inputs->style!=choice(dialog->style))return;

                // Use the running arrangement's settings while other edits are still in the dialog.
                auto next=*preview->inputs;
                const auto band=choice(dialog->band);
                next.settings.band=band>0?std::optional(static_cast<std::size_t>(band-1)):std::nullopt;
                if(next==*preview->inputs)return;
                try{
                    auto [document,material,notices]=arrange(preview->document->name(),next,
                        dm::objectIdentity(preview->document->root()));
                    if(audio.updateAudition(std::move(material),preview->run)){
                        preview->document=std::move(document);
                        preview->inputs=std::move(next);
                    }
                }catch(const std::exception& e){error(e.what());}
            };
            const auto readLength=[dialog,parseNumber]{return parseNumber(dialog->measures.getText(),1024);};
            dialog->chordMap.onChange=[dialog,previewRunning,readLength,startPreview]{
                if(dialog->chordMap.getSelectedId()<=1||previewRunning())return;
                if(const auto length=readLength();length&&*length)startPreview(*length,false);
            };
            dialog->measures.onTab=[readLength,startPreview,preview]{
                const auto length=readLength();
                if(length==preview->lastLength)return;
                preview->lastLength=length;
                if(length&&*length)startPreview(*length,false);
            };
            dialog->onPlayPreview=[dialog,readLength,startPreview]{
                if(const auto length=readLength())startPreview(*length,false);
                else dialog->showLengthError();
            };
            dialog->onRecomposePreview=[dialog,readLength,startPreview]{
                if(const auto length=readLength();length&&*length)startPreview(*length,true);
                else dialog->showLengthError();
            };
            dialog->canCompose=[dialog,readLength]{
                if(const auto length=readLength();length&&*length)return true;
                dialog->showLengthError();
                return false;
            };
            auto complete =
                [safe=Reference(this),readInputs,arrange,output]
                (desktop::StylePlayerDialog& state, int result){
                    state.stopLengthPreview();
                    state.stopMotifPreview();
                    if(!safe||!result)return;
                    try{
                        const auto name=state.segmentName.getText().trim().toStdString();
                        if(name.empty())throw std::runtime_error("Enter a name for the generated Segment");
                        std::optional<producer::formats::Guid> id;
                        if(output)if(const auto* identity=output->root().find("guid"))id=producer::formats::readGuid(identity->data,0);
                        auto [validation,material,notices]=arrange(name,readInputs(),id);
                        (void)material.compile(48000);
                        auto target=output?output:validation;
                        if(output) {
                            output->apply("Recompose StylePlayer",[&](auto& root){root=validation->root();});
                            if(auto* timeline=safe->viewFor(output))timeline->clearSelection();
                            safe->openDocument(output);safe->refresh();
                        }else safe->addDocument(target);
                        safe->setPrimary(target);
                        if(result==2)safe->playMusic(true,true);
                        if(!notices.empty()){
                            juce::String message;
                            for(const auto& line:notices)message+=juce::String(line)+"\n";
                            safe->showNotice(desktop::MessageBoxIcon::information,"StylePlayer",message);
                        }
                    }catch(const std::exception& e){safe->error(e.what());}
                };
            const std::weak_ptr<desktop::StylePlayerDialog> weak(window);
            if (dialog->show(mainContentView(), [weak,complete=std::move(complete)](int result) {
                    if (const auto state = weak.lock()) complete(*state,result);
                })) stylePlayerDialog_ = std::move(window);
        }catch(const std::exception& e){
            showMainNotice(desktop::MessageBoxIcon::warning,"DirectMusic Producer",e.what());
        }
    }
    void showApplicationWarning(const juce::String& title,const juce::String& message,ApplicationWarningLayout layout,
                                std::function<void()> closed) {
        if(applicationWarning&&applicationWarning->active())return;
        const auto toRect=[](IntRect area){
            return desktop::sequence::Rect{static_cast<float>(area.getX()),static_cast<float>(area.getY()),
                static_cast<float>(area.getWidth()),static_cast<float>(area.getHeight())};
        };
        const auto placement=IntRect{layout.width,layout.height}
            .withCentre(mainScreenBounds().getCentre()).constrainedWithin(windowWorkArea(mainContentView()).reduced(12));
        applicationWarning=std::make_unique<desktop::ApplicationWarningWindow>(title.toStdString(),message.toStdString(),
            desktop::ApplicationWarningWindow::Layout{layout.width,layout.height,toRect(layout.messageBounds),
                toRect({layout.warningOrigin.x-1,layout.warningOrigin.y-1,30,28}),layout.background});
        if(!applicationWarning->show(mainContentView(),toRect(placement),closed)){
            applicationWarning.reset();
            if(closed)closed();
        }
    }
    void showComposeWarning(const juce::String& message,ApplicationWarningLayout layout) {
        showApplicationWarning("Signpost Track",message,layout,
            [safe = Reference(this), focus = focusBeforeMenu()]() mutable {
                if(safe)safe->restoreWindowFocus(focus);
            });
    }
    void applyChordComposition(const std::shared_ptr<ProducerDocument>& segment,std::size_t track,std::uint32_t seed) {
        const auto changed=desktop::composeSegmentChords(*segment,desktop::snapshotCatalog(documents),track,seed);
        if(auto* timeline=viewFor(segment))timeline->chordCompositionFinished(track);
        if(changed)refresh();
    }
    void showComposeChords(std::optional<std::size_t> requested={}) {
        if(!canComposeChords())return;
        auto* view=currentView();
        const auto segment=view->document;
        const auto& tracks=segment->segment().signposts;
        const auto* selected=view->selectedSignpostTrack();
        const auto first=std::find_if(tracks.begin(),tracks.end(),[](const auto& lane){return !lane.events.empty();});
        const auto track=requested.value_or(selected?selected->index:first!=tracks.end()?first->index:tracks.front().index);
        const auto warn=[this](const juce::String& reason){
            showMainNotice(desktop::MessageBoxIcon::warning,"Signpost Track",
                "Unable to compose chords.\n"+reason);
        };
        try{
            const auto map=desktop::segmentCompositionMap(segment->snapshot(),desktop::snapshotCatalog(documents),track);
            if(!map){
                showComposeWarning(
                    "Unable to compose chords.\n"
                    "There must be chordmap track with a chordmap and either a\n"
                    "style track with a style or a pattern track.\n"
                    "If you wish to vary the chordmap or style at runtime, you can\n"
                    "designate these as 'Audition (Design) Only' in their track\n"
                    "property pages",
                    {391,165,{63,20,311,86},{22,25},0xffffffff});
                return;
            }
            const auto lane=std::find_if(tracks.begin(),tracks.end(),[&](const auto& candidate){return candidate.index==track;});
            if(lane==tracks.end()||lane->events.empty()){
                warn("Insert a Signpost and assign its group in the Chordmap.");
                return;
            }
            std::uint32_t availableGroups=0;
            for(const auto& signpost:map->signposts)availableGroups|=signpost.groups;
            if(std::ranges::any_of(lane->events,[availableGroups](const auto& event){
                return (event.chords&availableGroups&dm::signpostGroupMask)==0;
            })){
                showComposeWarning(
                    "Unable to compose chords.\n"
                    "The composition engine was unable to find any chords in the\n"
                    "chordmap that matched the given signposts.",
                    {391,126,{63,18,311,44},{22,24},0xffffffff});
                return;
            }
            if(map->nodes.empty()||dm::hasChordMapSignpostRoles(*map)){
                applyChordComposition(segment,track,map->nodes.empty()?0:nextChordPathSeed++);
                return;
            }
            showTextEntry({composeChordsTitle,
                    "Replace the Chord Track in these groups using "+map->name+" and the selected Signpost Track?",
                    "Seed (0–4294967295)", "Compose", 75, "Compose Chords display unavailable",
                    "PRODUCER_COMPOSE_SEED_SURFACE_FAILURE", false, "Seed"}, "0",
                [safe=Reference(this),segment,track](std::optional<juce::String> entered){
                    if(!safe||!entered)return;
                    try{
                        const auto text=entered->trim().toStdString();
                        std::uint32_t seed=0;
                        const auto parsed=std::from_chars(text.data(),text.data()+text.size(),seed);
                        if(parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size())
                            throw std::runtime_error("Enter a seed from 0 to 4294967295");
                        safe->applyChordComposition(segment,track,seed);
                    }catch(const std::exception& e){safe->error(e.what());}
                });
        }catch(const std::exception& e){warn(juce::String::fromUTF8(e.what()));}
    }
    static desktop::TextChoiceContent::Choices projectChoices(const juce::StringArray& names, int selected,
            float japanesePopupHeight = 11, float japaneseFaceHeight = 15) {
        desktop::TextChoiceContent::Choices choices{{}, selected};
        choices.items.reserve(static_cast<std::size_t>(names.size()));
        for (int index = 0; index < names.size(); ++index) {
            const auto label = names[index];
            choices.items.push_back({index + 1, label.toStdString(),
                producerJapaneseTextHeight(label, 12, japanesePopupHeight), true, std::nullopt, false,
                producerJapaneseTextHeight(label, 15, japaneseFaceHeight)});
        }
        return choices;
    }

    void showNativeProjectChoice(desktop::TextChoiceContent::Form form, std::vector<desktop::TextChoiceContent::Field> fields,
            std::function<void(const desktop::TextChoiceContent::Value&)> accept) {
        const auto title = form.title;
        projectChoiceSheet_.show(mainContentView(), title.c_str(), true,
            [accept = std::move(accept)](std::optional<desktop::TextChoiceContent::Value> values) {
                if (values) accept(*values);
            }, std::move(form), std::move(fields));
    }

    void showProjectChoice(ProjectChoiceForm layout, const juce::StringArray& names, std::function<void(int)> accept,
            int selected = 1) {
        using Content = desktop::TextChoiceContent;
        constexpr int height = 184, cancelWidth = 61, gap = 16;
        const auto acceptLeft = static_cast<float>((layout.width - layout.acceptWidth - cancelWidth - gap) / 2);
        const auto acceptWidth = static_cast<float>(layout.acceptWidth);
        Content::Form form{layout.width, height, {acceptLeft, 147, acceptWidth, 28},
            {acceptLeft + acceptWidth + gap, 147, cancelWidth, 28}, layout.title, layout.description,
            layout.acceptLabel, "Cancel", layout.failureStatus, layout.failureVariable, layout.title, layout.labelColon, true};
        const auto fieldWidth = layout.width * 4 / 5;
        const auto fieldLeft = static_cast<float>((layout.width - fieldWidth) / 2);
        std::vector<Content::Field> fields{{{fieldLeft, 104, static_cast<float>(fieldWidth), 22}, layout.fieldLabel,
            projectChoices(names, selected)}};
        showNativeProjectChoice(std::move(form), std::move(fields), [accept = std::move(accept)](const Content::Value& value) {
            accept(std::get<int>(value.front()));
        });
    }
    void showTextEntry(desktop::TextEntryContent::Layout layout, const juce::String& initialText,
                       std::function<void(std::optional<juce::String>)> finish) {
        const auto restoreBookmark = std::string_view(layout.title) == newBookmarkName.title;
        const auto safe = Reference(this);
        textEntrySheet_.show(mainContentView(), std::move(layout), initialText.toStdString(),
            [safe, restoreBookmark, finish=std::move(finish)](std::optional<std::string> entered) {
                if (safe && restoreBookmark) safe->bookmarkTools.focusAdd();
                finish(entered ? std::optional(juce::String::fromUTF8(entered->c_str())) : std::nullopt);
            });
    }
    void showNewProject(const juce::String& initialName = "Project1",std::function<void()> finished={}) {
        showTextEntry(newProjectName, initialName,
            [safe = Reference(this), finished = std::move(finished)](std::optional<juce::String> entered) {
                if (!safe || !entered) return;
                const auto name = entered->trim();
                if (name.isEmpty()) {
                    safe->error("Name must not be empty");
                    return;
                }
                safe->replaceProject(std::make_shared<producer::project::Session>(name.toStdString()));
                if (finished) finished();
            });
    }
    enum class OpenSelection { one, multiple };
    void chooseFilePanel(desktop::AppKitFilePanel::Mode mode, const juce::String& title,
                         const juce::File& initial, const juce::String& pattern, const juce::String& invalidType,
                         bool multiple, const juce::String& accessoryLabel,
                         std::function<void(const juce::Array<juce::File>&, bool)> completed) {
        desktop::AppKitFilePanel::Options options{
            title.toStdString(), initial.getFullPathName().toStdString(), {}, invalidType.toStdString(),
            multiple, accessoryLabel.toStdString()
        };
        for (const auto& filter : juce::StringArray::fromTokens(pattern, ";", "")) {
            if (filter.startsWith("*."))
                options.extensions.push_back(filter.substring(2).toStdString());
        }
        filePanel = std::make_unique<desktop::AppKitFilePanel>(mode, options,
            [safe = Reference(this), completed = std::move(completed)](const auto& selection) {
                if (!safe) return;
                safe->filePanel.reset();
                juce::Array<juce::File> files;
                for (const auto& path : selection.paths)
                    files.add(juce::File(path.string()));
                completed(files, selection.replacesExistingFile);
            });
    }
    void chooseOpenFiles(const juce::String& title, const juce::File& initial,
                         const juce::String& pattern, OpenSelection selection,
                         std::function<void(const juce::Array<juce::File>&)> completed,
                         const char* invalidType = "Choose a file with an allowed extension.") {
        const auto multiple = selection == OpenSelection::multiple;
        if (filePanel || midiImportPanel) return;
        chooseFilePanel(desktop::AppKitFilePanel::Mode::open, title, initial, pattern, ui(invalidType),
                        multiple, {}, [completed = std::move(completed)](const auto& files, bool) { completed(files); });
    }
    void chooseSaveFile(const juce::String& title, const juce::File& initial,
                        const juce::String& pattern, bool warnAboutOverwriting,
                        std::function<void(const juce::File&)> completed, bool showMidiType = false) {
        juce::ignoreUnused(warnAboutOverwriting);
        if (filePanel || midiImportPanel) {
            completed({});
            return;
        }
        chooseFilePanel(desktop::AppKitFilePanel::Mode::save, title, initial, pattern,
                        ui("Choose a file with an allowed extension."), false,
                        showMidiType ? ui(midiCaptureFileTypeLabel) : juce::String{},
                        [completed = std::move(completed)](const auto& files, bool) { completed(files.getFirst()); });
    }
    void chooseOpen(){
        chooseOpenFiles("Open Producer document",{},
            "*.pro;*.sgp;*.sgt;*.stp;*.sty;*.bnp;*.bnd;*.dlp;*.dls;*.wav;*.wvp;*.cdp;*.cdm;*.aup;*.spp;*.cop;*.tgp;*.mid;*.midi",
            OpenSelection::one,[safe=Reference(this)](const auto& files){
                const auto file=files.getFirst();
                if(safe&&file.existsAsFile())safe->openPath(file);
            });
    }
    void chooseReferenceProject(){
        if(confirmationPending)return;
        chooseOpenFiles("Open Reference Project",{},"*.pro",OpenSelection::one,
            [safe=Reference(this)](const auto& files){
                const auto selected=files.getFirst();
                if(!safe||selected==juce::File{})return;
                try{
                    const auto path=std::filesystem::canonical(selected.getFullPathName().toStdString());
                    auto session=std::make_shared<const project::Session>(project::Session::load(path));
                    if(safe->projectSession->attachReferenceProject(std::move(session)))safe->refresh();
                }catch(const std::exception& e){safe->error(e.what());}
            },"Choose a Producer project (.pro) file.");
    }
    void previewReferenceSegment(const std::shared_ptr<const project::Session>& reference,const ProducerDocument& source) {
        const auto& projects=projectSession->referenceProjects();
        if(std::ranges::find(projects,reference)==projects.end())return;
        for(int i=0;i<workspace.getNumDocuments();++i)
            if(auto* preview=dynamic_cast<ReferenceSegmentPreview*>(workspace.getDocument(i));preview&&preview->document==&source){
                workspace.setActiveDocument(preview);
                return;
            }
        auto* preview=new ReferenceSegmentPreview(reference,source);
        workspace.addDocument(preview,editorWindowColour,true);
        workspace.fitWindows();
        workspace.setActiveDocument(preview);
    }
    void confirmReferenceProjectClose(const std::shared_ptr<const project::Session>& reference) {
        if(confirmationPending)return;
        const auto files=projectSession->filesLinkedFrom(*reference);
        const auto close=[safe=Reference(this),reference,linked=!files.empty()]{
            if(!safe)return;
            if(linked&&safe->audio.playing())safe->stopMusic();
            safe->projectSession->detachReferenceProject(*reference);
            safe->workspace.closeProjectDocuments([&](const desktop::Workspace::Document& component){
                const auto* preview=dynamic_cast<const ReferenceSegmentPreview*>(&component);
                return !preview||preview->project!=reference;
            });
            safe->refresh();
        };
        if(files.empty()){close();return;}
        juce::String message="Closing this Reference Project makes these Segment Trigger links unavailable in the current Project.\n";
        for(const auto& file:files)message+="\n"+juce::String(file.string());
        confirmationPending=true;
        showConfirmation({"Close Reference Project "+std::string(reference->name()),message.toStdString(),
            desktop::MessageBoxIcon::warning,{{"Yes",1},{"No",0}},1,0},
            [safe=Reference(this),close](int answer){
                if(!safe)return;
                safe->confirmationPending=false;
                if(answer==1)close();
            });
    }
    juce::File projectDirectory() const {
        const auto path=projectSession->project().path().parent_path();
        return path.empty()?juce::File{}:juce::File(path.string());
    }
    juce::File treeDocumentFolder(const ProducerDocument& document) const {
        const auto base=projectDirectory();
        if(document.path().empty()){
            const auto draft=projectSession->draftDirectory(document);
            return draft.empty()?base:juce::File(draft.string());
        }
        const juce::File parent(document.path().parent_path().string());
        return base!=juce::File{}&&parent.isAChildOf(base)?parent:base;
    }
    void createProjectFolder(const juce::File& parent={}) {
        if(projectDirectory()==juce::File{}){
            saveProjectToFile([safe=Reference(this)](bool saved){
                if(safe&&saved)safe->createProjectFolder();
            });
            return;
        }
        const auto directory=parent==juce::File{}?projectDirectory():parent;
        if(!directory.isDirectory()){error("The selected Project folder is unavailable");return;}
        const auto folder=directory.getNonexistentChildFile("New Folder",{},false);
        if(const auto result=folder.createDirectory();result.failed()){error(result.getErrorMessage().toStdString());return;}
        refreshTree();
        beginFolderRename(folder);
    }
    void beginFolderRename(const juce::File& folder) {
        if(!rootItem||!folder.isAChildOf(projectDirectory())||!folder.isDirectory())return;
        const auto relative=folder.getRelativePathFrom(projectDirectory()).toStdString();
        auto* row=projectFolderRow(relative);
        for(auto* parent=row->getParentItem();parent;parent=parent->getParentItem())parent->setOpen(true);
        row->setSelected(true,true);
        tree.scrollToKeepItemVisible(row);
        tree.beginRename(row->renameBounds(),folder.getFileName(),
            [safe=Reference(this),session=std::weak_ptr(projectSession),folder](const auto& name){
                if(!safe||session.lock()!=safe->projectSession||name==folder.getFileName())return;
                if(name.isEmpty()||name.containsAnyOf("/\\:")||name.startsWithChar('.')){
                    safe->error("Enter a valid folder name");
                    return;
                }
                const auto to=folder.getSiblingFile(name);
                try{
                    safe->projectSession->moveProjectPath(folder.getFullPathName().toStdString(),to.getFullPathName().toStdString());
                    safe->refresh();
                    auto* renamed=safe->projectFolderRow(to.getRelativePathFrom(safe->projectDirectory()).toStdString());
                    for(auto* parent=renamed->getParentItem();parent;parent=parent->getParentItem())parent->setOpen(true);
                    renamed->setSelected(true,true);
                    safe->tree.scrollToKeepItemVisible(renamed);
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    bool treeHasEditFocus() const {
        return tree.treeHasFocus();
    }
    static bool isTreeClipboardCommand(int command) {
        return command==editCut||command==editCopy||command==editPaste||command==editPasteOverwrite;
    }
    const ProjectItem* selectedProjectTreeItem() const {
        const auto* item=dynamic_cast<const ProjectItem*>(tree.getSelectedItem(0));
        return item&&!item->unavailable?item:nullptr;
    }
    std::shared_ptr<ProducerDocument> treePathDocument(const juce::var& source) const {
        const auto* drag=dynamic_cast<const ProjectTreeDrag*>(source.getObject());
        const auto document=drag?drag->document.lock():nullptr;
        return document&&std::ranges::find(documents,document)!=documents.end()?document:nullptr;
    }
    bool canUseProjectFolder(const juce::File& folder) const {
        const auto base=projectDirectory();
        return projectOpen&&(folder==juce::File{}||
            ((folder==base||folder.isAChildOf(base))&&folder.isDirectory()&&!folder.isSymbolicLink()));
    }
    bool canCutTreePath(const juce::var& source) const {
        const auto base=projectDirectory();
        if(!projectOpen||base==juce::File{})return false;
        if(const auto* folder=dynamic_cast<const ProjectFolderDrag*>(source.getObject()))
            return folder->folder.isAChildOf(base)&&canUseProjectFolder(folder->folder);
        if(const auto document=treePathDocument(source)){
            if(document->path().empty())return true;
            const juce::File path(document->path().string());
            return path.isAChildOf(base)&&path.existsAsFile()&&!path.isSymbolicLink();
        }
        return false;
    }
    bool canTransferTreePath(const juce::var& source,const juce::File& folder,bool copy) const {
        if(!canUseProjectFolder(folder))return false;
        const auto target=folder==juce::File{}?projectDirectory():folder;
        if(const auto* row=dynamic_cast<const ProjectFolderDrag*>(source.getObject())){
            return target!=juce::File{}&&canCutTreePath(source)&&target!=row->folder&&!target.isAChildOf(row->folder)&&
                (copy||(target!=row->folder.getParentDirectory()&&!target.getChildFile(row->folder.getFileName()).exists()));
        }
        if(const auto document=treePathDocument(source)){
            if(copy)return true;
            if(!canCutTreePath(source)||target==treeDocumentFolder(*document))return false;
            return document->path().empty()||!target.getChildFile(juce::File(document->path().string()).getFileName()).exists();
        }
        return false;
    }
    std::optional<juce::File> treePasteFolder(const ProjectItem& item) const {
        if(item.projectFolder)return item.projectFolder;
        if(const auto document=treePathDocument(item.dragDescription))return treeDocumentFolder(*document);
        return {};
    }
    bool hasTreeClipboard() const {
        return treeClipboard&&treeClipboard->clipboardRevision==projectFileClipboard.changeToken();
    }
    bool canPasteTreePath(const juce::File& folder) {
        if(!canUseProjectFolder(folder))return false;
        if(!hasTreeClipboard()){
            const auto token=projectFileClipboard.changeToken();
            return token&&!filterProjectClipboardFiles(projectFileClipboard.files(*token)).isEmpty();
        }
        return treeClipboard->snapshot||
            (treeClipboard->session.lock()==projectSession&&canTransferTreePath(treeClipboard->source,folder,!treeClipboard->cut));
    }
    bool canEditTree(int command) {
        const auto* item=selectedProjectTreeItem();
        if(!item)return false;
        if(item->motifOwner)return canEditTreeMotif(command,item->motifIndex);
        if(command==editPaste){
            const auto folder=treePasteFolder(*item);
            return folder&&canPasteTreePath(*folder);
        }
        if(command==editCut)return canCutTreePath(item->dragDescription);
        if(command==editCopy)return treePathDocument(item->dragDescription)!=nullptr||
            (dynamic_cast<const ProjectFolderDrag*>(item->dragDescription.getObject())&&canCutTreePath(item->dragDescription));
        return false;
    }
    void editTree(int command) {
        const auto* item=selectedProjectTreeItem();
        if(!item)return;
        if(command==editPaste&&!item->motifOwner){
            if(const auto folder=treePasteFolder(*item))pasteTreePath(*folder);
        }else if(canEditTree(command)){
            if(item->motifOwner)editTreeMotif(command,item->motifOwner,item->motifIndex);
            else copyTreePath(item->dragDescription,command==editCut);
        }
    }
    void copyTreePath(juce::var source,bool cut) {
        if(cut&&!canCutTreePath(source))return;
        if(!flushScripts())return;
        std::optional<project::DocumentSnapshot> snapshot;
        if(!cut)if(const auto document=treePathDocument(source))snapshot=document->snapshot();
        if(!snapshot&&!canCutTreePath(source))return;
        cancelProjectFilePaste();
        treeClipboard=TreeClipboard{std::move(snapshot),std::move(source),projectSession,projectFileClipboard.changeToken(),cut};
        clipboard={};
        commands.commandStatusChanged();
    }
    void addTreePasteItem(desktop::MenuModel& menu,const juce::File& folder) {
        menu.addItem(TRANS("Paste"),canPasteTreePath(folder),false,
            projectMenuAction([folder](Main& main){main.pasteTreePath(folder);}));
    }
    void pasteTreePath(const juce::File& folder) {
        if(!canUseProjectFolder(folder))return;
        if(!hasTreeClipboard()){
            if(const auto token=projectFileClipboard.changeToken()){
                projectFileClipboard.files(*token);
                pendingProjectFilePaste=ProjectFilePaste{projectSession,projectSession->project().path(),
                    folder,tree.selectionRevision(),*token};
            }
            return;
        }
        if(!canPasteTreePath(folder))return;
        cancelProjectFilePaste();
        const auto item=*treeClipboard;
        if(transferTreePath(item.source,folder,!item.cut,item.snapshot)&&item.cut)treeClipboard.reset();
        commands.commandStatusChanged();
    }
    bool transferTreePath(const juce::var& source,const juce::File& folder,bool copy,
                          const std::optional<project::DocumentSnapshot>& snapshot={}) {
        if(snapshot?!canUseProjectFolder(folder):!canTransferTreePath(source,folder,copy))return false;
        if(!flushScripts())return false;
        const auto directory=folder==juce::File{}?projectDirectory():folder;
        const auto target=std::filesystem::path(directory.getFullPathName().toStdString());
        try{
            std::shared_ptr<ProducerDocument> document;
            std::filesystem::path transferredFolder;
            if(const auto* row=dynamic_cast<const ProjectFolderDrag*>(source.getObject())){
                const auto from=std::filesystem::path(row->folder.getFullPathName().toStdString());
                if(copy){
                    documents.reserve(documents.size()+projectSession->entries().size());
                    auto copied=projectSession->copyProjectFolder(from,target);
                    transferredFolder=std::move(copied.directory);
                    documents.insert(documents.end(),copied.documents.begin(),copied.documents.end());
                }else{
                    transferredFolder=target/from.filename();
                    projectSession->moveProjectPath(from,transferredFolder);
                }
            }else{
                document=treePathDocument(source);
                if(copy){
                    documents.reserve(documents.size()+1);
                    document=projectSession->pasteDocument(snapshot?*snapshot:document->snapshot(),target);
                    documents.push_back(document);
                }else if(document->path().empty())projectSession->moveProjectDraft(*document,target);
                else projectSession->moveProjectPath(document->path(),target/document->path().filename());
            }
            refresh();
            if(document)selectTreeDocument(document);
            else if(rootItem){
                auto* row=projectFolderRow(transferredFolder.lexically_relative(projectSession->project().path().parent_path()));
                for(auto* parent=row->getParentItem();parent;parent=parent->getParentItem())parent->setOpen(true);
                row->setSelected(true,true);
                tree.scrollToKeepItemVisible(row);
            }
            if(tree.presentationVisible())tree.focusTree();
            commands.commandStatusChanged();
            return true;
        }catch(const std::exception& e){error(e.what());return false;}
    }
    void confirmTreeAction(const juce::String& title,const juce::String& message,const juce::String& button,
            std::function<void(Main&)> action) {
        if(confirmationPending||afterTake||recordTake)return;
        showProjectActionConfirmation(title,message,{{button.toStdString(),1},{"Cancel",0}},1,
            [safe=Reference(this),
             session=std::weak_ptr(projectSession),action=std::move(action)](int answer){
                if(!safe||answer!=1||session.lock()!=safe->projectSession)return;
                try{action(*safe);}
                catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void confirmTreeRevert(const std::shared_ptr<ProducerDocument>& document) {
        if(!document->dirty())return;
        confirmTreeAction("Revert to Saved","Discard unsaved edits to \""+documentFileName(*document)+"\"?","Revert",
            [document](Main& main){
                if(document->revertToSaved()){
                    main.projectSession->openSegmentIdentity(*document);
                    main.refresh();
                }
            });
    }
    void confirmTreeDelete(const juce::File& file) {
        const bool folder=file.isDirectory();
        auto message="Move \""+file.getFileName()+"\" to Trash?";
        if(folder)message+=" Its files and subfolders will also move to Trash.";
        confirmTreeAction(folder?"Delete Folder":"Delete File",message,"Delete",[file](Main& main){
            const auto removed=main.projectSession->removeProjectPath(file.getFullPathName().toStdString(),[&]{
                if(file.exists()&&!file.moveToTrash())throw std::runtime_error("Could not move the selected item to Trash");
            });
            for(const auto& document:removed)main.forgetDraft(document);
            main.workspace.closeProjectDocuments([&](const desktop::Workspace::Document& view){
                const auto* editor=dynamic_cast<const DocumentEditor*>(&view);
                return !editor||std::ranges::find(removed,editor->document)==removed.end();
            });
            main.refresh();
        });
    }
    void beginProjectRename() {
        if(!rootItem||!tree.presentationVisible())return;
        const auto previous=projectSession->project().path();
        tree.scrollToKeepItemVisible(rootItem);
        tree.beginRename(rootItem->renameBounds(),projectSession->name(),
            [safe=Reference(this),session=std::weak_ptr(projectSession),previous](const auto& name){
                if(!safe||session.lock()!=safe->projectSession)return;
                try {
                    safe->projectSession->renameProject(name.toStdString());
                    if(!previous.empty()&&previous!=safe->projectSession->project().path())
                        safe->recentProjects.removeString(juce::File(previous.string()).getFullPathName());
                    safe->rememberProjectPath();
                    safe->rememberTransportAudioPath();
                    safe->rememberEditorViews();
                    safe->refresh();
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void chooseDuplicateProject() {
        if(confirmationPending||!flushScripts()||!storePluginInstruments())return;
        const auto source=projectDirectory();
        const auto parent=source==juce::File{}?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):source.getParentDirectory();
        const auto suggested=parent.getNonexistentChildFile(juce::String(projectSession->name())+" Copy",{},false);
        chooseSaveFile("Duplicate "+juce::String(projectSession->name()),suggested.withFileExtension(".pro"),"*.pro",false,
            [safe=Reference(this),session=projectSession](const juce::File& file){
                if(!safe||session!=safe->projectSession||file==juce::File{})return;
                const auto folder=file.getSiblingFile(file.getFileNameWithoutExtension());
                const auto copy=folder.getChildFile(file.getFileNameWithoutExtension()+".pro");
                try {
                    session->duplicateProject(copy.getFullPathName().toStdString());
                    safe->addRecentProject(copy);
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void confirmProjectDelete() {
        if(confirmationPending||afterTake||recordTake)return;
        const auto path=projectSession->project().path();
        auto message="Delete Project \""+juce::String(projectSession->name())+"\"? Unsaved changes will be discarded.";
        if(!path.empty())message+="\nYou can also move its design files inside the Project folder to Trash.";
        std::vector<desktop::ClassicMessageOptions::Button> buttons;
        if(path.empty())buttons.push_back({"Delete",1});
        else {
            buttons.push_back({"Delete Design Files",2});
            buttons.push_back({"Project File Only",1});
        }
        const auto preferred=buttons.size();
        buttons.push_back({"Cancel",0});
        showProjectActionConfirmation("Delete Project",message,std::move(buttons),preferred,
            [safe=Reference(this),session=projectSession,path](int answer){
                if(!safe||answer==0||safe->projectSession!=session)return;
                try {
                    if(!path.empty()){
                        juce::Array<juce::File> files;
                        if(answer==2){
                            const auto folder=std::filesystem::weakly_canonical(path.parent_path());
                            for(const auto& entry:session->entries()){
                                if(!entry.document||entry.document->path().empty())continue;
                                const auto child=std::filesystem::weakly_canonical(entry.document->path());
                                const auto relative=child.lexically_relative(folder);
                                if(!relative.empty()&&*relative.begin()!=".."&&std::filesystem::is_regular_file(child))
                                    files.addIfNotAlreadyThere(juce::File(child.string()));
                            }
                        }
                        const juce::File projectFile(path.string());
                        if(projectFile.existsAsFile())files.add(projectFile);
                        desktop::trashProjectFiles(files);
                        safe->recentProjects.removeString(projectFile.getFullPathName());
                        safe->saveRecentProjects();
                    }
                    safe->replaceProject(nullptr);
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    static constexpr const char* insertProjectFilter="*.sgp;*.sgt;*.stp;*.sty;*.bnp;*.bnd;*.dlp;*.dls;*.wvp;*.cdp;*.cdm;*.aup;*.spp;*.cop;*.tgp";
    static juce::Array<juce::File> filterProjectClipboardFiles(const juce::Array<juce::File>* offered) {
        juce::Array<juce::File> files;
        if(offered){
            const juce::WildcardFileFilter filter(insertProjectFilter,{},{});
            for(const auto& file:*offered)
                if(file.existsAsFile()&&filter.isFileSuitable(file))files.add(file);
        }
        return files;
    }
    void cancelProjectFilePaste() {
        pendingProjectFilePaste.reset();
        projectFileClipboard.cancel();
    }
    void pollProjectFilePaste() {
        if(projectFileClipboard.poll())commands.commandStatusChanged();
        if(!pendingProjectFilePaste)return;
        const auto& paste=*pendingProjectFilePaste;
        if(paste.session.lock()!=projectSession||paste.projectPath!=projectSession->project().path()||
            paste.selectionRevision!=tree.selectionRevision()||!canUseProjectFolder(paste.folder)||
            projectFileClipboard.changeToken()!=paste.token||hasTreeClipboard()){
            cancelProjectFilePaste();
            return;
        }
        if(projectFileClipboard.pending())return;
        const auto request=std::exchange(pendingProjectFilePaste,std::nullopt);
        const auto files=filterProjectClipboardFiles(projectFileClipboard.readyFiles(request->token));
        if(projectFileClipboard.changeToken()==request->token)insertProjectPaths(files,request->folder);
    }
    void insertProjectPaths(const juce::Array<juce::File>& files,const juce::File& folder={}) {
        if(!projectOpen||files.isEmpty())return;
        try {
            std::vector<std::filesystem::path> paths;
            for(const auto& file:files)paths.emplace_back(file.getFullPathName().toStdString());
            documents.reserve(documents.size()+paths.size());
            importedToolGraphsAwaitingGroup.reserve(importedToolGraphsAwaitingGroup.size()+paths.size());
            const auto inserted=projectSession->insertFiles(paths,folder.getFullPathName().toStdString());
            for(const auto& document:inserted){
                documents.push_back(document);
                if(document->kind()==dm::Kind::toolGraph)importedToolGraphsAwaitingGroup.push_back(document.get());
            }
            const auto& last=inserted.back();
            refreshTree();
            treeDocuments.at(last.get())->setOpen(true);
            selectTreeDocument(last,juce::sendNotification);
            if(tree.presentationVisible())tree.focusTree();
        }catch(const std::exception& e){error(e.what());}
    }
    void chooseInsertProjectFiles(const juce::File& folder={}){
        if(!projectOpen)return;
        chooseOpenFiles("Insert Files into Project",folder==juce::File{}?projectDirectory():folder,
            insertProjectFilter,OpenSelection::multiple,
            [safe=Reference(this),session=projectSession,folder](const auto& files){
                if(safe&&safe->projectSession==session)safe->insertProjectPaths(files,folder);
            });
    }
    void chooseMediaImport(bool midi){
        if(midi){chooseMidiImport();return;}
        chooseOpenFiles("Import Wave File",{},"*.wav",OpenSelection::one,
            [safe=Reference(this)](const auto& files){
                const auto file=files.getFirst();
                if(safe&&file.existsAsFile())safe->openPath(file);
            });
    }
    void chooseMidiImport(){
        if(filePanel||midiImportPanel||confirmationPending)return;
        auto* const parent=mainContentView();
        if(!parent)return;
        auto* const editor=workspace.getActiveDocument();
        constexpr std::array extensions{"mid","midi"};
        midiImportPanel=std::make_unique<desktop::AppKitOpenFileSheet>(
            parent,ui("Import Standard MIDI File").toStdString(),extensions,
            [safe=Reference(this),session=std::weak_ptr(projectSession),parent,
             editorRef=desktop::Workspace::DocumentReference(editor),hadEditor=editor!=nullptr,
             restore=focusBeforeMenu()](filedialogbridge_status status,filedialogbridge_error reason,
                                        const std::filesystem::path& path){
                if(!safe)return;
                safe->midiImportPanel.reset();
                if(session.lock()!=safe->projectSession||parent!=safe->mainContentView()||
                   (hadEditor&&!editorRef)||
                   static_cast<desktop::Workspace::Document*>(editorRef)!=safe->workspace.getActiveDocument())return;
                if(status==FILEDIALOGBRIDGE_SELECTED){
                    const juce::File file{juce::String(path.string())};
                    if(file.hasFileExtension("mid;midi")&&file.existsAsFile()){
                        safe->openPath(file);
                        return;
                    }
                    safe->error(safe->ui("Choose a file with an allowed extension.").toStdString());
                }else if(status==FILEDIALOGBRIDGE_FAILED){
                    safe->error(filedialogbridge_error_message(reason));
                }else{
                    restoreMenuFocus(restore);
                }
            });
        if(const auto reason=midiImportPanel->startError();reason!=FILEDIALOGBRIDGE_OK){
            midiImportPanel.reset();
            if(reason!=FILEDIALOGBRIDGE_PARENT_BUSY)error(filedialogbridge_error_message(reason));
        }
    }
    enum class ProjectImport { midi, wave, variations };
    void chooseProjectImport(ProjectImport mode,const juce::File& folder) {
        const auto title=mode==ProjectImport::midi?"Import MIDI Files as Segments":
            mode==ProjectImport::wave?"Import Wave Files as Segments":"Import Wave Files as Segment Variations";
        chooseOpenFiles(title,folder==juce::File{}?projectDirectory():folder,
            mode==ProjectImport::midi?"*.mid;*.midi":"*.wav",OpenSelection::multiple,
            [safe=Reference(this),session=projectSession,mode,folder](const auto& files){
                if(safe&&safe->projectSession==session&&!files.isEmpty())
                    safe->importProjectFiles(files,mode,folder);
            });
    }
    void importProjectFiles(const juce::Array<juce::File>& files,ProjectImport mode,const juce::File& folder) {
        try {
            std::vector<std::shared_ptr<ProducerDocument>> imported;
            const auto add=[&](auto root){imported.push_back(std::make_shared<ProducerDocument>(std::move(root),true));};
            juce::StringArray notices;
            if(mode==ProjectImport::midi){
                for(const auto& file:files){
                    auto converted=producer::formats::importMidi(producer::formats::readFile(file.getFullPathName().toStdString()),
                        file.getFileNameWithoutExtension().toStdString());
                    for(const auto& notice:converted.notices)notices.addIfNotAlreadyThere(juce::String(notice));
                    add(std::move(converted.segment));
                }
            }else{
                const bool variations=mode==ProjectImport::variations;
                if(variations&&files.size()>32)throw std::runtime_error("Select up to 32 Waves for a Segment with variations");
                auto segment=producer::formats::Chunk{};
                std::size_t track=0;
                std::int64_t length=0;
                for(int i=0;i<files.size();++i){
                    const auto& file=files.getReference(i);
                    const auto name=file.getFileNameWithoutExtension().toStdString();
                    if(i==0||!variations){
                        segment=dm::newBlankSegment(name,false);
                        track=dm::addWaveTrack(segment);
                        length=0;
                    }
                    auto root=producer::formats::Chunk::parse(producer::formats::readFile(file.getFullPathName().toStdString()));
                    auto wave=dm::makeWaveDocument(std::move(root),name);
                    const auto pcm=dm::inspectPcm(wave);
                    const auto duration=std::llround(static_cast<double>(pcm.frames)*10000000.0/pcm.sampleRate);
                    if(duration<=0)throw std::runtime_error("Cannot import an empty Wave");
                    const auto mask=std::uint32_t{1}<<(variations?i:0);
                    dm::insertWaveItem(segment,track,0,wave,{0,0,duration},mask,dm::waveSourceLoop(wave));
                    length=std::max<std::int64_t>(length,duration);
                    add(std::move(wave));
                    if(!variations||i==files.size()-1){
                        if(variations){
                            const auto used=files.size()==32?UINT32_MAX:(std::uint32_t{1}<<files.size())-1;
                            dm::changeWavePart(segment,{track,0},{0,used});
                            dm::setWavePartVisibleVariations(segment,{{track,0},used,true});
                        }
                        dm::setSegmentLength(segment,{.milliseconds=static_cast<std::uint64_t>((length+9999)/10000)});
                        add(std::move(segment));
                    }
                }
            }
            auto updated=*projectSession;
            for(const auto& document:imported)updated.add(document,folder.getFullPathName().toStdString());
            documents.reserve(documents.size()+imported.size());
            *projectSession=std::move(updated);
            documents.insert(documents.end(),imported.begin(),imported.end());
            refreshTree();
            openTreeDocument(imported.back());
            if(!notices.isEmpty())
                showNotice(desktop::MessageBoxIcon::information,"MIDI Import",notices.joinIntoString("\n"));
        }catch(const std::exception& e){error(e.what());}
    }
    desktop::AudioExportRequest exportRequest(const ProducerDocument& source,const juce::File& file,
            producer::music::Tick begin,producer::music::Tick end,double rate) const {
        auto catalog=desktop::snapshotCatalog(documents);
        catalog.push_back(projectSession->project().snapshot());
        const auto* path=transportAudioPath();
        return {source.snapshot(),std::move(catalog),begin,end,rate,file.getFullPathName().toStdString(),waveSelectionFor(source),
            path?std::optional(*path):std::nullopt,referencePlaybackCatalogs(),playback.soundFont};
    }
    static bool sameOutputPath(const std::filesystem::path& first,const std::filesystem::path& second){
        if(first.empty()||second.empty())return false;
        std::error_code error;
        return std::filesystem::equivalent(first,second,error)||
            std::filesystem::weakly_canonical(first)==std::filesystem::weakly_canonical(second);
    }
    void protectCaptureSource(const std::filesystem::path& destination,const std::filesystem::path& source) const {
        if(sameOutputPath(destination,source))
            throw std::runtime_error("Choose a different destination. Capture cannot replace a Project source.");
    }
    void validateWaveCaptureDestination(const std::filesystem::path& destination) const {
        if(rangeExportUses(destination))
            throw std::runtime_error("Audio range export is already using this destination");
        if(midiCapture&&sameOutputPath(destination,midiCaptureFile.getFullPathName().toStdString()))
            throw std::runtime_error("MIDI capture is already using this destination");
        protectCaptureSource(destination,projectSession->project().path());
        for(const auto& document:documents){
            protectCaptureSource(destination,document->path());
            if(document->kind()!=dm::Kind::segment||document->path().empty())continue;
            for(const auto& item:dm::inspectWaveItems(document->root())){
                if(item.reference.filename.empty())continue;
                const auto source=project::resolveReference(document->path(),item.reference.filename);
                if(source.path)protectCaptureSource(destination,*source.path);
            }
        }
    }
    bool rangeExportUses(const std::filesystem::path& destination) const {
        return exportJob&&std::ranges::any_of(rangeExportDestinations,[&](const auto& path){
            return sameOutputPath(destination,path);
        });
    }
    bool waveCaptureUses(const std::filesystem::path& destination) const {
        return waveCapture&&std::any_of(waveCapture->destinations().begin(),waveCapture->destinations().end(),
            [&](const auto& path){return sameOutputPath(path,destination);});
    }
    void showWaveCaptureOptions(){
        if(fileOutputStartFailed)return;
        constexpr int cancelCapture=4;
        auto perform=[safe=Reference(this)](int choice){
            if(!safe||!choice)return;
            if(choice==cancelCapture){
                if(safe->waveCapture&&safe->waveCapture->cancel())safe->audio.setOutputCapture(nullptr);
                return;
            }
            if(safe->waveCapture||safe->fileOutputStartFailed)return;
            safe->waveCaptureSource=static_cast<WaveCaptureSource>(choice);
            safe->updateWaveCaptureControls(safe->audio.stats().outputReady);
        };
        if (!waveCaptureMenu_) waveCaptureMenu_ = std::make_unique<desktop::ClassicContextMenu>();
        using Item = desktop::ClassicContextMenu::Item;
        std::vector<Item> items;
        if (waveCapture) items.push_back({cancelCapture, TRANS("Cancel WAV Capture")});
        else items = {
            Item::heading("WAV Capture Source"),
            {.id=1,.label=TRANS("Automatic"),.checked=waveCaptureSource==WaveCaptureSource::automatic},
            {.id=2,.label=TRANS("Mix Output"),.checked=waveCaptureSource==WaveCaptureSource::mix},
            {.id=3,.label=TRANS("AudioPath FileOutput"),.checked=waveCaptureSource==WaveCaptureSource::fileOutput}
        };
        if(!exportTools.displayed())return;
        waveCaptureMenu_->openNative(exportTools.menuHost(),exportTools.menuAnchor(ExportControl::waveCapture),items,"WAV Capture menu",
            "PRODUCER_WAV_CAPTURE_MENU_SURFACE_FAILURE", {.minimumWidth=184,.fontHeight=14.0f}, std::move(perform));
    }
    producer::engine::FileOutputLayout captureFileOutput() const {
        if(auto active=audio.playingFileOutput())return *active;
        const auto* path=primaryDocument?dm::enabledEmbeddedAudioPath(primaryDocument->root()):nullptr;
        if(!path)path=transportAudioPath();
        if(!path)return {};
        std::vector<std::string> notices;
        if(const auto plan=desktop::prepareAudioPath(*path,notices))return plan->fileOutput;
        return {};
    }
    void chooseWaveCapture(){
        if(waveCapture||fileOutputStartFailed)return;
        const auto initial=waveCaptureFile==juce::File{}
            ?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):waveCaptureFile;
        chooseSaveFile("Export to Wave: Set Filename",initial,"*.wav",false,
            [safe=Reference(this)](const juce::File& file){
                if(!safe||safe->waveCapture||file==juce::File{})return;
                if(!file.hasFileExtension("wav")){safe->error("Choose a .wav destination for WAV capture");return;}
                safe->waveCaptureFile=file;
                safe->exportTools.setDestination(desktop::NativeExportToolbar::Destination::wave,
                    file.getFileName().toStdString(),file.getFullPathName().toStdString());
                safe->waveCaptureResult.clear();
                safe->updateWaveCaptureControls(safe->audio.stats().outputReady);
            });
    }
    void showFileOutputStartFailure(const std::filesystem::path& destination,const std::exception& failure){
        fileOutputStartFailed=true;
        waveCaptureResult="FileOutput capture could not start";
        updateWaveCaptureControls(audio.stats().outputReady);
        const auto closed=[safe=Reference(this)]{
            if(safe)safe->exportTools.focus(ExportControl::waveCapture);
        };
        fileOutputWarning=std::make_unique<desktop::FileOutputWarningWindow>(destination.string(),failure.what());
        if(!fileOutputWarning->show(mainContentView(),closed)) {
            fileOutputWarning.reset();
            closed();
        }
    }
    void clearWaveCaptureDestination(){
        waveCaptureFile=juce::File{};
        exportTools.setDestination(desktop::NativeExportToolbar::Destination::wave,{},{});
    }
    void clearFileOutputFailure(){
        fileOutputStartFailed=false;
        fileOutputWarning.reset();
        clearWaveCaptureDestination();
        waveCaptureResult.clear();
        updateWaveCaptureControls(audio.stats().outputReady);
    }
    void startWaveCapture(){
        const auto file=waveCaptureFile;
        if(file==juce::File{}||waveCapture||fileOutputStartFailed)return;
        producer::engine::FileOutputLayout layout;
        try{
            if(waveCaptureSource!=WaveCaptureSource::mix)layout=captureFileOutput();
            if(waveCaptureSource==WaveCaptureSource::fileOutput&&!layout.configured())
                throw std::runtime_error("The AudioPath has no FileOutput effects");
        }catch(const std::exception& e){error(e.what());return;}
        const auto start=[safe=Reference(this),file,layout]{
            if(!safe||safe->waveCapture||safe->waveCaptureFile!=file)return;
            const std::filesystem::path path=file.getFullPathName().toStdString();
            auto failurePath=path;
            try{
                if(!layout.issue.empty())throw std::runtime_error(layout.issue);
                std::vector<std::filesystem::path> destinations{path};
                for(std::size_t index=1;index<layout.buffers;++index)
                    destinations.push_back(path.parent_path()/(path.stem().string()+std::to_string(index)+path.extension().string()));
                for(const auto& destination:destinations){
                    failurePath=destination;
                    safe->validateWaveCaptureDestination(destination);
                    if(layout.buffers&&std::filesystem::exists(std::filesystem::symlink_status(destination)))
                        throw std::runtime_error("FileOutput destination already exists: "+destination.filename().string());
                }
                failurePath=path;
                const auto stats=safe->audio.stats();
                if(!stats.outputReady)throw std::runtime_error("No active audio output is available for WAV capture");
                auto take=std::make_unique<desktop::WaveCapture>(std::move(destinations),stats.sampleRate,
                    layout.buffers?std::optional(layout.pathKey):std::nullopt);
                if(!safe->audio.setOutputCapture(take.get(),stats.sampleRate))
                    throw std::runtime_error("The audio output changed. Start WAV capture again.");
                safe->waveCapture=std::move(take);
                safe->waveCaptureRate=stats.sampleRate;
                safe->waveCaptureResult.clear();
                safe->updateWaveCaptureControls(true);
            }catch(const desktop::WaveCapture::FileOutputStartError& e){safe->showFileOutputStartFailure(e.destination,e);}
            catch(const std::exception& e){
                if(layout.configured())safe->showFileOutputStartFailure(failurePath,e);
                else safe->error(e.what());
            }
        };
        if(layout.configured())start();
        else confirmCaptureReplacement(file,"WAV",start);
    }
    void confirmCaptureReplacement(const juce::File& file,const juce::String& format,std::function<void()> start){
        if(!file.existsAsFile()){start();return;}
        desktop::ClassicMessageOptions options{"Replace "+format.toStdString()+" capture?",
            "Replace "+file.getFileName().toStdString()+" when this capture is saved?",
            desktop::MessageBoxIcon::warning,{{"Replace",1,true},{"Cancel",0}},1,0};
        const auto replace=[start=std::move(start)](int result){if(result==1)start();};
        showMainMessage(std::move(options),replace);
    }
    void finishWaveCapture(){
        if(waveCapture->stage()!=desktop::WaveCapture::Stage::recording)return;
        audio.setOutputCapture(nullptr);
        waveCapture->finish();
        updateWaveCaptureControls(false);
    }
    void updateWaveCaptureControls(bool outputReady){
        using Stage=desktop::WaveCapture::Stage;
        const auto stage=waveCapture?waveCapture->stage():Stage::cancelled;
        const auto recording=stage==Stage::recording;
        const auto finishing=stage==Stage::finishing;
        const auto browseEnabled=!waveCapture&&!fileOutputStartFailed;
        const auto captureEnabled=fileOutputStartFailed||(waveCapture?recording||finishing:outputReady&&waveCaptureFile!=juce::File{});
        const auto title=fileOutputStartFailed?"Clear failed WAV capture":
            !waveCapture?"Start WAV Capture":recording?"Stop WAV Capture":"Finalizing WAV...";
        const auto source=waveCaptureSource==WaveCaptureSource::mix?"Mix Output":
            waveCaptureSource==WaveCaptureSource::fileOutput?"AudioPath FileOutput":"Automatic";
        const juce::String tooltip=fileOutputStartFailed?"Clear failed WAV capture":
            recording?"Stop WAV capture (right-click to cancel)":finishing?"Finalizing WAV (right-click to cancel)":
            juce::String("Start or stop export to WAV file. Right-click to change source (")+source+").";
        exportTools.setControl(ExportControl::waveBrowse,{"Choose WAV capture destination","Set Wave Filename",browseEnabled});
        exportTools.setControl(ExportControl::waveCapture,{title,tooltip.toStdString(),captureEnabled,recording||fileOutputStartFailed});
    }
    void pollWaveCapture(){
        if(!waveCapture)return;
        using Stage=desktop::WaveCapture::Stage;
        const auto stage=waveCapture->stage();
        if(stage!=Stage::succeeded&&stage!=Stage::cancelled&&stage!=Stage::failed)return;
        audio.setOutputCapture(nullptr);
        if(stage==Stage::succeeded){
            waveCaptureResult=waveCapture->bufferCapture()?
                "Captured "+juce::String(waveCapture->destinations().size())+" FileOutput WAV(s)":"Captured "+waveCaptureFile.getFileName();
            clearWaveCaptureDestination();
        }
        else if(stage==Stage::cancelled)waveCaptureResult="WAV capture cancelled";
        else{
            waveCaptureResult="WAV capture failed";
            quitAfterExport={};
            try{waveCapture->rethrowFailure();}catch(const std::exception& e){error(e.what());}
            catch(...){error("Unknown WAV capture failure");}
        }
        waveCapture.reset();
        updateWaveCaptureControls(audio.stats().outputReady);
        completeQuitAfterExports();
    }
    void completeQuitAfterExports(){
        if(!exportJob&&!waveCapture&&!midiCapture&&quitAfterExport){auto done=std::move(quitAfterExport);done();}
    }
    void chooseMidiCapture(){
        if(midiCapture)return;
        const auto initial=midiCaptureFile==juce::File{}
            ?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):midiCaptureFile;
        chooseSaveFile("Export to MIDI: Set Filename",initial,"*.mid;*.midi",false,
            [safe=Reference(this)](const juce::File& file){
                if(!safe)return;
                safe->exportTools.focus(ExportControl::midiBrowse);
                if(safe->midiCapture||file==juce::File{})return;
                if(!file.hasFileExtension("mid;midi")){safe->error("Choose a .mid or .midi destination for MIDI capture");return;}
                safe->midiCaptureFile=file;
                safe->exportTools.setDestination(desktop::NativeExportToolbar::Destination::midi,
                    file.getFileName().toStdString(),file.getFullPathName().toStdString());
                safe->midiCaptureResult.clear();
                safe->updateMidiCaptureControls(safe->audio.stats().outputReady);
            }, true);
    }
    void showMidiCaptureOptions(){
        if(midiCapture||midiCaptureFile==juce::File{})return;
        auto closed=[safe=Reference(this)](std::optional<bool> leadIn){
            if(!safe)return;
            if(leadIn){
                safe->midiCaptureLeadIn=*leadIn;
                safe->viewSettings->setValue("midi-capture-lead-in",*leadIn);
            }
            safe->exportTools.focus(ExportControl::midiCapture);
        };
        if(midiExportStartWindow&&midiExportStartWindow->active())return;
        midiExportStartWindow=std::make_unique<desktop::MidiExportStartWindow>(midiCaptureLeadIn);
        if(!midiExportStartWindow->show(mainContentView(),closed)) {
            midiExportStartWindow.reset();
            closed(std::nullopt);
        }
    }
    void startMidiCapture(){
        const auto file=midiCaptureFile;
        if(file==juce::File{}||midiCapture)return;
        const auto start=[safe=Reference(this),file]{
            if(!safe||safe->midiCapture||safe->midiCaptureFile!=file)return;
            try{
                const auto path=file.getFullPathName().toStdString();
                if(safe->rangeExportUses(path)||
                    safe->waveCaptureUses(path))
                    throw std::runtime_error("Audio export is already using this destination");
                safe->protectCaptureSource(path,safe->projectSession->project().path());
                for(const auto& document:safe->documents)safe->protectCaptureSource(path,document->path());
                const auto stats=safe->audio.stats();
                auto take=std::make_unique<desktop::MidiPerformanceCapture>(path,stats.sampleRate,safe->midiCaptureLeadIn);
                if(!safe->audio.setMidiPerformanceCapture(take.get(),stats.sampleRate))
                    throw std::runtime_error("Stop the performance and select an active audio output before arming MIDI capture");
                safe->midiCapture=std::move(take);
                safe->midiCaptureInitialRun=safe->audio.transportPosition().run;
                safe->midiCaptureManualFinish=false;
                safe->midiCaptureResult.clear();
                safe->updateMidiCaptureControls(true);
                safe->resized();
            }catch(const std::exception& e){safe->error(e.what());}
        };
        confirmCaptureReplacement(file,"MIDI",start);
    }
    void finishMidiCapture(){
        midiCaptureManualFinish=true;
        audio.setMidiPerformanceCapture(nullptr);
        midiCapture->finish();
        updateMidiCaptureControls(false);
    }
    void cancelMidiCapture(){
        if(midiCapture&&midiCapture->cancel())audio.setMidiPerformanceCapture(nullptr);
    }
    void updateMidiCaptureControls(bool outputReady){
        using Stage=desktop::MidiPerformanceCapture::Stage;
        const auto stage=midiCapture?midiCapture->stage():Stage::cancelled;
        const bool armed=stage==Stage::armed,recording=stage==Stage::recording;
        const auto captureEnabled=midiCapture?armed||recording:outputReady&&!audio.midiPerformanceRunning()&&midiCaptureFile!=juce::File{};
        const auto title=!midiCapture?"Arm MIDI Capture":armed?"Cancel MIDI Wait":recording?"Stop MIDI Capture":"Finalizing MIDI...";
        const auto tooltip=midiCapture?title:"Start or stop export to MIDI file. Right-click to set start time.";
        exportTools.setControl(ExportControl::midiBrowse,{"Choose MIDI capture destination","Set MIDI Filename",!midiCapture});
        exportTools.setControl(ExportControl::midiCapture,{title,tooltip,captureEnabled,armed||recording});
        exportTools.setControl(ExportControl::discardMidi,{"Discard MIDI Take","Discard MIDI Take",recording||stage==Stage::finishing});
    }
    void pollMidiCapture(){
        if(!midiCapture)return;
        using Stage=desktop::MidiPerformanceCapture::Stage;
        const auto stage=midiCapture->stage();
        if(stage!=Stage::succeeded&&stage!=Stage::cancelled&&stage!=Stage::failed)return;
        audio.setMidiPerformanceCapture(nullptr);
        if(stage==Stage::succeeded){
            midiCaptureResult="Captured "+midiCaptureFile.getFileName();
            const auto transport=audio.transportPosition();
            const auto primaryFinished=transport.phase==engine::TransportPhase::stopped||
                transport.phase==engine::TransportPhase::ended;
            if(!midiCaptureManualFinish&&transport.run!=midiCaptureInitialRun&&primaryFinished){
                midiCaptureFile=juce::File{};
                exportTools.setDestination(desktop::NativeExportToolbar::Destination::midi,{},{});
            }
        }
        else if(stage==Stage::cancelled)midiCaptureResult="MIDI capture cancelled";
        else{
            midiCaptureResult="MIDI capture failed";
            quitAfterExport={};
            try{midiCapture->rethrowFailure();}catch(const std::exception& e){error(e.what());}
            catch(...){error("Unknown MIDI capture failure");}
        }
        midiCapture.reset();
        updateMidiCaptureControls(audio.stats().outputReady);
        resized();
        completeQuitAfterExports();
    }
    void chooseAudioExport(){
        const auto source=target();if(exportJob||!source||source->kind()!=dm::Kind::segment)return;
        const auto chooseFile=[safe=Reference(this),source](desktop::ExportRangeContent::Range range){
            if(!safe)return;
            try {
                const auto integer=[](const std::string& field){
                    const auto text=juce::String::fromUTF8(field.c_str()).trim().toStdString();
                    std::size_t used=0;const auto value=std::stoll(text,&used);
                    if(used!=text.size())throw std::runtime_error("Enter whole tick values");
                    return value;
                };
                const auto begin=integer(range.begin),end=integer(range.end);
                if(begin<0||begin>=end||end>source->segment().length)throw std::runtime_error("Export range must be inside the Segment");
                const auto folder=source->path().empty()?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):juce::File(source->path().string()).getParentDirectory();
                safe->chooseSaveFile("Export Audio",folder.getChildFile(source->name()+".wav"),"*.wav",true,
                    [safe,source,begin,end,rate=range.sampleRate,split=range.splitHalion](const juce::File& file){
                        if(!safe||safe->exportJob||safe->preparingPluginExport||file==juce::File{})return;
                        try {
                            if(!file.hasFileExtension("wav"))throw std::runtime_error("Choose a .wav destination for audio export");
                            if(safe->waveCaptureUses(file.getFullPathName().toStdString()))
                                throw std::runtime_error("WAV capture is already using this destination");
                            if(safe->midiCapture&&sameOutputPath(file.getFullPathName().toStdString(),safe->midiCaptureFile.getFullPathName().toStdString()))
                                throw std::runtime_error("MIDI capture is already using this destination");
                            auto request=safe->exportRequest(*source,file,begin,end,rate);
                            request.splitInstrumentOutputs=split;
                            safe->startRangeExport(std::move(request),file);
                        }catch(const std::exception& e){safe->error(e.what());}
                    });
            }catch(const std::exception& e){safe->error(e.what());}
        };
        const auto segmentLength=juce::String(static_cast<juce::int64>(source->segment().length));
        exportRangeSheet_.show(mainContentView(),desktop::ExportRangeContent::title,false,
            [chooseFile](std::optional<desktop::ExportRangeContent::Range> range){
                if(range)chooseFile(*range);
            },segmentLength.toStdString(),pluginInstruments&&pluginInstruments->hasHalionExportOutputs());
    }
    void startRangeExport(desktop::AudioExportRequest request,const juce::File& file){
        const auto rate=request.sampleRate;
        const auto begin=request.begin;
        auto source=dm::inspectSegment(request.source.root());
        auto scoreKey=desktop::playbackDocumentKey(request.source.root(),request.source.path());
        auto tempo=producer::music::TempoMap(std::move(source.tempos));
        preparingPluginExport=true;
        commands.commandStatusChanged();
        auto complete=[safe=Reference(this),session=projectSession,request=std::move(request),file]
            (auto rack,auto problem) mutable{
            if(!safe||safe->projectSession!=session)return;
            safe->preparingPluginExport=false;
            try{
                if(!problem.empty())throw std::runtime_error(problem);
                request.instruments=std::move(rack);
                auto destinations=desktop::audioExportDestinations(request);
                for(const auto& destination:destinations){
                    if(safe->waveCaptureUses(destination))
                        throw std::runtime_error("WAV capture is already using this destination");
                    if(safe->midiCapture&&sameOutputPath(destination,safe->midiCaptureFile.getFullPathName().toStdString()))
                        throw std::runtime_error("MIDI capture is already using this destination");
                }
                safe->exportJob=std::make_unique<desktop::AudioExportJob>(std::move(request));
                safe->rangeExportDestinations=std::move(destinations);
                safe->exportName=file.getFileName();safe->exportResult.clear();
                safe->updateRangeExportToolbar(-1, "Preparing audio...", true);
                safe->resized();
            }catch(const std::exception& e){safe->error(e.what());}
            safe->commands.commandStatusChanged();
        };
        if(pluginInstruments)pluginInstruments->prepareExport(rate,std::move(complete),std::move(source),std::move(tempo),begin,std::move(scoreKey));
        else complete(std::shared_ptr<engine::InstrumentRack>{},std::string{});
    }
    void updateRangeExportToolbar(double fraction, const juce::String& status, bool cancellable) {
        rangeExportToolbar.setProgress(fraction, status.toStdString(), cancellable);
    }
    void pollExport(){
        if(!exportJob)return;
        using Stage=desktop::AudioExportJob::Stage;
        const auto stage=exportJob->stage();
        if(stage==Stage::preparing||stage==Stage::rendering||stage==Stage::cancelling||stage==Stage::publishing){
            const auto fraction = exportJob->fraction();
            const bool cancellable = stage == Stage::preparing || stage == Stage::rendering;
            if (stage == Stage::cancelling) updateRangeExportToolbar(-1, "Cancelling...", cancellable);
            else if (stage == Stage::preparing) updateRangeExportToolbar(fraction, "Preparing audio...", cancellable);
            else if (stage == Stage::publishing || fraction >= 1) updateRangeExportToolbar(fraction, "Finalizing...", cancellable);
            else updateRangeExportToolbar(fraction, "Exporting " + juce::String(static_cast<int>(std::max(0.0, fraction) * 100)) + "%", cancellable);
            return;
        }
        if(stage==Stage::succeeded)exportResult="Exported "+exportName;
        else if(stage==Stage::cancelled)exportResult="Audio export cancelled";
        else {
            exportResult="Audio export failed";
            try{exportJob->rethrowFailure();}catch(const std::exception& e){if(!quitAfterExport)error(e.what());}
            catch(...){if(!quitAfterExport)error("Unknown audio export failure");}
        }
        exportJob.reset();rangeExportDestinations.clear();resized();
        completeQuitAfterExports();
    }
    static void publishSingleFile(const std::filesystem::path& path, producer::formats::ByteView bytes,
                                  atomicwrite_mode mode, std::string_view description) {
        const auto check=[&](atomicwrite_result result,const char* operation){
            if(result.status==ATOMICWRITE_OK)return;
            if(result.status==ATOMICWRITE_CONFLICT)
                throw std::runtime_error("The MIDI destination already exists. Choose it again to confirm replacement.");
            if(result.status==ATOMICWRITE_EXCLUSIVE_UNSUPPORTED)
                throw std::runtime_error("The destination volume does not support exclusive MIDI file creation.");
            const auto message=std::string(operation)+" "+std::string(description)+" "+path.filename().string();
            if(result.os_error)throw std::system_error(result.os_error,std::generic_category(),message);
            throw std::runtime_error(message);
        };
        atomicwrite_handle* raw=nullptr;
        check(atomicwrite_begin(path.c_str(),mode,&raw),"Prepare");
        const std::unique_ptr<atomicwrite_handle,decltype(&atomicwrite_free)> handle(raw,atomicwrite_free);
        check(atomicwrite_append(handle.get(),bytes.data(),bytes.size()),"Write");
        const auto result=atomicwrite_commit(handle.get());
        if(result.status==ATOMICWRITE_PUBLISHED_CLEANUP_FAILED){
            if(!std::ranges::equal(producer::formats::readFile(path),bytes))
                throw std::runtime_error(std::string(description)+" was published but the destination could not be verified.");
            juce::Logger::writeToLog(juce::String(std::string(description))+" published with a temporary file cleanup error.");
            return;
        }
        check(result,"Publish");
    }
    void chooseMidiExport(){
        const auto document=target();
        if(!document||document->kind()!=dm::Kind::segment||filePanel||midiImportPanel)return;
        try {
            auto output=producer::formats::exportMidi(document->root());
            const auto folder=document->path().empty()?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):juce::File(document->path().string()).getParentDirectory();
            chooseFilePanel(desktop::AppKitFilePanel::Mode::save,"Export Standard MIDI File",
                folder.getChildFile(document->name()+".mid"),"*.mid",ui("Choose a file with an allowed extension."),false,{},
                [safe=Reference(this),output=std::move(output)](const auto& files,bool replacesExistingFile){
                    if(!safe||files.isEmpty())return;
                    try {
                        const auto path=files.getFirst().getFullPathName().toStdString();
                        if((safe->midiCapture&&sameOutputPath(path,safe->midiCaptureFile.getFullPathName().toStdString()))||
                            safe->waveCaptureUses(path))
                            throw std::runtime_error("A performance capture is already using this destination");
                        const auto mode=replacesExistingFile?ATOMICWRITE_REPLACE:ATOMICWRITE_CREATE_NEW;
                        publishSingleFile(path,output.bytes,mode,"MIDI export");
                        if(!output.notices.empty()){
                            juce::String message;
                            for(const auto& line:output.notices)message+=juce::String(line)+"\n";
                            safe->showNotice(desktop::MessageBoxIcon::information,"MIDI Export",message);
                        }
                    }catch(const std::exception& e){safe->error(e.what());}
                });
        }catch(const std::exception& e){error(e.what());}
    }
    void save(bool as){
        if(!flushScripts())return;
        if(const auto document=saveTarget())saveDocumentFromCommand(document,as);
    }
    void saveDocumentFromCommand(const std::shared_ptr<ProducerDocument>& document,bool as){
        auto* editor=dynamic_cast<ScriptEditor*>(rootEditor(document));
        if(!editor){saveDocument(document,as);return;}
        juce::WeakReference<ScriptEditor> safe(editor);
        saveDocument(document,as,[safe](bool saved){
            if(saved&&safe)safe->recheckSavedSource();
        });
    }
    void synchronizeWaveLoopDesign(ProducerDocument& document){
        if(document.kind()!=dm::Kind::segment)return;
        std::vector<std::pair<dm::WaveAddress,dm::WaveLoopRange>> updates;
        for(const auto& item:dm::inspectWaveItems(document.root())){
            if(!item.hasSource())continue;
            std::optional<dm::WaveLoopRange> range;
            if(item.loopStart||item.loopEnd)range=dm::WaveLoopRange{item.loopStart,item.loopEnd};
            else try{
                range=dm::waveSourceLoop(resolveWaveSource(document,item.reference).snapshot.root());
            }catch(const std::exception&){
                // A missing source leaves its saved design range intact.
            }
            if(range&&range!=item.designLoop)updates.emplace_back(item.address,*range);
        }
        if(!updates.empty())document.apply("Refresh Wave Loop References",[&](auto& root){
            for(const auto& [address,range]:updates)dm::setWaveItemDesignLoop(root,address,range);
        });
    }
    void migrateWavePartVisibility(const std::shared_ptr<ProducerDocument>& document) {
        if(document->kind()!=dm::Kind::segment)return;
        const auto* timeline=viewFor(document);
        const auto state=timeline?std::optional(timeline->viewState()):readTimelineView(*document);
        if(!state||state->waveParts.empty())return;
        std::vector<dm::WavePartVisibility> updates;
        for(const auto& part:dm::inspectWaveParts(document->root())){
            if(part.view.visibleVariations)continue;
            const auto saved=std::ranges::find_if(state->waveParts,[&](const auto& entry){
                return entry.track==static_cast<int>(part.address.track)&&entry.channel==part.settings.pchannel&&entry.index==part.index;
            });
            if(saved!=state->waveParts.end()&&saved->legacyVisible&&*saved->legacyVisible!=UINT32_MAX)
                updates.push_back({part.address,*saved->legacyVisible,saved->expanded});
        }
        document->setWavePartVisibility(updates);
    }
    void saveDocument(const std::shared_ptr<ProducerDocument>& document,bool as,Completion done={}) {
        if(projectSession->needsCoordinatedSave(*document)){
            if(as){error("Save Project to commit the related references before using Save As.");if(done)done(false);}
            else saveProjectToFile(std::move(done));
            return;
        }
        const bool segmentSaveAs=as&&document->kind()==dm::Kind::segment&&!document->path().empty();
        const auto commit=[safe=Reference(this),session=projectSession,document,segmentSaveAs,done=std::move(done)](const juce::File& file){
            bool saved=false;
            if(safe&&safe->projectSession==session&&file!=juce::File{})try {
                std::shared_ptr<ProducerDocument> copy;
                const bool replacing=segmentSaveAs&&file.exists();
                if(segmentSaveAs){
                    safe->documents.reserve(safe->documents.size()+1);
                    const auto destination=file.getFullPathName().toStdString();
                    if(replacing&&destination==document->path()){
                        safe->migrateWavePartVisibility(document);
                        safe->synchronizeWaveLoopDesign(*document);
                    }
                    copy=session->saveSegmentCopy(*document,destination,replacing);
                    if(copy&&std::ranges::find(safe->documents,copy)==safe->documents.end())safe->documents.push_back(copy);
                }else {
                    safe->migrateWavePartVisibility(document);
                    safe->synchronizeWaveLoopDesign(*document);
                    session->saveDocument(*document,file.getFullPathName().toStdString(),
                        [](const std::filesystem::path& path, producer::formats::ByteView bytes){
                            publishSingleFile(path,bytes,ATOMICWRITE_REPLACE,"Producer document");
                        });
                }
                safe->rememberEditorViews();safe->refresh();saved=true;
                if(copy&&replacing)safe->openDocument(copy);
                else if(copy)safe->selectTreeDocument(copy,juce::sendNotificationSync);
            }catch(const std::exception& e){safe->error(e.what());safe->refresh();}
            else if(safe&&safe->projectSession==session&&segmentSaveAs){
                if(const auto row=safe->treeDocuments.find(document.get());row!=safe->treeDocuments.end()){
                    auto* fileRow=row->second->getParentItem();
                    fileRow->setSelected(true,true,juce::sendNotificationSync);
                    safe->tree.scrollToKeepItemVisible(fileRow);
                    if(safe->tree.presentationVisible())safe->tree.focusTree();
                }
            }
            if(done)done(saved);
        };
        if(!as&&!document->path().empty()){commit(juce::File(document->path().string()));return;}
        auto directory=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
        const auto kind=document->kind();
        if((kind==dm::Kind::style||kind==dm::Kind::chordMap)&&!projectSession->project().path().empty())
            directory=juce::File(projectSession->project().path().string()).getParentDirectory();
        if(const auto folder=projectSession->draftDirectory(*document);!folder.empty())directory=juce::File(folder.string());
        const auto initial=document->path().empty()?directory.getChildFile(document->name()+dm::authoringExtension(kind)):juce::File(document->path().string());
        chooseSaveFile(segmentSaveAs?"Save Segment As":"Save Producer document",initial,segmentSaveAs?"*.sgp":"*",true,commit);
    }
    void saveProjectFromCommand() {
        if(confirmationPending||!flushScripts()||!storePluginInstruments())return;
        auto dirty=documentsToConfirmForProjectSave();
        if(dirty.empty()){
            saveProjectToFile();
            return;
        }
        confirmDocumentSaves(std::move(dirty),ProjectAction::save,[this](SelectedDocuments selected){
            if(selected.empty()&&!projectSession->hasCommittedFileChanges())return;
            saveSelectedProjectDocuments(selected,true);
            rememberProjectPath();rememberTransportAudioPath();rememberEditorViews();refresh();
            if(const auto* item=tree.getSelectedItem(0))revealTreeItemHorizontally(*item);
        });
    }
    void saveProjectToFile(Completion done={}) {
        if(!flushScripts()||!storePluginInstruments()){if(done)done(false);return;}
        const auto commit=[safe=Reference(this),session=projectSession,done=std::move(done)](const juce::File& file) {
            bool saved=false;
            if(safe&&safe->projectSession==session&&file!=juce::File{}){
                try{
                    for(const auto& document:safe->documents){
                        safe->migrateWavePartVisibility(document);
                        if(document->dirty())safe->synchronizeWaveLoopDesign(*document);
                    }
                    session->save(file.getFullPathName().toStdString());
                    safe->rememberProjectPath();safe->rememberTransportAudioPath();safe->rememberEditorViews();safe->refresh();saved=true;
                }catch(const std::exception& e){
                    safe->error(e.what());
                    safe->refresh();
                }
            }
            if(done)done(saved);
        };
        if(!projectSession->project().path().empty()){commit(juce::File(projectSession->project().path().string()));return;}
        chooseSaveFile("Save Project and child documents",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(projectSession->name()+".pro"),
            "*.pro",true,commit);
    }
    static juce::String formatTransportMilliseconds(juce::int64 milliseconds){
        const auto digits=[](juce::int64 value,int width){return juce::String(value).paddedLeft('0',width);};
        return digits(milliseconds/3600000,2)+":"+digits(milliseconds/60000%60,2)+":"+
            digits(milliseconds/1000%60,2)+"."+digits(milliseconds%1000,3);
    }
    static juce::String formatTransportTime(double seconds){
        return formatTransportMilliseconds(std::llround(std::max(0.0,seconds)*1000));
    }
    static juce::String formatTransportOffset(double seconds,bool live){
        const auto magnitude=std::abs(seconds)*1000;
        const auto milliseconds=live?std::llround(magnitude):static_cast<juce::int64>(magnitude);
        return (seconds<0?"-":"")+formatTransportMilliseconds(milliseconds);
    }
    static juce::String formatEventTime(const juce::String& label,double seconds){
        const auto milliseconds=static_cast<juce::int64>(std::abs(seconds)*1000);
        const auto digits=[](juce::int64 value,int width){return juce::String(value).paddedLeft('0',width);};
        return label+(seconds<0?" -":" ")+digits(milliseconds/60000,2)+":"+
            digits(milliseconds/1000%60,2)+"."+digits(milliseconds%1000,3);
    }
    void updateTransportButtons(bool playing){
        // SEG-14 figure 26 retains coloured glyphs after closing the Project.
        // Keep their command and accessibility states disabled without a target.
        const bool closedProject=projectWasClosed&&!projectOpen;
        const bool wavePlaying=waveTransportAuditioning();
        const bool showStop=playing||wavePlaying||showClosedProjectStop||waitingForInstrumentPlay();
        const auto startTitle=ui(showStop?"Stop Immediately":"Play From Start");
        const auto startTooltip=ui(playing?"Stop Immediately. Ctrl+click to stop Primary only.":
            showStop?"Stop Immediately":"Play From Start");
        const auto playTitle=ui(showStop?"Stop at Boundary":"Play");
        const auto playTooltip=ui(showStop?"Stop at Boundary":"Play (Space)");
        const auto startEnabled=playing||showClosedProjectStop||(hasPlayableTransportTarget()&&!recordTake);
        const auto playEnabled=playing||hasPlayableTransportTarget();
        transportControls.setControl(TransportControl::fromStart,{startTitle.toStdString(),{},startTooltip.toStdString(),
            showStop?"stop":"from-start",startEnabled,true,false,closedProject});
        transportControls.setControl(TransportControl::play,{playTitle.toStdString(),{},playTooltip.toStdString(),
            showStop?"stop-at-boundary":"play",playEnabled,true,false,closedProject});
        transportControls.setControl(TransportControl::transition,{"Transition",{},
            ui("Transition. Right-click or Shift+F10 to set options.").toStdString(),"transition",canConfigureTransition(),canTransition()});
        const bool auxiliary=!playing&&!wavePlaying&&(waitingForInstrumentPlay()||audio.auditioning()||hasSecondaries()||pendingScriptPrimary.has_value());
        const auto previousWidth=workspaceTools.contentWidth();
        showAuxiliaryStop=auxiliary;
        updateWorkspaceToolbar(playing);
        if(workspaceTools.contentWidth()!=previousWidth)resized();
    }
    void timerCallback() override {
        pollProjectFilePaste();
        if(pluginInstruments)pluginInstruments->poll();
        pollHalionPreload();
        commitLoopComposition();
        updateWaveAudition();
        pollExport();
        pollWaveCapture();
        pollMidiCapture();
        if(++midiPollTicks%30==0)audio.midi().poll();const auto midi=audio.midi().status();if(midi.disconnects!=seenDisconnects){seenDisconnects=midi.disconnects;audio.stop(true);}
        drainRecording();dispatchScriptTracks();audio.collectRetired();pollTransition();const bool scriptEnded=pollScriptPrimary();
        const auto timing=audio.transportPosition();const auto stats=audio.stats();
        pollHalionRecording(timing);
        if(const auto rate=dlsOutputRate(stats);rate!=dlsAuditionRate){
            dlsAuditionRate=rate;
            sequenceAuditionNotices.clear();
            refreshDlsAuditionNotices();
        }
        updateWaveCaptureControls(stats.outputReady);
        updateMidiCaptureControls(stats.outputReady);
        const bool showCursor=followsTransportCursor(),soundingAudio=audio.playing();
        const bool playing=timing.active()&&timing.run!=handledTransportEnd;
        const auto root=audioDocument.lock();
        const auto ref=audio.referencedPrimary();const auto sounding=ref?referencedDocument(*ref):root;
        const auto replacedPrimary=showCursor&&timing.replacedPrimary?root:nullptr;
        const bool directSegment=!ref&&!playingStyle&&!scriptPrimary&&!pendingScriptPrimary;
        if(synthStatusIsShowing())updateSynthStatus(stats);
        if(outputTools.displayed()||(halionMixer&&halionMixer->shown()))outputTools.update();
        updateHalionMixer();
        if(!timing.active()&&timing.phase!=engine::TransportPhase::idle&&timing.run!=handledTransportEnd){
            handledTransportEnd=timing.run;
            const bool ended=timing.phase==engine::TransportPhase::ended;
            const auto* parentEnd=ended&&replacedPrimary?&*timing.replacedPrimary:nullptr;
            if(timing.cancelledCountInRemaining>0)cancelledCountInSource=sounding;
            else {
                displayedElapsed=parentEnd&&primaryDocument==replacedPrimary?parentEnd->elapsed:timing.elapsed;
                if(directSegment&&sounding)segmentElapsed[sounding.get()]=displayedElapsed;
                cancelledCountInSource.reset();
            }
            if(showCursor&&sounding&&(!parentEnd||sounding!=replacedPrimary)){
                rememberCursor(sounding,ended?0:timing.tick);
                if(ended)if(auto* view=viewFor(sounding))view->revealStart(0);
            }
            if(parentEnd){
                rememberCursor(replacedPrimary,parentEnd->tick);
                if(auto* view=viewFor(replacedPrimary))view->revealStart(parentEnd->tick);
            }
        }
        if(!soundingAudio&&(wasPlaying||scriptEnded)&&!pendingScriptPrimary){
            playingStyle.reset();
            updateAudio(ref.has_value()||scriptEnded);
        }
        wasPlaying=soundingAudio;
        const auto chordMap=playing?nullptr:chordMapTransport.lock();
        const auto source=playing?sounding:chordMap||primaryStyle?nullptr:primaryDocument;
        const bool idleWorkspace = workspaceIsIdle();
        juce::String label=projectWasClosed?juce::String{}:chordMap?"Stopped    "+juce::String(chordMap->name())
            :primaryStyle?ui("Stopped")+"    "+primaryStyle->name:idleWorkspace?ui("For Help, press F1"):ui("No primary");
        const bool showLiveTime=playing&&(showCursor||!source);
        const auto* activeTimeline=currentView();
        const bool editorPosition=directSegment&&source&&activeTimeline&&activeTimeline->document!=source;
        const auto positionSource=editorPosition?activeTimeline->document:source;
        const auto* displayedPosition=playing&&replacedPrimary&&activeTimeline&&activeTimeline->document==replacedPrimary
            ?&*timing.replacedPrimary:nullptr;
        const auto editPosition=positionSource?cursorFor(positionSource):0;
        const auto transitionOffset=editorPosition&&showCursor&&transitionPosition&&
            transitionPosition->source.lock()==positionSource&&transitionPosition->editCursor==editPosition
            ?std::optional(transitionPosition->tick):std::nullopt;
        if(showLiveTime&&timing.phase!=engine::TransportPhase::countingIn){
            displayedElapsed=displayedPosition?displayedPosition->elapsed:timing.elapsed;
            if(directSegment&&sounding)segmentElapsed[sounding.get()]=displayedElapsed;
        }
        auto elapsed=displayedElapsed;
        if(positionSource&&directSegment&&activeTimeline&&(editorPosition||!playing)){
            const auto saved=segmentElapsed.find(positionSource.get());
            elapsed=saved==segmentElapsed.end()?0:saved->second;
        }
        const bool livePosition=showLiveTime&&!editorPosition;
        const bool cancelledCountIn=!playing&&positionSource&&cancelledCountInSource.lock()==positionSource&&editPosition==timing.tick;
        const auto offset=cancelledCountIn?-timing.cancelledCountInRemaining
            :displayedPosition?displayedPosition->offset:livePosition?timing.offset:
            positionSource?scoreTempo(positionSource).seconds(transitionOffset.value_or(editPosition)):0;
        auto elapsedText=ui("Elapsed")+" "+formatTransportTime(elapsed);
        auto offsetText=ui("Offset %s",formatTransportOffset(offset,livePosition||cancelledCountIn));
        const auto* activeBand=dynamic_cast<BandEditor*>(workspace.getActiveDocument());
        const auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument());
        if(dls&&dls->openedPoolWave()){
            elapsedText=dls->waveZoomStatus();
            offsetText=dls->waveFormatStatus();
        }else if(const auto* wave=dynamic_cast<WaveEditor*>(workspace.getActiveDocument())){
            elapsedText=wave->zoomStatus();
            offsetText=wave->formatStatus();
        }
        const bool showStatus=viewVisible(statusBar);
        const bool showPosition=showStatus&&!projectWasClosed&&!idleWorkspace&&!activeBand;
        const auto mixText=activeBand?activeBand->mixStatus():juce::String{};
        mainStatus.setCaption(StatusField::elapsed,elapsedText.toStdString());
        mainStatus.setCaption(StatusField::offset,offsetText.toStdString());
        mainStatus.setCaption(StatusField::mix,mixText.toStdString());
        mainStatus.setVisible(StatusField::offset,showPosition);
        mainStatus.setVisible(StatusField::elapsed,showPosition);
        mainStatus.setVisible(StatusField::mix,showStatus&&activeBand&&mixText.isNotEmpty());
        juce::String eventStatus;
        if(auto* view=currentView()){
            eventStatus=view->curveDrawStatus();
            if(eventStatus.isEmpty()){
                if(const auto note=view->noteStatusTime())eventStatus=formatEventTime(ui("Note"),scoreTempo(view->document).seconds(*note));
                else if(const auto curve=view->selectedCurve())eventStatus=formatEventTime(ui("Curve"),scoreTempo(view->document).seconds(curve->curve.time));
                else if(const auto point=view->patternSwitchStatusTime())
                    eventStatus=formatEventTime(ui("Switch Pt"),scoreTempo(view->document).seconds(*point));
                else if(const auto wave=view->selectedWave()){
                    const auto seconds=wave->clockTime?wave->placement.time/10000000.0:
                        scoreTempo(view->document).seconds(wave->placement.time);
                    eventStatus=formatEventTime(ui("Wave"),seconds);
                }
            }
        }
        mainStatus.setCaption(StatusField::note,eventStatus.toStdString());
        mainStatus.setVisible(StatusField::note,showPosition&&eventStatus.isNotEmpty());
        const auto direct=audio.transitionStatus();
        const auto* currentScript=displayedScriptPrimary(direct);
        if(source||(playing&&(ref||currentScript||playingStyle))){
            const auto name=playing?diagnosticPrimaryName():juce::String(source->name());
            label=ui(playing?(timing.phase==engine::TransportPhase::countingIn?"Count-in":"Playing"):"Stopped")+"    "+name;
            if(!editorPosition){
                const auto p=livePosition?audio.musicalPosition():producer::music::MeterMap(source->segment().meters).position(editPosition);
                label+="    "+juce::String(static_cast<juce::int64>(p.measure))+":"+juce::String(p.beat)+":"+juce::String(static_cast<juce::int64>(p.tick));
            }
            if(stats.loops)label+="    "+ui("Loop %s",juce::String(static_cast<juce::int64>(stats.loops)));
            const bool selectedScriptSegment=currentScript&&primaryDocument&&!ref&&!currentScript->sourceKey.empty()&&
                currentScript->sourceKey==desktop::playbackDocumentKey(primaryDocument->root(),primaryDocument->path());
            if(playing&&sounding!=primaryDocument&&!selectedScriptSegment&&!playingStyle)
                label+="    "+ui("Next: %s",primaryDocument?juce::String(primaryDocument->name()):ui("No primary"));
        }
        if(stats.triggeredSegments)label+="    SegmentRef x"+juce::String(stats.triggeredSegments);
        if(playing&&audio.controlSecondary())label+="    Control Secondary";
        if(playing)if(const auto lyric=audio.latestLyric();lyric&&!lyric->text.empty())
            label+="    Lyric: "+juce::String::fromUTF8(lyric->text.c_str());
        if(pendingScriptPrimary){
            const auto& pending=*pendingScriptPrimary;
            const bool transition=direct.token==pending.token&&direct.phase==engine::LaunchPhase::bridge;
            label+=(transition?(pending.ending?"    Script ending: ":"    Script intro: "):"    Script queued: ")+
                juce::String(pending.alias.empty()?pending.name:pending.alias);
        }
        juce::StringArray cueNames;
        for(const auto& request:transitionRequests){
            if(request.cue){
                const auto phase=request.cue->status().phase;
                if(phase==engine::LaunchPhase::waiting||phase==engine::LaunchPhase::bridge)
                    cueNames.add((phase==engine::LaunchPhase::bridge?"Bridge to ":"")+juce::String(request.target->name()));
            }else label+=(direct.token==request.token&&direct.phase==engine::LaunchPhase::bridge
                ?"    Transition to ":"    Transition queued: ")+juce::String(request.target->name());
        }
        if(!cueNames.isEmpty())label+="    Primary Queue: "+cueNames.joinIntoString(" > ");
        std::array<engine::SecondaryStatus,engine::SecondaryBank::capacity> secondaryStatus;
        auto tooltip=audioNotice;
        for(const auto& notice:sequenceAuditionNotices)tooltip+=notice+"\n";
        if(performanceNotice.isNotEmpty())tooltip+=performanceNotice.toStdString()+"\n";
        if(queuedInstrumentPlay)tooltip+="Waiting for HALion before playback.\n";
        else if(halionPreloading)tooltip+="Preparing HALion Programs…\n";
        if(halionPreloadError.isNotEmpty()&&halionPrimary())tooltip+=halionPreloadError.toStdString()+"\n";
        if(pluginInstruments&&!pluginInstruments->bandNotice().empty())tooltip+=pluginInstruments->bandNotice()+"\n";
        for(std::size_t i=0;i<secondarySlots.size();++i){
            auto& slot=secondarySlots[i];
            if(!slot.occupied())continue;
            const auto state=audio.secondaryStatus(i);
            const bool observed=state.launch.token==slot.token;
            if(stats.outputGeneration!=slot.outputGeneration||(observed&&
                (state.launch.phase==engine::LaunchPhase::cancelled||
                 (state.launch.phase==engine::LaunchPhase::started&&!state.playing)))){
                slot={};continue;
            }
            if(observed)secondaryStatus[i]=state;
            const auto name=slot.previewName.empty()?slot.document->name():slot.previewName;
            if(!slot.previewName.empty())label+=(observed&&state.playing?"    Audition: ":"    Audition queued: ")+juce::String(name);
            else label+=(observed&&state.playing?"    Secondary: ":"    Secondary queued: ")+juce::String(name);
            if(observed&&state.playing)if(const auto lyric=audio.latestLyric(i);lyric&&!lyric->text.empty())
                label+="    Lyric: "+juce::String::fromUTF8(lyric->text.c_str());
            if(!slot.notice.empty())tooltip+=name+":\n"+slot.notice;
        }
        for(std::size_t row=0;row<static_cast<std::size_t>(secondaryTools.rowCount());++row){
            using Activity=desktop::SecondaryToolbar::Activity;
            const auto slot=secondaryEngineSlot(row);
            auto state=Activity::stopped;
            if(slot){
                const auto& playback=secondaryStatus[*slot];
                if(secondarySlots[*slot].stopping)state=Activity::stopping;
                else if(playback.active)state=Activity::playing;
                else state=playback.launch.phase==engine::LaunchPhase::started?Activity::stopping:Activity::waiting;
            }
            secondaryTools.setActivity(row,state,canStartSecondary(row));
        }
        if(audio.auditioning())label="Audition    "+label;
        if(!tooltip.empty())label+="    Playback notices";
        if(recordTake)label="Recording    "+juce::String(recordDocument->name())+"    "+label;
        if(halionTake){
            const auto& take=*halionTake;
            label=ui(take.run?"Recording HALion knob":"HALion knob recording armed")+"    "+
                juce::String(take.document->name())+"    "+juce::String(take.target.name)+
                "    PChannel "+juce::String(take.target.channel+1)+"    "+label;
        }else if(halionTakeStatus.isNotEmpty())label=halionTakeStatus+"    "+label;
        if(midi.received||midi.sent)label+="    MIDI In "+juce::String(static_cast<juce::int64>(midi.received))+" / Out "+juce::String(static_cast<juce::int64>(midi.sent));
        if(midi.unrouted)label+="    Unrouted "+juce::String(static_cast<juce::int64>(midi.unrouted));
        if(exportResult.isNotEmpty())label+="    "+exportResult;
        if(waveCapture)label+="    "+ui("WAV Capture")+" "+formatTransportTime(waveCapture->frames()/waveCaptureRate);
        else if(waveCaptureResult.isNotEmpty())label+="    "+waveCaptureResult;
        if(midiCapture){
            using Stage=desktop::MidiPerformanceCapture::Stage;
            const auto stage=midiCapture->stage();
            label+=stage==Stage::armed?"    MIDI capture waiting":stage==Stage::recording?
                "    Capturing MIDI":"    Finalizing MIDI capture";
        }else if(midiCaptureResult.isNotEmpty())label+="    "+midiCaptureResult;
        if(!scriptTrackStatus.empty())label+="    "+juce::String(scriptTrackStatus).substring(0,180);
        if(auto hint=outputTools.hoverStatus();hint.isNotEmpty())label=hint;
        else if(auto hint=secondaryTools.hoverStatus();hint.isNotEmpty())label=hint;
        else if(auto hint=transportOptionsHoverHelp();hint.isNotEmpty())label=hint;
        else if(transportControls.hovered(TransportControl::transition))label=ui("Transition. Right-click or Shift+F10 to set options.");
        else if(transportControls.hovered(TransportControl::modifier))label=ui("Tempo Modifier. Right-click to change.");
        else if(exportTools.hovered(ExportControl::midiBrowse))label="Set MIDI Filename";
        mainStatus.setCaption(StatusField::message,label.toStdString());
        const auto recordTitle=ui(recordTake?"Stop MIDI Recording":"Record MIDI");
        const auto recordTooltip=ui(recordTake?"Stop MIDI Recording (Ctrl+R)":"Toggle MIDI Recording (Ctrl+R)");
        const auto recordEnabled=recordTake||(!primaryStyle&&waveTransport.document.expired()&&chordMapTransport.expired()&&
            transitionRequests.empty()&&transportDocument()&&midi.enabled&&midi.inputConnected);
        transportControls.setControl(TransportControl::record,{recordTitle.toStdString(),{},recordTooltip.toStdString(),
            recordTake?"stop-recording":"record",recordEnabled,true,false,projectWasClosed&&!projectOpen});
        updateTransportButtons(playing);
        transportControls.setControlEnabled(TransportControl::modifier,transitionRequests.empty());
        transportTools.setMetronomeEnabled(transitionRequests.empty());
        if(bookmarkTools.displayed())updateBookmarkControls();
        const auto transitionSource=transitionPosition?transitionPosition->source.lock():nullptr;
        if(transitionPosition&&(!showCursor||!transitionSource||cursorFor(transitionSource)!=transitionPosition->editCursor))
            transitionPosition.reset();
        const bool showPlayingWaveVariations=playing&&timing.phase==engine::TransportPhase::playing
            &&activeWaveSelection&&sounding&&audioDocument.lock()==sounding;
        const desktop::WaveVariations manualVariation(manualWaveMask(selectedWaveVariation));
        const auto* playingWaveVariations=!showPlayingWaveVariations?nullptr:
            selectedWaveVariation==autoWaveVariation?&*activeWaveSelection:&manualVariation;
        const auto* playingPatternVariations=playing&&timing.phase==engine::TransportPhase::playing&&
            !ref&&activePatternAudition?&*activePatternAudition:nullptr;
        for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<Timeline*>(workspace.getDocument(i))){
            view->showWavePlaybackVariations(view->document==sounding?playingWaveVariations:nullptr,timing.loops);
            view->showPatternPlaybackVariations(view->document==sounding?playingPatternVariations:nullptr,timing.tick,timing.loops);
            if(timelinePresentationPlayhead&&view==activeTimeline)
                view->setPlayhead(timelinePresentationPlayhead);
            else if(showCursor&&timing.phase==engine::TransportPhase::playing&&playing&&view->document==sounding)
                view->setPlayhead(timing.tick,directSegment||view==activeTimeline);
            else if(playing&&replacedPrimary&&view->document==replacedPrimary)view->setPlayhead(timing.replacedPrimary->tick);
            else if(const auto slot=slotFor(view->document);showCursor&&slot&&secondaryStatus[*slot].playing&&!secondaryStatus[*slot].countingIn)
                view->setPlayhead(secondaryStatus[*slot].position,view==activeTimeline&&view->isVertical());
            else if(transitionPosition&&view->document==transitionSource)view->setPlayhead(transitionPosition->tick);
            else view->setPlayhead(std::nullopt);
            cursors[view->document.get()]=view->cursor;
        }
        for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<PatternEditor*>(workspace.getDocument(i))){
            const bool stylePlaying=playing&&playingStyle&&playingStyle->owner==view->document&&playingStyle->pattern==view->pattern;
            view->setAuditionActive(view->embeddedTrack?playing&&sounding==view->document:
                stylePlaying||slotFor(view->document,view->pattern).has_value());
            view->setPatternPlayback(stylePlaying?std::span<const std::uint32_t>(playingStyle->variations):std::span<const std::uint32_t>{},
                stylePlaying&&showCursor?std::optional(timing.tick):std::nullopt);
        }
        if(!playing)audio.monitorAt(primaryDocument?cursorFor(primaryDocument):0);
        if(stats.monitorDrops)tooltip+="MIDI monitor capacity drops: "+std::to_string(stats.monitorDrops);
        if(stats.triggerDrops)tooltip+="SegmentRef voice capacity drops: "+std::to_string(stats.triggerDrops);
        if(stats.routingDrops)tooltip+="Shared Mute PChannel capacity drops: "+std::to_string(stats.routingDrops);
        if(stats.scriptDrops)tooltip+="Script Track delivery capacity drops: "+std::to_string(stats.scriptDrops);
        mainStatus.setTooltip(std::move(tooltip));
        updateTransportDisplay();commands.commandStatusChanged();
    }
    bool synthStatusIsShowing() const {
        if(const auto* palette=toolbarWindows[synthDockIndex].get())return palette->isVisible();
        return synthDock.isShowing();
    }
    void updateSynthStatus(const engine::AudioStats& stats) {
        const auto& synth=stats.synth;
        const auto rate=stats.sampleRate;
        const auto percent=[](double value){return juce::String(value,1).paddedLeft('0',4)+"%";};
        const auto cpu="CPU "+percent(synth.callbackPercent)+" Peak "+
            percent(synth.peakCallbackPercent)+" at "+formatTransportTime(synth.peakCallbackAtSeconds);
        const auto voices="Voices "+juce::String(synth.voices)+" Peak "+juce::String(synth.peakVoices)+
            " at "+formatTransportTime(synth.peakVoicesAtSeconds);
        const auto memory="Memory Use "+juce::String(static_cast<double>(synth.loadedPcmBytes)/1024,1)+" KiB";
        const auto latency=stats.outputReady&&rate>0
            ?"Latency "+juce::String(1000.0*synth.outputLatencySamples/rate,1)+" ms":"Latency —";
        const auto latencyHelp="Output latency reported by the device. Callback buffer: "+juce::String(stats.bufferFrames)+" frames.";
        synthTools.update({{cpu.toStdString(), voices.toStdString(), memory.toStdString(), latency.toStdString()},
            latencyHelp.toStdString(), stats.outputReady});
    }
    JUCE_DECLARE_WEAK_REFERENCEABLE(Main)
};

class Window final {
public:
    Window(const juce::File& viewSettings, std::function<void()> quitApplication)
        : content(std::make_unique<Main>(viewSettings,true,std::move(quitApplication))) {
        content->showMainWindow();
    }

    std::unique_ptr<Main> content;
};
class ProducerApplication {
public:
    explicit ProducerApplication(std::function<void()> stop) : stop_(std::move(stop)) {}

    void initialise(const juce::StringArray& args) {
        const auto argument=[&](const char* flag){const auto i=args.indexOf(flag);return i>=0&&i+1<args.size()?args[i+1]:juce::String{};};
        const auto viewSettings=argument("--ui-settings");
        const auto presentationProbe=argument("--timeline-presentation-probe");
        if (args.contains("--timeline-presentation-probe") &&
            (!juce::File::isAbsolutePath(presentationProbe) || !juce::File::isAbsolutePath(viewSettings) ||
             !juce::File::isAbsolutePath(argument("--open")))) {
            juce::Logger::writeToLog("--timeline-presentation-probe requires absolute output, --ui-settings and --open paths");
            setApplicationReturnValue(1);
            quit();
            return;
        }
        if(args.contains("--ui-settings")&&!juce::File::isAbsolutePath(viewSettings)){
            juce::Logger::writeToLog("--ui-settings requires an absolute file path");setApplicationReturnValue(1);quit();return;
        }
        const auto settingsFile = viewSettings.isEmpty() ? juce::File{} : juce::File(viewSettings);
        window = std::make_unique<Window>(settingsFile, [this] { systemRequestedQuit(); });
        if(const auto file=argument("--open");file.isNotEmpty()){
            if(!window->content->openPath(juce::File(file),!args.contains("--quiet-import"),Main::ProjectOpenView::firstDocument))setApplicationReturnValue(1);
        } else {
            constexpr const char* independentRuns[]{"--smoke-test","--audio-probe","--performance-probe","--halion-start-probe","--halion-audition-probe",
                "--dls-audition-probe","--wave-audition-probe","--document-audio-probe","--export-audio"};
            if(std::none_of(std::begin(independentRuns),std::end(independentRuns),[&](const auto flag){return args.contains(flag);}))
                window->content->restoreLastProject();
        }
        if(const auto output=argument("--export-audio");output.isNotEmpty()){
            const auto begin=argument("--export-begin").getLargeIntValue(),end=argument("--export-end").getLargeIntValue();
            window->content->exportAudioPath(juce::File(output),begin,end,
                argument("--export-rate").isEmpty()?48000:argument("--export-rate").getDoubleValue(),
                [this](bool ok){if(!ok)setApplicationReturnValue(1);},args.contains("--export-halion-outputs"));
        }
        const auto snapshot=argument("--snapshot");
        if(snapshot.isNotEmpty()){
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds,[this,snapshot]{if(window&&!window->content->snapshot(juce::File(snapshot)))setApplicationReturnValue(1);});
        }
        if(const auto nativeSnapshot=argument("--snapshot-native-sequence");nativeSnapshot.isNotEmpty()){
            const auto delay=argument("--snapshot-delay-ms");
            const auto milliseconds=delay.isEmpty()?1000:std::clamp(delay.getIntValue(),1,60000);
            juce::Timer::callAfterDelay(milliseconds,[this,nativeSnapshot]{
                if(window&&!window->content->snapshotNativeSequence(juce::File(nativeSnapshot)))setApplicationReturnValue(1);
            });
        }
        if (const auto menu = argument("--snapshot-timeline-menu"); menu.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, menu] {
                if (!window || !window->content->snapshotNativeMenu(juce::File(menu))) setApplicationReturnValue(1);
            });
        }
        if (const auto help = argument("--snapshot-help"); help.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, help] {
                if (window && !window->content->snapshotHelp(juce::File(help))) setApplicationReturnValue(1);
            });
        }
        if(const auto waveform=argument("--snapshot-native-waveform");waveform.isNotEmpty()){
            const auto delay=argument("--snapshot-delay-ms");
            const auto milliseconds=delay.isEmpty()?1000:std::clamp(delay.getIntValue(),1,60000);
            juce::Timer::callAfterDelay(milliseconds,[this,waveform]{
                if(window&&!window->content->snapshotNativeWaveform(juce::File(waveform)))setApplicationReturnValue(1);
            });
        }
        if(const auto properties=argument("--snapshot-properties");properties.isNotEmpty()){
            const auto delay=argument("--snapshot-delay-ms");
            const auto milliseconds=delay.isEmpty()?1000:std::clamp(delay.getIntValue(),1,60000);
            juce::Timer::callAfterDelay(milliseconds,[this,properties]{
                if(window&&!window->content->snapshotProperties(juce::File(properties)))setApplicationReturnValue(1);
            });
        }
        if (const auto messages = argument("--snapshot-script-messages"); messages.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, messages] {
                if (window && !window->content->snapshotScriptMessages(juce::File(messages))) setApplicationReturnValue(1);
            });
        }
        if (const auto confirmation = argument("--snapshot-save-confirmation"); confirmation.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, confirmation] {
                if (window && !window->content->snapshotSaveConfirmation(juce::File(confirmation)))
                    setApplicationReturnValue(1);
            });
        }
        const auto messageBox = argument("--snapshot-message-box");
        if (const auto path = messageBox.isEmpty() ? argument("--snapshot-warning") : messageBox; path.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, path] {
                const juce::File output(path);
                if (!output.getParentDirectory().createDirectory() ||
                    !desktop::snapshotClassicMessageWindow(output.getFullPathName().toRawUTF8())) setApplicationReturnValue(1);
            });
        }
        if (const auto warning = argument("--snapshot-file-output-warning"); warning.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, warning] {
                if (window && !window->content->snapshotFileOutputWarning(juce::File(warning)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto warning = argument("--snapshot-application-warning"); warning.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, warning] {
                if (window && !window->content->snapshotApplicationWarning(juce::File(warning)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto trackChoices = argument("--snapshot-track-choices"); trackChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, trackChoices] {
                if (window && !window->content->snapshotTrackChoices(juce::File(trackChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto parameter = argument("--snapshot-add-parameter"); parameter.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, parameter] {
                if (window && !window->content->snapshotAddParameter(juce::File(parameter))) setApplicationReturnValue(1);
            });
        }
        if (const auto assignment = argument("--snapshot-plugin-assignment"); assignment.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, assignment] {
                if (window && !window->content->snapshotPluginAssignment(juce::File(assignment)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto parameters = argument("--snapshot-plugin-parameters"); parameters.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, parameters] {
                if (window && !window->content->snapshotPluginParameters(juce::File(parameters)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto embellishment = argument("--snapshot-groove-embellishment"); embellishment.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, embellishment] {
                if (window && !window->content->snapshotGrooveEmbellishment(juce::File(embellishment)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto echoCurve = argument("--snapshot-echo-curve-frame"); echoCurve.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, echoCurve] {
                if (window && !window->content->snapshotEchoCurveFrame(juce::File(echoCurve)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto length = argument("--snapshot-segment-length"); length.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, length] {
                if (window && !window->content->snapshotSegmentLength(juce::File(length))) setApplicationReturnValue(1);
            });
        }
        if (const auto length = argument("--snapshot-motif-length"); length.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, length] {
                if (window && !window->content->snapshotMotifLength(juce::File(length)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto length = argument("--snapshot-pattern-length"); length.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, length] {
                if (!desktop::snapshotPatternLength(juce::File(length))) setApplicationReturnValue(1);
            });
        }
        if (const auto meter = argument("--snapshot-time-signature-form"); meter.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, meter] {
                if (!desktop::snapshotTimeSignature(juce::File(meter))) setApplicationReturnValue(1);
            });
        }
        if (const auto seed = argument("--snapshot-style-seed"); seed.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, seed] {
                if (window && !window->content->snapshotStyleSeed(juce::File(seed)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto warning = argument("--snapshot-clock-time-warning"); warning.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, warning] {
                if (window && !window->content->snapshotClockTimeWarning(juce::File(warning)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto projectName = argument("--snapshot-project-name"); projectName.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, projectName] {
                if (window && !window->content->snapshotTextEntry(newProjectName.title, juce::File(projectName)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto bookmarkName = argument("--snapshot-bookmark-name"); bookmarkName.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, bookmarkName] {
                if (window && !window->content->snapshotTextEntry(newBookmarkName.title, juce::File(bookmarkName)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto motifName = argument("--snapshot-motif-name"); motifName.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, motifName] {
                if (window && !window->content->snapshotTextEntry(renameMotifName.title, juce::File(motifName)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto treeName = argument("--snapshot-tree-name"); treeName.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, treeName] {
                if (window && !window->content->snapshotTextEntry(renameTreeItemName.title, juce::File(treeName)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto seed = argument("--snapshot-compose-seed"); seed.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, seed] {
                if (window && !window->content->snapshotTextEntry(composeChordsTitle, juce::File(seed)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto range = argument("--snapshot-export-range"); range.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, range] {
                if (window && !window->content->snapshotExportRange(juce::File(range)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto profile = argument("--snapshot-dls-profile"); profile.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, profile] {
                if (window && !window->content->snapshotDlsProfile(juce::File(profile)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto variable = argument("--snapshot-script-variable"); variable.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, variable] {
                if (window && !window->content->snapshotScriptVariable(juce::File(variable)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto streaming = argument("--snapshot-wave-streaming"); streaming.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, streaming] {
                if (window && !window->content->snapshotWaveStreaming(juce::File(streaming)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto choice = argument("--snapshot-project-choice"); choice.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, choice] {
                if (window && !window->content->snapshotProjectChoice(juce::File(choice)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto controller = argument("--snapshot-sequence-controller"); controller.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, controller] {
                if (window && !window->content->snapshotSequenceController(juce::File(controller))) setApplicationReturnValue(1);
            });
        }
        if (const auto batch = argument("--snapshot-note-batch"); batch.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, batch] {
                if (window && !window->content->snapshotNoteBatch(juce::File(batch))) setApplicationReturnValue(1);
            });
        }
        if (const auto colour = argument("--snapshot-note-colour"); colour.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, colour] {
                if (window && !window->content->snapshotNoteColour(juce::File(colour))) setApplicationReturnValue(1);
            });
        }
        if (const auto quantize = argument("--snapshot-quantize-divisions"); quantize.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, quantize] {
                if (window && !window->content->snapshotQuantizeDivisions(juce::File(quantize)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto waveChoices = argument("--snapshot-dls-region-wave"); waveChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, waveChoices] {
                if (window && !window->content->snapshotDlsRegionWave(juce::File(waveChoices))) setApplicationReturnValue(1);
            });
        }
        if (const auto collectionChoices = argument("--snapshot-dls-collection-choices"); collectionChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, collectionChoices] {
                if (window && !window->content->snapshotDlsCollectionChoices(juce::File(collectionChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto chordMapChoices = argument("--snapshot-chordmap-choices"); chordMapChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, chordMapChoices] {
                if (window && !window->content->snapshotChordMapChoices(juce::File(chordMapChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto wavePage = argument("--snapshot-wave-property-page"); wavePage.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, wavePage] {
                if (window && !window->content->snapshotWavePropertyPageChoices(juce::File(wavePage)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto waveTrack = argument("--snapshot-wave-track-choices"); waveTrack.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, waveTrack] {
                if (window && !window->content->snapshotWaveTrackChoices(juce::File(waveTrack)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto placement = argument("--snapshot-placement-wave-source"); placement.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, placement] {
                if (window && !window->content->snapshotPlacementWaveSourceChoices(juce::File(placement)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto waveDocument = argument("--snapshot-wave-track-document-choices"); waveDocument.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, waveDocument] {
                if (window && !window->content->snapshotWaveTrackDocumentChoices(juce::File(waveDocument)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto styleBands = argument("--snapshot-style-bands"); styleBands.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, styleBands] {
                if (window && !window->content->snapshotStyleBands(juce::File(styleBands)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto patternChoices = argument("--snapshot-pattern-choices"); patternChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, patternChoices] {
                if (window && !window->content->snapshotPatternChoices(juce::File(patternChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto newFileChoices = argument("--snapshot-new-file-choices"); newFileChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, newFileChoices] {
                if (window && !window->content->snapshotNewFileChoices(juce::File(newFileChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto partChoices = argument("--snapshot-pattern-part-display-choices"); partChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, partChoices] {
                if (!Timeline::snapshotPatternPartDisplayChoices(juce::File(partChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto muteRemap = argument("--snapshot-mute-remap"); muteRemap.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, muteRemap] {
                if (!window || !window->content->snapshotMuteRemap(juce::File(muteRemap)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto audioPathChoices = argument("--snapshot-audiopath-choices"); audioPathChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, audioPathChoices] {
                if (window && !window->content->snapshotAudioPathChoices(juce::File(audioPathChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto audioPathDrag = argument("--snapshot-audiopath-palette-drag"); audioPathDrag.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, audioPathDrag] {
                if (window && !window->content->snapshotAudioPathPaletteDrag(juce::File(audioPathDrag)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto audioPathCell = argument("--snapshot-audiopath-effect-cell-drag"); audioPathCell.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, audioPathCell] {
                if (window && !window->content->snapshotAudioPathEffectCellDrag(juce::File(audioPathCell)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto alertChoices = argument("--snapshot-alert-choices"); alertChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, alertChoices] {
                if (window && !window->content->snapshotAlertChoices(juce::File(alertChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto paletteDrag = argument("--snapshot-toolgraph-palette-drag"); paletteDrag.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, paletteDrag] {
                if (window && !window->content->snapshotToolGraphPaletteDrag(juce::File(paletteDrag)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto containerFiles = argument("--snapshot-container-files"); containerFiles.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, containerFiles] {
                if (!ObjectGraphEditor::snapshotContainerFiles(juce::File(containerFiles)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto triggerChoices = argument("--snapshot-trigger-choices"); triggerChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, triggerChoices] {
                if (window && !window->content->snapshotTriggerChoices(juce::File(triggerChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto pchannelChoices = argument("--snapshot-pchannel-choices"); pchannelChoices.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, pchannelChoices] {
                if (window && !window->content->snapshotPChannelChoices(juce::File(pchannelChoices)))
                    setApplicationReturnValue(1);
            });
        }
        if (const auto settings = argument("--snapshot-settings"); settings.isNotEmpty()) {
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds, [this, settings] {
                if (window && !window->content->snapshotApplicationSettings(juce::File(settings)))
                    setApplicationReturnValue(1);
            });
        }
        if(const auto guid=argument("--snapshot-guid");guid.isNotEmpty()){
            const auto delay=argument("--snapshot-delay-ms");
            const auto milliseconds=delay.isEmpty()?1000:std::clamp(delay.getIntValue(),1,60000);
            juce::Timer::callAfterDelay(milliseconds,[this,guid]{
                if(window&&!window->content->snapshotGuid(juce::File(guid)))setApplicationReturnValue(1);
            });
        }
        if (presentationProbe.isNotEmpty()) {
            timelinePresentationProbe(juce::File(presentationProbe), args.contains("--timeline-presentation-playhead"));
        }
        else if(const auto probe=argument("--performance-probe");probe.isNotEmpty()){
            const auto seconds=argument("--seconds");
            performanceProbe(juce::File(probe),std::clamp(seconds.isEmpty()?10:seconds.getIntValue(),3,3600),
                             argument("--audio-device").toStdString());
        }
        else if(const auto probe=argument("--dls-audition-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),false,true,1);}
        else if(const auto probe=argument("--wave-audition-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),false,true,2,true);}
        else if(const auto probe=argument("--audio-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),true);}
        else if(const auto probe=argument("--halion-start-probe");probe.isNotEmpty()){
            const auto tick=argument("--at-tick");
            halionStartProbe(juce::File(probe),args.contains("--cancel-play"),args.contains("--save-prepared"),
                std::clamp(argument("--seconds").getDoubleValue(),0.0,60.0),
                tick.isEmpty()?std::nullopt:std::optional<producer::music::Tick>{tick.getLargeIntValue()});
        }
        else if(const auto probe=argument("--halion-audition-probe");probe.isNotEmpty()){
            const auto pchannel=std::clamp(argument("--pchannel").getIntValue(),1,16);
            halionAuditionProbe(juce::File(probe),static_cast<std::uint32_t>(pchannel-1),argument("--at-tick").getLargeIntValue());
        }
        else if(const auto probe=argument("--monitor-probe");probe.isNotEmpty()){monitorProbe(juce::File(probe));}
        else if(const auto probe=argument("--document-audio-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),false,false,(args.contains("--require-dls")?1u:0u)|(args.contains("--require-waves")?2u:0u)|(args.contains("--require-pcm")?4u:0u));}
        else if(args.contains("--smoke-test"))juce::Timer::callAfterDelay(2500,[this]{quit();});
    }
    void shutdown() {
        loadTimer.reset();
        window.reset();
    }
    void systemRequestedQuit() {
        if(window)window->content->requestQuit([this]{quit();});
        else quit();
    }
    int returnValue() const { return returnValue_; }

private:
    void quit() { stop_(); }
    void setApplicationReturnValue(int value) { returnValue_ = value; }

    const std::function<void()> stop_;
    int returnValue_ = 0;
    std::unique_ptr<Window> window;
    producer::engine::AudioStats first;
    struct ProbeTimer : juce::Timer {std::function<void()> action;void timerCallback() override {if(action)action();}};
    std::unique_ptr<ProbeTimer> loadTimer;
    unsigned loadEdits=0,loadFailures=0;
    producer::engine::AudioStats loadBaseline;
    double loadBegan=0;
    void timelinePresentationProbe(const juce::File& snapshot, bool playhead) {
        juce::Timer::callAfterDelay(1200, [this, snapshot, playhead] {
            loadTimer = std::make_unique<ProbeTimer>();
            loadTimer->action = [this, snapshot, playhead, step = 0]() mutable {
                constexpr int scrollSteps = 24;
                constexpr int zoomSteps = 14;
                constexpr int playheadSteps = 32;
                if (step == (playhead ? playheadSteps : scrollSteps + zoomSteps)) {
                    loadTimer->stopTimer();
                    std::fprintf(stderr, "Timeline presentation probe complete\n");
                    const auto written = playhead ? window->content->snapshotNativeSequence(snapshot)
                                                  : window->content->snapshot(snapshot);
                    if (!written) setApplicationReturnValue(1);
                    quit();
                    return;
                }
                const bool secondPhase = step >= scrollSteps;
                const bool forward = step % 2 == 0;
                if (playhead && step == scrollSteps) {
                    const auto checkpoint = snapshot.getSiblingFile(snapshot.getFileNameWithoutExtension() + "-playhead.png");
                    if (!window->content->snapshotNativeSequence(checkpoint)) {
                        loadTimer->stopTimer();
                        setApplicationReturnValue(1);
                        quit();
                        return;
                    }
                }
                const char* kind = playhead ? (secondPhase ? "playhead-scroll" : "playhead")
                                            : (secondPhase ? "zoom" : "scroll");
                std::fprintf(stderr, "Timeline presentation probe step=%d kind=%s direction=%d\n",
                             step, kind, forward ? 1 : -1);
                const auto changed = playhead ? window->content->timelinePresentationPlayheadStep(forward, secondPhase)
                                              : window->content->timelinePresentationStep(secondPhase, forward);
                if (!changed) {
                    std::fprintf(stderr, "Timeline presentation probe step=%d did not change the view\n", step);
                    loadTimer->stopTimer();
                    setApplicationReturnValue(1);
                    quit();
                    return;
                }
                ++step;
            };
            loadTimer->startTimer(150);
        });
    }
    void performanceProbe(const juce::File& destination,int seconds,const std::string& device) {
        const auto error=window->content->audio.configureOutput(48000,256,device.empty()?std::nullopt:std::optional(device));
        if(!error.empty()){
            juce::Logger::writeToLog(juce::String(error));
            setApplicationReturnValue(1);quit();return;
        }
        window->content->performanceDemo();
        juce::Timer::callAfterDelay(300,[this,destination,seconds]{loadBaseline=window->content->audio.stats();loadBegan=juce::Time::getMillisecondCounterHiRes();window->content->playMusic(false,true);
            loadTimer=std::make_unique<ProbeTimer>();loadTimer->action=[this]{if(!window->content->performanceEdit(loadEdits))++loadFailures;++loadEdits;};loadTimer->startTimer(2000);
            juce::Timer::callAfterDelay(seconds*1000,[this,destination,seconds]{finishPerformanceProbe(destination,seconds);});
        });
    }
    void finishPerformanceProbe(const juce::File& destination,int seconds) {
            loadTimer->stopTimer();const auto stats=window->content->audio.stats();const auto elapsed=(juce::Time::getMillisecondCounterHiRes()-loadBegan)/1000;
            const bool finalPlaying=window->content->audio.playing();window->content->audio.stop(true);auto* object=new juce::DynamicObject;juce::var result(object);
            const auto frames=stats.frames-loadBaseline.frames;const auto misses=stats.renderDeadlineMisses-loadBaseline.renderDeadlineMisses;
            const bool passed=stats.error.empty()&&stats.sampleRate==48000&&stats.bufferFrames==256&&stats.maximumVoices==64&&
                frames>=static_cast<std::uint64_t>(seconds*48000*0.99)&&misses==0&&loadFailures==0&&loadEdits>0&&finalPlaying&&(seconds<=8||stats.loops>0);
            object->setProperty("passed",passed);object->setProperty("requestedSeconds",seconds);object->setProperty("elapsedSeconds",elapsed);
            object->setProperty("device",juce::String(stats.device));object->setProperty("sampleRate",stats.sampleRate);object->setProperty("bufferFrames",static_cast<int>(stats.bufferFrames));
            object->setProperty("frames",static_cast<juce::int64>(frames));object->setProperty("callbacks",static_cast<juce::int64>(stats.callbacks-loadBaseline.callbacks));
            object->setProperty("maximumVoices",static_cast<int>(stats.maximumVoices));object->setProperty("sequenceTracks",8);object->setProperty("edits",static_cast<int>(loadEdits));object->setProperty("editFailures",static_cast<int>(loadFailures));
            object->setProperty("renderDeadlineMisses",static_cast<juce::int64>(misses));object->setProperty("maximumCallbackSeconds",stats.maximumCallbackSeconds);
            object->setProperty("sampleFrames",static_cast<juce::int64>(stats.sampleFrames-loadBaseline.sampleFrames));
            object->setProperty("loops",static_cast<juce::int64>(stats.loops));object->setProperty("peak",stats.peak);object->setProperty("error",juce::String(stats.error));
            object->setProperty("playingAtEnd",finalPlaying);object->setProperty("positionTicks",static_cast<juce::int64>(window->content->audio.position()));object->setProperty("generation",static_cast<juce::int64>(stats.generation));
            object->setProperty("os",juce::SystemStats::getOperatingSystemName());object->setProperty("cpu",juce::SystemStats::getCpuModel());
#if JUCE_DEBUG
            object->setProperty("debugBuild",true);
#else
            object->setProperty("debugBuild",false);
#endif
            object->setProperty("scope","Core Audio callback execution time versus block duration; 8 Sequence tracks, 64 configured voices, automated document edits with Undo/Redo every 8 edits. Not driver xrun, acoustic or loopback measurement.");
            destination.getParentDirectory().createDirectory();const bool written=destination.replaceWithText(juce::JSON::toString(result,true));setApplicationReturnValue(passed&&written?0:1);quit();
    }
    void monitorProbe(const juce::File& destination){
        destination.getParentDirectory().createDirectory();loadTimer=std::make_unique<ProbeTimer>();loadTimer->action=[this,destination]{if(!window)return;const auto audio=window->content->audio.stats();const auto midi=window->content->audio.midi().status();auto* object=new juce::DynamicObject;juce::var result(object);object->setProperty("device",juce::String(audio.device));object->setProperty("sampleRate",audio.sampleRate);object->setProperty("callbacks",static_cast<juce::int64>(audio.callbacks));object->setProperty("frames",static_cast<juce::int64>(audio.frames));object->setProperty("sampleFrames",static_cast<juce::int64>(audio.sampleFrames));object->setProperty("dlsFrames",static_cast<juce::int64>(audio.dlsFrames));object->setProperty("waveFrames",static_cast<juce::int64>(audio.waveFrames));object->setProperty("waveStreamMisses",static_cast<juce::int64>(audio.waveStreamMisses));object->setProperty("lastBlockPeak",audio.lastBlockPeak);object->setProperty("peak",audio.peak);object->setProperty("monitorDrops",static_cast<juce::int64>(audio.monitorDrops));object->setProperty("triggeredSegments",static_cast<int>(audio.triggeredSegments));object->setProperty("triggerDrops",static_cast<juce::int64>(audio.triggerDrops));object->setProperty("routingDrops",static_cast<juce::int64>(audio.routingDrops));object->setProperty("scriptDrops",static_cast<juce::int64>(audio.scriptDrops));window->content->scriptDiagnostics(*object);window->content->transportDiagnostics(*object);object->setProperty("primaryPlaying",window->content->audio.playing());object->setProperty("auditionPlaying",window->content->audio.auditioning());object->setProperty("nonzeroFrames",static_cast<juce::int64>(audio.nonzeroFrames));
            const auto audition=window->content->audio.auditionPosition();
            window->content->stylePlayerDiagnostics(*object);
            object->setProperty("auditionRun",static_cast<juce::int64>(audition.run));
            object->setProperty("auditionTick",static_cast<juce::int64>(audition.tick));
            object->setProperty("auditionElapsed",audition.elapsed);
            const auto motif=window->content->audio.motifAuditionPosition();
            object->setProperty("motifAuditionPlaying",motif.active());
            object->setProperty("motifAuditionRun",static_cast<juce::int64>(motif.run));
            object->setProperty("motifAuditionElapsed",motif.elapsed);
            const auto& synth=audio.synth;
            object->setProperty("voices",static_cast<int>(synth.voices));
            object->setProperty("peakVoices",static_cast<int>(synth.peakVoices));
            object->setProperty("peakVoicesAtSeconds",synth.peakVoicesAtSeconds);
            object->setProperty("callbackPercent",synth.callbackPercent);
            object->setProperty("peakCallbackPercent",synth.peakCallbackPercent);
            object->setProperty("peakCallbackAtSeconds",synth.peakCallbackAtSeconds);
            object->setProperty("loadedPcmBytes",static_cast<juce::int64>(synth.loadedPcmBytes));
            object->setProperty("outputLatencySamples",synth.outputLatencySamples);
            object->setProperty("bufferFrames",static_cast<int>(audio.bufferFrames));
            object->setProperty("renderDeadlineMisses",static_cast<juce::int64>(audio.renderDeadlineMisses));
            object->setProperty("externalCallbackDrops",static_cast<juce::int64>(audio.externalCallbackDrops));
            window->content->statusDiagnostics(*object);
            object->setProperty("midiEnabled",midi.enabled);
            object->setProperty("echoInputConnected",midi.echoInputConnected);
            object->setProperty("midiThru",midi.thru);
            object->setProperty("midiSent",static_cast<juce::int64>(midi.sent));
            object->setProperty("midiOutputOffsetMs",midi.latencyAdjustmentMs);
            object->setProperty("primaryName",window->content->diagnosticPrimaryName());object->setProperty("currentTempo",window->content->audio.currentTempo());object->setProperty("controlSecondary",window->content->audio.controlSecondary());if(const auto lyric=window->content->audio.latestLyric()){object->setProperty("primaryLyric",juce::String::fromUTF8(lyric->text.c_str()));object->setProperty("primaryLyricTick",static_cast<juce::int64>(lyric->time));}object->setProperty("secondaryPlaying",static_cast<int>(audio.secondaryPlaying));object->setProperty("secondaryWaiting",static_cast<int>(audio.secondaryWaiting));object->setProperty("secondarySampleFrames",static_cast<juce::int64>(audio.secondarySampleFrames));const auto transition=window->content->audio.transitionStatus();object->setProperty("transitionPhase",static_cast<int>(transition.phase));object->setProperty("transitionToken",static_cast<juce::int64>(transition.token));object->setProperty("positionTicks",static_cast<juce::int64>(window->content->audio.position()));const auto position=window->content->audio.musicalPosition();object->setProperty("positionMeasure",static_cast<juce::int64>(position.measure));object->setProperty("positionBeat",position.beat);object->setProperty("positionBeatTick",static_cast<juce::int64>(position.tick));object->setProperty("inputId",juce::String(midi.inputId));object->setProperty("inputPort",static_cast<int>(midi.inputPort));object->setProperty("inputConnected",midi.inputConnected);object->setProperty("echo",midi.echo);object->setProperty("received",static_cast<juce::int64>(midi.received));object->setProperty("inputDrops",static_cast<juce::int64>(midi.inputDrops));object->setProperty("captureDrops",static_cast<juce::int64>(midi.captureDrops));object->setProperty("disconnects",static_cast<juce::int64>(midi.disconnects));object->setProperty("error",juce::String(audio.error)+juce::String(midi.error));object->setProperty("scope","Diagnostic snapshots from the actual desktop Core Audio/MIDI session. No acoustic recording.");if(!destination.replaceWithText(juce::JSON::toString(result,true))){setApplicationReturnValue(1);quit();}};loadTimer->action();loadTimer->startTimer(200);
    }
    void halionStartProbe(const juce::File& destination,bool cancel,bool savePrepared,double observeSeconds,
            std::optional<producer::music::Tick> tick){
        auto& main=*window->content;
        if(tick)main.probeStartTick(*tick);
        const bool beginning=!tick;
        const auto initial=main.audio.stats();
        const auto initialRun=main.audio.transportPosition().run;
        const auto began=juce::Time::getMillisecondCounterHiRes();
        const bool playImmediately=cancel||observeSeconds==0;
        bool accepted=playImmediately&&main.playMusic(false,beginning);
        juce::DynamicObject request;
        main.transportDiagnostics(request);
        const bool queued=request.getProperty("waitingForInstrumentPlay");
        if(cancel)juce::Timer::callAfterDelay(80,[this]{
            if(window)window->content->perform(desktop::NativeApplicationCommands::Invocation(stop));
        });
        loadTimer=std::make_unique<ProbeTimer>();
        loadTimer->action=[this,destination,cancel,savePrepared,observeSeconds,accepted,queued,initial,initialRun,began,beginning,tick,attempted=playImmediately,
            ready=-1.0,started=-1.0,firstPcm=-1.0,nextSample=0.0,samples=juce::Array<juce::var>{}]() mutable {
            const auto elapsed=juce::Time::getMillisecondCounterHiRes()-began;
            auto& main=*window->content;
            const auto stats=main.audio.stats();
            const auto timing=main.audio.transportPosition();
            if(ready<0&&main.projectInstrumentsReady())ready=elapsed;
            if(!attempted&&ready>=0){
                attempted=true;
                accepted=main.playMusic(false,beginning);
            }
            if(started<0&&timing.run!=initialRun)started=elapsed;
            if(firstPcm<0&&stats.nonzeroFrames>initial.nonzeroFrames)firstPcm=elapsed;
            if(observeSeconds>0&&started>=0&&elapsed>=nextSample){
                auto* entry=new juce::DynamicObject;
                entry->setProperty("positionSeconds",timing.offset);
                entry->setProperty("peak",stats.lastBlockPeak);
                samples.add(juce::var(entry));
                nextSample=elapsed+50;
            }
            const bool complete=cancel?ready>=0&&elapsed>=ready+350:
                firstPcm>=0&&(observeSeconds==0||timing.offset>=observeSeconds);
            if(elapsed<90000+observeSeconds*1000&&!complete)return;
            loadTimer->stopTimer();
            const bool passed=accepted&&(queued||observeSeconds>0)&&complete&&stats.error.empty()&&
                (cancel?started<0&&firstPcm<0:started>=0&&firstPcm>=started&&stats.sampleFrames==0&&stats.dlsFrames==0);
            if(passed&&savePrepared)main.perform(desktop::NativeApplicationCommands::Invocation(saveProject));
            auto* object=new juce::DynamicObject;
            juce::var result(object);
            object->setProperty("passed",passed);
            object->setProperty("accepted",accepted);
            object->setProperty("queued",queued);
            if(tick)object->setProperty("requestedStartTick",static_cast<juce::int64>(*tick));
            object->setProperty("cancelRequested",cancel);
            object->setProperty("instrumentsReadyMs",ready);
            object->setProperty("transportStartMs",started);
            object->setProperty("firstCallbackPcmMs",firstPcm);
            object->setProperty("sampleRate",stats.sampleRate);
            object->setProperty("peak",stats.peak);
            if(observeSeconds>0)object->setProperty("callbackSamples",juce::var(std::move(samples)));
            object->setProperty("error",juce::String(stats.error));
            const bool written=destination.getParentDirectory().createDirectory()&&
                destination.replaceWithText(juce::JSON::toString(result,true));
            setApplicationReturnValue(passed&&written?0:1);
            quit();
        };
        loadTimer->startTimer(5);
    }
    void halionAuditionProbe(const juce::File& destination,std::uint32_t channel,producer::music::Tick tick){
        auto& main=*window->content;
        main.probeStartTick(tick);
        const auto started=std::chrono::steady_clock::now();
        const auto initial=main.audio.stats();
        loadTimer=std::make_unique<ProbeTimer>();
        loadTimer->action=[this,destination,channel,tick,started,initial,attempted=false]() mutable {
            auto& main=*window->content;
            if(!attempted)attempted=main.probeHalionKeyboard(channel,tick);
            const auto stats=main.audio.stats();
            const auto frames=stats.nonzeroFrames-initial.nonzeroFrames;
            if(frames<256&&std::chrono::steady_clock::now()-started<std::chrono::seconds(30))return;
            loadTimer->stopTimer();
            const bool passed=attempted&&frames>=256&&stats.error.empty()&&stats.sampleFrames==initial.sampleFrames&&
                stats.dlsFrames==initial.dlsFrames&&!main.audio.primaryClockRunning();
            auto* result=new juce::DynamicObject;
            juce::var object(result);
            result->setProperty("passed",passed);
            result->setProperty("pchannel",static_cast<int>(channel)+1);
            result->setProperty("tick",static_cast<juce::int64>(tick));
            result->setProperty("sampleRate",stats.sampleRate);
            result->setProperty("soundingFrames",static_cast<juce::int64>(frames));
            result->setProperty("peak",stats.peak);
            result->setProperty("error",juce::String(stats.error));
            const bool written=destination.getParentDirectory().createDirectory()&&destination.replaceWithText(juce::JSON::toString(object));
            setApplicationReturnValue(passed&&written?0:1);
            quit();
        };
        loadTimer->startTimer(10);
    }
    void audioProbe(const juce::File& destination,bool demo,bool audition=false,unsigned requiredPcm=0,bool waveAudition=false,unsigned waited=0){
        if(!audition&&!window->content->projectInstrumentsReady()&&waited<40){
            juce::Timer::callAfterDelay(250,[this,destination,demo,audition,requiredPcm,waveAudition,waited]{
                if(window)audioProbe(destination,demo,audition,requiredPcm,waveAudition,waited+1);
            });
            return;
        }
        if(demo)window->content->demo();
        juce::Timer::callAfterDelay(300,[this,audition,waveAudition]{if(audition){if(waveAudition)window->content->auditionActiveWave();else window->content->auditionActiveDls();}else window->content->playMusic(false,true);});
        juce::Timer::callAfterDelay(900,[this]{window->content->audio.stop();});
        juce::Timer::callAfterDelay(1400,[this]{first=window->content->audio.stats();});
        juce::Timer::callAfterDelay(1700,[this,audition,waveAudition]{if(audition){if(waveAudition)window->content->auditionActiveWave();else window->content->auditionActiveDls();}else window->content->playMusic(false,true);});
        juce::Timer::callAfterDelay(2300,[this]{window->content->audio.stop();});
        juce::Timer::callAfterDelay(2800,[this,destination,audition,requiredPcm,waveAudition]{
            const auto second=window->content->audio.stats();
            const bool passed=first.error.empty()&&second.error.empty()&&first.callbacks>0&&first.nonzeroFrames>0&&second.nonzeroFrames>first.nonzeroFrames&&first.lastBlockPeak==0&&second.lastBlockPeak==0&&(!(requiredPcm&1)||(first.dlsFrames>0&&second.dlsFrames>first.dlsFrames))&&(!(requiredPcm&2)||(first.waveFrames>0&&second.waveFrames>first.waveFrames))&&(!(requiredPcm&4)||(first.sampleFrames>0&&second.sampleFrames>first.sampleFrames));
            auto* object=new juce::DynamicObject;juce::var result(object);
            object->setProperty("passed",passed);object->setProperty("device",juce::String(second.device));object->setProperty("sampleRate",second.sampleRate);
            object->setProperty("callbacks",static_cast<juce::int64>(second.callbacks));object->setProperty("frames",static_cast<juce::int64>(second.frames));
            object->setProperty("firstSoundingFrames",static_cast<juce::int64>(first.nonzeroFrames));object->setProperty("totalSoundingFrames",static_cast<juce::int64>(second.nonzeroFrames));
            object->setProperty("firstSampleFrames",static_cast<juce::int64>(first.sampleFrames));object->setProperty("totalSampleFrames",static_cast<juce::int64>(second.sampleFrames));object->setProperty("requiredDls",bool(requiredPcm&1));object->setProperty("requiredWaves",bool(requiredPcm&2));object->setProperty("requiredPcm",bool(requiredPcm&4));object->setProperty("firstDlsFrames",static_cast<juce::int64>(first.dlsFrames));object->setProperty("totalDlsFrames",static_cast<juce::int64>(second.dlsFrames));object->setProperty("firstWaveFrames",static_cast<juce::int64>(first.waveFrames));object->setProperty("totalWaveFrames",static_cast<juce::int64>(second.waveFrames));
            object->setProperty("peak",second.peak);object->setProperty("firstStopPeak",first.lastBlockPeak);object->setProperty("secondStopPeak",second.lastBlockPeak);object->setProperty("error",juce::String(second.error));
            object->setProperty("scope",audition?(waveAudition?"Actual Core Audio callbacks from the separate Wave audition renderer, Stop and replay; no acoustic capture.":"Actual Core Audio callbacks from the separate DLS audition renderer, Stop and replay; no acoustic capture."):"Actual Core Audio callbacks with rendered output, Stop and replay; not acoustic or system-loopback capture.");
            destination.getParentDirectory().createDirectory();const bool written=destination.replaceWithText(juce::JSON::toString(result,true));
            setApplicationReturnValue(passed&&written?0:1);quit();
        });
    }
};

}

int main(int argc, char* argv[]) {
    juce::StringArray args;
    for (int i = 1; i < argc; ++i)
        args.add(juce::String::fromUTF8(argv[i]));

    if(args.size()==2&&args[0]==desktop::halionStartupCheckOption){
        if(args[1]=="full")return desktop::runHalionStartupCheck(desktop::HalionProduct::full);
        if(args[1]=="sonic")return desktop::runHalionStartupCheck(desktop::HalionProduct::sonic);
        return 1;
    }

    std::optional<juce::ScopedJuceInitialiser_GUI> eventRuntime;
    ProducerApplication application{desktop::stopAppKitApplication};
    return desktop::runAppKitApplication([&] {
        eventRuntime.emplace();
        application.initialise(args);
    }, [&] { application.systemRequestedQuit(); }, [&] {
        application.shutdown();
        eventRuntime.reset();
        return application.returnValue();
    });
}
