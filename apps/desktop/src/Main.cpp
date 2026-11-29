#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <producer/project/document.h>
#include <producer/formats/project.h>
#include <producer/formats/midi_segment.h>
#include <producer/formats/compose_chords.h>
#include <producer/project/session.h>
#include <producer/engine/audio_player.h>
#include <producer/engine/midi_take.h>

#include "appearance/ProducerLook.h"
#include "appearance/ReskiaDragImage.h"
#include "appearance/ReskiaRaster.h"
#include "appearance/ApplicationSettings.h"
#include "appearance/IconAssets.h"
#include "appearance/SecondaryToolbar.h"
#include "appearance/OutputStatusToolbar.h"
#include "appearance/FloatingStatusWindow.h"
#include "appearance/DlsConditionsToolbar.h"
#include "appearance/PluginInstruments.h"
#include "appearance/TransportOptions.h"
#include "appearance/DragCursor.h"
#include "appearance/Workspace.h"
#if JUCE_MAC
#include "appearance/AppKitWindow.h"
#endif
#if PRODUCER_DESKTOP_RESKIA
#include "appearance/WindowBackingRepaint.h"
#endif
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
#include "editors/ScriptEditor.h"
#include "editors/ScriptMessageWindow.h"
#include "appearance/HelpWindow.h"
#include <producer/formats/script.h>
#include <producer/formats/tool_graph.h>
#include "editors/DlsEditor.h"
#include "editors/WaveEditor.h"
#include "editors/StyleEditor.h"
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
#include <optional>
#include <map>
#include <span>

namespace dm = producer::formats::directmusic;
namespace engine = producer::engine;
namespace project = producer::project;
using ProducerDocument = producer::project::Document;

#if JUCE_MAC
namespace desktop {
juce::Array<juce::File> clipboardProjectFiles();
juce::int64 projectClipboardChangeCount();
void trashProjectFiles(const juce::Array<juce::File>&);
}
#endif

namespace {
class ReferenceSegmentPreview final : public juce::Component {
public:
    ReferenceSegmentPreview(std::shared_ptr<const project::Session> reference,const ProducerDocument& source)
        : project(std::move(reference)), document(&source),
          timeline(std::make_shared<ProducerDocument>(source.root())) {
        setName(juce::String(project->name())+": "+source.name()+" (Reference)");
        timeline.setEnabled(false);
        addAndMakeVisible(timeline);
        timeline.refreshDocument();
        setSize(760,540);
    }
    void resized() override {timeline.setBounds(getLocalBounds());}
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

class ProjectTree final : public juce::TreeView {
public:
    void beginRename(juce::Rectangle<int>,juce::String,std::function<void(const juce::String&)>);
    void cancelRename();
    bool startRowDrag(juce::TreeViewItem&, const juce::var& description);
    void finishRowDrag();
    std::function<bool(const juce::var&,const juce::File&,bool)> canTransfer;
    std::function<void(juce::var,juce::File,bool)> transfer;
private:
    std::unique_ptr<juce::TextEditor> renameField_;
    std::function<void(const juce::String&)> renameFileOrDocument_;
    void finishRename(bool);
    bool keyPressed(const juce::KeyPress&) override;
    void itemDragMove(const SourceDetails&) override;
    void itemDragExit(const SourceDetails&) override;
    void itemDropped(const SourceDetails&) override;
    juce::Rectangle<int> dropArea() const;
    juce::Rectangle<int> dropHighlight;
    bool copyDrop=false;
    juce::Component::SafePointer<juce::Component> dragScrollComponent;
    bool previousIgnoreDragFlag=false;
    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "Project Tree background", [this](juce::Graphics& g) {
            g.fillAll(findColour(backgroundColourId));
        });
    }
    void paintOverChildren(juce::Graphics&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    void focusOfChildComponentChanged(FocusChangeType) override { repaint(); }
};

bool ProjectTree::startRowDrag(juce::TreeViewItem& item, const juce::var& description) {
    if (!desktop::useReskiaDragImages() || description.isVoid())
        return false;

    auto& desktopInstance = juce::Desktop::getInstance();
    auto* input = desktopInstance.getNumDraggingMouseSources() == 1 ? desktopInstance.getDraggingMouseSource(0) : nullptr;
    auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this);
    auto* content = getViewport()->getViewedComponent();
    if (!input || !container || !content || container->isDragAndDropActive())
        return false;

    const auto bounds = item.getItemPosition(false).withHeight(item.getItemHeight());
    const auto image = desktop::makeReskiaDragImage(*content, bounds, 0.6f, "Project Tree row drag");
    if (!image.getImage().isValid())
        return false;

    const auto offset = bounds.getPosition() - content->getLocalPoint(nullptr, input->getScreenPosition()).toInt();
    finishRowDrag();
    dragScrollComponent = input->getComponentUnderMouse();
    if (dragScrollComponent) {
        previousIgnoreDragFlag = dragScrollComponent->getViewportIgnoreDragFlag();
        dragScrollComponent->setViewportIgnoreDragFlag(true);
    }
    container->startDragging(description, this, image, true, &offset, input);
    if (container->isDragAndDropActive())
        desktop::presentReskiaDragImage(*this, description, image, *input, "Project Tree row drag window");
    else
        finishRowDrag();
    return container->isDragAndDropActive();
}

void ProjectTree::finishRowDrag() {
    if (dragScrollComponent)
        dragScrollComponent->setViewportIgnoreDragFlag(previousIgnoreDragFlag);
    dragScrollComponent = nullptr;
}

void drawProjectTreeFrame(juce::Graphics& output, juce::Rectangle<int> content) {
    if (content.isEmpty()) return;
    const auto frame = content.expanded(1);
    desktop::paintClassicControl(output, frame, "Project Tree frame", [&](juce::Graphics& g) {
        g.setColour(juce::Colour(0xffd9d9d9));
        g.drawRect(frame);
        g.setColour(juce::Colour(0xff737373));
        g.fillRect(frame.withHeight(1));
        g.fillRect(frame.withWidth(1));
    });
}

void drawDockTarget(juce::Graphics& g, juce::Rectangle<int> border) {
    if (border.isEmpty()) return;
    g.setColour(juce::Colour(0xff2563a8).withAlpha(0.24f));
    g.fillRect(border);
    g.setColour(juce::Colour(0xff2563a8));
    g.drawRect(border, 2);
}

void drawTreeDividerGuide(juce::Graphics& g, juce::Rectangle<int> guide) {
    const auto clip = guide.getIntersection(g.getClipBounds());
    if (clip.isEmpty()) return;
    g.setColour(juce::Colours::white);
    g.fillRect(guide);
    juce::RectangleList<int> dots;
    for (int y = clip.getY(); y < clip.getBottom(); ++y)
        for (int x = guide.getX() + (y - guide.getY()) % 2; x < guide.getRight(); x += 2)
            dots.addWithoutMerging({x, y, 1, 1});
    g.setColour(juce::Colours::black);
    g.fillRectList(dots);
}

juce::Rectangle<int> dockGuideBounds(juce::Rectangle<int> preview) {
    return preview.isEmpty() ? preview : preview.expanded(2, 1);
}

class ProjectTreeFrame final : public juce::Component {
public:
    ProjectTreeFrame() {
        setInterceptsMouseClicks(false, false);
        setAccessible(false);
    }

private:
    void paint(juce::Graphics& g) override {
        drawProjectTreeFrame(g, getLocalBounds().reduced(1));
    }
};

class FloatingProjectTreeWindow final : public desktop::FloatingStatusWindow, public juce::DragAndDropContainer {
public:
    using FloatingStatusWindow::FloatingStatusWindow;

private:
    void dragOperationEnded(const juce::DragAndDropTarget::SourceDetails& details) override {
        if (auto* tree = dynamic_cast<ProjectTree*>(details.sourceComponent.get()))
            tree->finishRowDrag();
    }

    void paintOverChildren(juce::Graphics& g) override {
        if (const auto* content = getContentComponent()) drawProjectTreeFrame(g, content->getBounds());
    }
};

class ProjectTreeDragControl : public juce::Component, private juce::KeyListener {
public:
    ProjectTreeDragControl() { setMouseClickGrabsKeyboardFocus(false); }
    ~ProjectTreeDragControl() override {
        if (keyTarget) keyTarget->removeKeyListener(this);
    }

    std::function<void(juce::Rectangle<int>)> onPreviewChanged;
    std::function<void(juce::Point<int> start, juce::Point<int> position)> onDrag;
    std::function<void()> onDragEnded;
    virtual juce::Rectangle<int> previewBounds() const { return {}; }
    bool isDragging() const noexcept { return drag.has_value(); }

protected:
    using juce::Component::keyPressed;
    bool keyPressed(const juce::KeyPress& key, juce::Component*) override {
        return key.isKeyCode(juce::KeyPress::escapeKey) && cancelDrag();
    }

    struct Drag {
        juce::Point<int> start, position;
    };
    std::optional<Drag> drag;

    bool cancelDrag() {
        if (!drag) return false;
        const auto previous = previewBounds();
        drag.reset();
        updateMouseCursor();
        if (keyTarget) keyTarget->removeKeyListener(this);
        keyTarget = nullptr;
        repaintPreview(previous);
        if (onDragEnded) onDragEnded();
        return true;
    }

private:
    virtual void drop(juce::Point<int> start, juce::Point<int> position) = 0;

    void visibilityChanged() override { if (!isShowing()) cancelDrag(); }

    void mouseDown(const juce::MouseEvent& event) override {
        if (!event.mods.isLeftButtonDown() || event.mods.isPopupMenu()) return;
        cancelDrag();
        const auto start = event.getScreenPosition();
        drag = Drag{start, start};
        updateMouseCursor();
        auto* target = getCurrentlyFocusedComponent();
        if (target == nullptr) target = getTopLevelComponent();
        if (target != this) {
            keyTarget = target;
            target->addKeyListener(this);
        }
        repaintPreview({});
    }

    void mouseDrag(const juce::MouseEvent& event) override {
        if (!drag) return;
        const auto previous = previewBounds();
        drag->position = event.getScreenPosition();
        repaintPreview(previous);
        if (onDrag && event.mouseWasDraggedSinceMouseDown()) onDrag(drag->start, drag->position);
    }

    void mouseUp(const juce::MouseEvent& event) override {
        if (!drag) return;
        const auto start = drag->start;
        const auto position = event.getScreenPosition();
        cancelDrag();
        if (start != position && event.mouseWasDraggedSinceMouseDown()) drop(start, position);
    }

    void repaintPreview(juce::Rectangle<int> previous) {
        if (!onPreviewChanged) return;
        const auto next = previewBounds();
        if (previous == next) return;
        if (!previous.isEmpty()) onPreviewChanged(previous);
        if (!next.isEmpty()) onPreviewChanged(next);
    }

    juce::Component::SafePointer<juce::Component> keyTarget;
};

class ProjectTreeDockHandle final : public ProjectTreeDragControl {
public:
    static constexpr int thickness = 4;
    static constexpr int resizeInset = 6;
    std::function<void(juce::Point<int>, juce::Point<int>)> onDrop;

    ProjectTreeDockHandle() { setAccessible(false); }

private:
    juce::MouseCursor getMouseCursor() override {
        return isDragging() ? desktop::closedHandCursor() : juce::MouseCursor::DraggingHandCursor;
    }

    void drop(juce::Point<int> start, juce::Point<int> position) override {
        if (onDrop) onDrop(start, position);
    }

    void paint(juce::Graphics& output) override {
        const auto bounds = getLocalBounds();
        desktop::paintClassicControl(output, bounds, "Project Tree dock handle", [&](juce::Graphics& g) {
            auto area = bounds;
            g.setColour(juce::Colours::white);
            const bool vertical = area.getWidth() == thickness;
            g.fillRect(vertical ? area.removeFromLeft(1) : area.removeFromTop(1));
            g.setColour(juce::Colour(0xffa0a0a0));
            g.fillRect(vertical ? area.removeFromRight(1) : area.removeFromBottom(1));
        });
    }
};

class ProjectTreeDivider final : public ProjectTreeDragControl {
public:
    static constexpr int thickness = 8;
    static constexpr int minimumWidth = 32;
    static constexpr int defaultWidth = 184;

    ProjectTreeDivider() {
        setTitle("Project Tree width");
        setMouseCursor(splitterCursor());
        setWantsKeyboardFocus(true);
    }

    void setPaneWidth(int width, int limit, bool right) {
        if (paneWidth != width || maximumWidth != limit || onRight != right) cancelDrag();
        onRight = right;
        maximumWidth = limit;
        if (paneWidth == width) return;
        paneWidth = width;
        if (auto* handler = getAccessibilityHandler())
            handler->notifyAccessibilityEvent(juce::AccessibilityEvent::valueChanged);
    }

    int getPaneWidth() const noexcept { return paneWidth; }
    std::function<void(int)> onResize;

    juce::Rectangle<int> previewBounds() const override {
        if (!drag) return {};
        const auto width = std::clamp(widthAt(drag->start, drag->position), minimumWidth, maximumWidth);
        const int shift = onRight ? paneWidth - width : width - paneWidth;
        const int centre = getX() + getLocalPoint(nullptr, drag->start).x + shift;
        return {centre - 2, getY(), 4, getHeight()};
    }

private:
    using ProjectTreeDragControl::keyPressed;

    static juce::MouseCursor splitterCursor() {
        return desktop::createIconCursor("tree-splitter", {20, 20}, {10, 10});
    }

    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "Project Tree divider", [&](juce::Graphics& g) {
            g.setColour(juce::Colour(0xffd6d6d6));
            g.fillRect(onRight ? 0 : getWidth() - 1, 0, 1, getHeight());

            if (hasKeyboardFocus(false)) {
                g.setColour(juce::Colour(0xff163a57));
                const int focusX = onRight ? getWidth() - 4 : 2;
                for (int y = 2; y < getHeight() - 2; y += 4)
                    g.fillRect(focusX, y, 2, 2);
            }
        });
    }

    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }

    int widthAt(juce::Point<int> start, juce::Point<int> position) const {
        const int shift = position.x - start.x;
        return paneWidth + (onRight ? -shift : shift);
    }

    void drop(juce::Point<int> start, juce::Point<int> position) override {
        onResize(widthAt(start, position));
    }

    bool keyPressed(const juce::KeyPress& key) override {
        if (key.isKeyCode(juce::KeyPress::escapeKey)) return cancelDrag();
        const int step = onRight ? -8 : 8;
        if (key.getModifiers().isAnyModifierKeyDown()) return false;
        if (key == juce::KeyPress::leftKey) onResize(paneWidth - step);
        else if (key == juce::KeyPress::rightKey) onResize(paneWidth + step);
        else return false;
        return true;
    }

    class WidthValue final : public juce::AccessibilityRangedNumericValueInterface {
    public:
        explicit WidthValue(ProjectTreeDivider& dividerToAdjust) : divider(dividerToAdjust) {}

        bool isReadOnly() const override { return false; }
        double getCurrentValue() const override { return divider.paneWidth; }
        void setValue(double width) override {
            if (std::isfinite(width))
                divider.onResize(juce::roundToInt(std::clamp(width, double(minimumWidth), double(divider.maximumWidth))));
        }
        AccessibleValueRange getRange() const override {
            return {{minimumWidth, double(divider.maximumWidth)}, 1.0};
        }

    private:
        ProjectTreeDivider& divider;
    };

    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override {
        return std::make_unique<juce::AccessibilityHandler>(*this, juce::AccessibilityRole::slider,
            juce::AccessibilityActions{}, juce::AccessibilityHandler::Interfaces{std::make_unique<WidthValue>(*this)});
    }

    int paneWidth = defaultWidth;
    int maximumWidth = defaultWidth;
    bool onRight = false;
};

enum class ProjectTreeSort { filename, fileType, fileSize };

class ProjectItem final : public juce::TreeViewItem {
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
    }
    int getItemHeight() const override { return 16; }
    int getItemWidth() const override {
        if(!allowHorizontalScroll)return -1;
        return textX()+juce::GlyphArrangement::getStringWidthInt(juce::Font(juce::FontOptions(12.0f)),label_)+9;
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
            int compareElements(const juce::TreeViewItem* left,const juce::TreeViewItem* right) const {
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
    }
    juce::var getDragSourceDescription() override {
        if (auto* tree = dynamic_cast<ProjectTree*>(getOwnerView()); tree && tree->startRowDrag(*this, dragDescription))
            return {};
        return dragDescription;
    }
    bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails& details) override {
        if(const auto* member=dynamic_cast<ContainerMemberDrag*>(details.description.getObject()))
            return memberDropTarget(details,*member)!=nullptr;
        return documentDropTarget(details)!=nullptr;
    }
    void itemDropped(const juce::DragAndDropTarget::SourceDetails& details,int) override {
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
    void paintItem(juce::Graphics& output,int width,int height) override {
        const int paintWidth = std::max(width, textX());
        desktop::paintClassicControl(output, {0, 0, paintWidth, height}, "Project Tree rows", [&](juce::Graphics& g) {
            paintRow(g, width, height);
        });
    }
    void paintRow(juce::Graphics& g,int width,int height) {
        const auto iconTop=(height-14)/2;
        paintGlyph(g,glyph_,iconTop,isOpen(),unavailable);
        if (linkedObject)
            desktop::drawIcon(g, desktop::IconGroup::tree, "reference-badge", 0, iconTop);
        const int left=textX();
        if(width<=left)return;
        const juce::Font font(juce::FontOptions(12.0f));
        const auto selected = isSelected();
        const auto focused = selected && getOwnerView()->hasKeyboardFocus(true);
        const auto labelWidth = std::min(width-left,juce::GlyphArrangement::getStringWidthInt(font,label_)+4);
        const juce::Rectangle<int> textBounds(left,0,labelWidth,height);
        if(selected){
            g.setColour(juce::Colour(focused ? 0xff0067b8 : 0xffd4d0c8));
            g.fillRect(textBounds.withTrimmedBottom(1));
            if(focused){
                g.setColour(juce::Colour(0xff163a57));
                for(int x=left;x<textBounds.getRight();x+=2){g.fillRect(x,0,1,1);g.fillRect(x,height-2,1,1);}
                for(int y=2;y<height-2;y+=2){g.fillRect(left,y,1,1);g.fillRect(textBounds.getRight()-1,y,1,1);}
            }
        }
        g.setFont(font);
        g.setColour(unavailable ? juce::Colours::grey : focused ? juce::Colours::white : juce::Colours::black);
        g.drawText(label_,textBounds.reduced(2,0),juce::Justification::centredLeft,true);
    }
    void paintOpenCloseButton(juce::Graphics& output,const juce::Rectangle<float>& area,juce::Colour background,bool) override {
        const auto box=area.toNearestInt().withSizeKeepingCentre(9,9);
        desktop::paintClassicControl(output, box, "Project Tree disclosure", [&](juce::Graphics& g) {
            g.setColour(background);g.fillRect(box);
            g.setColour(juce::Colour(0xff707070));g.drawRect(box);
            desktop::drawControlIcon(g, isOpen() ? "collapse-tree" : "expand-tree", box.getX() + 2, box.getY() + 2);
        });
    }
    void paintHorizontalConnectingLine(juce::Graphics& g,const juce::Line<float>& line) override { paintBranch(g,line); }
    void paintVerticalConnectingLine(juce::Graphics& g,const juce::Line<float>& line) override { paintBranch(g,line); }
    bool openEditor(bool fromKeyboard=false) {
        const auto open=fromKeyboard&&openWithReturn?openWithReturn:open_;
        if(!open)return false;
        open();
        return true;
    }
    void itemDoubleClicked(const juce::MouseEvent& e) override {
        if(!openEditor())juce::TreeViewItem::itemDoubleClicked(e);
    }
    void itemClicked(const juce::MouseEvent& e) override {
        if(isSelected()&&select_)select_();
        else setSelected(true,true);
        if(e.mods.isPopupMenu()&&getOwnerView()){
            auto* content=getOwnerView()->getViewport()->getViewedComponent();
            if(e.eventComponent!=content){
                showContextMenuForRow();
                return;
            }
            // TreeView supplies a row-relative position with the viewport content as the event component.
            const auto position=content->localPointToGlobal(getItemPosition(false).getPosition()+e.getPosition());
            showContextMenu({position.x,position.y-1,1,1});
        }
    }
    bool showContextMenuForRow(){
        auto* view=getOwnerView();
        if(!view)return false;
        auto row=renameBounds().getIntersection(view->getViewport()->getBounds());
        return !row.isEmpty()&&showContextMenu(view->localAreaToGlobal(row.removeFromLeft(1)));
    }
    bool showContextMenu(juce::Rectangle<int> anchor){
        if(!showProperties&&!populateMenu)return false;
        juce::PopupMenu menu;
        if(populateMenu)populateMenu(menu);
        if(showProperties)menu.addItem(TRANS("Properties"),showProperties);
        if(menu.getNumItems()==0||getOwnerView()==nullptr)return false;
        static ProducerMenuLook look{0,ProducerMenuLook::Scope::popupAndSubmenus,12.0f,
            ProducerMenuLook::SubmenuArrow::triangle,1,ProducerMenuLook::Density::compact};
        menu.setLookAndFeel(&look);
        // A desktop popup can extend past the docked or floating tree and is fitted to the display.
        auto options=juce::PopupMenu::Options{}.withTargetComponent(getOwnerView())
            .withTargetScreenArea(anchor).withMinimumWidth(producerPopupWidth);
        menu.showMenuAsync(options);
        return true;
    }
    void addOpenItem(juce::PopupMenu& menu) const {
        if(open_)menu.addItem(TRANS("Open"),open_);
    }
    void useOpenMenu() {
        if(open_)populateMenu=[open=open_](auto& menu){menu.addItem(TRANS("Open"),open);};
    }
    void itemSelectionChanged(bool selected) override {if(selected&&select_)select_();}
    std::shared_ptr<ProducerDocument> motifOwner;
    std::optional<std::size_t> motifIndex;
    std::function<void()> openWithReturn;
    std::function<void()> showProperties;
    std::function<void()> rename;
    juce::Rectangle<int> renameBounds() const {
        return getItemPosition(true).withHeight(getItemHeight()).withTrimmedLeft(textX());
    }
    std::function<void()> deleteReference;
    juce::String tooltip;
    std::function<void(juce::PopupMenu&)> populateMenu;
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
    static void paintBranch(juce::Graphics& output,const juce::Line<float>& line) {
        const juce::Rectangle<float> span(line.getStart(), line.getEnd());
        desktop::paintClassicControl(output, span.expanded(1.0f).getSmallestIntegerContainer(),
                                      "Project Tree branches", [&](juce::Graphics& g) {
            constexpr float dash[]{1.0f,1.0f};
            g.setColour(juce::Colour(0xff808080));
            g.drawDashedLine(line,dash,2);
        });
    }
public:
    static void paintGlyph(juce::Graphics& g,Glyph glyph,int y,bool open=false,bool muted=false) {
        const auto* name = glyphName(glyph);
        if (name == nullptr)
            return;
        desktop::drawIcon(g, desktop::IconGroup::tree, name, 0, y,
                          muted ? desktop::IconState::disabled : desktop::IconState::normal,
                          open && glyph == Glyph::objectFolder);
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
    ProjectItem* findDropTarget(const juce::DragAndDropTarget::SourceDetails& details,Accept accepts) {
        if(accepts(*this))return this;
        // JUCE sends a drop on an open, populated folder's row to its parent.
        auto* hovered=getOwnerView()?dynamic_cast<ProjectItem*>(getOwnerView()->getItemAt(details.localPosition.y)):nullptr;
        if(hovered&&hovered->getParentItem()==this&&accepts(*hovered))return hovered;
        return nullptr;
    }
    ProjectItem* documentDropTarget(const juce::DragAndDropTarget::SourceDetails& details) {
        const auto* payload=dynamic_cast<ProjectTreeDrag*>(details.description.getObject());
        const auto source=payload?payload->document.lock():nullptr;
        if(!source)return nullptr;
        return findDropTarget(details,[&](const auto& row){
            return row.acceptDocument&&row.dropDocument&&row.acceptDocument(*source);
        });
    }
    ProjectItem* memberDropTarget(const juce::DragAndDropTarget::SourceDetails& details,const ContainerMemberDrag& member) {
        return findDropTarget(details,[&](const auto& row){
            return row.acceptContainerMember&&row.dropContainerMember&&row.acceptContainerMember(member);
        });
    }
    juce::String label_,key_; std::function<void()> open_,select_;
    Glyph glyph_=Glyph::none;
};

bool ProjectTree::keyPressed(const juce::KeyPress& key) {
    if(key==juce::KeyPress::F2Key)
        if(const auto* item=dynamic_cast<ProjectItem*>(getSelectedItem(0));item&&item->rename&&
           getItemOnRow(item->getRowNumberInTree())==item){
            const auto rename=item->rename;
            rename();
            return true;
        }
    if(key.getModifiers()==juce::ModifierKeys::shiftModifier&&
       (key.isKeyCode(juce::KeyPress::upKey)||key.isKeyCode(juce::KeyPress::downKey)))
        return juce::TreeView::keyPressed(juce::KeyPress(key.getKeyCode()));
    if(key==juce::KeyPress::deleteKey||key==juce::KeyPress::backspaceKey)
        if(auto* item=dynamic_cast<ProjectItem*>(getSelectedItem(0));item&&item->deleteReference&&
           getItemOnRow(item->getRowNumberInTree())==item){
            const auto remove=item->deleteReference;
            remove();
            return true;
        }
    if(key==juce::KeyPress::returnKey)
        if(auto* item=dynamic_cast<ProjectItem*>(getSelectedItem(0))){
            if(getItemOnRow(item->getRowNumberInTree())!=item)return true;
            if(item->openEditor(/*fromKeyboard=*/true))return true;
        }
    if(key==juce::KeyPress(juce::KeyPress::F10Key,juce::ModifierKeys::shiftModifier,0))
        if(auto* item=dynamic_cast<ProjectItem*>(getSelectedItem(0));item&&item->showContextMenuForRow())return true;
    return juce::TreeView::keyPressed(key);
}

void ProjectTree::beginRename(juce::Rectangle<int> row,juce::String name,
                              std::function<void(const juce::String&)> commit) {
    cancelRename();
    row.setWidth(getWidth()-row.getX()-3);
    row=row.getIntersection(getLocalBounds());
    if(row.isEmpty())return;
    renameFileOrDocument_=std::move(commit);
    renameField_=std::make_unique<juce::TextEditor>("Rename");
    auto& field=*renameField_;
    useReskiaTextEditor(field);
    field.setTitle("Rename");
    field.setFont(juce::FontOptions(12.0f));
    field.setIndents(2,0);
    field.setBorder({});
    field.setSelectAllWhenFocused(true);
    field.setText(name,false);
    field.setBounds(row);
    field.onReturnKey=[this]{finishRename(true);};
    field.onEscapeKey=[this]{finishRename(false);};
    field.onFocusLost=[this]{finishRename(false);};
    addAndMakeVisible(field);
    field.toFront(true);
    field.grabKeyboardFocus();
    field.selectAll();
}

void ProjectTree::finishRename(bool accepted) {
    const auto safe=juce::Component::SafePointer<ProjectTree>(this);
    const auto field=juce::Component::SafePointer<juce::TextEditor>(renameField_.get());
    juce::MessageManager::callAsync([safe,field,accepted]{
        if(!safe||!field||field.getComponent()!=safe->renameField_.get())return;
        const auto focused=field->hasKeyboardFocus(false);
        const auto value=field->getText().trim();
        auto commit=std::move(safe->renameFileOrDocument_);
        safe->cancelRename();
        if(focused&&safe->isShowing())safe->grabKeyboardFocus();
        if(accepted&&commit)commit(value);
    });
}

void ProjectTree::cancelRename() {
    if(renameField_)renameField_->onFocusLost={};
    renameField_.reset();
    renameFileOrDocument_={};
}

juce::Rectangle<int> ProjectTree::dropArea() const {
    const auto& viewport=*getViewport();
    return getLocalArea(&viewport,juce::Rectangle<int>(0,0,viewport.getViewWidth(),viewport.getViewHeight()));
}
void ProjectTree::itemDragMove(const SourceDetails& details) {
    TreeView::itemDragMove(details);
    const auto previous=dropHighlight;
    dropHighlight={};
    copyDrop=juce::ModifierKeys::getCurrentModifiersRealtime().isAltDown();
    const auto area=dropArea();
    if(const auto* row=area.contains(details.localPosition)?dynamic_cast<ProjectItem*>(getItemAt(details.localPosition.y)):nullptr;
       row&&row->projectFolder&&canTransfer&&canTransfer(details.description,*row->projectFolder,copyDrop)){
        dropHighlight=row->getItemPosition(true).withRight(area.getRight()).getIntersection(area).reduced(1,0);
    }
    if(!previous.isEmpty()||!dropHighlight.isEmpty())repaint(previous.getUnion(dropHighlight));
}
void ProjectTree::itemDragExit(const SourceDetails& details) {
    TreeView::itemDragExit(details);
    repaint(std::exchange(dropHighlight,{}));
}
void ProjectTree::itemDropped(const SourceDetails& details) {
    itemDragExit(details);
    const auto copy=juce::ModifierKeys::getCurrentModifiersRealtime().isAltDown();
    if(const auto* row=dropArea().contains(details.localPosition)?
        dynamic_cast<ProjectItem*>(getItemAt(details.localPosition.y)):nullptr;
       row&&row->projectFolder&&canTransfer&&transfer&&canTransfer(details.description,*row->projectFolder,copy)){
        transfer(details.description,*row->projectFolder,copy);
        return;
    }
    TreeView::itemDropped(details);
}
void ProjectTree::paintOverChildren(juce::Graphics& output) {
    if(!dropHighlight.isEmpty()){
        desktop::paintClassicControl(output, dropHighlight, "Project Tree file drop highlight", [&](juce::Graphics& g) {
            g.setColour(juce::Colour(0xff2367b5));
            g.drawRect(dropHighlight);
            if(copyDrop){
                auto badge=dropHighlight.reduced(2,1).removeFromRight(14);
                g.fillRect(badge);
                g.setColour(juce::Colours::white);
                g.setFont(juce::FontOptions(12.0f));
                g.drawText("+",badge,juce::Justification::centred);
            }
        });
    }
    auto& viewport=*getViewport();
    const auto& vertical=viewport.getVerticalScrollBar();
    const auto& horizontal=viewport.getHorizontalScrollBar();
    if(!vertical.isVisible()||!horizontal.isVisible())return;
    const juce::Rectangle<int> viewportCorner{vertical.getX(),horizontal.getY(),vertical.getWidth(),horizontal.getHeight()};
    const auto corner=getLocalArea(&viewport,viewportCorner);
    desktop::paintClassicControl(output, corner, "Project Tree scrollbar corner", [&](juce::Graphics& g) {
        g.setColour(findColour(juce::ResizableWindow::backgroundColourId));
        g.fillRect(corner);
    });
}

juce::String documentFileName(const ProducerDocument& document) {
    return juce::String(documentDesignFileName(document));
}
juce::String segmentChoiceName(const ProducerDocument& document) {
    return documentFileName(document)+": "+juce::String(document.name());
}

enum class CloseChoice {cancel,save,discard};
enum class DocumentCloseChoice {cancel,save,saveAll,discard,discardAll};
enum class ProjectAction {save,replace,close,quit};

void drawWarningTriangle(juce::Graphics& g,int x,int y) {
    desktop::drawControlIcon(g, "warning", x - 1, y - 1);
}

class DocumentSaveConfirmation final : public juce::DialogWindow {
    static constexpr int width = 466;
    static constexpr int frame = 3;
    static constexpr int captionHeight = 18;
    static constexpr int messageWidth = width - 2 * frame - 70;
    inline static const juce::Colour face{0xffcecac1};
    inline static const juce::Colour shadow{0xff757575};
    inline static const juce::Colour darkEdge{0xff383838};

    static juce::Font systemFont(int style = juce::Font::plain) {
        return juce::Font{juce::FontOptions("Tahoma", 12.0f, style).withPointHeight(11.0f)};
    }

    static void paintFace(juce::Graphics& g, juce::Rectangle<int> bounds, bool down) {
        const auto light = juce::Colours::white;
        drawProducerBevelEdges(g, bounds, down ? darkEdge : light, down ? light : darkEdge);
        drawProducerBevelEdges(g, bounds.reduced(1), down ? shadow : face, down ? face : shadow);
    }

    struct Button final : juce::TextButton {
        Button(const char* text, DocumentCloseChoice action, int mnemonicIndex = -1)
            : TextButton(text), choice(action), mnemonic(mnemonicIndex) {}

        DocumentCloseChoice choice;
        int mnemonic;
        std::function<bool()> isDefault;

        void paintButton(juce::Graphics& output, bool, bool down) override {
            desktop::paintClassicControl(output, getLocalBounds(), "Save confirmation buttons",
                [this, down](juce::Graphics& g) { paintContents(g, down); });
        }

        void paintContents(juce::Graphics& g, bool down) {
            auto bounds = getLocalBounds();
            g.fillAll(face);
            if (isDefault && isDefault()) {
                g.setColour(juce::Colours::black);
                g.drawRect(bounds);
                bounds.reduce(1, 1);
            }
            paintFace(g, bounds, down);
            g.setColour(juce::Colours::black);
            const auto textArea = getLocalBounds().translated(down ? 1 : 0, down ? 1 : 0);
            if (!getWantsKeyboardFocus()) {
                desktop::drawControlIcon(g, "palette-close", textArea.getCentreX() - 3, textArea.getCentreY() - 3);
                return;
            }
            const auto label = getButtonText();
            const auto font = systemFont();
            g.setFont(font);
            g.drawText(label, textArea, juce::Justification::centred);
            if (mnemonic >= 0) {
                const auto advance = [&](int end) {
                    return juce::GlyphArrangement::getStringWidthInt(font, label.substring(0, end));
                };
                const auto start = textArea.getCentreX() - advance(label.length()) / 2;
                g.fillRect(start + advance(mnemonic), textArea.getBottom() - 5,
                           advance(mnemonic + 1) - advance(mnemonic), 1);
            }
            if (hasKeyboardFocus(false))
                drawProducerFocusDots(g, getLocalBounds().reduced(4, 3));
        }

        bool keyPressed(const juce::KeyPress& key) override {
            if (key == juce::KeyPress::spaceKey) {
                triggerClick();
                return true;
            }
            return TextButton::keyPressed(key);
        }

        void focusGained(FocusChangeType cause) override {
            TextButton::focusGained(cause);
            if (auto* parent = getParentComponent())
                parent->repaint();
        }
        void focusLost(FocusChangeType cause) override {
            TextButton::focusLost(cause);
            if (auto* parent = getParentComponent())
                parent->repaint();
        }
    };

    struct Message final : juce::Label {
        juce::TextLayout layout;
        void paint(juce::Graphics& output) override {
            const auto bounds = getLocalBounds();
            desktop::paintClassicControl(output, bounds, "Save confirmation message", [&](juce::Graphics& g) {
                layout.draw(g, bounds.toFloat());
            });
        }
    };

    struct Content final : juce::Component {
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, {11, 15, 30, 28}, "Save confirmation warning icon",
                [](juce::Graphics& g) { drawWarningTriangle(g, 12, 16); });
        }
    } content;

    Message message;
    Button close{"Close", DocumentCloseChoice::cancel};
    std::array<Button, 5> buttons{{
        {"Yes", DocumentCloseChoice::save, 0},
        {"Yes All", DocumentCloseChoice::saveAll, 4},
        {"No", DocumentCloseChoice::discard, 0},
        {"No All", DocumentCloseChoice::discardAll, 1},
        {"Cancel", DocumentCloseChoice::cancel}
    }};

public:
    DocumentSaveConfirmation(juce::Component& owner, const juce::String& text, bool batch)
        : DialogWindow("DirectMusic Producer", face, false, false) {
        setAssociatedComponent(&owner);
        setTitleBarHeight(captionHeight);
        setTitleBarButtonsRequired(0, false);
        setDropShadowEnabled(false);
        close.setWantsKeyboardFocus(false);
        close.onClick = [this] { closeButtonPressed(); };
        juce::Component::addAndMakeVisible(close);

        message.setText(text, juce::dontSendNotification);
        juce::AttributedString body;
        body.append(text, systemFont(), juce::Colours::black);
        body.setJustification(juce::Justification::topLeft);
        message.layout.createLayout(body, messageWidth);
        const int textHeight = static_cast<int>(std::ceil(message.layout.getHeight()));
        message.setBounds(56, 12, messageWidth, textHeight);
        content.addAndMakeVisible(message);
        const int buttonY = std::max(61, message.getBottom() + 14);
        int x = batch ? 11 : (width - 2 * frame - (2 * 91 + 77)) / 2;
        for (auto& button : buttons) {
            if (!batch && (button.choice == DocumentCloseChoice::saveAll
                           || button.choice == DocumentCloseChoice::discardAll))
                continue;
            button.setBounds(x, buttonY, 77, 21);
            button.isDefault = [this, selected = &button] { return selected == defaultButton(); };
            button.onClick = [this, choice = button.choice] { exitModalState(static_cast<int>(choice)); };
            content.addAndMakeVisible(button);
            x += 91;
        }

        setContentNonOwned(&content, false);
        const int height = captionHeight + 2 * frame + buttonY + 30;
        setResizeLimits(width, height, width, height);
        centreAroundComponent(&owner, width, height);
        desktop::addAppOwnedWindowToDesktop(*this, "Save confirmation");
    }

    ~DocumentSaveConfirmation() override { clearContentComponent(); }

    void focusYes() { buttons.front().grabKeyboardFocus(); }

private:
    juce::BorderSize<int> getBorderThickness() const override { return juce::BorderSize<int>(frame); }

    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "Save confirmation frame",
            [this](juce::Graphics& g) { paintFrame(g); });
    }

    void paintFrame(juce::Graphics& g) {
        g.fillAll(face);
        drawProducerBevelEdges(g, getLocalBounds(), face, darkEdge);
        drawProducerBevelEdges(g, getLocalBounds().reduced(1), juce::Colours::white, shadow);
        const auto caption = getTitleBarArea();
        g.setGradientFill(juce::ColourGradient(
            juce::Colour(0xff0d215c), static_cast<float>(caption.getX()), 0,
            juce::Colour(0xff9dc3eb), static_cast<float>(caption.getRight() - 16), 0, false));
        g.fillRect(caption);
        g.setColour(juce::Colours::white);
        g.setFont(systemFont(juce::Font::bold));
        g.drawText(getName(), caption.withTrimmedLeft(2).withRight(close.getX() - 2), juce::Justification::centredLeft);
    }

    void resized() override {
        DialogWindow::resized();
        const auto caption = getTitleBarArea();
        close.setBounds(caption.getRight() - 18, caption.getY() + 2, 16, 14);
    }

    Button* defaultButton() {
        const auto focused = std::ranges::find_if(buttons, [](const auto& button) {
            return button.hasKeyboardFocus(false);
        });
        return focused != buttons.end() ? &*focused : &buttons.front();
    }

    void closeButtonPressed() override { exitModalState(static_cast<int>(DocumentCloseChoice::cancel)); }

    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::returnKey) {
            defaultButton()->triggerClick();
            return true;
        }
        if (key == juce::KeyPress::escapeKey || key == juce::KeyPress('w', juce::ModifierKeys::commandModifier, 0)) {
            closeButtonPressed();
            return true;
        }
        if (!key.getModifiers().isCommandDown() && !key.getModifiers().isCtrlDown()) {
            const int letter = juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
            for (auto& button : buttons) {
                if (button.isVisible() && button.mnemonic >= 0
                    && juce::CharacterFunctions::toLowerCase(button.getButtonText()[button.mnemonic]) == letter) {
                    button.triggerClick();
                    return true;
                }
            }
        }
        return DialogWindow::keyPressed(key);
    }
};

class FileOutputWarning final : public juce::DialogWindow {
    struct Message final : juce::Label {
        void paint(juce::Graphics& output) override {
            const auto bounds = getLocalBounds();
            desktop::paintClassicControl(output, bounds, "FileOutput warning message", [&](juce::Graphics& g) {
                layout.draw(g, bounds.toFloat());
            });
        }
        juce::TextLayout layout;
    };
    struct Content final : juce::Component {
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, getLocalBounds(), "FileOutput warning background", [&](juce::Graphics& g) {
                g.fillAll(juce::Colour(0xfffafafa));
                g.setColour(juce::Colour(0xffefefef));
                g.fillRect(getLocalBounds().removeFromBottom(42));
                drawWarningTriangle(g,23,26);
            });
        }
    };
public:
    FileOutputWarning(juce::Component& owner,const juce::String& path,const juce::String& detail)
        : DialogWindow("DirectMusic Producer",juce::Colour(0xfffafafa),true,false) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        const auto text="Not all FileOutput DMOs were started successfully. The following files may be in use by another application or marked as read-only:\n"
            +path+"\n"+detail;
        message.setText(text,juce::dontSendNotification);
        juce::AttributedString body{text};
        body.setFont(juce::Font(juce::FontOptions(11.0f)));
        body.setColour(juce::Colours::black);
        body.setWordWrap(juce::AttributedString::byChar);
        body.setLineSpacing(0.0f);
        constexpr int width=411,left=62,top=24;
        const int textWidth=width-left-18;
        message.layout.createLayout(body,static_cast<float>(textWidth-12));
        const int textHeight=static_cast<int>(std::ceil(message.layout.getHeight()))+2;
        message.setSize(textWidth-12,textHeight);
        viewport.setViewedComponent(&message,false);
        viewport.setScrollBarsShown(true,false);
        const int visibleHeight=std::min(textHeight,270);
        viewport.setBounds(left,top,textWidth,visibleHeight);
        const int footer=top+visibleHeight+19;
        ok.setBounds(width-91,footer+8,75,23);
        ok.isDefault=[] {return true;};
        ok.onClick=[this]{closeButtonPressed();};
        content.addAndMakeVisible(viewport);
        content.addAndMakeVisible(ok);
        content.setSize(width,footer+42);
        setContentNonOwned(&content,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "File output warning");
    }
    ~FileOutputWarning() override {clearContentComponent();}
    void focusOK() {ok.grabKeyboardFocus();}

private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::returnKey||key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        return DialogWindow::keyPressed(key);
    }
    Content content;
    Message message;
    juce::Viewport viewport;
    ProducerDialogButton ok{"OK"};
};

class ProducerWarningDialog final : public juce::DialogWindow {
public:
    struct Layout {
        int width, height;
        juce::Rectangle<int> messageBounds;
        juce::Point<int> warningOrigin;
        juce::Colour background = juce::Colour(0xfffafafa);
    };

    ProducerWarningDialog(juce::Component& owner,const juce::String& title,const juce::String& text,Layout layout)
        : DialogWindow(title,layout.background,true,false),content(layout.warningOrigin,layout.background) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        message.setText(text,juce::dontSendNotification);
        message.setFont(juce::FontOptions(11.0f));
        message.setColour(juce::Label::textColourId,juce::Colours::black);
        message.setJustificationType(juce::Justification::centredLeft);
        message.setBorderSize({});
        message.setMinimumHorizontalScale(1.0f);
        message.setBounds(layout.messageBounds);
        content.addAndMakeVisible(message);
        ok.setBounds(layout.width-91,layout.height-33,75,23);
        ok.isDefault=[] {return true;};
        ok.onClick=[this]{closeButtonPressed();};
        content.addAndMakeVisible(ok);
        content.setSize(layout.width,layout.height);
        setContentNonOwned(&content,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Producer warning");
    }
    ~ProducerWarningDialog() override {clearContentComponent();}
    void focusOK() {ok.grabKeyboardFocus();}

private:
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::returnKey||key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        return DialogWindow::keyPressed(key);
    }
    struct Content final : juce::Component {
        Content(juce::Point<int> origin,juce::Colour background):origin(origin),background(background){}
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, getLocalBounds(), "Application warning background", [&](juce::Graphics& g) {
                g.fillAll(background);
                g.setColour(juce::Colour(0xffefefef));
                g.fillRect(getLocalBounds().removeFromBottom(42));
                drawWarningTriangle(g,origin.x,origin.y);
            });
        }
        const juce::Point<int> origin;
        const juce::Colour background;
    } content;
    struct Message final : juce::Label {
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, getLocalBounds(), "Application warning message",
                [this](juce::Graphics& g) { juce::Label::paint(g); });
        }
    } message;
    ProducerDialogButton ok{"OK"};
};

class DlsInstrumentDialog final : public juce::DialogWindow,private juce::ListBoxModel {
public:
    DlsInstrumentDialog(juce::Component& owner,const juce::StringArray& collections,std::uint32_t patch)
        : DialogWindow("Choose DLS Instrument",juce::Colour(0xffefefef),true,false),originalPatch_(patch) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        form_.setSize(363,253);
        collectionsFrame_.setBounds(45,8,265,45);
        collections_.setBounds(59,24,236,19);
        collections_.setTitle("DLS Collections");
        collections_.addItemList(collections,1);
        collections_.setEnabled(!collections.isEmpty());
        instrumentsFrame_.setBounds(13,56,335,138);
        instruments_.setBounds(24,73,315,113);
        instruments_.setRowHeight(16);
        instruments_.setTitle("Instruments");
        instruments_.setColour(juce::ListBox::backgroundColourId,juce::Colours::white);
        instruments_.setOutlineThickness(1);
        instruments_.setColour(juce::ListBox::outlineColourId,juce::Colour(0xffa6a6a6));
        instruments_.setModel(this);
        for(auto* component:std::initializer_list<juce::Component*>{&collectionsFrame_,&collections_,
                &instrumentsFrame_,&instruments_,&ok_,&cancel_})
            form_.addAndMakeVisible(component);
        for(std::size_t i=0;i<readouts_.size();++i){
            auto& field=readouts_[i];
            const int x=13+static_cast<int>(i)*61;
            field.caption.setText(field.title,juce::dontSendNotification);
            field.caption.setBounds(x,202,52,17);
            field.value.setBounds(x,222,52,18);
            field.value.setColour(juce::Label::backgroundColourId,juce::Colours::white);
            field.value.setColour(juce::Label::outlineColourId,juce::Colour(0xffa6a6a6));
            for(auto* label:std::array<juce::Label*,2>{&field.caption,&field.value}){
                label->setFont(juce::FontOptions(11));
                label->setBorderSize({0,3,0,2});
                form_.addAndMakeVisible(*label);
            }
            field.caption.setAccessible(false);
            field.value.setTitle(field.title);
        }
        ok_.setBounds(202,219,70,22);
        cancel_.setBounds(279,219,70,22);
        ok_.isDefault=[this]{return ok_.isEnabled();};
        ok_.onClick=[this]{accept();};
        cancel_.onClick=[this]{closeButtonPressed();};
        collections_.onChange=[this]{if(collectionChanged)collectionChanged(collectionIndex());};
        if(!collections.isEmpty())collections_.setSelectedId(1,juce::dontSendNotification);
        updateSelection();
        setContentNonOwned(&form_,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "DLS instrument chooser");
    }
    ~DlsInstrumentDialog() override {clearContentComponent();instruments_.setModel(nullptr);}

    std::function<void(int)> collectionChanged;
    int collectionIndex() const {return collections_.getSelectedItemIndex();}
    std::optional<std::size_t> selectedInstrument() const {
        const auto row=instruments_.getSelectedRow();
        if(row<0||static_cast<std::size_t>(row)>=choices_.size())return {};
        return choices_[static_cast<std::size_t>(row)].index;
    }
    void setInstruments(std::vector<dm::DlsInstrument> choices) {
        instruments_.deselectAllRows();
        choices_=std::move(choices);
        instruments_.updateContent();
        instruments_.setWantsKeyboardFocus(!choices_.empty());
        if(!choices_.empty())instruments_.selectRow(0);
        updateSelection();
    }
    void focusInitial() {
        if(collections_.isEnabled())collections_.grabKeyboardFocus();
        else cancel_.grabKeyboardFocus();
    }

private:
    class ReadoutValue final : public juce::Label {
    private:
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, getLocalBounds(), "DLS instrument readouts",
                [this](juce::Graphics& g) { juce::Label::paint(g); });
        }
        void textWasChanged() override {
            if(auto* handler=getAccessibilityHandler())
                handler->notifyAccessibilityEvent(juce::AccessibilityEvent::valueChanged);
        }
        std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override {
            class Handler final : public juce::AccessibilityHandler {
            public:
                explicit Handler(juce::Label& field)
                    : AccessibilityHandler(field,juce::AccessibilityRole::label),field_(field) {}
                juce::String getTitle() const override {return field_.getTitle()+" "+field_.getText();}
            private:
                juce::Label& field_;
            };
            return std::make_unique<Handler>(*this);
        }
    };
    struct Readout {const char* title;juce::Label caption;ReadoutValue value;};
    juce::Component form_;
    ProducerGroupFrame collectionsFrame_{"DLS Collections"},instrumentsFrame_{"Instruments"};
    ProducerClassicComboBox collections_;
    ProducerChoiceList instruments_{"Instruments",nullptr};
    ProducerDialogButton ok_{"OK"},cancel_{"Cancel"};
    std::array<Readout,3> readouts_{{{"Bank Hi",{},{}},{"Bank Lo",{},{}},{"Patch",{},{}}}};
    std::vector<dm::DlsInstrument> choices_;
    const std::uint32_t originalPatch_;

    void closeButtonPressed() override {exitModalState(0);}
    void accept() {if(collectionIndex()>=0&&selectedInstrument())exitModalState(1);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){accept();return true;}
        return DialogWindow::keyPressed(key);
    }
    int getNumRows() override {return static_cast<int>(choices_.size());}
    juce::String getNameForRow(int row) override {
        if(!juce::isPositiveAndBelow(row,getNumRows()))return {};
        const auto& item=choices_[static_cast<std::size_t>(row)];
        return item.name.empty()?"Instrument "+juce::String(item.program+1):juce::String(item.name);
    }
    void paintListBoxItem(int row, juce::Graphics& output, int width, int height, bool selected) override {
        desktop::paintClassicControl(output, {0, 0, width, height}, "DLS instrument choice rows", [&](juce::Graphics& g) {
            if(selected)g.fillAll(juce::Colour(0xff0067b8));
            g.setColour(selected?juce::Colours::white:juce::Colours::black);
            g.setFont(juce::FontOptions(11));
            g.drawFittedText(getNameForRow(row),3,0,width-6,height,juce::Justification::centredLeft,1);
        });
    }
    void selectedRowsChanged(int) override {updateSelection();}
    void returnKeyPressed(int) override {accept();}
    void updateSelection() {
        auto value=originalPatch_;
        if(selectedInstrument()){
            const auto& choice=choices_[static_cast<std::size_t>(instruments_.getSelectedRow())];
            value=((choice.bank&0x7f7f)<<8)|choice.program;
        }
        for(std::size_t i=0;i<readouts_.size();++i)
            readouts_[i].value.setText(juce::String((value>>((2-i)*8))&127u),juce::dontSendNotification);
        ok_.setEnabled(collectionIndex()>=0&&selectedInstrument().has_value());
    }
};

class PropertiesWindow final : public juce::DocumentWindow {
public:
    enum class Layout { normal,pchannel,dlsRegion,dlsWave,standaloneWave,motif,patternTrack,patternCurve,patternSwitch,patternNote,chord,chordConnection,chordMap,styleTrack,styleReference,signpostGroup,segmentLoop,groove,marker,lyric,parameterTrack,parameterCurve,embeddedAudioPath,segmentTrigger,scriptRoutine,scriptTrack };
    PropertiesWindow(juce::Component& owner,ProducerProperties& sheet)
        : DocumentWindow(TRANS("Properties"),ProducerPropertyTabLook::windowColour(),closeButton,false) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        empty_.setJustificationType(juce::Justification::centred);
        empty_.setFont(juce::FontOptions(12.0f));
        empty_.setColour(juce::Label::backgroundColourId,juce::Colour(0xfff0f0f0));
        empty_.setBorderSize({24,58,0,0});
        empty_.setText(TRANS("No properties available"),juce::dontSendNotification);
        setContentNonOwned(&sheet,false);
        setResizable(true,false);
        setResizeLimits(320,200,780,900);
        const auto area=owner.getScreenBounds();
        setBounds(area.getRight()-438,area.getY()+130,410,382);
#if JUCE_MAC
        if(desktop::appKitWindowsRequested()){
            const auto peerOptions=juce::DesktopWindowOptions().withStyleFlags(getDesktopWindowStyleFlags())
                                                             .withAssociatedComponent(&owner);
            appKit.emplace(*this,peerOptions,getBounds(),juce::Point<int>{320,200},juce::Point<int>{780,900},
                           [this]{closeButtonPressed();},&owner,[this]{notifyGeometryChanged();},true);
            juce::Logger::writeToLog("Properties window: AppKit");
            return;
        }
#endif
        addToDesktop();
    }
    ~PropertiesWindow() override {
        geometryChanged={};
#if JUCE_MAC
        appKit.reset();
#endif
        clearContentComponent();
        setLookAndFeel(nullptr);
    }
    void closeButtonPressed() override {if(closeRequested)closeRequested();}
    void display(juce::Component& sheet,bool noProperties) {
        auto& content=noProperties?static_cast<juce::Component&>(empty_):sheet;
        if(getContentComponent()!=&content)setContentNonOwned(&content,false);
    }
    void setShown(bool shown) {
#if JUCE_MAC
        if(appKit){appKit->setShown(shown);return;}
#endif
        setVisible(shown);
    }
    void activate() {
#if JUCE_MAC
        if(appKit){appKit->activate();return;}
#endif
        toFront(true);
    }
    juce::Rectangle<int> screenContentBounds() const {
#if JUCE_MAC
        if(appKit)return appKit->contentBounds();
#endif
        return getBounds();
    }
    juce::String geometryState() {
#if JUCE_MAC
        if(appKit)return appKit->windowState();
#endif
        return getWindowStateAsString();
    }
    void placeFor(juce::Rectangle<int> ownerArea,Layout kind,const juce::String& geometry,bool keepPosition=false) {
        const juce::ScopedValueSetter guard(placing,true);
        const auto previousPosition=screenContentBounds().getPosition();
        const auto compact=kind!=Layout::normal;
        const auto height=kind==Layout::scriptRoutine?220:kind==Layout::scriptTrack?184:
            kind==Layout::parameterCurve?208:
            kind==Layout::standaloneWave?234:kind==Layout::pchannel?187:
            kind==Layout::motif||kind==Layout::patternTrack||kind==Layout::patternCurve||
                kind==Layout::patternSwitch||kind==Layout::chord||kind==Layout::chordConnection||kind==Layout::chordMap||
                kind==Layout::styleTrack||kind==Layout::styleReference||kind==Layout::signpostGroup||kind==Layout::segmentLoop||
                kind==Layout::groove||kind==Layout::marker||kind==Layout::lyric||
                kind==Layout::parameterTrack||kind==Layout::embeddedAudioPath||
                kind==Layout::segmentTrigger?172:200;
        const auto minimumWidth=compact?391:320;
#if JUCE_MAC
        if(appKit)appKit->setContentLimits({minimumWidth,height},{780,900});
        else
#endif
            setResizeLimits(minimumWidth,height,780,900);
        if(keepPosition){
            // Read the remembered size without moving the visible window to the old position.
            const auto state=geometry.trimStart();
            const auto saved=juce::Rectangle<int>::fromString(state.startsWithIgnoreCase("fs ")?state.substring(3):state);
            const auto size=saved.isEmpty()?juce::Rectangle<int>(compact?391:410,compact?height:382):saved;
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
        else if(kind==Layout::styleReference||kind==Layout::segmentTrigger||kind==Layout::scriptRoutine||kind==Layout::scriptTrack)
            setScreenContentBounds({ownerArea.getX()+ownerArea.getWidth()*44/100,
                                  ownerArea.getY()+ownerArea.getHeight()*46/100,391,height});
        else if(kind==Layout::parameterCurve||kind==Layout::embeddedAudioPath)
            setScreenContentBounds({ownerArea.getX()+ownerArea.getWidth()*44/100,
                                  ownerArea.getY()+ownerArea.getHeight()*44/100,391,height});
        else if(kind==Layout::chord||kind==Layout::chordConnection||kind==Layout::chordMap||kind==Layout::patternCurve||kind==Layout::patternSwitch||
                kind==Layout::patternNote||kind==Layout::styleTrack||kind==Layout::signpostGroup||kind==Layout::segmentLoop)
            setScreenContentBounds({ownerArea.getX()+ownerArea.getWidth()*48/100,
                                  ownerArea.getY()+ownerArea.getHeight()*56/100,391,
                                  kind==Layout::patternNote?218:height});
        else setScreenContentBounds({ownerArea.getRight()-438,ownerArea.getY()+130,410,382});
    }
    void moved() override {
        DocumentWindow::moved();
        notifyComponentGeometryChanged();
    }
    void resized() override {
        DocumentWindow::resized();
        notifyComponentGeometryChanged();
    }
    std::function<void()> closeRequested,geometryChanged;
    Layout layout=Layout::normal;
private:
    juce::Label empty_;
    bool placing=false;
#if JUCE_MAC
    std::optional<desktop::AppKitWindow> appKit;
#endif
    void setScreenContentBounds(juce::Rectangle<int> bounds) {
#if JUCE_MAC
        if(appKit){appKit->setContentBounds(bounds);return;}
#endif
        setBoundsConstrained(bounds);
    }
    bool restoreGeometry(const juce::String& geometry) {
#if JUCE_MAC
        if(appKit)return appKit->restoreContentBounds(geometry);
#endif
        return restoreWindowStateFromString(geometry);
    }
    void notifyComponentGeometryChanged() {
#if JUCE_MAC
        if(appKit)return;
#endif
        notifyGeometryChanged();
    }
    void notifyGeometryChanged() {
        if(!placing&&geometryChanged)geometryChanged();
    }
};
class WaveItemPropertiesWindow final : public juce::DialogWindow {
public:
    explicit WaveItemPropertiesWindow(juce::Component& owner)
        : DialogWindow(TRANS("Wave Properties"),ProducerPropertyTabLook::windowColour(),true,false) {
        setUsingNativeTitleBar(true);
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        empty_.setJustificationType(juce::Justification::centred);
        empty_.setFont(juce::FontOptions(11.0f));
        empty_.setText("No properties available",juce::dontSendNotification);
        corner_.setAccessible(false);
        juce::Component::addAndMakeVisible(corner_);
    }
    ~WaveItemPropertiesWindow() override {
#if JUCE_MAC
        appKit.reset();
#endif
        clearContentComponent();
        setLookAndFeel(nullptr);
    }
    void closeButtonPressed() override {if(closeRequested)closeRequested();}
    std::function<void()> closeRequested;
    void display(juce::Component& content,const juce::String& title,juce::Rectangle<int> ownerBounds,bool focus) {
        setName(title);
        setContentNonOwned(&content,true);
#if JUCE_MAC
        if(appKit)
            appKit->setContentBounds(appKit->contentBounds().withSize(getWidth(),getHeight()));
#endif
        if(!isOnDesktop()){
            setTopLeftPosition(ownerBounds.getX()+ownerBounds.getWidth()*3/5-getWidth()/2,ownerBounds.getCentreY()-26);
#if JUCE_MAC
            if(desktop::appKitWindowsRequested()){
                auto* owner=getAssociatedComponent();
                const auto options=juce::DesktopWindowOptions().withStyleFlags(getDesktopWindowStyleFlags())
                                                              .withAssociatedComponent(owner);
                appKit.emplace(*this,options,getBounds(),juce::Point<int>{1,1},juce::Point<int>{3200,2400},
                               [this]{closeButtonPressed();},owner,std::function<void()>{},true);
                juce::Logger::writeToLog("Wave Properties window: AppKit");
            }else
#endif
                addToDesktop();
        }
        showForSelection(focus);
    }
    void showForSelection(bool focus) {
#if JUCE_MAC
        if(appKit){
            appKit->setShown(true);
            if(focus)appKit->activate();
            return;
        }
#endif
        setVisible(true);
        toFront(focus);
    }
    void hide() {
#if JUCE_MAC
        if(appKit){appKit->setShown(false);return;}
#endif
        setVisible(false);
    }
    void resized() override {
        DialogWindow::resized();
        corner_.setBounds(getLocalBounds().removeFromBottom(10).removeFromRight(10));
        corner_.toFront(false);
    }
    bool showsNoProperties() const {return getContentComponent()==&empty_;}
    void showNoProperties(){
        if(auto* content=getContentComponent())empty_.setSize(content->getWidth(),content->getHeight());
        setName("Properties");
        setContentNonOwned(&empty_,false);
    }
private:
    class MoveCorner final : public juce::Component {
    public:
        explicit MoveCorner(WaveItemPropertiesWindow& window) : window(window) {}
    private:
        void mouseDown(const juce::MouseEvent& event) override {
            start_=window.screenOrigin();
            pointer_=event.getScreenPosition();
        }
        void mouseDrag(const juce::MouseEvent& event) override {
            window.moveTo(start_+event.getScreenPosition()-pointer_);
        }
        WaveItemPropertiesWindow& window;
        juce::Point<int> start_,pointer_;
    };
    juce::Point<int> screenOrigin() const {
#if JUCE_MAC
        if(appKit)return appKit->contentBounds().getPosition();
#endif
        return getPosition();
    }
    void moveTo(juce::Point<int> point) {
#if JUCE_MAC
        if(appKit){appKit->setContentBounds(appKit->contentBounds().withPosition(point));return;}
#endif
        setTopLeftPosition(point);
    }
    juce::Label empty_;
    MoveCorner corner_{*this};
#if JUCE_MAC
    std::optional<desktop::AppKitWindow> appKit;
#endif
};
class AddWavePartDialog final : public juce::DialogWindow {
public:
    AddWavePartDialog(juce::Component& owner,std::set<std::uint32_t> occupied,
                      std::function<juce::String(std::uint32_t)> channelName,
                      std::function<void(std::uint32_t)> create)
        : DialogWindow("Add Wave Part(s)",juce::Colour(0xfff0f0f0),true,false),
          occupied_(std::move(occupied)),channelName_(std::move(channelName)),create_(std::move(create)) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        setLookAndFeel(&owner.getLookAndFeel());
        form_.setSize(310,91);
        for(auto* label:{&caption_,&name_,&status_}){
            label->setFont(juce::FontOptions(11));
            label->setBorderSize({0,3,0,2});
            form_.addAndMakeVisible(label);
        }
        caption_.setText("PChannel:",juce::dontSendNotification);
        caption_.setBounds(10,9,74,18);
        name_.setTitle("PChannel name");
        name_.setColour(juce::Label::backgroundColourId,juce::Colour(0xffeeeeee));
        name_.setColour(juce::Label::outlineColourId,juce::Colour(0xffa3a3a3));
        name_.setBounds(157,9,140,18);
        status_.setBounds(10,31,287,18);
        number_.setTitle("PChannel");
        number_.setFont(juce::FontOptions(11));
        number_.setIndents(3,0);
        number_.setInputRestrictions(10,"0123456789");
        number_.setSelectAllWhenFocused(true);
        number_.setBounds(86,9,52,18);
        number_.setExplicitFocusOrder(1);
        form_.addAndMakeVisible(number_);
        up_.setTitle("Increase PChannel");
        down_.setTitle("Decrease PChannel");
        up_.setBounds(122,10,15,8);
        down_.setBounds(122,18,15,8);
        for(auto* spin:{&up_,&down_}){
            spin->setWantsKeyboardFocus(false);
            spin->setMouseClickGrabsKeyboardFocus(false);
            form_.addAndMakeVisible(spin);
        }
        up_.onClick=[this]{step(1);};
        down_.onClick=[this]{step(-1);};
        createButton_.setBounds(12,54,157,22);
        close_.setBounds(182,54,105,22);
        createButton_.setExplicitFocusOrder(2);
        close_.setExplicitFocusOrder(3);
        form_.addAndMakeVisible(createButton_);
        form_.addAndMakeVisible(close_);
        createButton_.isDefault=[this]{return createButton_.isEnabled();};
        createButton_.onClick=[this]{createPart();};
        close_.onClick=[this]{closeButtonPressed();};
        number_.onTextChange=[this]{updateChannel();};
        number_.onReturnKey=[this]{createPart();};
        number_.onEscapeKey=[this]{closeButtonPressed();};
        setCandidate(occupied_.empty()?0:std::min(*occupied_.rbegin()+1,channelCount-1));
        setContentNonOwned(&form_,true);
        centreAroundComponent(&owner,getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Add Wave part");
    }
    ~AddWavePartDialog() override {clearContentComponent();setLookAndFeel(nullptr);}
    void focusChannel() {number_.grabKeyboardFocus();number_.selectAll();}
private:
    static constexpr std::uint32_t channelCount=0xfffffffcu;
    juce::Component form_;
    juce::Label caption_,name_,status_;
    ProducerInsetTextEditor number_;
    ProducerSpinButton up_{true},down_{false};
    ProducerDialogButton createButton_{"Create New Part"},close_{"Close"};
    std::set<std::uint32_t> occupied_;
    std::function<juce::String(std::uint32_t)> channelName_;
    std::function<void(std::uint32_t)> create_;

    std::optional<std::uint32_t> channel() const {
        const auto value=number_.getText().getLargeIntValue();
        return value>=1&&value<=channelCount?std::optional(static_cast<std::uint32_t>(value-1)):std::nullopt;
    }
    void updateChannel(){
        const auto value=channel();
        auto name=value?channelName_(*value):juce::String{};
        if(value&&name.isEmpty())name=juce::String(static_cast<juce::int64>(*value)+1);
        name_.setText(name,juce::dontSendNotification);
        status_.setText(!value?"Enter a PChannel number":occupied_.contains(*value)?"PChannel is used":"PChannel is unused",
            juce::dontSendNotification);
        createButton_.setEnabled(value.has_value());
        up_.setEnabled(!value||*value+1<channelCount);
        down_.setEnabled(value&&*value>0);
    }
    void setCandidate(std::uint32_t value){
        number_.setText(juce::String(static_cast<juce::int64>(value)+1),false);
        updateChannel();
    }
    void step(int direction){
        const auto value=static_cast<std::int64_t>(channel().value_or(0))+direction;
        const auto next=number_.isEmpty()?0:std::clamp<std::int64_t>(value,0,channelCount-1);
        setCandidate(static_cast<std::uint32_t>(next));
        focusChannel();
    }
    void createPart(){
        const auto value=channel();
        if(!value)return;
        try{
            create_(*value);
            occupied_.insert(*value);
            setCandidate(std::min(*value+1,channelCount-1));
            focusChannel();
        }catch(const std::exception& e){status_.setText(e.what(),juce::dontSendNotification);}
    }
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        return DialogWindow::keyPressed(key);
    }
};
class OptionsButton final : public ProducerToolbarButton {
public:
    using ProducerToolbarButton::ProducerToolbarButton;
    std::function<void()> options,activate;
    bool activateWithSpace=false;
    void setPrimaryActionAvailable(bool available) {
        if(primaryActionAvailable_==available)return;
        primaryActionAvailable_=available;
        repaint();
    }
    void clicked(const juce::ModifierKeys&) override {if(isPrimaryActionEnabled()&&activate)activate();}
    void mouseDown(const juce::MouseEvent& event) override {
        popupPress_=event.mods.isPopupMenu();
        if(popupPress_){if(isEnabled()&&options)options();return;}
        if(isPrimaryActionEnabled())TextButton::mouseDown(event);
    }
    void mouseUp(const juce::MouseEvent& event) override {if(!popupPress_)TextButton::mouseUp(event);}
private:
    bool isPrimaryActionEnabled() const override {return primaryActionAvailable_&&isEnabled();}
    bool keyPressed(const juce::KeyPress& key) override {
        if(activateWithSpace&&isEnabled()&&key==juce::KeyPress::spaceKey){
            if(isPrimaryActionEnabled())triggerClick();
            return true;
        }
        if(isEnabled()&&options&&key==juce::KeyPress(juce::KeyPress::F10Key,juce::ModifierKeys::shiftModifier,0)){
            options();
            return true;
        }
        if(!isPrimaryActionEnabled()&&key==juce::KeyPress::returnKey)return true;
        return ProducerToolbarButton::keyPressed(key);
    }
    bool popupPress_=false;
    bool primaryActionAvailable_=true;
};

class TransportOptionsToolbar final : public juce::Component {
public:
    static constexpr int contentWidth = 244;

    TransportOptionsToolbar() {
        setTitle("Transport Options");
        for (auto* control : std::array<juce::Component*, 5>{&audioPath, &metronome, &playCursor, &toggleMidi, &midiOptions})
            addAndMakeVisible(*control);
        audioPath.setTitle("Default AudioPath");
        audioPath.setTooltip("Select the default AudioPath.");
        metronome.setTooltip("Toggle Metronome. Right-click to set options.");
        playCursor.setTooltip("Toggle Play Cursor");
        toggleMidi.setTooltip("Toggle MIDI");
        for (auto* toggle : {&metronome, &playCursor, &toggleMidi}) {
            toggle->setClickingTogglesState(true);
            toggle->activateWithSpace = true;
        }
    }

    ProducerToolbarComboBox audioPath;
    using Icon = ProducerToolbarButton::Icon;
    OptionsButton metronome{"Metronome", Icon::metronome},
        playCursor{"Play Cursor", Icon::playCursor}, toggleMidi{"Toggle MIDI", Icon::midiMonitor};
    ProducerToolbarButton midiOptions{"MIDI/Performance...", Icon::midiPerformance};

    juce::String hoverStatus() {
        if (!isShowing()) return {};
        const std::array<ProducerToolbarButton*, 4> buttons{&metronome, &playCursor, &toggleMidi, &midiOptions};
        for (auto* button : buttons)
            if (button->isMouseOver()) return button->getTooltip();
        for (auto* button : buttons)
            if (button->hasKeyboardFocus(false)) return button->getTooltip();
        return {};
    }

private:
    void resized() override {
        audioPath.setBounds(0, 5, 148, ProducerToolbarComboBox::height);
        metronome.setBounds(150, 5, 22, 20);
        playCursor.setBounds(173, 5, 22, 20);
        toggleMidi.setBounds(196, 5, 22, 20);
        midiOptions.setBounds(219, 5, 22, 20);
    }


};

class BookmarkList final : public ProducerToolbarComboBox {
public:
    std::function<void()> onContextMenu;

private:
    void mouseDown(const juce::MouseEvent& event) override {
        if(event.mods.isPopupMenu()){
            if(isEnabled()&&onContextMenu){
                dismissList();
                onContextMenu();
            }
            return;
        }
        ProducerToolbarComboBox::mouseDown(event);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress(juce::KeyPress::F10Key,juce::ModifierKeys::shiftModifier,0)){
            if(onContextMenu)onContextMenu();
            return true;
        }
        if(key==juce::KeyPress::upKey||key==juce::KeyPress::downKey||key==juce::KeyPress::leftKey||
           key==juce::KeyPress::rightKey)
            return ComboBox::keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
        return ProducerToolbarComboBox::keyPressed(key);
    }
};

class ToolbarReadout final : public juce::Label {
public:
    explicit ToolbarReadout(const juce::String& title,bool centred=false) : centred_(centred) {
        setTitle(title);
        setDescription(title);
        setFont(juce::FontOptions(11.0f));
        setColour(backgroundColourId, juce::Colour(0xffeeeeee));
    }

private:
    void paint(juce::Graphics& output) override {
        const auto bounds = getLocalBounds();
        desktop::paintClassicControl(output, bounds, "Toolbar readout text and background", [&](juce::Graphics& g) {
            g.fillAll(findColour(backgroundColourId));
            const auto textArea = bounds.reduced(3,1);
            juce::Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(textArea);
            const auto font=getFont();
            g.setFont(font);
            g.setColour(findColour(textColourId));
            const auto baseline=static_cast<int>(std::lround(textArea.getCentreY()+(font.getAscent()-font.getDescent())/2));
            g.drawSingleLineText(getText(),centred_?textArea.getCentreX():textArea.getX(),baseline,
                centred_?juce::Justification::horizontallyCentred:juce::Justification::left);
        });
    }
    void paintOverChildren(juce::Graphics& output) override {
        const auto bounds = getLocalBounds();
        drawProducerInsetTextFrame(output, bounds, isEnabled());
        const auto edge = bounds.withLeft(bounds.getRight() - 1);
        desktop::paintClassicControl(output, edge, "Toolbar readout edge", [&](juce::Graphics& g) {
            g.setColour(juce::Colours::white);
            g.fillRect(edge);
        });
    }
    const bool centred_;
};

class MidiCaptureFileType final : public juce::FilePreviewComponent {
public:
    MidiCaptureFileType() {
        addAndMakeVisible(label);
        label.setFont(juce::FontOptions(13.0f));
        setSize(270, 26);
    }

    void refreshColour() {
        const auto dark = juce::Desktop::getInstance().isDarkModeActive();
        label.setColour(juce::Label::textColourId, juce::Colour(dark ? 0xffebebeb : 0xff202020));
    }

private:
    void resized() override { label.setBounds(getLocalBounds()); }
    void selectedFileChanged(const juce::File&) override {}

    juce::Label label{{}, "File type: MIDI Files (*.mid, *.midi)"};
};

void drawToolbarSeparator(juce::Graphics& g, int x, int y, int height) {
    g.setColour(juce::Colour(0xffadadad));
    g.fillRect(x, y, 1, height);
    g.setColour(juce::Colour(0xfffafafa));
    g.fillRect(x+1, y, 1, height);
}

class SynthStatusToolbar final : public juce::Component {
public:
    static constexpr int contentWidth = 714;

    SynthStatusToolbar() {
        for (auto* control : std::array<juce::Component*, 5>{&cpu, &voices, &memory, &latency, &reset})
            addAndMakeVisible(*control);
        cpu.setTooltip("Audio callback time as a percentage of its block period. Peak time is measured from the last Reset or device start.");
        voices.setTooltip("Active voices at the end of each audio callback. Peak time uses Primary elapsed time during playback, or the device clock for standalone voices.");
        memory.setTooltip("Decoded PCM and Wave stream caches in loaded playback plans. Shared storage is counted once per renderer.");
        reset.setTooltip("Reset peaks");
    }

    ToolbarReadout cpu{"CPU", true}, voices{"Voices", true}, memory{"Memory Use", true}, latency{"Latency", true};
    ProducerDialogButton reset{"Reset"};

private:
    void paint(juce::Graphics& output) override {
        const std::array<const juce::Component*, 5> controls{&cpu, &voices, &memory, &latency, &reset};
        for (std::size_t i = 1; i < controls.size(); ++i) {
            const auto left = controls[i-1]->getBounds();
            const auto right = controls[i]->getBounds();
            const auto x = (left.getRight() + right.getX() - 2) / 2;
            const juce::Rectangle<int> separator{x, right.getY() + 2, 2, right.getHeight() - 4};
            desktop::paintClassicControl(output, separator, "Synth Status field separators", [&](juce::Graphics& g) {
                drawToolbarSeparator(g, separator.getX(), separator.getY(), separator.getHeight());
            });
        }
    }

    void resized() override {
        cpu.setBounds(0, 4, 211, 22);
        voices.setBounds(217, 4, 208, 22);
        memory.setBounds(430, 4, 128, 22);
        latency.setBounds(564, 4, 102, 22);
        reset.setBounds(672, 4, 40, 22);
    }


};

enum Command { newFile=100,openFile,saveFile,saveAs,undo,redo,play,fromStart,stop,showPropertySheet,treeToggle,zoomIn,zoomOut,closeDocument,quit,about,
    newProject,openProject,saveProject,closeProject,cascade,tile,closeAll,stopBeat,stopMeasure,panic,importMidiFile,exportMidiFile,midiOptions,recordMidi,exportAudioFile,
    playSecondary,stopSecondary,transition,composeSegmentChords,showStylePlayer,assignAudioPath,defaultAudioPath,
    standardToolbar,bookmarksToolbar,statusBar,transportControls,transportOptions,outputStatus,secondaryToolbar,
    synthStatus,exportToolbar,dlsConditions,tileVertically,minimiseChild,resizeChild,stopBoundary,showScriptMessages,helpContents,insertProjectFiles,runtimeSaveAs,importWaveFile,workspaceToolbar,sequenceToolbar,showPluginInstruments,
    closeChild,nextChild,openSettings,helpContext,toggleMainFullScreen };
constexpr juce::CommandID firstSecondaryShortcut=250;
bool isSecondaryShortcut(juce::CommandID id) {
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
const ViewCommand* findViewCommand(juce::CommandID id) {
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

class DockableToolbar final : public juce::Component {
public:
    static constexpr int rowHeight=30;
    static constexpr int minimumVisibleWidth=14;
    static constexpr int leftInset=6, rightInset=5;
    struct Control {
        juce::Component& component;
        int width;
        int gapBefore=0;
        bool separatorBefore=false;
        int height=24;
    };
    explicit DockableToolbar(const char* name, bool wrapControls=false) : wrapControls_(wrapControls) {
        setName(name);
        setTitle(name);
        setWantsKeyboardFocus(true);
        setMouseClickGrabsKeyboardFocus(false);
    }
    std::function<void(juce::Point<int> screen,juce::Point<int> grip)> onDrop;
    std::function<void(juce::Point<int> screen,juce::Point<int> grip)> onDrag;
    std::function<void()> onDragEnded;
    int naturalWidth() const noexcept {return width;}
    bool isGrabbed() const noexcept {return grab.has_value();}
    juce::Component* content() const noexcept {return content_.getComponent();}
    void setContent(juce::Component* content, std::function<int(int)> heightForWidth={}) {
        if(content_&&content_!=content)removeChildComponent(content_.getComponent());
        content_=content;
        heightForWidth_=std::move(heightForWidth);
        if(content){
            addChildComponent(content);
            content->setVisible(isVisible());
        }
        resized();
    }
    void setContentWidth(int contentWidth) { width=contentWidth+leftInset+rightInset; }
    int heightForWidth(int availableWidth) const {
        if(heightForWidth_)return heightForWidth_(std::max(1,availableWidth-leftInset-rightInset));
        return layoutFixedControls(availableWidth,false);
    }
    void layoutControls(std::initializer_list<Control> controls) {
        controls_=std::vector<Control>(controls);
        int x=leftInset;
        for(const auto& [control,controlWidth,gap,separator,controlHeight]:controls_){
            if(control.getParentComponent()!=this)addChildComponent(control);
            control.setVisible(controlWidth>0);
            if(controlWidth<=0)continue;
            if(x>leftInset)x+=gap;
            x+=controlWidth+controlSpacing;
        }
        width=std::max(leftInset,x-controlSpacing)+rightInset;
        resized();
        repaint();
    }

private:
    static constexpr int controlSpacing=2;
    juce::MouseCursor getMouseCursor() override {
        return grab ? desktop::closedHandCursor() : juce::MouseCursor::DraggingHandCursor;
    }

    int layoutFixedControls(int availableWidth,bool place) const {
        int x=leftInset,y=0;
        const int innerWidth=std::max(0,availableWidth-leftInset-rightInset);
        for(const auto& [control,controlWidth,gap,separator,controlHeight]:controls_){
            if(controlWidth<=0)continue;
            if(x>leftInset&&wrapControls_&&x+gap+controlWidth>leftInset+innerWidth){
                x=leftInset;
                y+=rowHeight;
            }
            if(x>leftInset)x+=gap;
            if(place)
                control.setBounds(x,y+(rowHeight-controlHeight)/2,
                    wrapControls_?std::min(controlWidth,innerWidth):controlWidth,controlHeight);
            x+=controlWidth+controlSpacing;
        }
        return y+rowHeight;
    }
    void resized() override {
        if(content_)content_->setBounds(getLocalBounds().withTrimmedLeft(leftInset).withTrimmedRight(rightInset));
        else layoutFixedControls(getWidth(),true);
    }
    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "Dockable toolbar background and separators",
            [this](juce::Graphics& g) { paintFace(g); });
    }
    void paintFace(juce::Graphics& g) const {
        g.fillAll(juce::Colour(0xffeeeeee));
        const auto end=static_cast<float>(getWidth());
        g.setColour(juce::Colour(0xfffafafa));
        g.drawHorizontalLine(0,0,end);
        g.setColour(juce::Colour(0xffadadad));
        g.drawHorizontalLine(getHeight()-1,0,end);
        if(content_||wrapControls_||getWidth()==width)
            g.drawVerticalLine(getWidth()-1,0,static_cast<float>(getHeight()));
        for(const auto& [control,controlWidth,gap,separator,controlHeight]:controls_){
            if(!separator||controlWidth<=0||control.getX()<=leftInset)continue;
            const int x=control.getX()-2-gap/2;
            drawToolbarSeparator(g,x,control.getY(),control.getHeight());
        }
    }
    void mouseDown(const juce::MouseEvent& event) override {
        if(!event.mods.isLeftButtonDown()||event.mods.isPopupMenu())return;
        grab=event.getPosition();
        updateMouseCursor();
        focusBeforeGrab=getCurrentlyFocusedComponent();
        grabKeyboardFocus();
    }
    void mouseDrag(const juce::MouseEvent& event) override {
        if(grab&&onDrag&&event.mouseWasDraggedSinceMouseDown())
            onDrag(event.getScreenPosition(),*grab);
    }
    std::optional<juce::Point<int>> finishGrab() {
        const auto anchor=std::exchange(grab,std::nullopt);
        if(anchor)updateMouseCursor();
        if(anchor&&onDragEnded)onDragEnded();
        auto focus=std::exchange(focusBeforeGrab,nullptr);
        if(focus&&focus->isShowing())focus->grabKeyboardFocus();
        return anchor;
    }
    void mouseUp(const juce::MouseEvent& event) override {
        const auto anchor=finishGrab();
        if(anchor&&event.getPosition()!=*anchor&&event.mouseWasDraggedSinceMouseDown()&&onDrop)
            onDrop(event.getScreenPosition(),*anchor);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        return key==juce::KeyPress::escapeKey&&finishGrab().has_value();
    }
    void visibilityChanged() override {
        if(content_)content_->setVisible(isVisible());
        if(!isVisible()&&grab)finishGrab();
    }
    int width=0;
    const bool wrapControls_;
    std::vector<Control> controls_;
    juce::Component::SafePointer<juce::Component> content_;
    std::function<int(int)> heightForWidth_;
    std::optional<juce::Point<int>> grab;
    juce::Component::SafePointer<juce::Component> focusBeforeGrab;
};

class ToolbarTooltip final : public juce::Component, private juce::Timer {
public:
    ToolbarTooltip() : Component("Toolbar tooltip") {
        setAlwaysOnTop(true);
        setAccessible(false);
        setInterceptsMouseClicks(false, false);
        juce::Desktop::getInstance().addGlobalMouseListener(this);
        startTimer(25);
    }

    ~ToolbarTooltip() override {
        stopTimer();
        juce::Desktop::getInstance().removeGlobalMouseListener(this);
    }

private:
    static constexpr int initialDelay=500, reshowDelay=100, displayTime=5000;

    using Tool = std::pair<juce::Component*, juce::String>;
    static Tool findTool(juce::Component* component) {
        if (component == nullptr || component->isCurrentlyBlockedByAnotherModalComponent()) return {};
        Tool tool;
        for (; component != nullptr; component = component->getParentComponent()) {
            if (dynamic_cast<DockableToolbar*>(component) != nullptr) return tool;
            if (auto* client = dynamic_cast<juce::TooltipClient*>(component)) {
                if (auto tip = client->getTooltip(); tip.isNotEmpty()) tool = {component, std::move(tip)};
            }
        }
        return {};
    }

    void timerCallback() override {
        const auto now = juce::Time::getMillisecondCounterHiRes();
        auto& desktop = juce::Desktop::getInstance();
        const auto source = desktop.getMainMouseSource();
        const auto pointer = source.getScreenPosition().roundToInt();
        // A temporary window can mask the toolbar below it in the native hit test.
        if (isVisible() && getScreenBounds().contains(pointer)) hideTip(now);
        const auto [tool, text] = source.canHover() && juce::Process::isForegroundProcess()
            && !juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()
            ? findTool(desktop.findComponentAt(pointer)) : Tool{};
        if (tool != hovered_.getComponent() || text != text_) {
            hideTip(now);
            hovered_ = tool;
            text_ = text;
            showAt_ = tool != nullptr ? now + (now < reshowUntil_ ? reshowDelay : initialDelay) : 0.0;
        }
        if (isVisible() && now >= hideAt_) hideTip(now);
        if (tool != nullptr && showAt_ != 0.0 && now >= showAt_) {
            showAt_ = 0.0;
            showTip(*tool, pointer);
            hideAt_ = now + displayTime;
        }
    }

    void hideTip(double now) {
        if (!isVisible()) return;
        setVisible(false);
        removeFromDesktop();
        reshowUntil_ = now + initialDelay;
    }

    void resetHover() {
        hideTip(juce::Time::getMillisecondCounterHiRes());
        hovered_ = nullptr;
        text_.clear();
        showAt_ = reshowUntil_ = 0.0;
    }

    void mouseDown(const juce::MouseEvent&) override { resetHover(); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override { resetHover(); }

    void showTip(juce::Component& tool, juce::Point<int> pointer) {
        const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForPoint(pointer.toFloat());
        if (display == nullptr) return;
        const auto area = display->userBounds.getLargestIntegerWithin();
        const auto width = std::min(area.getWidth(), juce::GlyphArrangement::getStringWidthInt(font_, text_) + 8);
        constexpr int height=19;
        auto position = pointer + juce::Point<int>{-1, 19};
        if (dynamic_cast<juce::ComboBox*>(&tool) || dynamic_cast<juce::Slider*>(&tool)
            || dynamic_cast<juce::Label*>(&tool) || dynamic_cast<juce::TextEditor*>(&tool)) {
            const auto control = tool.getScreenBounds();
            position = {control.getCentreX()-width/2, control.getBottom()+1};
        }
        if (position.y+height > area.getBottom()) position.y = std::min(pointer.y, tool.getScreenY())-height-2;
        setBounds(juce::Rectangle<int>{position.x, position.y, width, height}.constrainedWithin(area));
        addToDesktop(juce::DesktopWindowOptions().withStyleFlags(juce::ComponentPeer::windowIgnoresMouseClicks
            | juce::ComponentPeer::windowIgnoresKeyPresses | juce::ComponentPeer::windowIsTemporary)
            .withAssociatedComponent(&tool));
        desktop::enableAppKitBackingForOwnedPeer(*this, "Toolbar tooltip");
        setVisible(true);
        repaint();
    }

    void paint(juce::Graphics& output) override {
        const auto bounds = getLocalBounds();
        desktop::paintClassicControl(output, bounds, "Toolbar tooltip", [&](juce::Graphics& g) {
            g.fillAll(juce::Colour(0xffffffdf));
            g.setColour(juce::Colour(0xff666666));
            g.drawRect(bounds);
            g.setColour(juce::Colours::black);
            g.setFont(font_);
            g.drawFittedText(text_, bounds.reduced(4, 0), juce::Justification::centredLeft, 1);
        });
    }

    const juce::Font font_{juce::FontOptions(11.0f)};
    juce::Component::SafePointer<juce::Component> hovered_;
    juce::String text_;
    double showAt_=0.0, hideAt_=0.0, reshowUntil_=0.0;
};

class DockDragPreview final : public juce::Component {
public:
    DockDragPreview(juce::Component& source, juce::Rectangle<int> area) {
        constexpr auto scale = 2.0f;
#if JUCE_MAC && PRODUCER_DESKTOP_RESKIA
        if (desktop::appKitWindowsRequested() && desktop::appKitReskiaFrameRequested()) {
            const auto visibleArea = area.getIntersection(source.getLocalBounds());
            if (const auto* failure = desktop::rasteriseReskiaImage(image_, visibleArea, scale,
                    [&source](juce::Graphics& g) { source.paintEntireComponent(g, true); })) {
                juce::Logger::writeToLog(juce::String("Dock drag snapshot: using JUCE after Reskia failure: ") + failure);
                image_ = {};
            } else {
                juce::Logger::writeToLog("Dock drag snapshot: Reskia raster");
            }
        }
#endif
        if (!image_.isValid())
            image_ = source.createComponentSnapshot(area, true, scale);
        setBounds(source.localAreaToGlobal(area));
        setInterceptsMouseClicks(false,false);
        addToDesktop(juce::DesktopWindowOptions().withStyleFlags(juce::ComponentPeer::windowIgnoresMouseClicks
            |juce::ComponentPeer::windowIgnoresKeyPresses|juce::ComponentPeer::windowIsTemporary)
            .withAssociatedComponent(&source));
        desktop::enableAppKitBackingForOwnedPeer(*this, "Dock drag preview");
        setAlwaysOnTop(true);
        setVisible(true);
    }
private:
    void paint(juce::Graphics& output) override {
        const auto bounds = getLocalBounds();
        desktop::paintClassicControl(output, bounds, "Dock drag image", [&](juce::Graphics& g) {
            g.setOpacity(0.8f);
            g.drawImage(image_, bounds.toFloat());
            g.setColour(juce::Colour(0xff2563a8));
            g.drawRect(bounds, 2);
        });
    }
    juce::Image image_;
};

constexpr auto childWindowMenuTitle = "Child Window Menu";
constexpr int childWindowMenuWidth = 18;
constexpr int statusBarHeight = 21;

class StatusBarLabel final : public juce::Label {
    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "Status bar labels", [this](juce::Graphics& g) {
#if PRODUCER_DESKTOP_RESKIA
            desktop::paintWithSeparatedReskiaGlyphs(g, [this, &g] { juce::Label::paint(g); });
#else
            juce::Label::paint(g);
#endif
        });
    }
};

class MainLook final : public ProducerLook {
public:
    bool setChildWindowGlyph(ProjectItem::Glyph glyph) {
        return std::exchange(childWindowGlyph, glyph) != glyph;
    }

    juce::Font getMenuBarFont(juce::MenuBarComponent&,int,const juce::String& text) override {
        return juce::Font(juce::FontOptions(producerJapaneseTextHeight(text,12.0f,10.0f)));
    }

    int getMenuBarItemWidth(juce::MenuBarComponent& bar, int index, const juce::String& text) override {
        return text == childWindowMenuTitle ? childWindowMenuWidth : ProducerLook::getMenuBarItemWidth(bar, index, text);
    }

    void drawMenuBarItem(juce::Graphics& g, int width, int height, int index, const juce::String& text,
                         bool overItem, bool open, bool overBar, juce::MenuBarComponent& bar) override {
        const bool showIcon = text == childWindowMenuTitle;
        ProducerLook::drawMenuBarItem(g, width, height, index, showIcon ? juce::String{} : text,
                                      overItem, open, overBar, bar);
        if (showIcon) ProjectItem::paintGlyph(g, childWindowGlyph, (height - 14) / 2);
    }

private:
    ProjectItem::Glyph childWindowGlyph = ProjectItem::Glyph::document;
};

class Main final : public juce::Component, public juce::DragAndDropContainer,
    public juce::MenuBarModel, public juce::ApplicationCommandTarget, private juce::Timer {
    void dragOperationEnded(const juce::DragAndDropTarget::SourceDetails& details) override {
        if (details.sourceComponent == &tree)
            tree.finishRowDrag();
    }

    class InWindowMenuModel final : public juce::MenuBarModel {
    public:
        explicit InWindowMenuModel(Main& owner) : owner(owner) {}

        juce::StringArray getMenuBarNames() override {
            auto names = owner.getMenuBarNames();
            if (owner.workspace.isMaximised()) names.insert(0, childWindowMenuTitle);
            return names;
        }

        juce::PopupMenu getMenuForIndex(int index, const juce::String& name) override {
            return name == childWindowMenuTitle ? owner.createChildWindowMenu() : owner.getMenuForIndex(index, name);
        }

        void menuItemSelected(int, int) override {}
        void menuBarActivated(bool active) override { owner.menuBarActivated(active); }

    private:
        Main& owner;
    };

public:
    explicit Main(const juce::File& settingsFile)
        : viewSettings(openViewSettings(settingsFile)),
          applicationSettings(desktop::loadApplicationSettings(*viewSettings)),
          japaneseUI(desktop::configureApplicationLanguage(applicationSettings.language)),
          workspace(viewSettings->getBoolValue("maximise-child-windows")) {
        transitionRequests.reserve(engine::Renderer::primaryQueueCapacity+2);
        recentProjects.setMaxNumberOfItems(4);
        recentProjects.restoreFromString(viewSettings->getValue("recent-projects"));
        setLookAndFeel(&look); commands.registerAllCommandsForTarget(this);commands.setFirstCommandTarget(this);
        for(auto* popupLook:{&fileMenuLook,&editMenuLook,&viewMenuLook,&chordMapMenuLook,&windowMenuLook,
                            &addInsMenuLook,&helpMenuLook,&childWindowMenuLook})
            popupLook->useJapaneseTextSize=japaneseUI;
        addKeyListener(commands.getKeyMappings()); setApplicationCommandManagerToWatch(&commands);
        inWindowMenuModel.setApplicationCommandManagerToWatch(&commands);
        menu.setModel(&inWindowMenuModel);
        menu.setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff2d91e8));
#if JUCE_MAC
        juce::PopupMenu applicationMenu;
        applicationMenu.addCommandItem(&commands,openSettings);
        applicationMenu.addSeparator();
        juce::MenuBarModel::setMacMainMenu(this,&applicationMenu);
#endif
        tree.canTransfer=[this](const auto& source,const auto& folder,bool copy){
            return canTransferTreePath(source,folder,copy);
        };
        tree.transfer=[this](auto source,auto folder,bool copy){
            // Rebuilding the tree must wait until JUCE has finished delivering the drop.
            juce::MessageManager::callAsync([safe=juce::Component::SafePointer<Main>(this),session=std::weak_ptr(projectSession),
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
            repaint(area);
        };
        treeDockHandle.onDrag = [this](auto start, auto position) {
            const int width = treeDivider.getPaneWidth();
            const int gripX = projectTreeDockGripX(start, width);
            if (!projectTreeDragPreview) {
                const auto area = tree.getLocalBounds().withHeight(std::min(tree.getHeight(), projectTreeFloatingContentHeight));
                if (!area.isEmpty()) projectTreeDragPreview = std::make_unique<DockDragPreview>(tree, area);
            }
            if (projectTreeDragPreview)
                projectTreeDragPreview->setTopLeftPosition(position - juce::Point<int>{gripX, projectTreeTitleGripY}
                    + desktop::FloatingStatusWindow::contentOrigin());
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
        for (auto* c : std::initializer_list<juce::Component*>{&menu,&tree,&treeDivider,&treeDockHandle,&workspace,&primary,&status}) addAndMakeVisible(c);
        // In-window popups are also children of Main and must cover the Tree frame.
        addChildComponent(treeFrame);
        workspace.activeChanged=[this]{activeChanged();};
        workspace.documentKeyMappings=commands.getKeyMappings();
        workspace.layoutChanged=[this]{
            updateChildWindowMenuGlyph();
            inWindowMenuModel.menuItemsChanged();
            resized();updateWindowTitle();commands.commandStatusChanged();
        };
        workspace.confirmCloseDocument=[this](auto* editor,auto done){
            confirmEditorClose(editor,std::move(done));
        };
        workspace.returnTargetForClose=[](auto* editor)->juce::Component*{
            if(auto* band=dynamic_cast<BandEditor*>(editor))return band->returnTo.getComponent();
            if(auto* pattern=dynamic_cast<PatternEditor*>(editor))return pattern->returnTo.getComponent();
            return nullptr;
        };
        addChildComponent(workspace.minimisedBar());
        constexpr int frameButtons[]{juce::DocumentWindow::minimiseButton,juce::DocumentWindow::maximiseButton,juce::DocumentWindow::closeButton};
        constexpr const char* frameLabels[]{"Minimise child window","Restore child window","Close child window"};
        for(std::size_t i=0;i<childControls.size();++i){
            auto& button=childControls[i];
            button.reset(i==1?look.createRestoreWindowButton():look.createDocumentWindowButton(frameButtons[i]));
            button->setTitle(frameLabels[i]);button->setTooltip(frameLabels[i]);
            addChildComponent(*button);
        }
        childControls[0]->onClick=[this]{workspace.minimiseActive();};
        childControls[1]->onClick=[this]{workspace.toggleActiveSize();};
        childControls[2]->onClick=[this]{closeActiveEditor();};
        tree.setTitle("Project Tree");
        tree.setIndentSize(19);
        tree.setColour(juce::TreeView::selectedItemBackgroundColourId,juce::Colours::transparentBlack);
        auto& treeViewport=*tree.getViewport();
        treeViewport.setScrollBarThickness(ProducerLook::classicScrollbarThickness);
        auto& treeVertical=treeViewport.getVerticalScrollBar();
        auto& treeHorizontal=treeViewport.getHorizontalScrollBar();
        treeVertical.setTitle("Project Tree vertical scroll");
        treeHorizontal.setTitle("Project Tree horizontal scroll");
        look.useClassicScrollbar(treeVertical);
        look.useClassicScrollbar(treeHorizontal);
        primary.setTitle("Primary Segment");primary.setTooltip("Select Transport");
        primary.onChange=[this]{if(updating)return;waveTransport={};const auto i=primary.getSelectedId()-2;setPrimary(i>=0&&i<static_cast<int>(documents.size())?documents[static_cast<std::size_t>(i)]:nullptr);};
        bookmarkList.setTitle("Bookmarks");
        bookmarkList.setTextWhenNothingSelected("No bookmark selected");
        bookmarkList.canChoose=[this]{return canRecallBookmark();};
        bookmarkList.onChoose=[this](int id){recallBookmark(id);};
        bookmarkList.onContextMenu=[this]{showBookmarkMenu();};
        bookmarkAdd.onClick=[this]{showNewBookmark();};
        bookmarkDelete.onClick=[this]{changeSelectedBookmark(true);};
        bookmarkDeleteAll.onClick=[this]{confirmRemoveAllBookmarks();};
        bookmarkDelete.setTooltip("Remove Bookmark");
        bookmarkDeleteAll.setTooltip("Remove All Bookmarks");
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
        addAndMakeVisible(transportTransition);
        transportTransition.setTooltip(ui("Transition. Right-click or Shift+F10 to set options."));
        transportTransition.setWantsKeyboardFocus(true);
        transportTransition.activateWithSpace=true;
        transportTransition.setPrimaryActionAvailable(false);
        transportTransition.setEnabled(false);
        transportTransition.options=[this]{showTransportTransitionOptions();};
        transportTransition.activate=[this]{transitionToSelectedSegment();};
        addAndMakeVisible(tempoModifierButton);
        addAndMakeVisible(currentTempoBox);
        currentTempoBox.addAndMakeVisible(currentTempo);
        currentTempoBox.addAndMakeVisible(currentTempoUp);
        currentTempoBox.addAndMakeVisible(currentTempoDown);
        tempoModifierButton.setTitle(ui("Tempo Modifier"));
        tempoModifierButton.setTooltip(ui("Tempo Modifier. Right-click to change."));
        tempoModifierButton.setClickingTogglesState(true);
        tempoModifierButton.setWantsKeyboardFocus(true);
        tempoModifierButton.activateWithSpace=true;
        tempoModifierButton.activate=[this]{applyTempoModifier(tempoModifier.factor,tempoModifierButton.getToggleState());};
        tempoModifierButton.options=[this]{showAlternateTempo();};
        currentTempo.setTitle(ui("Current Tempo"));currentTempo.setTooltip(ui("Current Tempo (BPM)"));currentTempo.setInputRestrictions(9,"0123456789.");
        currentTempo.setFont(juce::FontOptions(12.0f));
        currentTempo.setSelectAllWhenFocused(true);
        currentTempo.onReturnKey=[this]{commitCurrentTempo();};
        currentTempo.onFocusLost=[this]{commitCurrentTempo();};
        currentTempoUp.setTitle("Increase Current Tempo");
        currentTempoDown.setTitle("Decrease Current Tempo");
        currentTempoUp.setTooltip("Current Tempo (BPM)");
        currentTempoDown.setTooltip("Current Tempo (BPM)");
        for(auto* button:{&currentTempoUp,&currentTempoDown}){
            button->setWantsKeyboardFocus(true);
            button->setMouseClickGrabsKeyboardFocus(false);
        }
        currentTempoUp.onClick=[this]{commitCurrentTempo(1);};
        currentTempoDown.onClick=[this]{commitCurrentTempo(-1);};
        restoreTransportOptions();
        updateTempoModifierButton();
        updatePrimaryCaption();
        updateTransportDisplay();
        transportTools.metronome.setToggleState(metronomeOptions.enabled,juce::dontSendNotification);
        transportTools.metronome.activate=[this]{
            auto next=metronomeOptions;next.enabled=transportTools.metronome.getToggleState();applyMetronomeOptions(next);
        };
        transportTools.metronome.options=[this]{showMetronomeOptions();};
        transportTools.toggleMidi.setToggleState(audio.midi().status().enabled,juce::dontSendNotification);
        transportTools.toggleMidi.onClick=[this]{
            audio.midi().setEnabled(transportTools.toggleMidi.getToggleState());
            commands.commandStatusChanged();
        };
        const std::pair<Command, juce::TextButton&> toolbarCommands[]{
            {newFile,newButton},{openFile,openButton},{insertProjectFiles,insertFilesButton},{saveAs,saveAsButton},
            {saveFile,saveButton},{showPropertySheet,propertiesButton},
            {cascade,cascadeWindows},{tile,tileWindows},{tileVertically,tileVerticalWindows},
            {zoomIn,zoomInButton},{zoomOut,zoomOutButton},{treeToggle,treeButton},
            {fromStart,fromStartButton},{play,playButton},{stop,stopButton},{recordMidi,recordButton},
            {stopBeat,stopBeatButton},{stopMeasure,stopMeasureButton},{panic,panicButton}
        };
        for (const auto& [id,button] : toolbarCommands) {
            if(id==fromStart||id==play||id==stop||id==stopBeat||id==stopMeasure||id==panic||id==recordMidi){
                button.onClick=[this,id]{
                    if(audio.primaryClockRunning()){
                        const bool followers=!juce::ModifierKeys::getCurrentModifiers().isCtrlDown();
                        if(id==fromStart){stopMusic(false,followers);return;}
                        if(id==play){audio.stopAt(engine::StopMode::configured,followers);return;}
                    }
                    perform(InvocationInfo(id));
                };
                const char* help=id==fromStart?"Play From Start":id==play?"Play / Stop [Space]":id==stop?"Stop Immediately":id==stopBeat?"Stop at Next Beat":id==stopMeasure?"Stop at Next Measure":id==recordMidi?"Record MIDI into the playing Segment":"Panic (All Notes Off)";
                button.setTooltip(ui(help));
            }else button.setCommandToTrigger(&commands,id,true);
            addChildComponent(button);
        }
        verticalSegmentButton.setToggleable(true);
        verticalSegmentButton.setButtonText(ui("Vertical"));
        verticalSegmentButton.setTooltip(ui("Switch between horizontal and vertical Segment"));
        verticalSegmentButton.onClick=[this]{toggleVerticalSegment();};
        verticalPlayback.setTitle(ui("Vertical Segment Playback Display"));
        verticalPlayback.setTooltip(ui("Vertical Segment Playback Display"));
        verticalPlayback.useJapaneseTextSize=japaneseUI;
        verticalPlayback.addItem(ui("Keyboard Follow"),1);
        verticalPlayback.addItem(ui("Page Turn"),2);
        verticalPlayback.onChange=[this]{
            if(auto* view=currentView();view&&view->isVertical()){
                view->setVerticalPages(verticalPlayback.getSelectedId()==2);
                view->focusEditor();
            }
        };
        updateVerticalSegmentToolbar();
        insertFilesButton.setTooltip(ui("Insert Files (Ctrl+I)"));
        propertiesButton.setToggleable(true);
        settingsButton.setTitle(ui("Settings"));
        settingsButton.setCommandToTrigger(&commands,openSettings,true);
        treeButton.setToggleable(true);
        zoomInButton.setTitle(ui("Zoom In"));zoomOutButton.setTitle(ui("Zoom Out"));treeButton.setTitle(ui("Project Tree"));
        stopBeatButton.setTitle(ui("Stop at Next Beat"));stopMeasureButton.setTitle(ui("Stop at Next Measure"));
        stopBeatButton.setButtonText(ui(juce::String::fromUTF8("Beat ■")));
        stopMeasureButton.setButtonText(ui(juce::String::fromUTF8("Bar ■")));
        panicButton.setButtonText(ui("Panic"));
        initialiseToolbarDocks();
        addChildComponent(exportProgress);exportProgress.setName("Audio export progress");
        addChildComponent(cancelExport);cancelExport.onClick=[this]{if(exportJob)exportJob->cancel();};
        for(auto* field:{&noteStatus,&elapsedStatus,&offsetStatus,&bandMixStatus})addChildComponent(*field);
        for(auto* field:{&status,&noteStatus,&elapsedStatus,&offsetStatus,&bandMixStatus}){
            field->setFont(juce::FontOptions(11.0f));
            field->setBorderSize(juce::BorderSize<int>(1,4,1,4));
        }
        noteStatus.setTitle("Note or curve status");
        bandMixStatus.setTitle("Band pan and volume status");
        transportTools.midiOptions.setCommandToTrigger(&commands,midiOptions,true);
        transportTools.audioPath.onChange=[this]{chooseTransportAudioPath(transportTools.audioPath.getSelectedId());};
        setTransportAudioPathPreset(stereoReverbAudioPath);
        refreshTransportAudioPathChoices();
        transportTools.playCursor.setToggleState(viewSettings->getBoolValue("play-cursor",true),juce::dontSendNotification);
        transportTools.playCursor.onClick=[this]{viewSettings->setValue("play-cursor",transportTools.playCursor.getToggleState());};
        outputTools.layoutChanged=[this]{resized();};
        outputTools.allNotesOff=[this]{stopMusic(true);};
        outputTools.channelNameChanged=[this]{
            for(int i=0;i<workspace.getNumDocuments();++i){
                if(auto* view=dynamic_cast<Timeline*>(workspace.getDocument(i)))view->refreshPChannelNames();
                else if(auto* band=dynamic_cast<BandEditor*>(workspace.getDocument(i)))band->refreshDocument();
            }
        };
        synthTools.reset.onClick=[this]{ audio.resetSynthPeaks(); };
        waveCaptureBrowse.setTitle("Choose WAV capture destination");
        waveCaptureBrowse.setTooltip("Set Wave Filename");
        waveCaptureBrowse.onClick=[this]{chooseWaveCapture();};
        waveCaptureButton.setEnabled(false);
        waveCaptureButton.activateWithSpace=true;
        waveCaptureButton.activate=[this]{
            if(waveCapture)finishWaveCapture();
            else if(fileOutputStartFailed)clearFileOutputFailure();
            else startWaveCapture();
        };
        waveCaptureButton.options=[this]{showWaveCaptureOptions();};
        midiCaptureBrowse.setTitle("Choose MIDI capture destination");
        midiCaptureBrowse.setTooltip("Set MIDI Filename");
        midiCaptureBrowse.activateWithSpace=true;
        midiCaptureBrowse.activate=[this]{chooseMidiCapture();};
        midiCaptureButton.setTooltip("Start or stop export to MIDI file. Right-click to set start time.");
        midiCaptureButton.setEnabled(false);
        midiCaptureButton.options=[this]{showMidiCaptureOptions();};
        midiCaptureButton.activate=[this]{
            if(!midiCapture)startMidiCapture();
            else if(midiCapture->stage()==desktop::MidiPerformanceCapture::Stage::armed)cancelMidiCapture();
            else finishMidiCapture();
        };
        midiCaptureCancel.onClick=[this]{cancelMidiCapture();};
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
        propertySheet.containerFiles=[this](const auto& owner){
            if(owner->kind()==dm::Kind::container){
                openObjectGraph(owner,ObjectGraphEditor::Location::standalone)->addObject();
                return;
            }
            if(!propertiesWindow||(owner->kind()!=dm::Kind::script&&owner->kind()!=dm::Kind::segment))return;
            using Safe=juce::Component::SafePointer<Main>;
            const auto report=[safe=Safe(this)](const auto& message){
                if(safe)safe->error(message,safe->propertiesWindow.get());
            };
            try{
                const auto* content=dm::embeddedContainer(owner->root());
                if(!content)return;
                entryDialog=ObjectGraphEditor::openFilesDialog(*propertiesWindow,owner,*content,documents,
                    [safe=Safe(this),session=projectSession,owner](const auto& draft,auto){
                        if(!safe||safe->projectSession!=session)return;
                        if(owner->apply("Add/Remove Container Files",[&](auto& root){
                            dm::setEmbeddedContainer(root,draft);
                        }))safe->refresh();
                    },report);
            }catch(const std::exception& e){report(e.what());}
        };
        propertySheet.failure=[this](const auto& message){error(message,propertiesWindow.get());};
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
        setSize(1280,800);
        startTimerHz(30);
    }
    ~Main() override {
        stopTimer();
        juce::PopupMenu::dismissAllActiveMenus();
        audio.setOutputCapture(nullptr);
        waveCapture.reset();
        audio.setMidiPerformanceCapture(nullptr);
        midiCapture.reset();
        rememberEditorViews();
        viewSettings->setValue("maximise-child-windows",workspace.maximisesOnOpen());
        for(std::size_t i=0;i<toolbarWindows.size();++i){
            const auto key=toolbarDockKey(i);
            if(const auto& floating=toolbarWindows[i]){
                viewSettings->setValue(key+"float-x",floating->getX());
                viewSettings->setValue(key+"float-y",floating->getY());
            }else{
                viewSettings->removeValue(key+"float-x");
                viewSettings->removeValue(key+"float-y");
            }
        }
        if(propertiesWindow&&propertiesWindow->isVisible())rememberPropertiesBounds();
        propertiesWindow.reset();
        if(settingsWindow)rememberSettingsWindowState();
        settingsWindow.reset();
        projectTreeWindow.reset();
        for(auto& toolbarWindow:toolbarWindows)toolbarWindow.reset();
        metronomeOptionsWindow.reset();
        alternateTempoWindow.reset();
        messageWindow.reset();
        finishHelpFocusTransfer();
        helpWindow.reset();
#if JUCE_MAC
        juce::MenuBarModel::setMacMainMenu(nullptr);
#endif
        inWindowMenuModel.setApplicationCommandManagerToWatch(nullptr);
        setApplicationCommandManagerToWatch(nullptr);
        removeKeyListener(commands.getKeyMappings());
        tree.setRootItem(nullptr);
        workspace.activeChanged={};workspace.layoutChanged={};workspace.closeAllDocumentsAsync(false,[](bool){});
        setLookAndFeel(nullptr);
    }
    juce::String mainWindowState() const {
        return viewSettings->getValue("main-window-state");
    }
    void restoreFloatingToolbars() {
        for(std::size_t i=0;i<toolbarWindows.size();++i){
            const auto key=toolbarDockKey(i);
            if(viewSettings->containsKey(key+"float-x")&&viewSettings->containsKey(key+"float-y")){
                const juce::Point<int> position(viewSettings->getIntValue(key+"float-x"),viewSettings->getIntValue(key+"float-y"));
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
        const auto appendBounds = [&object](const juce::String& property, juce::Rectangle<int> bounds) {
            auto* geometry = new juce::DynamicObject;
            geometry->setProperty("x", bounds.getX());
            geometry->setProperty("y", bounds.getY());
            geometry->setProperty("width", bounds.getWidth());
            geometry->setProperty("height", bounds.getHeight());
            object.setProperty(property, juce::var(geometry));
        };
        const auto appendGeometry = [&object, &appendBounds](const juce::String& name, const juce::DocumentWindow* window) {
            object.setProperty(name + "Floating", window != nullptr);
            if (window) appendBounds(name + "Bounds", window->getBounds());
        };
        if (const auto* mainWindow = findParentComponentOfClass<juce::DocumentWindow>()) {
            if (const auto* peer = mainWindow->getPeer()) {
                const auto frame = peer->getFrameSizeIfPresent();
                if (frame)
                    appendBounds("mainWindowFrame", frame->addedTo(mainWindow->getScreenBounds()));
#if JUCE_MAC
                if (const auto native = desktop::appKitWindowStatus(*mainWindow)) {
                    if (!frame)
                        appendBounds("mainWindowFrame", native->frame);
                    object.setProperty("mainWindowFullScreen", native->fullScreen);
                    object.setProperty("mainWindowMinimised", native->minimised);
                    object.setProperty("mainWindowKey", native->key);
                }
#endif
            }
        }
        appendGeometry("outputStatus",toolbarWindows[outputDockIndex].get());
        appendGeometry("synthStatus",toolbarWindows[synthDockIndex].get());
        appendGeometry("transportOptions",toolbarWindows[optionsDockIndex].get());
        appendGeometry("scriptMessage", messageWindow.get());
        object.setProperty("propertiesWindowFloating", propertiesWindow != nullptr);
        if(propertiesWindow)appendBounds("propertiesWindowBounds",propertiesWindow->screenContentBounds());
        object.setProperty("propertiesWindowVisible", propertiesWindow && propertiesWindow->isVisible());
#if JUCE_MAC
        if (propertiesWindow && propertiesWindow->isVisible()) {
            if (const auto marked = desktop::appKitMarkedTextBounds(*propertiesWindow)) {
                appendBounds("propertiesMarkedTextBounds", *marked);
                if (const auto native = desktop::appKitWindowStatus(*propertiesWindow))
                    appendBounds("propertiesNativeFrame", native->frame);
            }
        }
#endif
        object.setProperty("scriptMessageVisible", messageWindow && messageWindow->isVisible());
        object.setProperty("synthStatusVisible", synthTools.isShowing());
        object.setProperty("transportOptionsVisible", transportTools.isShowing());
        object.setProperty("defaultAudioPath", transportTools.audioPath.getText());
        object.setProperty("persistLatency", performanceOptions.persistLatency);
        object.setProperty("metronomeEnabled", metronomeOptions.enabled);
        object.setProperty("tempoModifierPercent",tempoModifier.factor*100);
        object.setProperty("tempoModifierEnabled",tempoModifier.enabled);
        object.setProperty("displayedCurrentTempo",currentTempo.getText());
        object.setProperty("waveVariation", selectedWaveVariation == autoWaveVariation ? 0 : selectedWaveVariation);
        object.setProperty("workspaceTop", workspace.getY());
        appendBounds("workspaceBounds",workspace.getBounds());
        appendBounds("projectTreeBounds",tree.isVisible()?tree.getBounds():juce::Rectangle<int>{});
        appendBounds("projectTreeDividerBounds",treeDivider.isVisible()?treeDivider.getBounds():juce::Rectangle<int>{});
        appendBounds("projectTreeDividerPreview",treeDivider.previewBounds());
        appendBounds("projectTreeDockPreview",projectTreeDockPreview);
        appendBounds("projectTreeDragPreview",projectTreeDragPreview?projectTreeDragPreview->getScreenBounds():juce::Rectangle<int>{});
        appendBounds("projectTreeDockHandleBounds",treeDockHandle.isVisible()?treeDockHandle.getBounds():juce::Rectangle<int>{});
        appendGeometry("projectTreeWindow", projectTreeWindow.get());
        object.setProperty("projectTreePlacement",projectTreeWindow?"floating":projectTreeOnRight?"right":"left");
        object.setProperty("projectTreeDragging",treeDockHandle.isDragging()||
            (projectTreeWindow&&projectTreeWindow->isTitleDragging()));
        object.setProperty("projectTreeHasFocus",tree.hasKeyboardFocus(true));
        if (const auto* selected = tree.getSelectedItem(0))
            object.setProperty("projectTreeSelection", selected->getUniqueName());
        if (const auto openness = tree.getOpennessState(false))
            object.setProperty("projectTreeOpenness", openness->toString(juce::XmlElement::TextFormat{}.singleLine()));
        appendBounds("statusBarBounds",status.isVisible()?status.getBounds():juce::Rectangle<int>{});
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
            appendBounds(name+"Bounds",dockedToolbarVisible(i)?bar->getBounds():juce::Rectangle<int>{});
            object.setProperty(name+"Row",placement.row);
            object.setProperty(name+"Offset",placement.x);
            object.setProperty(name+"Bottom",placement.bottom);
            object.setProperty(name+"NaturalWidth",bar->naturalWidth());
            object.setProperty(name+"Grabbed",bar->isGrabbed());
            object.setProperty(name+"Floating",floating&&floating->isVisible());
            object.setProperty(name+"TitleGrabbed",floating&&floating->isTitleDragging());
            appendBounds(name+"FloatingBounds",floating&&floating->isVisible()?floating->getScreenBounds():juce::Rectangle<int>{});
        }
    }
    bool importMidiPath(const juce::File& file,bool report=true) {
        try {
            const auto input=producer::formats::readFile(file.getFullPathName().toStdString());auto converted=producer::formats::importMidi(input,file.getFileNameWithoutExtension().toStdString());
            auto document=std::make_shared<ProducerDocument>(std::move(converted.segment),true);addDocument(std::move(document));
            if(report&&!converted.notices.empty()){juce::String message;for(const auto& line:converted.notices)message+=juce::String(line)+"\n";juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,"MIDI Import",message);}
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
        const auto* peer=getPeer();
        if(!projectTreeFocusPending||!peer||!peer->isFocused())return;
        projectTreeFocusPending=false;
        if(tree.isShowing()&&rootItem&&rootItem->isSelected()&&!workspace.getActiveDocument())
            tree.grabKeyboardFocus();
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
            std::function<void(bool)> done){
        try{
            if(!primaryDocument)throw std::runtime_error("Choose a Primary Segment for audio export");
            auto request=exportRequest(*primaryDocument,file,begin,end,rate);
            auto complete=[safe=juce::Component::SafePointer<Main>(this),request=std::move(request),done=std::move(done)]
                (auto rack,auto problem) mutable{
                if(!safe)return;
                try{
                    if(!problem.empty())throw std::runtime_error(problem);
                    request.instruments=std::move(rack);
                    done(desktop::exportAudio(request));
                }catch(const std::exception& e){juce::Logger::writeToLog(e.what());safe->error(e.what());done(false);}
            };
            if(pluginInstruments)pluginInstruments->prepareExport(rate,std::move(complete));
            else complete(std::shared_ptr<engine::InstrumentRack>{},std::string{});
        }catch(const std::exception& e){juce::Logger::writeToLog(e.what());error(e.what());if(done)done(false);}
    }
    bool projectInstrumentsReady() const noexcept {return !pluginInstruments||pluginInstruments->ready();}
    bool playMusic(bool report = true,bool beginning = false,std::optional<std::uint64_t> recording={}) {
        if(!projectInstrumentsReady()){
            if(report)error("Project instruments are loading.");
            return false;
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
            if(!audio.start(at,recording,beginning)){
                if(recomposed||afterLoop)audioRevision=UINT64_MAX;
                pendingLoopComposition.reset();
                if(report){const auto why=audio.stats().error;error(why.empty()?"No audio output device":why);}
                return false;
            }
            transitionPosition.reset();
            if(beginning){
                const auto start=at.value_or(segmentStart(segment));
                rememberCursor(primaryDocument,start);
                if(auto* view=viewFor(primaryDocument))view->revealStart(start);
            }
            rememberWaveStart(*primaryDocument,wave);
            keepActiveWaveSelection(wave.selection);
            if(auditionPatternDisplays&&activePatternAudition)
                patternAuditionHistory.insert_or_assign(primaryDocument.get(),activePatternAudition->history);
            if(recomposed&&primaryDocument->apply("Recompose on Play",[&](auto& root){root=recomposed->root();})){
                if(pendingLoopComposition)pendingLoopComposition->revision=primaryDocument->revision();
                refreshComposedPlayback(*primaryDocument);
            }
            return true;
        }catch(const std::exception& e){if(report)error(e.what());return false;}
    }
    void transportDiagnostics(juce::DynamicObject& output) const {
        const auto timing=audio.transportPosition();
        output.setProperty("transportActive",timing.active());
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
        output.setProperty("displayedElapsed",elapsedStatus.getText());
        output.setProperty("displayedOffset",offsetStatus.getText());
        output.setProperty("displayedNote",noteStatus.getText());
        if(const auto sourceTick=audio.transitionStatus().sourceTick)
            output.setProperty("transitionSourceTick",static_cast<juce::int64>(*sourceTick));
        output.setProperty("playCursor",transportTools.playCursor.getToggleState());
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
        const auto* dialog=dynamic_cast<const desktop::StylePlayerDialog*>(entryDialog.get());
        if(!dialog||!dialog->isShowing())return;
        const auto bounds=dialog->getScreenBounds();
        output.setProperty("stylePlayerBounds",juce::Array<juce::var>{
            bounds.getX(),bounds.getY(),bounds.getWidth(),bounds.getHeight()});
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
        file.getParentDirectory().createDirectory(); juce::FileOutputStream stream(file);
        if(!stream.openedOk())return false;
        auto image=createComponentSnapshot(getLocalBounds());
        juce::Graphics graphics(image);
        graphics.reduceClipRegion(workspace.getBounds());
        graphics.setOrigin(workspace.getPosition());
        workspace.paintNativeDocuments(graphics);
        return juce::PNGImageFormat().writeImageToStream(image,stream);
    }
#if PRODUCER_DESKTOP_RESKIA
    void selectSequenceRendererForSnapshot() {
        if(auto* timeline=currentView();timeline&&timeline->canUseReskiaSequenceRenderer())
            timeline->selectSequenceRenderer(true);
    }
#endif
    void requestQuit(std::function<void()> done) {
        confirmProjectClose([this,done=std::move(done)]() mutable {
            if(!exportJob&&!waveCapture&&!midiCapture){done();return;}
            if(exportJob)exportJob->cancel();
            if(waveCapture)finishWaveCapture();
            if(midiCapture)finishMidiCapture();
            quitAfterExport=std::move(done);
        },ProjectAction::quit);
    }
    juce::StringArray getMenuBarNames() override {
        juce::StringArray names{ui("File"),ui("Edit"),ui("View"),ui("Add-Ins")};
        if(dynamic_cast<ChordMapEditor*>(workspace.getActiveDocument()))names.insert(3,ui("Chordmap"));
        if(workspace.getNumDocuments()>0)names.add(ui("Window"));
        names.add(ui("Help"));
        return names;
    }
    juce::PopupMenu getMenuForIndex(int,const juce::String& name) override {
        juce::PopupMenu result;
        const auto add = [&](int id) { result.addCommandItem(&commands,id); };
        if(name==ui("File")) {
            result.setLookAndFeel(&fileMenuLook);
            const auto document=saveTarget();
            const auto addImport=[&]{
                juce::PopupMenu formats;
                formats.addCommandItem(&commands,importMidiFile,ui("MIDI File as Segment..."));
                formats.addCommandItem(&commands,importWaveFile,ui("Wave File as Wave Document..."));
                result.addSubMenu(ui("Import"),std::move(formats));
            };
            const auto addSaveDocument=[&]{
                if(document){
                    const auto file=documentFileName(*document);
                    result.addCommandItem(&commands,saveFile,ui("Save %s",file));
                    result.addCommandItem(&commands,saveAs,ui("Save %s As...",file));
                }else{
                    add(saveFile);add(saveAs);
                }
            };
            const auto addSaveProject=[&]{
                if(projectOpen)
                    result.addCommandItem(&commands,saveProject,ui("Save Project %s",juce::String(projectSession->name())));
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
            const auto safe=juce::Component::SafePointer<Main>(this);
            result.addItem(ui("Open Reference Project..."),[safe]{if(safe)safe->chooseReferenceProject();});
            for(const auto& reference:projectSession->referenceProjects())
                result.addItem(ui("Close Reference Project %s",juce::String(reference->name())),[safe,reference]{
                    if(safe)safe->confirmReferenceProjectClose(reference);
                });
            juce::Array<juce::File> available;
            juce::StringArray filenames;
            for(int i=0;i<recentProjects.getNumFiles();++i){
                const auto file=recentProjects.getFile(i);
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
                    result.addItem(juce::String(i+1)+" "+label,[safe=juce::Component::SafePointer<Main>(this),file]{
                        if(safe)safe->openPath(file);
                    });
                }
                result.addSeparator();
            }
            add(quit);
        }
        if(name==ui("Edit")) {
            result.setLookAndFeel(&editMenuLook);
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
                juce::PopupMenu modes;
                modes.addCommandItem(&commands,editPaste,ui("Merge"));
                modes.addCommandItem(&commands,editPasteOverwrite,ui("Overwrite"));
                const bool canPaste=modes.containsAnyActiveItems();
                result.addSubMenu(ui("Paste"),std::move(modes),canPaste);
            }else {add(editPaste);add(editPasteOverwrite);}
            add(editSelectAll);
            result.addSeparator();juce::PopupMenu insert;
            for(int id:{editInsertNote,editInsertTempo,editInsertMeter,editInsertCurve,editInsertChord,editInsertSignpost,editInsertCommand,editInsertMarker,editInsertLyric,editInsertMute,editInsertParam,editInsertSegmentRef,editInsertStyleRef,editInsertScriptCall})insert.addCommandItem(&commands,id);
            juce::PopupMenu tracks;for(int id:{editAddSequence,editAddTempo,editAddMeter,editAddBands,editAddChord,editAddSignpost,editAddCommand,editAddMarker,editAddLyric,editAddMute,editAddParam,editAddSegmentRef,editAddStyleTrack,editAddScriptTrack})tracks.addCommandItem(&commands,id);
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
            result.setLookAndFeel(&viewMenuLook);
            for(const auto& view : viewCommands) {
                if(!viewFeatureEnabled(view.id))continue;
                if(view.id==showPropertySheet)result.addSeparator();
                add(view.id);
            }
#if JUCE_MAC
            result.addSeparator();
            add(toggleMainFullScreen);
#endif
            if(projectWasClosed)return result;
            result.addSeparator();
            if(workspace.getNumDocuments()>0){add(zoomIn);add(zoomOut);}
            auto* timeline=currentView();
            const bool segmentActive=timeline&&timeline->document->kind()==dm::Kind::segment;
#if PRODUCER_DESKTOP_RESKIA
            if(segmentActive&&timeline->canUseReskiaSequenceRenderer()){
                juce::PopupMenu renderers;
                const auto useReskia=timeline->usesReskiaSequenceRenderer();
                juce::Component::SafePointer<Timeline> safe(timeline);
                renderers.addItem("JUCE",true,!useReskia,[safe]{if(safe)safe->selectSequenceRenderer(false);});
                renderers.addItem("Reskia",true,useReskia,[safe]{if(safe)safe->selectSequenceRenderer(true);});
                result.addSubMenu(ui("Sequence Rendering"),std::move(renderers));
            }
#endif
            if(applicationSettings.verticalEnabled)
                result.addItem(ui("Vertical Segment (Experimental)"),segmentActive,
                    segmentActive&&timeline->isVertical(),
                    [safe=juce::Component::SafePointer<Main>(this)]{if(safe)safe->toggleVerticalSegment();});
            juce::PopupMenu transport;
            for(int id:{fromStart,play,stop,stopBoundary,stopBeat,stopMeasure,panic,recordMidi,midiOptions,playSecondary,stopSecondary,transition,defaultAudioPath})
                transport.addCommandItem(&commands,id);
            juce::PopupMenu variations;
            const auto addVariation = [&](int choice, const juce::String& label) {
                variations.addItem(label, true, selectedWaveVariation == choice,
                    [safe = juce::Component::SafePointer<Main>(this), choice] {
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
                menu.setLookAndFeel(&chordMapMenuLook);
                return menu;
            }
        }
        if(name==ui("Add-Ins")){
            result.setLookAndFeel(&addInsMenuLook);
            add(showScriptMessages);add(showStylePlayer);add(showPluginInstruments);
        }
        if(name==ui("Window")) {
            result.setLookAndFeel(&windowMenuLook);
            add(cascade);add(tile);add(tileVertically);result.addSeparator();
            add(closeAll);result.addSeparator();
            int number = 1;
            for (auto* editor : workspace.documentsFrontToBack()) {
                auto label = juce::String(number++) + " " + editor->getName();
                if (workspace.isMinimised(editor))
                    label += ui(" (Minimised)");
                result.addItem(label, true, editor == workspace.getActiveDocument(),
                    [safe = juce::Component::SafePointer<Main>(this), target = juce::Component::SafePointer<juce::Component>(editor)] {
                        if (safe && target)
                            safe->activateWindowMenuEditor(*target.getComponent());
                    });
            }
            result.addSeparator();add(minimiseChild);add(resizeChild);
        }
        if(name==ui("Help")){
            result.setLookAndFeel(&helpMenuLook);
            add(helpContents);result.addSeparator();add(about);
        }
        return result;
    }
    void menuItemSelected(int,int) override {}
    juce::Component::SafePointer<juce::Component> focusBeforeMenu() const {
        auto* focused=getCurrentlyFocusedComponent();
        return focused&&(isParentOf(focused)||workspace.containsFocus(focused)||focused==&tree||tree.isParentOf(focused))?focused:nullptr;
    }
    static void restoreMenuFocus(juce::Component::SafePointer<juce::Component> target) {
        // An embedded popup can take accessibility focus while the editor
        // keeps keyboard focus. Restore both after dismissal when appropriate.
        if(target)juce::MessageManager::callAsync([target]{
            if(!target||!target->isShowing()||!target->isEnabled()||target->isCurrentlyBlockedByAnotherModalComponent())return;
            if(const auto* focused=getCurrentlyFocusedComponent();focused&&focused!=target.getComponent())return;
            const auto* peer=target->getPeer();
            if(!peer||!peer->isFocused())return;
            if(!target->hasKeyboardFocus(false))target->grabKeyboardFocus();
            if(target&&target->hasKeyboardFocus(false))
                if(auto* accessibility=target->getAccessibilityHandler())accessibility->grabFocus();
        });
    }
    void menuBarActivated(bool active) override {
        if(active)menuReturnFocus=focusBeforeMenu();
        else restoreMenuFocus(std::exchange(menuReturnFocus,nullptr));
    }
    juce::ApplicationCommandTarget* getNextCommandTarget() override { return nullptr; }
    void getAllCommands(juce::Array<juce::CommandID>& list) override {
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
#if JUCE_MAC
        list.add(toggleMainFullScreen);
#endif
        for(const auto& view : viewCommands)list.add(view.id);
        for(int row=0;row<desktop::SecondaryToolbar::shortcutRows;++row)list.add(firstSecondaryShortcut+row);
    }
    void getCommandInfo(juce::CommandID id,juce::ApplicationCommandInfo& info) override {
        if(isSecondaryShortcut(id)){
            const auto row=static_cast<std::size_t>(id-firstSecondaryShortcut);
            const auto title=ui("Play / Stop Secondary %s",juce::String(static_cast<int>(row)+1));
            info.setInfo(title,title,"Transport",0);
            const auto slot=secondaryEngineSlot(row);
            info.setActive(secondaryTools.isShowing()&&row<static_cast<std::size_t>(secondaryTools.rowCount())&&
                (slot?!secondarySlots[*slot].stopping:canStartSecondary(row)));
            info.addDefaultKeypress('1'+static_cast<int>(row),juce::ModifierKeys::ctrlModifier|juce::ModifierKeys::altModifier);
            return;
        }
        if(const auto* view=findViewCommand(id)){
            const auto label=ui(view->label);
            info.setInfo(label,label,"View",0);
            info.setActive(view->preference!=nullptr&&viewFeatureEnabled(view->id));
            info.setTicked(id==showPropertySheet?propertiesVisible():viewVisible(*view));
            if(id==showPropertySheet)info.addDefaultKeypress(juce::KeyPress::F11Key,0);
            if(id==treeToggle)info.addDefaultKeypress(juce::KeyPress::F11Key,juce::ModifierKeys::shiftModifier);
            return;
        }
        const auto d = target(); const bool text = dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr;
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
            if(id==editCut)info.addDefaultKeypress('x',juce::ModifierKeys::commandModifier);
            if(id==editCopy)info.addDefaultKeypress('c',juce::ModifierKeys::commandModifier);
            if(id==editPaste)info.addDefaultKeypress('v',juce::ModifierKeys::commandModifier);
            if(id==editPasteOverwrite)info.addDefaultKeypress('v',juce::ModifierKeys::commandModifier|juce::ModifierKeys::shiftModifier);
            if(id==editSelectAll)info.addDefaultKeypress('a',juce::ModifierKeys::commandModifier);
            if(id==editDelete){info.addDefaultKeypress(juce::KeyPress::deleteKey,0);info.addDefaultKeypress(juce::KeyPress::backspaceKey,0);}
            if(id==editCut)info.addDefaultKeypress('x',juce::ModifierKeys::ctrlModifier);
            if(id==editCopy)info.addDefaultKeypress('c',juce::ModifierKeys::ctrlModifier);
            if(id==editPaste)info.addDefaultKeypress('v',juce::ModifierKeys::ctrlModifier);
            if(id==editSelectAll)info.addDefaultKeypress('a',juce::ModifierKeys::ctrlModifier);
            if(id==editQuantizeNotes)info.addDefaultKeypress('q',juce::ModifierKeys::ctrlModifier);
            if(id==editVelocity)info.addDefaultKeypress('l',juce::ModifierKeys::ctrlModifier);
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
            case newProject:title="New Project...";info.addDefaultKeypress('n',juce::ModifierKeys::commandModifier|juce::ModifierKeys::shiftModifier);break;
            case openProject:title="Open Project...";break;
            case saveProject:title="Save Project";info.addDefaultKeypress('s',juce::ModifierKeys::commandModifier|juce::ModifierKeys::shiftModifier);break;
            case closeProject:title=projectOpen?ui("Close Project %s",juce::String(projectSession->name())):ui("Close Project");break;
            case cascade:title="Cascade";break;
            case tile:title="Tile Horizontally";break;
            case tileVertically:title="Tile Vertically";break;
            case minimiseChild:title="Minimise Child";break;
            case resizeChild:title=workspace.isMaximised()?"Restore Child":"Maximise Child";break;
            case closeChild:title="Close Child";info.addDefaultKeypress(juce::KeyPress::F4Key,juce::ModifierKeys::ctrlModifier);break;
            case nextChild:title="Next Window";info.addDefaultKeypress(juce::KeyPress::F6Key,juce::ModifierKeys::ctrlModifier);break;
            case closeAll:title="Close All";break;
            case newFile:title="New Files...";info.addDefaultKeypress('n',juce::ModifierKeys::commandModifier);break;
            case editAddTracks:
                title="Add Track(s)...";
                info.addDefaultKeypress(juce::KeyPress::insertKey,juce::ModifierKeys::ctrlModifier);
                info.addDefaultKeypress('t',juce::ModifierKeys::commandModifier|juce::ModifierKeys::shiftModifier);
                break;
            case editAddSequencePart:
                title=currentView()&&currentView()->selectedPatternPart()?"Add Pattern Part(s)...":"Add Sequence Part(s)...";
                info.addDefaultKeypress(juce::KeyPress::insertKey,juce::ModifierKeys::ctrlModifier|juce::ModifierKeys::shiftModifier);
                break;
            case editInsertNote:title="Insert Note";break;
            case openFile:title="Open...";info.addDefaultKeypress('o',juce::ModifierKeys::commandModifier);break;
            case insertProjectFiles:title="Insert Files into Project...";info.addDefaultKeypress('i',juce::ModifierKeys::ctrlModifier);break;
            case importMidiFile:title="Import MIDI File...";info.addDefaultKeypress('i',juce::ModifierKeys::commandModifier);break;
            case importWaveFile:title="Import Wave File...";break;
            case exportMidiFile:title="Export MIDI File...";info.addDefaultKeypress('e',juce::ModifierKeys::commandModifier|juce::ModifierKeys::shiftModifier);break;
            case exportAudioFile:title="Export Audio...";info.addDefaultKeypress('e',juce::ModifierKeys::commandModifier|juce::ModifierKeys::altModifier);break;
            case saveFile:title="Save File";info.addDefaultKeypress('s',juce::ModifierKeys::commandModifier);break;
            case saveAs:title="Save As...";info.addDefaultKeypress('s',juce::ModifierKeys::commandModifier|juce::ModifierKeys::altModifier);break;
            case runtimeSaveAs:title="Runtime Save As...";break;
            case undo:
                title=historyDocument&&!historyDocument->undoLabel().empty()
                    ?ui("Undo %s",juce::String(std::string(historyDocument->undoLabel()))):ui("Undo");
                info.addDefaultKeypress('z',juce::ModifierKeys::commandModifier);
                info.addDefaultKeypress('z',juce::ModifierKeys::ctrlModifier);
                break;
            case redo:
                title=historyDocument&&!historyDocument->redoLabel().empty()
                    ?ui("Redo %s",juce::String(std::string(historyDocument->redoLabel()))):ui("Redo");
                info.addDefaultKeypress('z',juce::ModifierKeys::commandModifier|juce::ModifierKeys::shiftModifier);
                info.addDefaultKeypress('y',juce::ModifierKeys::ctrlModifier);
                break;
            case play:title="Play / Stop";info.addDefaultKeypress(juce::KeyPress::spaceKey,0);break;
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
                info.addDefaultKeypress(',',juce::ModifierKeys::commandModifier);
                break;
            case recordMidi:title="Record MIDI";info.addDefaultKeypress('r',juce::ModifierKeys::ctrlModifier);break;
            case panic:title="Panic (All Notes Off)";info.addDefaultKeypress(juce::KeyPress::escapeKey,0);break;
            case zoomIn:title="Zoom In";break;
            case zoomOut:title="Zoom Out";break;
#if JUCE_MAC
            case toggleMainFullScreen: {
                const auto window = desktop::appKitWindowStatus(*this);
                title = window && window->fullScreen ? "Exit Full Screen" : "Enter Full Screen";
                info.addDefaultKeypress('f', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::commandModifier);
                const auto label = ui(title);
                info.setInfo(label, label, "Producer", 0);
                info.setActive(window && !window->minimised && getCurrentlyModalComponent() == nullptr);
                return;
            }
#endif
            case closeDocument:title="Close";info.addDefaultKeypress('w',juce::ModifierKeys::commandModifier);break;
            case quit:title="Quit";info.addDefaultKeypress('q',juce::ModifierKeys::commandModifier);break;
            case helpContents:title="Contents";break;
            case helpContext:title="Context Help";info.addDefaultKeypress(juce::KeyPress::F1Key,0);break;
            case about:title="About DirectMusic Producer...";break;
            default:break;
        }
        const auto* graphHistory=(id==undo||id==redo)?dynamic_cast<ToolGraphEditor*>(workspace.getActiveDocument()):nullptr;
        // Flashing the Edit menu would take keyboard focus from the PChannel Group list.
        const auto flags=graphHistory&&graphHistory->hasPChannelGroupFocus()
            ?juce::ApplicationCommandInfo::dontTriggerVisualFeedback:0;
        const auto label=ui(title);
        info.setInfo(label,label,"Producer",flags);
        if(id==saveProject||id==closeProject||id==insertProjectFiles)info.setActive(projectOpen);
        if(id==saveFile||id==saveAs) info.setActive(saveTarget()!=nullptr);
        if(id==closeDocument)info.setActive(workspace.getActiveDocument()!=nullptr||propertiesHasFocus()||messagesHaveFocus()||helpHasFocus());
        if(id==minimiseChild||id==resizeChild||id==closeChild||id==nextChild)info.setActive(workspace.getActiveDocument()!=nullptr);
        if(id==zoomIn||id==zoomOut){
            const auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument());
            const auto* wave=dynamic_cast<WaveEditor*>(workspace.getActiveDocument());
            info.setActive((dls&&dls->canZoomWave(id==zoomIn))||(wave&&wave->canZoom(id==zoomIn))||
                (currentView()&&currentView()->document->kind()==dm::Kind::segment));
        }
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
        if(id==stop)info.setActive(audio.playing()||audio.auditioning()||hasSecondaries()||pendingScriptPrimary.has_value());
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
    bool perform(const InvocationInfo& invocation) override {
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
                        juce::ApplicationCommandInfo info(id);
                        getCommandInfo(id,info);
                        if((info.flags&juce::ApplicationCommandInfo::isDisabled)==0)treeClipboard.reset();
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
#if JUCE_MAC
            case toggleMainFullScreen:return desktop::toggleAppKitWindowFullScreen(*this);
#endif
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
                        &&invocation.invocationMethod==juce::ApplicationCommandTarget::InvocationInfo::fromKeyPress)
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
                transportTools.audioPath.showPopup();
                break;
            case saveFile:save(false);break;
            case saveAs:save(true);break;
            case runtimeSaveAs:if(const auto owner=saveTarget())exportRuntimeDocument(owner);break;
            case undo:if(flushScripts()){
                if(projectPropertiesSelected){if(projectSession->undoProjectEdit()){restoreProjectInstruments();refresh();}break;}
                const auto document=target();
                const auto label=document?std::string_view(document->undoLabel()):std::string_view{};
                const auto* focused=juce::Component::getCurrentlyFocusedComponent();
                // A playback control keeps the cut pending until focus returns to editing.
                if(label==Timeline::cutSegmentTriggerLabel&&invocation.invocationMethod==InvocationInfo::fromKeyPress&&
                    (focused==&fromStartButton||focused==&playButton||focused==&stopButton||
                     focused==&stopBeatButton||focused==&stopMeasureButton||focused==&transportTransition))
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
            case quit:juce::JUCEApplication::getInstance()->systemRequestedQuit();break;
            case about:juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,"DirectMusic Producer","macOS reconstruction\nC++20 / JUCE 9\nOriginal-style authoring, under development.");break;
            default:return false;
        }
        commands.commandStatusChanged(); return true;
    }
    bool keyPressed(const juce::KeyPress& key) override {
#if JUCE_MAC
        if(key==juce::KeyPress('E',juce::ModifierKeys::commandModifier,0)&&getCurrentlyModalComponent()==nullptr&&
            dynamic_cast<juce::TextEditor*>(getCurrentlyFocusedComponent())==nullptr){
            menu.showMenu(inWindowMenuModel.getMenuBarNames().indexOf(ui("Edit")));
            return true;
        }
#endif
        if(!key.isKeyCode(juce::KeyPress::tabKey)||
            key.getModifiers()!=juce::ModifierKeys::ctrlModifier||getCurrentlyModalComponent()!=nullptr)return false;
        return activateNextChild();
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
    juce::PopupMenu createChildWindowMenu() {
        juce::PopupMenu popup;
        if (!workspace.isMaximised() || workspace.getActiveDocument() == nullptr) return popup;
        using Item = juce::PopupMenu::Item;
        using Window = juce::DocumentWindow;
        popup.setLookAndFeel(&childWindowMenuLook);
        const auto addCommand = [this, &popup](Item item) {
            item.commandManager = &commands;
            popup.addItem(std::move(item));
        };
        addCommand(Item{ui("Restore")}.setID(resizeChild)
            .setImage(ProducerLook::createWindowControlIcon(Window::maximiseButton, true)));
        popup.addItem(1,ui("Move"),false);
        popup.addItem(2,ui("Size"),false);
        addCommand(Item{ui("Minimise")}.setID(minimiseChild)
            .setImage(ProducerLook::createWindowControlIcon(Window::minimiseButton)));
        popup.addItem(Item{ui("Maximise")}.setID(3).setEnabled(false)
            .setImage(ProducerLook::createWindowControlIcon(Window::maximiseButton, false, false)));
        popup.addSeparator();
        auto close = Item{ui("Close")}.setID(closeChild)
            .setImage(ProducerLook::createWindowControlIcon(Window::closeButton));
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
        if (workspace.isMaximised() && look.setChildWindowGlyph(activeChildGlyph()))
            menu.repaint(0, 0, childWindowMenuWidth, menu.getHeight());
    }
    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "Main workspace background", [](juce::Graphics& g) {
            g.fillAll(juce::Colour(0xffeeeeee));
        });
        for(const auto& row:toolbarRows){
            desktop::paintClassicControl(output, row, "Toolbar row bevels", [&](juce::Graphics& g) {
                const auto right=static_cast<float>(row.getRight());
                g.setColour(juce::Colour(0xfffafafa));
                g.drawHorizontalLine(row.getY(),0,right);
                g.setColour(juce::Colour(0xffadadad));
                g.drawHorizontalLine(row.getBottom()-1,0,right);
                g.drawVerticalLine(row.getRight()-1,static_cast<float>(row.getY()),static_cast<float>(row.getBottom()));
            });
        }
        if(status.isVisible()){
            const juce::Rectangle<int> edge{0,statusBarEdge(),getWidth(),1};
            desktop::paintClassicControl(output, edge, "Status bar edge", [&](juce::Graphics& g) {
                g.setColour(juce::Colour(0xff808080));
                g.fillRect(edge);
            });
            for(const auto* field:{&noteStatus,&elapsedStatus,&offsetStatus,&bandMixStatus}){
                if(!field->isVisible()||field->getBounds().isEmpty())continue;
                const auto bounds=field->getBounds();
                drawProducerInsetTextFrame(output,bounds,true);
                const auto highlight = bounds.withLeft(bounds.getRight()-1).withTrimmedTop(1);
                desktop::paintClassicControl(output, highlight, "Status bar field edge", [&](juce::Graphics& g) {
                    g.setColour(juce::Colours::white);
                    g.fillRect(highlight);
                });
            }
        }
    }
    void paintOverChildren(juce::Graphics& output) override {
        const auto guide = treeDivider.previewBounds();
        if (guide.isEmpty() && toolbarDockPreview.isEmpty() && projectTreeDockPreview.isEmpty()) return;
        const juce::Graphics::ScopedSaveState saved(output);
        // The native workspace owns the portion over its child document views.
        if (workspace.usesNativeDocumentViews()) output.excludeClipRegion(workspace.getBounds());
        for (const auto preview : {toolbarDockPreview, projectTreeDockPreview}) {
            if (preview.isEmpty()) continue;
            const auto border = dockGuideBounds(preview);
            desktop::paintClassicControl(output, border, "Dock target guide", [&](juce::Graphics& g) {
                drawDockTarget(g, border);
            });
        }
        const auto clip = guide.getIntersection(output.getClipBounds());
        if (clip.isEmpty()) return;
        desktop::paintClassicControl(output, clip, "Project Tree divider guide", [&](juce::Graphics& g) {
            drawTreeDividerGuide(g, guide);
        });
    }
    void resized() override {
        const bool hasMaximisedChild=workspace.isMaximised();
        menu.setBounds(0,0,getWidth(),20);
        for(std::size_t i=0;i<childControls.size();++i){
            childControls[i]->setVisible(hasMaximisedChild);
            childControls[i]->setBounds(getWidth()-62+static_cast<int>(i)*20,(menu.getHeight()-16)/2,18,16);
        }
        int y=menu.getBottom();
        toolbarRows.clear();
        constexpr int iconWidth=20;
        const bool verticalEnabled=applicationSettings.verticalEnabled;
        standardDock.layoutControls({{newButton,iconWidth},{openButton,iconWidth},{insertFilesButton,iconWidth},
            {saveAsButton,iconWidth,6,true},{saveButton,iconWidth},{treeButton,iconWidth,6,true},
            {tileWindows,iconWidth,6,true},{tileVerticalWindows,iconWidth},
            {verticalSegmentButton,verticalEnabled?62:0,6,true},
            {verticalPlayback,verticalEnabled?108:0,2,false,ProducerToolbarComboBox::height},
            {settingsButton,iconWidth,6,true}});
        const int boundaryStopWidth=projectOpen?38:0;
        workspaceDock.layoutControls({{propertiesButton,iconWidth},{cascadeWindows,iconWidth,6,true},
            {zoomInButton,iconWidth},{zoomOutButton,iconWidth},
            {stopBeatButton,boundaryStopWidth,6,true},{stopMeasureButton,boundaryStopWidth},{panicButton,projectOpen?39:0},
            {stopButton,showAuxiliaryStop?iconWidth:0,projectOpen?0:6,!projectOpen}});
        transportDock.layoutControls({{primary,153,0,false,ProducerToolbarComboBox::height},
            {fromStartButton,iconWidth,6,true},{playButton,iconWidth},{recordButton,iconWidth},
            {transportTransition,iconWidth,6,true},{currentTempoBox,64,6,true},{tempoModifierButton,61}});
        bookmarksDock.layoutControls({{bookmarkList,145,0,false,ProducerToolbarComboBox::height},
            {bookmarkAdd,iconWidth,6,true},
            {bookmarkDelete,iconWidth},{bookmarkDeleteAll,iconWidth}});
        exportDock.layoutControls({{waveCaptureName,102},{waveCaptureBrowse,28,2,true},
            {waveCaptureButton,iconWidth},{midiCaptureName,102,6,true},{midiCaptureBrowse,28,2,true},
            {midiCaptureButton,iconWidth},{midiCaptureCancel,midiCapture?132:0}});
        transportOptionsDock.setContentWidth(TransportOptionsToolbar::contentWidth);
        outputDock.setContentWidth(outputTools.dockedWidth());
        secondaryDock.setContentWidth(secondaryTools.dockedWidth());
        synthDock.setContentWidth(SynthStatusToolbar::contentWidth);
        dlsConditionsDock.setContentWidth(276);
        sequenceDock.setContentWidth(Timeline::sequenceToolbarWidth);
        const auto bars=dockBars();
        for(std::size_t i=0;i<bars.size();++i){
            const bool visible=toolbarVisible(i);
            bars[i]->setVisible(visible);
            if(auto* window=toolbarWindows[i].get()){
                window->setVisible(visible);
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
        auto tempoBounds=currentTempoBox.getLocalBounds();
        auto tempoButtons=tempoBounds.removeFromRight(16).reduced(0,1);
        currentTempo.setBounds(tempoBounds);
        currentTempoUp.setBounds(tempoButtons.removeFromTop(tempoButtons.getHeight()/2));
        currentTempoDown.setBounds(tempoButtons);
        placeToolbar(y,exportJob!=nullptr,{{exportProgress,224},{cancelExport,106}});
        const bool treeVisible=viewVisible(treeToggle),statusVisible=viewVisible(statusBar);
        const bool treeDocked = treeVisible && !projectTreeWindow;
        const int paneWidth = treeDocked ? preferredTreeDockWidth() : 0;
        const int left = projectTreeOnRight ? 0 : paneWidth;
        const auto bottom=statusBarEdge();
        lowerDockStart=applyDockLayout(true,bottom);
        const int height=std::max(0,lowerDockStart-y);
        tree.setVisible(treeVisible);
        if (projectTreeWindow) projectTreeWindow->setVisible(treeVisible);
        treeDivider.setVisible(treeDocked);
        treeDockHandle.setVisible(treeDocked);
        treeFrame.setVisible(treeDocked);
        if (treeDocked) {
            constexpr int bevel = ProjectTreeDockHandle::thickness;
            const int paneLeft = projectTreeOnRight ? getWidth() - paneWidth : 0;
            juce::Rectangle<int> panel(paneLeft, y + bevel, paneWidth, std::max(0, height - 2 * bevel));
            treeDivider.setPaneWidth(paneWidth, maximumTreeWidth(), projectTreeOnRight);
            if (projectTreeOnRight) {
                treeDivider.setBounds(panel.removeFromLeft(ProjectTreeDivider::thickness));
                // Leave the native window resize edge outside the Tree grip.
                panel.removeFromRight(ProjectTreeDockHandle::resizeInset);
                treeDockHandle.setBounds(panel.removeFromRight(bevel));
            } else {
                treeDivider.setBounds(panel.removeFromRight(ProjectTreeDivider::thickness));
                panel.removeFromLeft(bevel);
                treeDockHandle.setBounds(panel.withY(y).withHeight(bevel));
            }
            tree.setBounds(panel);
            treeFrame.setBounds(panel.isEmpty() ? juce::Rectangle<int>{} : panel.expanded(1));
        }
        const auto workspaceWidth=std::max(0,getWidth()-paneWidth);
        const auto stripHeight=std::min(height,workspace.minimisedBarHeight(workspaceWidth));
        workspace.setBounds(left,y,workspaceWidth,height-stripHeight);
        updateWorkspaceDragOverlay();
        workspace.layoutMinimisedBar({left,y+height-stripHeight,workspaceWidth,stripHeight});
        auto statusArea=getLocalBounds().removeFromBottom(statusBarHeight).reduced(4,2);
        const auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument());
        const auto* wave=dynamic_cast<WaveEditor*>(workspace.getActiveDocument());
        const bool waveView=(dls&&dls->openedPoolWave())||wave;
        const bool showDocumentStatus=statusVisible&&!projectWasClosed&&!workspaceIsIdle();
        if(!projectWasClosed){
            const int positionWidth=japaneseUI?std::max(166,juce::GlyphArrangement::getStringWidthInt(
                offsetStatus.getFont(),ui("Offset %s","-00:00:00.000"))+10):166;
            constexpr int preferredNoteWidth=118;
            constexpr int minimumStatusWidth=120;
            constexpr int fieldGap=2;
            const auto availableFieldWidth=[&]{
                return std::max(0,statusArea.getWidth()-minimumStatusWidth-fieldGap);
            };
            const auto placeField=[&](juce::Label& field,int width){
                field.setBounds(statusArea.removeFromRight(width));
                if(width>0)statusArea.removeFromRight(fieldGap);
            };
            const int preferredOffsetWidth=wave&&wave->showsSelectionStatus()?510:waveView?226:positionWidth;
            placeField(offsetStatus,std::min(preferredOffsetWidth,availableFieldWidth()));
            bandMixStatus.setBounds(offsetStatus.getBounds());
            const int preferredElapsedWidth=waveView?88:positionWidth;
            placeField(elapsedStatus,availableFieldWidth()>=preferredElapsedWidth?preferredElapsedWidth:0);
            placeField(noteStatus,availableFieldWidth()>=preferredNoteWidth?preferredNoteWidth:0);
        }
        offsetStatus.setVisible(showDocumentStatus&&!offsetStatus.getBounds().isEmpty());
        elapsedStatus.setVisible(showDocumentStatus&&!elapsedStatus.getBounds().isEmpty());
        noteStatus.setVisible(showDocumentStatus&&!noteStatus.getBounds().isEmpty()&&noteStatus.getText().isNotEmpty());
        status.setVisible(statusVisible);status.setBounds(statusArea);repaint();
    }
private:
    std::unique_ptr<juce::PropertiesFile> viewSettings;
    desktop::ApplicationSettings applicationSettings;
    const bool japaneseUI;
    std::unique_ptr<desktop::ApplicationSettingsWindow> settingsWindow;
    juce::Component::SafePointer<juce::Component> settingsReturnFocus;
    juce::RecentlyOpenedFilesList recentProjects;

    juce::String ui(juce::StringRef english) const { return desktop::applicationText(japaneseUI,english); }
    juce::String ui(juce::StringRef english,const juce::String& value) const {
        return ui(english).replaceFirstOccurrenceOf("%s",value);
    }
    void rememberSettingsWindowState() {
        viewSettings->setValue("application-settings-window",settingsWindow->getWindowStateAsString());
    }
    void showApplicationSettings() {
        if(!settingsWindow){
            settingsWindow=std::make_unique<desktop::ApplicationSettingsWindow>(
                *this,commands,midiOptions,applicationSettings,japaneseUI);
            if(const auto state=viewSettings->getValue("application-settings-window");state.isNotEmpty()){
                // Restore placement while allowing for the title bar used by this build.
                const auto size=settingsWindow->getLocalBounds();
                settingsWindow->restoreWindowStateFromString(state);
                settingsWindow->setSize(size.getWidth(),size.getHeight());
            }
            settingsWindow->onClose=[this]{
                rememberSettingsWindowState();
                restoreMenuFocus(std::exchange(settingsReturnFocus,nullptr));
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
                menuItemsChanged();
                inWindowMenuModel.menuItemsChanged();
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

    int projectTreeDockGripX(juce::Point<int> start, int width) const {
        const int paneLeft = projectTreeOnRight ? getWidth() - width : 0;
        return getLocalPoint(nullptr, start).x - paneLeft;
    }

    std::optional<bool> projectTreeDockSide(juce::Point<int> screen, int gripX, int width) const {
        const auto position = getLocalPoint(nullptr, screen);
        const int paneLeft = position.x - gripX;
        constexpr int edgeTolerance = 4;
        if (position.x >= 0 && position.x < getWidth()
            && position.y >= workspace.getY() && position.y < lowerDockStart) {
            if (position.x < getWidth() / 2 && paneLeft <= edgeTolerance) return false;
            if (position.x >= getWidth() / 2 && paneLeft + width >= getWidth() - edgeTolerance) return true;
        }
        return std::nullopt;
    }

    void showProjectTreeDockPreview(juce::Point<int> screen, int gripX, int width) {
        juce::Rectangle<int> area;
        if (const auto right = projectTreeDockSide(screen, gripX, width)) {
            const int dockWidth = preferredTreeDockWidth();
            area = { *right ? getWidth() - dockWidth : 0, workspace.getY(),
                     dockWidth, lowerDockStart - workspace.getY() };
        }
        setDockPreview(projectTreeDockPreview, area);
    }

    void dockProjectTree(bool right) {
        if (!projectTreeWindow && projectTreeOnRight == right) return;
        const auto focus = juce::Component::SafePointer<juce::Component>(getCurrentlyFocusedComponent());
        const bool treeHadFocus = tree.hasKeyboardFocus(true);
        const bool windowHadFocus = projectTreeWindow && projectTreeWindow->hasKeyboardFocus(true);
        if (projectTreeWindow) {
            projectTreeWindow.reset();
            addChildComponent(tree);
        }
        projectTreeOnRight = right;
        viewSettings->setValue("project-tree-dock-right", right);
        resized();
        if (treeHadFocus) tree.grabKeyboardFocus();
        else if (focus && focus->isShowing()) focus->grabKeyboardFocus();
        else if (windowHadFocus) restoreEditorFocus(false);
    }

    void moveProjectTree(juce::Point<int> screen, int gripX, int width) {
        if (const auto right = projectTreeDockSide(screen, gripX, width)) {
            dockProjectTree(*right);
            return;
        }
        if (projectTreeWindow) {
            projectTreeWindow->constrainToDisplay();
            return;
        }
        const auto focus = juce::Component::SafePointer<juce::Component>(getCurrentlyFocusedComponent());
        const bool treeHadFocus = tree.hasKeyboardFocus(true);
        const auto contentOrigin = desktop::FloatingStatusWindow::contentOrigin();
        projectTreeWindow = std::make_unique<FloatingProjectTreeWindow>(*this, "Project Tree", tree,
            screen, width - 2 * contentOrigin.x, [](int) { return projectTreeFloatingContentHeight; },
            juce::Point<int>{gripX, projectTreeTitleGripY});
        auto& window = *projectTreeWindow;
        window.preserveFocusOnTitleDrag();
        window.addKeyListener(commands.getKeyMappings());
        window.titleDragged = [this, &window, contentOrigin](auto position, int gripXInContent, int) {
            showProjectTreeDockPreview(position, gripXInContent + contentOrigin.x, window.getWidth());
        };
        window.titleDragEnded = [this] { setDockPreview(projectTreeDockPreview, {}); };
        const auto safe = juce::Component::SafePointer<Main>(this);
        const auto floating = juce::Component::SafePointer<desktop::FloatingStatusWindow>(&window);
        window.titleDrop = [safe, floating, contentOrigin](auto release, int gripXInContent, int) {
            juce::MessageManager::callAsync([safe, floating, release, gripXInContent, contentOrigin] {
                if (safe && floating)
                    safe->moveProjectTree(release, gripXInContent + contentOrigin.x, floating->getWidth());
            });
        };
        window.hide = [this] { setViewVisible(treeToggle, false); };
        resized();
        window.toFront(treeHadFocus);
        if (treeHadFocus) tree.grabKeyboardFocus();
        else if (focus && focus->isShowing() && !focus->hasKeyboardFocus(false)) focus->grabKeyboardFocus();
    }

    void closeActiveEditor() {
        if(auto* editor=workspace.getActiveDocument())workspace.closeDocumentAsync(editor,true,{});
    }
    void updateWindowTitle() {
        auto* owner=getTopLevelComponent();
        if(owner==this)return;
        juce::String title="DirectMusic Producer";
        if(auto* editor=dynamic_cast<DocumentEditor*>(workspace.getActiveDocument())){
            if(workspace.isMaximised())title+=" - ["+juce::String(editor->title())+"]";
            else title+=" - "+documentFileName(*editor->document);
        }
        owner->setName(title);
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
            && (tree.hasKeyboardFocus(true) || treeDivider.hasKeyboardFocus(false)
                || (projectTreeWindow && (projectTreeWindow->isActiveWindow() || projectTreeWindow->hasKeyboardFocus(true))));
        if(id==synthStatus&&visible&&!viewVisible(synthStatus))synthTools.cpu.setText({},juce::dontSendNotification);
        viewSettings->setValue(findViewCommand(id)->preference,visible);
        if(id!=showPropertySheet){
            resized();
            if(hidingFocusedTree)restoreEditorFocus(false);
        }else if(visible){
            refreshProperties();
            if(activate&&propertiesWindow&&propertiesWindow->isVisible()){
                propertiesWindow->activate();
                if(containerReferenceProperties.content&&
                   propertiesWindow->getContentComponent()==containerReferenceProperties.content.get())
                    containerReferenceProperties.content->grabKeyboardFocus();
                else if(scriptRoutineProperties.view)scriptRoutineProperties.content->grabKeyboardFocus();
                else if(propertiesWindow->layout!=PropertiesWindow::Layout::chordConnection&&
                   propertiesWindow->layout!=PropertiesWindow::Layout::chordMap&&
                   !propertySheet.segmentTriggerView())
                    propertySheet.focusInitialProperty();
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
                if(std::exchange(restoreMotifTreeFocus,false)&&tree.isShowing()&&tree.getSelectedItem(0)){
                    if(auto* owner=dynamic_cast<juce::TopLevelWindow*>(getTopLevelComponent()))owner->toFront(true);
                    tree.grabKeyboardFocus();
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
            &&(propertiesWindow->isActiveWindow()||propertiesWindow->hasKeyboardFocus(true));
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
            case PropertiesWindow::Layout::signpostGroup:return "signpost-group-properties-window";
            case PropertiesWindow::Layout::segmentLoop:return "segment-loop-properties-window";
            case PropertiesWindow::Layout::groove:return "groove-level-properties-window";
            case PropertiesWindow::Layout::marker:return "marker-properties-window";
            case PropertiesWindow::Layout::lyric:return "lyric-properties-window";
            case PropertiesWindow::Layout::parameterTrack:return "parameter-track-properties-window";
            case PropertiesWindow::Layout::parameterCurve:return "parameter-curve-properties-window";
            case PropertiesWindow::Layout::embeddedAudioPath:return "embedded-audio-path-properties-window";
            case PropertiesWindow::Layout::segmentTrigger:return "segment-trigger-properties-window";
            case PropertiesWindow::Layout::scriptRoutine:return "script-routine-properties-window";
            case PropertiesWindow::Layout::scriptTrack:return "script-track-properties-window";
            default:return "properties-window";
        }
    }
    void rememberPropertiesBounds() {
        viewSettings->setValue(propertiesBoundsPreference(),propertiesWindow->geometryState());
    }
    juce::Component& bindSegmentTriggerProperties(Timeline& view) {
        const auto address=view.selectedSegmentRefAddress();
        const auto revision=view.document->revision();
        auto& binding=triggerProperties;
        if(binding.content&&binding.view.getComponent()==&view&&binding.address==address&&
            ((binding.revision==revision&&binding.choicesRevision==triggerChoicesRevision)||binding.committing))return *binding.content;
        const bool replacingVisibleForm=binding.content&&propertiesWindow->isVisible()&&
            propertiesWindow->getContentComponent()==binding.content.get();
        auto safe=juce::Component::SafePointer<Timeline>(&view);
        const auto meter=dm::trackMeter(view.document->segment(),view.selectedSegmentRefTrack()->index);
        std::unique_ptr<juce::TabbedComponent> content;
        if(address){
            auto [segments,styles]=segmentTriggerSources(*view.document,true);
            auto selected=*view.selectedSegmentRef();
            if(selected.reference&&view.document->projectFileId()&&selected.reference->projectFileId()&&
               !(selected.itemFlags&dm::triggerMotif)){
                if(const auto target=projectSession->segmentTriggerTarget(*view.document,selected))
                    selected.reference=projectSession->segmentTriggerReferenceFor(*view.document,*target,*selected.reference);
                else selected.reference.reset();
            }
            content=desktop::SegmentTriggerDialog::modelessEditor(std::move(selected),
                meter,std::move(segments),std::move(styles),[this,safe,address](const auto& event){
                    auto& binding=triggerProperties;
                    if(!safe||binding.view!=safe||safe->selectedSegmentRefAddress()!=address||
                        safe->document->revision()!=binding.revision||binding.committing)return;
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
                },[this](const auto& message){error(message.toStdString());});
        }else content=desktop::SegmentTriggerDialog::modelessEmpty(meter);
        if(replacingVisibleForm)content->setCurrentTabIndex(binding.content->getCurrentTabIndex(),false);
        binding.view=safe;
        binding.address=address;
        binding.revision=revision;
        binding.choicesRevision=triggerChoicesRevision;
        const juce::ScopedValueSetter guard(binding.committing,true);
        propertiesWindow->display(*content,false);
        binding.content=std::move(content);
        return *binding.content;
    }
    juce::Component& bindScriptRoutineProperties(Timeline& view) {
        auto& binding=scriptRoutineProperties;
        const auto track=view.selectedScriptTrack()->index;
        const auto address=view.selectedScriptCallAddress();
        const bool multiple=view.multipleScriptRoutinesSelected();
        const auto revision=view.document->revision();
        if(binding.content&&binding.view.getComponent()==&view&&binding.track==track&&
            binding.multiple==multiple&&(binding.committing||(binding.address==address&&binding.revision==revision)))
            return *binding.content;
        const auto safe=juce::Component::SafePointer<Timeline>(&view);
        const auto meter=dm::trackMeter(view.document->segment(),track);
        binding.view=nullptr;
        auto content=desktop::ScriptRoutineDialog::modelessEditor(view.selectedScriptCall(),multiple,meter,
            view.document->segment().length,
            address?scriptRoutineSources(*view.document,true):std::vector<desktop::ScriptSource>{},
            [this,safe](const auto& event){
                auto& binding=scriptRoutineProperties;
                if(!safe||!binding.address||binding.view!=safe||currentView()!=safe.getComponent()||
                    safe->selectedScriptCallAddress()!=binding.address||safe->document->revision()!=binding.revision||
                    binding.committing||!propertiesWindow||!propertiesWindow->isVisible())return false;
                const juce::ScopedValueSetter guard(binding.committing,true);
                safe->editScriptCall(event);
                if(safe){
                    binding.address=safe->selectedScriptCallAddress();
                    binding.revision=safe->document->revision();
                }
                return bool(safe);
            },[this](const auto& message){error(message,propertiesWindow.get());});
        propertiesWindow->display(*content,false);
        binding.content=std::move(content);
        binding.view=safe;
        binding.track=track;
        binding.address=address;
        binding.multiple=multiple;
        binding.revision=revision;
        return *binding.content;
    }
    juce::TabbedComponent& bindContainerReference(const std::shared_ptr<ProducerDocument>& owner,
                                                  std::size_t index,const dm::ContainedObject& item) {
        auto& binding=containerReferenceProperties;
        const auto revision=owner->revision();
        if(binding.content&&binding.owner.lock()==owner&&binding.index==index&&binding.revision==revision)
            return *binding.content;
        const auto tab=std::exchange(openContainerReferenceCache,false)?2:
            binding.content&&binding.owner.lock()==owner?binding.content->getCurrentTabIndex():0;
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
            [safe=juce::Component::SafePointer<Main>(this),owner=std::weak_ptr(owner),index,revision](bool keep){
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
                    }catch(const std::exception& e){safe->error(e.what(),safe->propertiesWindow.get());}
                });
            });
        pages->setWantsKeyboardFocus(true);
        propertiesWindow->display(*pages,false);
        binding.owner=owner;
        binding.index=index;
        binding.revision=revision;
        binding.content=std::move(pages);
        return *binding.content;
    }
    void showPropertiesWindow(bool noProperties=false,ChordMapEditor* connectionEditor=nullptr,
                              const std::shared_ptr<ProducerDocument>& chordMap={},
                              const producer::formats::Chunk* embeddedAudioPath=nullptr,
                              const dm::ContainedObject* containerReference=nullptr,
                              bool keepTabPosition=false) {
        if(!viewVisible(showPropertySheet)||!isShowing())return;
        const bool newWindow=!propertiesWindow;
        if(newWindow){
            propertiesWindow=std::make_unique<PropertiesWindow>(*this,propertySheet);
            propertiesWindow->geometryChanged=[this]{rememberPropertiesBounds();};
            propertiesWindow->closeRequested=[this]{setViewVisible(showPropertySheet,false);};
            propertiesWindow->addKeyListener(commands.getKeyMappings());
        }
        auto* triggerView=noProperties||containerReference?nullptr:propertySheet.segmentTriggerView();
        auto* scriptView=noProperties||connectionEditor||chordMap||embeddedAudioPath||containerReference?
            nullptr:propertySheet.scriptRoutineView();
        if(!scriptView)scriptRoutineProperties.view=nullptr;
        const auto* timeline=currentView();
        const bool emptyTriggerProperties=noProperties&&timeline&&timeline->showsEmptyPropertiesAfterSegmentTriggerUndo();
        const auto layout=containerReference?PropertiesWindow::Layout::normal
            :connectionEditor?PropertiesWindow::Layout::chordConnection
            :chordMap?PropertiesWindow::Layout::chordMap
            :embeddedAudioPath?PropertiesWindow::Layout::embeddedAudioPath
            :scriptView?PropertiesWindow::Layout::scriptRoutine
            :propertySheet.showsScriptTrackProperties()?PropertiesWindow::Layout::scriptTrack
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
            propertiesWindow->placeFor(getScreenBounds(),layout,viewSettings->getValue(
                keepCurveBounds?"parameter-curve-properties-window":propertiesBoundsPreference()),keepPosition);
        }
        auto& content=containerReference?static_cast<juce::Component&>(bindContainerReference(
                target(),propertyContainerMember->first,*containerReference))
            :connectionEditor?propertySheet.bindChordConnection(*connectionEditor)
            :chordMap?propertySheet.bindChordMap(chordMap)
            :embeddedAudioPath?propertySheet.bindEmbeddedAudioPath(*embeddedAudioPath,changedLayout)
            :scriptView?bindScriptRoutineProperties(*scriptView)
            :triggerView?bindSegmentTriggerProperties(*triggerView)
            :static_cast<juce::Component&>(propertySheet);
        propertiesWindow->display(content,noProperties);
        if(!triggerView)triggerProperties.view=nullptr;
        propertiesWindow->setName(containerReference?content.getName()
            :connectionEditor?TRANS("Connection Properties")
            :chordMap?ui("%s Chordmap Properties",juce::String(chordMap->name()))
            :embeddedAudioPath?ui("%s Audiopath Properties",juce::String(dm::documentName(*embeddedAudioPath)))
            :scriptView?TRANS("Script Routine Properties")
            :noProperties?TRANS("Properties"):propertySheet.windowTitle());
        if(!propertiesWindow->isVisible()){
            propertiesWindow->setShown(true);
            commands.commandStatusChanged();
        }
    }
    void arrangeChildWindows(desktop::Workspace::Arrangement arrangement) {
        workspace.arrange(arrangement);
        restoreEditorFocus(false);
    }
    void restoreEditorFocus(bool selectEditorProperties=true) {
        if(auto* owner=dynamic_cast<juce::TopLevelWindow*>(getTopLevelComponent()))owner->toFront(true);
        if(auto* editor=workspace.getActiveDocument()){
            if(selectEditorProperties)useEditorProperties();
            if(auto* timeline=dynamic_cast<Timeline*>(editor))timeline->focusEditor();
            else if(auto* pattern=dynamic_cast<PatternEditor*>(editor))pattern->focusEditor();
            else editor->grabKeyboardFocus();
        } else if(tree.isShowing())tree.grabKeyboardFocus();
        refreshProperties();
    }
    void activateWindowMenuEditor(juce::Component& target) {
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
    void restoreWindowFocus(juce::Component::SafePointer<juce::Component>& previous) {
        auto* focus=previous.getComponent();
        previous=nullptr;
        const auto* editor=workspace.getActiveDocument();
        if(focus&&focus->isShowing()&&(!workspace.containsFocus(focus)||editor==focus||(editor&&editor->isParentOf(focus)))){
            if(auto* owner=dynamic_cast<juce::TopLevelWindow*>(focus->getTopLevelComponent()))owner->toFront(false);
            focus->grabKeyboardFocus();
        }else restoreEditorFocus();
        commands.commandStatusChanged();
    }
    ScriptMessageWindow& scriptMessages() {
        if(!messageWindow){
            messageWindow=std::make_unique<ScriptMessageWindow>(*this);
            messageWindow->addKeyListener(commands.getKeyMappings());
            messageWindow->closed=[this]{restoreWindowFocus(messageFocus);};
        }
        return *messageWindow;
    }
    bool messagesHaveFocus() const {
        return messageWindow&&messageWindow->isVisible()
            &&(messageWindow->isActiveWindow()||messageWindow->hasKeyboardFocus(true));
    }
    void openScriptMessages() {
        auto& window=scriptMessages();
        auto* focus=juce::Component::getCurrentlyFocusedComponent();
        if(focus&&(isParentOf(focus)||workspace.containsFocus(focus)))messageFocus=focus;
        window.show();
        commands.commandStatusChanged();
    }
    bool helpHasFocus() const {
        return helpWindow&&helpWindow->isVisible()
            &&(helpWindow->isActiveWindow()||helpWindow->hasKeyboardFocus(true));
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
            try{helpWindow=std::make_unique<desktop::HelpWindow>(*this,japaneseUI);}
            catch(const std::exception& e){error(e.what());return;}
            helpWindow->closed=[this]{restoreHelpFocus();};
        }
        if(!helpHasFocus()){
            finishHelpFocusTransfer();
            helpFocus=juce::Component::getCurrentlyFocusedComponent();
            if(auto* editor=dynamic_cast<juce::TextEditor*>(helpFocus.getComponent())){
                helpTextFocus=editor;
                helpText=editor->getText();
                helpSelection=editor->getHighlightedRegion();
                editor->getProperties().set(desktop::helpFocusTransfer,true);
                if(editor->onFocusLost){
                    // JUCE posts the editor's focus-loss callback asynchronously.
                    // Suppress that notification once while Help takes focus.
                    const juce::Component::SafePointer<juce::TextEditor> safe(editor);
                    editor->onFocusLost=[safe,callback=std::move(editor->onFocusLost)]() mutable {
                        auto original=std::move(callback);
                        if(auto* field=safe.getComponent()){
                            const bool intoHelp=field->getProperties()[desktop::helpFocusTransfer];
                            field->onFocusLost=original;
                            if(!intoHelp)original();
                        }
                    };
                }
            }
        }
        helpWindow->show(topic);
    }
    void finishHelpFocusTransfer() {
        if(helpTextFocus)helpTextFocus->getProperties().remove(desktop::helpFocusTransfer);
        helpTextFocus=nullptr;
    }
    void restoreHelpFocus() {
        const auto editor=helpTextFocus;
        finishHelpFocusTransfer();
        restoreWindowFocus(helpFocus);
        if(editor&&editor->hasKeyboardFocus(false)&&editor->getText()==helpText)
            editor->setHighlightedRegion(helpSelection);
        helpText.clear();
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
        recentProjects.addFile(file);
        saveRecentProjects();
    }
    void saveRecentProjects() {
        const auto history=recentProjects.toString();
        if(history!=viewSettings->getValue("recent-projects")){
            viewSettings->setValue("recent-projects",history);
            menuItemsChanged();
            inWindowMenuModel.menuItemsChanged();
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
        auto& audioPathOptions = transportTools.audioPath;
        audioPathOptions.dismissList();
        audioPathOptions.clear(juce::dontSendNotification);
        transportAudioPathChoices.clear();
        auto selected=transportAudioPathPreset;
        const auto current=transportAudioPathDocument.lock();
        for(const auto& document:documents)if(document->kind()==dm::Kind::audioPath){
            const auto id=firstProjectAudioPath+static_cast<int>(transportAudioPathChoices.size());
            transportAudioPathChoices.push_back(document);
            const auto filename=juce::File(juce::String(document->path().string())).getFileName();
            const auto name=juce::String(document->name());
            audioPathOptions.addItem(filename.isEmpty()?name:filename+": "+name,id);
            if(document==current)selected=id;
        }
        if(selected<firstProjectAudioPath)transportAudioPathDocument.reset();
        for(std::size_t i=0;i<transportAudioPathNames.size();++i)
            audioPathOptions.addItem(transportAudioPathNames[i],1+static_cast<int>(i));
        audioPathOptions.setSelectedId(selected,juce::dontSendNotification);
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
    void rememberEditorView(juce::Component* editor) {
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
    void rememberClosedEditorView(juce::Component* editor) {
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
    using ToolbarBounds=std::array<juce::Rectangle<int>,toolbarCount>;
    DockableToolbar standardDock{"Standard Toolbar"},bookmarksDock{"Bookmarks",true},
        transportDock{"Transport Controls"},transportOptionsDock{"Transport Options"},
        outputDock{"Output Status"},secondaryDock{"Secondary Segment Toolbar"},synthDock{"Synth Status"},
        exportDock{"Wave/MIDI Export Toolbar",true},dlsConditionsDock{"DLS Conditions (Audition)"},
        workspaceDock{"Workspace Toolbar"},sequenceDock{"Sequence Toolbar"};
    std::array<std::unique_ptr<desktop::FloatingStatusWindow>,toolbarCount> toolbarWindows;
    ToolbarTooltip toolbarTooltip;
    ToolbarPositions toolbarDockPositions;
    std::unique_ptr<DockDragPreview> toolbarDragPreview;
    juce::Rectangle<int> toolbarDockPreview;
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
        transportOptionsDock.setContent(&transportTools);
        outputDock.setContent(&outputTools,[this](int width){return outputTools.dockedHeight(width);});
        secondaryDock.setContent(&secondaryTools,[this](int width){return secondaryTools.dockedHeight(width);});
        synthDock.setContent(&synthTools);
        dlsConditionsDock.setContent(&dlsConditionTools);
        sequenceDock.setContent(nullptr,Timeline::sequenceToolbarHeightForWidth);
        const auto bars=dockBars();
        const bool legacyRows=!viewSettings->getBoolValue("toolbar-dock-rows");
        for(std::size_t i=0;i<bars.size();++i){
            addChildComponent(*bars[i]);
            const auto key=toolbarDockKey(i);
            auto& position=toolbarDockPositions[i];
            position.bottom=viewSettings->getBoolValue(key+"bottom");
            int defaultRow=static_cast<int>(i);
            if(legacyRows&&i==transportDockIndex)defaultRow=1;
            position.row=std::clamp(viewSettings->getIntValue(key+"row",defaultRow),0,3200);
            position.x=std::clamp(viewSettings->getIntValue(key+"x"),0,3200);
            bars[i]->onDrag=[this,i](auto screen,auto grip){
                auto& bar=*dockBars()[i];
                if(!toolbarDragPreview)toolbarDragPreview=std::make_unique<DockDragPreview>(bar,bar.getLocalBounds());
                toolbarDragPreview->setTopLeftPosition(screen-grip);
                showToolbarDockPreview(i,getLocalPoint(nullptr,screen),grip.x);
            };
            bars[i]->onDragEnded=[this]{clearToolbarDrag();};
            bars[i]->onDrop=[this,i](auto screen,auto grip){
                if(dropToolbar(i,getLocalPoint(nullptr,screen),grip.x))return;
                if(auto* window=toolbarWindows[i].get()){
                    window->setTopLeftPosition(screen-grip-dockBars()[i]->getPosition());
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
        addChildComponent(*dockBars()[index]);
        if(index==secondaryDockIndex)secondaryTools.setFloating(false);
        resized();
        restoreEditorFocus();
    }
    void floatToolbar(std::size_t index,juce::Point<int> screen,juce::Point<int> grip,bool activate) {
        auto& bar=*dockBars()[index];
        auto& window=toolbarWindows[index];
        const bool isSecondary=index==secondaryDockIndex;
        if(isSecondary)secondaryTools.setFloating(true);
        const auto floatingGrip=activate?grip+desktop::FloatingStatusWindow::contentOrigin()
                                        :juce::Point<int>{};
        const int width=isSecondary?279:bar.naturalWidth();
        window=std::make_unique<desktop::FloatingStatusWindow>(*this,bar.getName(),bar,screen,width,
            [&bar,isSecondary,this](int available){
                return isSecondary?std::clamp((secondaryTools.rowCount()+1)*DockableToolbar::rowHeight,85,410)
                                  :bar.heightForWidth(available);
            },floatingGrip);
        if(isSecondary){
            window->setResizable(true,false);
            window->setResizeLimits(230,100,780,900);
        }
        window->dragFrame=!isSecondary;
        window->addKeyListener(commands.getKeyMappings());
        const auto safe=juce::Component::SafePointer<Main>(this);
        const auto floating=juce::Component::SafePointer<desktop::FloatingStatusWindow>(window.get());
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
            showToolbarDockPreview(index,floatingToolbarDropPoint(screen,centreOffset),x);
        };
        window->titleDragEnded=[this]{clearToolbarDrag();};
        window->titleDrop=[safe,floating,index](auto position,int x,int centreOffset){
            juce::MessageManager::callAsync([safe,floating,index,position,x,centreOffset]{
                if(!safe||!floating)return;
                if(!safe->dropToolbar(index,safe->floatingToolbarDropPoint(position,centreOffset),x))
                    floating->constrainToDisplay();
            });
        };
        resized();
        if(activate)window->toFront(true);
    }
    int statusBarEdge() const {return getHeight()-(viewVisible(statusBar)?statusBarHeight:0);}
    juce::Point<int> floatingToolbarDropPoint(juce::Point<int> screen,int centreOffset) const {
        auto point=getLocalPoint(nullptr,screen);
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
        return viewVisible(dockedToolbarCommands[index])&&(index!=sequenceDockIndex||sequenceDock.content()!=nullptr);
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
    std::optional<ToolbarPositions> planToolbarDrop(std::size_t index,juce::Point<int> point,int gripX) const {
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
        std::map<int,juce::Rectangle<int>> rows;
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
        if (!workspace.usesNativeDocumentViews()) return;
        const auto toolbar = dockGuideBounds(toolbarDockPreview);
        const auto treeDock = dockGuideBounds(projectTreeDockPreview);
        const auto divider = treeDivider.previewBounds();
        const auto workspaceBounds = workspace.getBounds();
        const auto visible = toolbar.getUnion(treeDock).getUnion(divider).getIntersection(workspaceBounds);
        workspace.setNativeDragOverlay(visible - workspaceBounds.getPosition(), [=](juce::Graphics& g) {
            g.setOrigin(-visible.getPosition());
            drawDockTarget(g, toolbar);
            drawDockTarget(g, treeDock);
            drawTreeDividerGuide(g, divider);
        });
    }
    void setDockPreview(juce::Rectangle<int>& current, juce::Rectangle<int> area) {
        if(area==current)return;
        const auto dirty = current.getUnion(area).expanded(2);
        current=area;
        updateWorkspaceDragOverlay();
        repaint(dirty);
    }
    void showToolbarDockPreview(std::size_t index,juce::Point<int> point,int gripX) {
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
    bool dropToolbar(std::size_t index,juce::Point<int> point,int gripX) {
        const auto positions=planToolbarDrop(index,point,gripX);
        if(!positions)return false;
        toolbarDockPositions=*positions;
        rememberToolbarDocks();
        if(toolbarWindows[index])returnToolbarToDock(index);
        else resized();
        return true;
    }
    void finishToolbarRow(int& y,int width,int height=30) {
        toolbarRows.emplace_back(0,y,std::min(getWidth(),width),height);
        y+=height;
    }
    void placeToolbar(int& y,bool visible,std::initializer_list<std::pair<juce::Component&,int>> controls) {
        int x=4;
        for(const auto& [control,width] : controls) {
            control.setVisible(visible&&width>0);
            if(!visible||width<=0)continue;
            if(x>4&&x+width>getWidth()-4){finishToolbarRow(y,x+2);x=4;}
            control.setBounds(x,y+3,std::min(width,std::max(0,getWidth()-8)),24);
            x+=width+2;
        }
        if(visible)finishToolbarRow(y,x+2);
    }
    MainLook look;
    ProducerMenuLook fileMenuLook{271}, editMenuLook{267}, viewMenuLook{294}, chordMapMenuLook{211}, windowMenuLook{211};
    ProducerMenuLook addInsMenuLook{211}, helpMenuLook{256};
    ProducerMenuLook childWindowMenuLook{195};
    juce::ApplicationCommandManager commands;
    InWindowMenuModel inWindowMenuModel{*this};
    juce::MenuBarComponent menu;
    juce::Component::SafePointer<juce::Component> menuReturnFocus;
    std::vector<juce::Rectangle<int>> toolbarRows;
    std::unique_ptr<ProjectItem> projectTreeRoot;
    ProjectItem* rootItem=nullptr;
    std::map<const ProducerDocument*,ProjectItem*> treeDocuments;
    std::map<const ProducerDocument*,std::vector<ProjectItem*>> treeStylePatterns;
    std::map<std::filesystem::path,ProjectItem*> treeFolders;
    struct TreeClipboard {
        std::optional<project::DocumentSnapshot> snapshot;
        juce::var source;
        std::weak_ptr<project::Session> session;
        juce::int64 clipboardRevision;
        bool cut;
    };
    std::optional<TreeClipboard> treeClipboard;
    ProjectTree tree;
    ProjectTreeDivider treeDivider;
    ProjectTreeDockHandle treeDockHandle;
    ProjectTreeFrame treeFrame;
    std::unique_ptr<DockDragPreview> projectTreeDragPreview;
    juce::Rectangle<int> projectTreeDockPreview;
    std::unique_ptr<desktop::FloatingStatusWindow> projectTreeWindow;
    bool projectTreeOnRight = false;
    desktop::Workspace workspace;
    std::array<std::unique_ptr<juce::Button>,3> childControls;
    using ToolbarIcon=ProducerToolbarButton::Icon;
    ProducerToolbarComboBox primary;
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
    OptionsButton tempoModifierButton{"x100%"};
    static constexpr int minimumTempoPercent=static_cast<int>(engine::PlaybackSettings::minimumSpeed*100),
        maximumTempoPercent=static_cast<int>(engine::PlaybackSettings::maximumSpeed*100);
    desktop::TempoModifierOptions tempoModifier;
    BookmarkList bookmarkList;
    ProducerToolbarButton bookmarkAdd{"Add Bookmark...",ToolbarIcon::addBookmark},
        bookmarkDelete{"Remove Bookmark",ToolbarIcon::deleteBookmark},
        bookmarkDeleteAll{"Remove All Bookmarks...",ToolbarIcon::deleteAllBookmarks};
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
    juce::Component::SafePointer<juce::Component> messageFocus;
    std::unique_ptr<desktop::HelpWindow> helpWindow;
    juce::Component::SafePointer<juce::Component> helpFocus;
    juce::Component::SafePointer<juce::TextEditor> helpTextFocus;
    juce::String helpText;
    juce::Range<int> helpSelection;
    OptionsButton transportTransition{"Transition",ToolbarIcon::transition};
    desktop::TransitionOptions transitionOptions;
    std::weak_ptr<ProducerDocument> transitionBridge;
    std::unique_ptr<juce::DialogWindow> transitionOptionsWindow;
    ProducerToolbarButton newButton{"New Files",ToolbarIcon::newFile},openButton{"Open",ToolbarIcon::openFile},
        insertFilesButton{"Insert Files",ToolbarIcon::insertFiles},saveAsButton{"Save As...",ToolbarIcon::saveAs},
        saveButton{"Save File",ToolbarIcon::save};
    ProducerToolbarButton cascadeWindows{"Cascade",ToolbarIcon::cascade},tileWindows{"Tile Horizontally",ToolbarIcon::tileHorizontal},
        tileVerticalWindows{"Tile Vertically",ToolbarIcon::tileVertical};
    ProducerToolbarButton verticalSegmentButton{"Vertical"};
    ProducerToolbarComboBox verticalPlayback;
    ProducerToolbarButton fromStartButton{"Play From Start",ToolbarIcon::fromStart},playButton{"Play",ToolbarIcon::play},
        stopButton{"Stop Immediately",ToolbarIcon::stop},recordButton{"Record MIDI",ToolbarIcon::record};
    ProducerToolbarButton propertiesButton{"Properties",ToolbarIcon::properties},zoomInButton{"Zoom In",ToolbarIcon::zoomIn},
        zoomOutButton{"Zoom Out",ToolbarIcon::zoomOut},treeButton{"Project Tree",ToolbarIcon::projectTree};
    ProducerToolbarButton settingsButton{"Settings",ToolbarIcon::settings};
    ProducerToolbarButton stopBeatButton{juce::String::fromUTF8("Beat ■")},
        stopMeasureButton{juce::String::fromUTF8("Bar ■")},panicButton{"Panic"};
    static constexpr int noAudioPath=1,dry3dAudioPath=2,monoAudioPath=3,stereoReverbAudioPath=5,firstProjectAudioPath=6;
    static constexpr std::array transportAudioPathNames{"No Default Audiopath","Standard 3D (Dry)","Standard Mono",
        "Standard Stereo","Standard Stereo & Reverb"};
    TransportOptionsToolbar transportTools;
    SynthStatusToolbar synthTools;
    ToolbarReadout waveCaptureName{"WAV capture destination"};
    ProducerToolbarButton waveCaptureBrowse{"...",ToolbarIcon::browse};
    OptionsButton waveCaptureButton{"Start WAV Capture",ToolbarIcon::waveCapture};
    ToolbarReadout midiCaptureName{"MIDI capture destination"};
    OptionsButton midiCaptureBrowse{"...",ToolbarIcon::browse};
    juce::TextButton midiCaptureCancel{"Discard MIDI Take"};
    OptionsButton midiCaptureButton{"Arm MIDI Capture",ToolbarIcon::midiCapture};
    juce::Component currentTempoBox;
    ProducerInsetTextEditor currentTempo;
    ProducerSpinButton currentTempoUp{true,true}, currentTempoDown{false,true};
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
    std::map<const ProducerDocument*,double> segmentElapsed;
    struct ClosedTimeline {
        std::optional<juce::Rectangle<int>> bounds;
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
    std::shared_ptr<ProducerDocument> recordDocument;
    std::size_t recordTrack=0;
    std::uint64_t nextTake=1,recordDropStart=0,seenDisconnects=0;
    unsigned midiPollTicks=0;
    std::function<void(bool)> afterTake;
    StatusBarLabel status,noteStatus,elapsedStatus,offsetStatus,bandMixStatus;
    ProducerProperties propertySheet;
    struct {
        std::unique_ptr<juce::TabbedComponent> content;
        juce::Component::SafePointer<Timeline> view;
        std::optional<std::pair<std::size_t,std::size_t>> address;
        std::uint64_t revision=0,choicesRevision=0;
        bool committing=false;
    } triggerProperties;
    std::uint64_t triggerChoicesRevision=0;
    struct {
        std::unique_ptr<juce::Component> content;
        juce::Component::SafePointer<Timeline> view;
        std::size_t track=SIZE_MAX;
        std::optional<std::pair<std::size_t,std::size_t>> address;
        std::uint64_t revision=0;
        bool committing=false;
        bool multiple=false;
    } scriptRoutineProperties;
    struct {
        std::unique_ptr<juce::TabbedComponent> content;
        std::weak_ptr<ProducerDocument> owner;
        std::size_t index=0;
        std::uint64_t revision=0;
    } containerReferenceProperties;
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
    std::unique_ptr<AddWavePartDialog> addWavePartDialog;
    EditorClipboard clipboard;
    bool restoreMotifTreeFocus=false;
    bool defaultWaveSnapToZero=true;
    std::unique_ptr<juce::AlertWindow> entryDialog;
    std::unique_ptr<AddParameterDialog> addParameterDialog;
    std::unique_ptr<DlsInstrumentDialog> dlsInstrumentDialog;
    std::unique_ptr<juce::DialogWindow> metronomeOptionsWindow;
    std::unique_ptr<juce::DialogWindow> alternateTempoWindow;
    std::unique_ptr<juce::DialogWindow> performanceOptionsWindow;
    std::unique_ptr<juce::DialogWindow> newFileWindow;
    std::unique_ptr<juce::DialogWindow> newSegmentLengthDialog;
    std::unique_ptr<juce::DialogWindow> addTracksDialog;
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
    bool projectWasClosed=false;
    bool showClosedProjectStop=false;
    juce::String closedProjectTempo;
    bool projectTreeFocusPending=false;
    int transportAudioPathPreset=stereoReverbAudioPath;
    std::weak_ptr<ProducerDocument> transportAudioPathDocument;
    std::vector<std::shared_ptr<ProducerDocument>> transportAudioPathChoices;
    std::optional<producer::formats::Chunk> standardTransportAudioPath;
    std::optional<producer::formats::Chunk> activeTransportAudioPath;
    MidiCaptureFileType midiCaptureFileType;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::FileChooser> scriptPasteChooser;
    double exportFraction=-1.0;
    juce::ProgressBar exportProgress{exportFraction};
    juce::TextButton cancelExport{"Cancel Export"};
    juce::String exportName, exportResult;
    juce::File waveCaptureFile, rangeExportFile;
    enum class WaveCaptureSource {automatic=1,mix,fileOutput};
    WaveCaptureSource waveCaptureSource=WaveCaptureSource::automatic;
    juce::String waveCaptureResult;
    bool fileOutputStartFailed=false;
    std::unique_ptr<FileOutputWarning> fileOutputWarning;
    double waveCaptureRate=0;
    juce::File midiCaptureFile;
    juce::String midiCaptureResult;
    std::unique_ptr<juce::DialogWindow> midiExportStartWindow;
    std::uint64_t midiCaptureInitialRun=0;
    bool midiCaptureLeadIn=false;
    bool midiCaptureManualFinish=false;
    std::function<void()> quitAfterExport;
    std::unique_ptr<desktop::AudioExportJob> exportJob;
    std::unique_ptr<desktop::WaveCapture> waveCapture;
    std::unique_ptr<desktop::MidiPerformanceCapture> midiCapture;
    juce::ScopedMessageBox confirmation;
    std::unique_ptr<DocumentSaveConfirmation> documentSaveConfirmation;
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
    void setPrimary(std::shared_ptr<ProducerDocument> document) {
        primaryStyle.reset();
        chordMapTransport.reset();
        unresolvedBookmarkPrimary.reset();
        primary.setTooltip("Select Transport");
        primaryDocument=std::move(document);
        if(!audio.playing()&&transitionRequests.empty())updateAudio(true);
        updatePrimaryCaption();
        commands.commandStatusChanged();
    }
    bool hasPlayableTransportTarget() const {
        return primaryStyle||!waveTransport.document.expired()||(primaryDocument&&chordMapTransport.expired());
    }
    bool workspaceIsIdle() const {
        return workspace.getNumDocuments() == 0 && !primaryDocument && !primaryStyle && !audio.primaryClockRunning();
    }
    void updatePrimaryCaption(){
        const bool blankSelection = projectWasClosed || workspaceIsIdle();
        primary.setTextWhenNothingSelected(unresolvedBookmarkPrimary ? missingBookmarkLabel(*unresolvedBookmarkPrimary)
            : blankSelection ? juce::String{} : ui("No primary"));
        if(primaryStyle){
            primary.setText(documentFileName(*primaryStyle->owner)+": "+primaryStyle->name,juce::dontSendNotification);
            return;
        }
        if(const auto wave=waveTransport.document.lock()){
            if(!waveTransport.poolWave){
                primary.setText(juce::String(wave->name()),juce::dontSendNotification);
                return;
            }
            try{
                const auto index=*waveTransport.poolWave;
                const auto name=dm::sampleName(dm::dlsWaveAt(wave->root(),index));
                primary.setText(name.empty()?"Wave "+juce::String(static_cast<juce::int64>(index)+1):juce::String(name),
                    juce::dontSendNotification);
                return;
            }catch(const std::runtime_error&){
                // Undo or discard can remove the selected Wave from the collection.
                if(waveTransportAuditioning())stopWaveAudition();
                waveTransport={};
            }
        }
        if(const auto chordMap=chordMapTransport.lock()){
            primary.setText(documentFileName(*chordMap)+": "+chordMap->name(),juce::dontSendNotification);
            return;
        }
        const auto selected=std::find(documents.begin(),documents.end(),primaryDocument);
        primary.setSelectedId(selected==documents.end()?(blankSelection||unresolvedBookmarkPrimary?0:1):
            static_cast<int>(selected-documents.begin())+2,juce::dontSendNotification);
    }
    void stopMusic(bool panic=false,bool followers=true) {
        waveAudition.reset();
        pollTransition();
        audio.stop(panic,followers);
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
        tempoModifierButton.setToggleState(tempoModifier.enabled,juce::dontSendNotification);
        const auto caption="x"+juce::String(tempoModifier.factor*100,2).trimCharactersAtEnd("0").trimCharactersAtEnd(".")+"%";
        tempoModifierButton.setButtonText(caption);
        tempoModifierButton.setDescription(caption);
    }
    void showAlternateTempo() {
        if(!tempoModifierButton.isEnabled()||(alternateTempoWindow&&alternateTempoWindow->isVisible()))return;
        alternateTempoWindow=desktop::alternateTempoDialog(*this,tempoModifier.factor*100,minimumTempoPercent,maximumTempoPercent,
            [safe=juce::Component::SafePointer<Main>(this)](double percent){
                return safe&&safe->applyTempoModifier(percent/100,safe->tempoModifier.enabled);
            });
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
    void commitCurrentTempo(int step=0) {
        const auto target=currentTempoTarget();
        if(!target||target!=tempoEditTarget)return;
        const auto text=currentTempo.getText();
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
        currentTempoBox.setEnabled(target.has_value());
        const auto colour=(hasPrimary||projectWasClosed)?juce::Colours::black:juce::Colour(0xff707070);
        if(currentTempo.findColour(juce::TextEditor::textColourId)!=colour)
            currentTempo.applyColourToAllText(colour,true);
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
            if(currentTempo.getText()!=value)currentTempo.setText(value,juce::dontSendNotification);
        }
    }
    void error(const std::string& message,juce::Component* associated=nullptr) {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"DirectMusic Producer",juce::String(message),{},associated);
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
    void askToSave(const juce::String& message,std::function<void(CloseChoice)> choose) {
        confirmationPending=true;
        confirmation=juce::AlertWindow::showScopedAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::WarningIcon)
            .withTitle("Unsaved changes").withMessage(message)
            .withButton(juce::MessageBoxButtonOptions("Save",static_cast<int>(CloseChoice::save)))
            .withButton(juce::MessageBoxButtonOptions("Discard",static_cast<int>(CloseChoice::discard)).withRole(juce::MessageBoxButtonRole::destroy))
            .withButton(juce::MessageBoxButtonOptions("Cancel",static_cast<int>(CloseChoice::cancel)).withRole(juce::MessageBoxButtonRole::cancel).withPreferredAction())
            .withAssociatedComponent(this),[choose=std::move(choose)](int result){choose(static_cast<CloseChoice>(result));});
    }
    void askToSaveChanges(const juce::String& message,bool batch,std::function<void(DocumentCloseChoice)> choose) {
        confirmationPending=true;
        documentSaveConfirmation=std::make_unique<DocumentSaveConfirmation>(*this,message,batch);
        auto* dialog=documentSaveConfirmation.get();
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [window=juce::Component::SafePointer(dialog),choose=std::move(choose)](int result){
                if(!window)return;
                window->setVisible(false);
                choose(static_cast<DocumentCloseChoice>(result));
            }),false);
        dialog->focusYes();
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
            [safe=juce::Component::SafePointer<Main>(this),decisions](DocumentCloseChoice choice){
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
        const auto safe=juce::Component::SafePointer<Main>(this);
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
    void confirmEditorClose(juce::Component* component,Completion done) {
        const auto safe=juce::Component::SafePointer<Main>(this);
        const auto view=juce::Component::SafePointer<juce::Component>(component);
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
        const bool openEditor=view==ProjectOpenView::firstDocument;
        auto replacement=next?next:std::make_shared<project::Session>();
        for(const auto& reference:projectSession->referenceProjects())replacement->attachReferenceProject(reference);
        showClosedProjectStop=!next&&projectOpen&&audio.primaryClockRunning();
        if (!next && projectOpen) {
            updateTransportDisplay(true);
            closedProjectTempo = currentTempo.getText();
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
        audio.stop(true);primaryDocument.reset();secondaryTargets={};secondarySlots={};selectedSecondaryRow=0;transitionRequests.clear();scriptPrimary.reset();pendingScriptPrimary.reset();audioDocument.reset();audioRevision=UINT64_MAX;cursors.clear();segmentElapsed.clear();wasPlaying=false;workspace.activeChanged={};
        if(projectSession->referenceProjects().empty())workspace.closeProjectDocuments();
        else workspace.closeProjectDocuments([&](const juce::Component& component){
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
            rootItem->setSelected(true,true,juce::dontSendNotification);
            projectTreeFocusPending=!openEditor&&tree.isShowing();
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
                scriptMessages().append("Script Designer / "+juce::String(document->name())+" — "+
                    juce::String(line),selectMessage);
            },[this](const juce::StringArray& lines){
                auto& window=scriptMessages();
                for(int row=0;row<lines.size();++row)
                    window.append(lines[row],row==lines.size()-1);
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
                    scriptMessages().append("Script Designer / "+juce::String(document->name())+
                        " / Refresh / "+juce::String(items[i].alias)+" — "+juce::String(e.what()));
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
            workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);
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
            workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();return;
        }
        document->normalizeScriptTrackGroupsForEditing();
        const auto at=cursorFor(document);auto* view=new Timeline(document);view->cursor=at;
        view->sequenceToolbarAvailabilityChanged=[safe=juce::Component::SafePointer<Main>(this)]{
            juce::MessageManager::callAsync([safe]{if(safe)safe->bindSequenceToolbar();});
        };
        view->setNoteBatchSettings(*viewSettings);
        view->pchannelName=[this](auto channel){return projectChannelName(channel);};
        if(projectOpen)view->renamePChannel=[this](auto channel,const auto& name){
            if(projectOpen&&projectSession->setPChannelName(channel,name.toStdString()))refresh();
        };
        view->dlsPatchDisplay=[this,document](const auto& instrument){return bandDlsPatchDisplay(*document,instrument);};
        view->refreshPChannelNames();
        view->changed=[this]{refresh();};view->selectionChanged=[this,document,view]{
            if(cancelledCountInSource.lock()==document)cancelledCountInSource.reset();
            if(!transportTools.playCursor.getToggleState()){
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
        view->assignSegmentRef=[this,document,safe=juce::Component::SafePointer<Timeline>(view)](std::size_t track,std::optional<std::size_t> index){
            if(safe)showSegmentRef(document,safe,track,index);
        };
        view->segmentRefName=[this,document](const auto& event){
            if(const auto target=projectSession->segmentTriggerTarget(*document,event))return juce::String(target->name());
            const auto& ref=*event.reference;
            if(document->projectFileId()&&ref.projectFileId())return juce::String("Empty");
            return juce::String(ref.name.empty()?ref.filename:ref.name);
        };
        view->addParameter=[this,document,safe=juce::Component::SafePointer<Timeline>(view)](std::size_t track){
            if(safe)showAddParameter(document,safe,track);
        };
        view->assignScriptCall=[this,document,safe=juce::Component::SafePointer<Timeline>(view)](std::size_t track,std::optional<std::size_t> index){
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
        view->validateWaveEdit=[this,document](const auto& root){validateWaveEdit(root,document->path());};view->setSize(760,560);
        view->refreshDocument();
        workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);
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
    juce::Component* rootEditor(const std::shared_ptr<ProducerDocument>& document) const {
        for(int i=0;i<workspace.getNumDocuments();++i){
            auto* component=workspace.getDocument(i);
            if(auto* editor=dynamic_cast<DocumentEditor*>(component);editor&&editor->document==document&&editor->isRootEditor())return component;
        }
        return nullptr;
    }
    ObjectGraphEditor* openObjectGraph(const std::shared_ptr<ProducerDocument>& owner,ObjectGraphEditor::Location location){
        for(int i=0;i<workspace.getNumDocuments();++i)
            if(auto* view=dynamic_cast<ObjectGraphEditor*>(workspace.getDocument(i));view&&view->document==owner&&view->location==location){
                workspace.setActiveDocument(view);activeChanged();return view;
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
        workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);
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
        workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);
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
        return [safe=juce::Component::SafePointer<Main>(this),session=std::weak_ptr(projectSession),action]{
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
        confirmation=juce::AlertWindow::showScopedAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::NoIcon)
            .withTitle("Confirm Runtime Default Destination").withMessage(message)
            .withButton(juce::MessageBoxButtonOptions("Yes",static_cast<int>(Choice::change)).withPreferredAction())
            .withButton(juce::MessageBoxButtonOptions("No",static_cast<int>(Choice::keep)))
            .withButton(juce::MessageBoxButtonOptions("Cancel",static_cast<int>(Choice::cancel))
                .withRole(juce::MessageBoxButtonRole::cancel))
            .withAssociatedComponent(this),
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession,owner,selected](int result){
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
        chooser=std::make_unique<juce::FileChooser>("Runtime Save As",initial,"*"+extension);
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|
            juce::FileBrowserComponent::warnAboutOverwriting,
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession,owner,extension,
             initial,confirmDefault=runtimeName.has_value()](const auto& selected){
                const auto file=selected.getResult();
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
        using Safe=juce::Component::SafePointer<Main>;
        const Safe safe(this);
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
        parent.populateMenu=[addFiles,safe=Safe(this),owner,rename=parent.rename](auto& menu){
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
            entry->setSelected(true,true,juce::dontSendNotification);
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
            if(!openCache&&tree.isShowing())tree.grabKeyboardFocus();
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
        entryDialog=std::make_unique<AppOwnedAlertWindow>("Assign ToolGraph to AudioPath","Select the AudioPath that will own the embedded copy.",
            juce::MessageBoxIconType::NoIcon,this);
        entryDialog->setLookAndFeel(&look);
        entryDialog->addComboBox("path",names,"AudioPath");
        entryDialog->getComboBoxComponent("path")->setSelectedId(1,juce::dontSendNotification);
        entryDialog->addButton("Assign",1,juce::KeyPress(juce::KeyPress::returnKey));
        entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get()),
                graph,paths=std::move(paths),primary](int result){
                if(dialog)dialog->setVisible(false);
                if(!safe||!dialog||result!=1)return;
                try{
                    const auto index=static_cast<std::size_t>(dialog->getComboBoxComponent("path")->getSelectedId()-1);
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
            }),false);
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
        workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);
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
            entryDialog=std::make_unique<AppOwnedAlertWindow>("Assign AudioPath",
                "Copy a Project AudioPath into this Segment, or use the Transport default.",
                juce::MessageBoxIconType::NoIcon,this);
            auto* dialog=entryDialog.get();dialog->setLookAndFeel(&look);
            dialog->addComboBox("path",names,"AudioPath");dialog->getComboBoxComponent("path")->setSelectedId(selected);
            dialog->addButton("Apply",1,juce::KeyPress(juce::KeyPress::returnKey));
            dialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
            dialog->enterModalState(true,juce::ModalCallbackFunction::create([safe=juce::Component::SafePointer<Main>(this),
                window=juce::Component::SafePointer<juce::AlertWindow>(dialog),segment,choices=std::move(choices)](int result){
                if(window)window->setVisible(false);
                if(!safe||!window||result!=1)return;
                try{
                    const auto id=window->getComboBoxComponent("path")->getSelectedId();
                    const auto* path=id>1?&choices.at(static_cast<std::size_t>(id-2))->root():nullptr;
                    segment->apply("Assign AudioPath",[&](auto& root){dm::setEmbeddedAudioPath(root,path);});
                    safe->refresh();
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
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
        tree.grabKeyboardFocus();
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
            tree.grabKeyboardFocus();
        }
        if(copied){
            treeClipboard.reset();
            clipboard=std::move(*copied);
        }
        commands.commandStatusChanged();
    }
    void renameTreeMotif(const std::shared_ptr<ProducerDocument>& owner,std::size_t index){
        const auto pattern=dm::inspectStyle(owner->root()).patterns.at(index);
        const auto revision=owner->revision();
        entryDialog=std::make_unique<AppOwnedAlertWindow>("Rename Motif",juce::String{},juce::MessageBoxIconType::NoIcon,this);
        entryDialog->setLookAndFeel(&look);
        entryDialog->addTextEditor("name",juce::String(pattern.name),"Name");
        entryDialog->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
        entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer(entryDialog.get()),
             owner,revision,index,settings=pattern.settings](int result){
                if(dialog)dialog->setVisible(false);
                if(!safe||!dialog||owner->revision()!=revision||std::ranges::find(safe->documents,owner)==safe->documents.end())return;
                try{
                    if(result==1&&owner->apply("Rename Motif",[&](auto& root){
                        dm::changeStylePattern(root,index,dialog->getTextEditorContents("name").trim().toStdString(),settings);
                    }))safe->refresh();
                    safe->focusTreeMotif(owner,index);
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
    }
    void populateMotifMenu(juce::PopupMenu& menu,const std::shared_ptr<ProducerDocument>& owner,std::size_t index,bool hasBand){
        const auto safe=juce::Component::SafePointer<Main>(this);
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
        workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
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
        view->selectionChanged=[this,view,owner,index]{
            if(!updating&&!view->embeddedTrack&&workspace.getActiveDocument()==view){
                if(view->hasKeyboardFocus(true)&&view->selectedPatternNote())setStylePatternProperties(owner,index);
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
        workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        return view;
    }
    void showAddParameter(const std::shared_ptr<ProducerDocument>& owner,Timeline* view,std::size_t track){
        try{
            using Stage=AddParameterDialog::Stage;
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
            addParameterDialog=std::make_unique<AddParameterDialog>(*this,std::move(stages),startWithTools);
            auto* dialog=addParameterDialog.get();
            dialog->enterModalState(true,juce::ModalCallbackFunction::create(
                [safe=juce::Component::SafePointer<Main>(this),window=juce::Component::SafePointer<AddParameterDialog>(dialog),
                    timeline=juce::Component::SafePointer<Timeline>(view),owner,track,revision=owner->revision()](int result){
                    if(window)window->setVisible(false);
                    if(!safe||!window||!timeline)return;
                    if(timeline->isShowing())timeline->focusEditor();
                    if(result!=1||owner->revision()!=revision)return;
                    try{
                        const auto choice=window->selection();
                        if(!choice)return;
                        const auto& object=choice->object;
                        const bool segmentEcho=object.effect&&object.effect->objectClass==dm::echoEffectClass;
                        dm::ParamAddress selected{track};
                        const auto* fallback=safe->transportAudioPath();
                        const bool edited=owner->apply("Add Parameter",[&](auto& root){
                            if(object.effect&&object.effect->objectClass==dm::wavesReverbClass)
                                selected=dm::addPerformanceWavesInGain(root,track,*object.effect,safe->playbackDefaultAudioPath());
                            else if(object.effect)selected=dm::addEchoParameter(root,track,*object.effect,choice->parameter);
                            else selected=dm::addVelocityParameter(root,track,window->stage(),object.tool,object.channel,fallback);
                        });
                        if(edited)safe->refresh();
                        timeline->selectParamLane(selected,!segmentEcho);
                        if(segmentEcho&&timeline->isShowing())timeline->focusEditor();
                    }catch(const std::exception& e){safe->error(e.what());}
                }),false);
            dialog->focusInitial();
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
        chooser=std::make_unique<juce::FileChooser>(title,
            juce::File(projectSession->project().path().parent_path().string()),"*.sgp;*.sgt");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Main>(this),session=std::weak_ptr(projectSession),
                timeline=juce::Component::SafePointer<Timeline>(view),owner,track,index,revision,
                reference=std::move(reference)](const auto& selected) {
                if(!safe||!timeline||session.lock()!=safe->projectSession||revision!=owner->revision())return;
                try{
                    if(selected.getResult()==juce::File{})safe->projectSession->declineSegmentReference(*owner,reference);
                    else{
                        safe->documents.reserve(safe->documents.size()+1);
                        const auto target=safe->projectSession->recoverSegmentFile(selected.getResult().getFullPathName().toStdString());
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
        auto window=std::make_unique<desktop::SegmentTriggerDialog>(*this,original,
            meter,std::move(segments),std::move(styles),std::move(title));
        auto* dialog=window.get();
        entryDialog=std::move(window);
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),window=juce::Component::SafePointer<desktop::SegmentTriggerDialog>(dialog),
                timeline=juce::Component::SafePointer<Timeline>(view),owner,track,index](int result){
                if(window)window->setVisible(false);
                if(!safe||!window||!timeline||result!=1)return;
                try{
                    const auto event=window->value();
                    std::size_t selected=0;
                    if(owner->apply(index?"Segment Trigger Properties":"Insert Segment Trigger",[&](auto& root){
                        selected=dm::setSegmentTrigger(root,track,index,event);
                    }))safe->refresh();
                    timeline->selectSegmentRef(track,selected);
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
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
            scriptPasteChooser=std::make_unique<juce::FileChooser>("Open '"+name+"' Script",directory,"*.spt;*.spp");
            scriptPasteChooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
                [safe=juce::Component::SafePointer<Main>(this),paste](const auto& chosen){
                    const auto file=chosen.getResult();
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
        auto window=std::make_unique<desktop::ScriptRoutineDialog>(*this,original,
            meter,owner->segment().length,scriptRoutineSources(*owner,false));
        auto* dialog=window.get();
        entryDialog=std::move(window);
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),window=juce::Component::SafePointer<desktop::ScriptRoutineDialog>(dialog),
                timeline=juce::Component::SafePointer<Timeline>(view),owner,track,index,meter](int result){
                if(window)window->setVisible(false);
                if(!safe||!window||!timeline||result!=1)return;
                try{
                    const auto event=window->value();
                    std::size_t selected=0;
                    if(owner->apply("Script Routine Properties",[&](auto& root){
                        selected=dm::setScriptTrackEvent(root,track,index,event,&meter);
                    }))safe->refresh();
                    timeline->selectScriptCall(track,selected,!index);
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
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
        entryDialog=std::make_unique<AppOwnedAlertWindow>("Motif Band","Copy a Band from this Style into the Motif.",juce::MessageBoxIconType::NoIcon,this);
        entryDialog->setLookAndFeel(&look);entryDialog->addComboBox("band",names,"Band");
        entryDialog->getComboBoxComponent("band")->setSelectedId(1,juce::dontSendNotification);
        entryDialog->addButton("Copy",1,juce::KeyPress(juce::KeyPress::returnKey));entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create([safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get()),owner,pattern,addresses](int result){
            if(dialog)dialog->setVisible(false);if(!safe||!dialog||result!=1)return;
            try{
                const auto source=addresses.at(static_cast<std::size_t>(dialog->getComboBoxComponent("band")->getSelectedId()-1));
                dm::BandAddress address;
                owner->apply("Copy Motif Band",[&](auto& root){address=dm::setStyleMotifBand(root,pattern,dm::bandAt(root,source));});
                safe->closeStyleChildren(owner,false);safe->refresh();safe->openBand(owner,address);
            }catch(const std::exception& e){safe->error(e.what());}
        }),false);
    }
    void openBand(const std::shared_ptr<ProducerDocument>& document,dm::BandAddress address,juce::Component* source=nullptr,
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
            view->refreshDocument();
            view->returnTo=source;
            if(channel)view->selectPChannel(*channel);
            view->changed=[this]{refresh();};view->failure=[this](const auto& message){error(message);};
            view->selectionChanged=[this,document,safe=juce::Component::SafePointer<BandEditor>(view)]{if(!safe)return;setPropertyDocument(document);propertyBand=safe->address;propertyInstrument=safe->selectedInstrument();refreshProperties();commands.commandStatusChanged();};
            view->assignDls=[this,document,safe=juce::Component::SafePointer<BandEditor>(view)]{if(safe)showAssignDls(document,safe->address,safe->selectedInstrument());};
            view->requestProperties=[this,view]{
                if(view->selectionChanged)view->selectionChanged();
                propertySheet.showPChannelPage();
                setViewVisible(showPropertySheet,true);
            };
            view->insertInPrimary=[this](const auto& band){if(!primaryDocument){error("Choose a Primary Segment first.");return;}const auto at=std::clamp<producer::music::Tick>(cursorFor(primaryDocument),0,INT32_MAX);primaryDocument->apply("Insert Band",[&](auto& root){const auto s=dm::inspectSegment(root);std::size_t track=SIZE_MAX;for(const auto& t:s.tracks)if(t.classId==0xd2ac2894){track=t.index;break;}if(track==SIZE_MAX)track=dm::addTrack(root,dm::TrackType::bands);auto copy=band;const auto id=dm::newGuid();if(auto* guid=copy.find("guid"))guid->data.assign(id.begin(),id.end());else copy.children.push_back(producer::formats::leaf("guid",producer::formats::Bytes(id.begin(),id.end())));dm::setBandEvent(root,track,{},at,at,copy);});refresh();};
            workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        }catch(const std::exception& e){error(e.what());}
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
        view->chooseWaveFile=[this,safe=juce::Component::SafePointer<DlsEditor>(view)]{
            chooseDlsWaveFile([safe](const auto& root,const auto& name){if(safe)safe->addWave(root,name);});
        };
        view->chooseProjectWave=[this,view]{showProjectWaveImport(*view);};
        view->createWaveDocument=[this](auto wave){addDocument(std::make_shared<ProducerDocument>(std::move(wave),true));};
        view->audition=[this](std::vector<producer::engine::Sample> samples,int key){try{audio.audition({{0,768,0,static_cast<std::uint8_t>(key),96}},std::move(samples),1536,{},playback.voiceLimit);}catch(const std::exception& e){error(e.what());}};
        view->stopAudition=[this]{audio.stopAudition();};workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
        return view;
    }
    void chooseDlsWaveFile(std::function<void(const producer::formats::Chunk&,const std::string&)> imported){
        chooser=std::make_unique<juce::FileChooser>("Insert Wave",juce::File{},"*.wav;*.wvp");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Main>(this),imported=std::move(imported)](const auto& choice){
                const auto path=choice.getResult();
                if(!safe||path==juce::File{})return;
                try{
                    const auto wave=producer::formats::Chunk::parse(producer::formats::readFile(path.getFullPathName().toStdString()));
                    imported(wave,path.getFileNameWithoutExtension().toStdString());
                }catch(const std::exception& e){safe->error(e.what());}
            });
    }
    void revealTreeItemHorizontally(const juce::TreeViewItem& item){
        if(item.getItemWidth()<=0)return;
        // Opening or restoring folders queues a layout before the scrollbar can reach the row.
        const auto key=item.getItemIdentifierString();
        juce::MessageManager::callAsync([tree=juce::Component::SafePointer(&tree),key]{
            auto* selected=tree?tree->getSelectedItem(0):nullptr;
            if(!selected||selected->getItemIdentifierString()!=key)return;
            tree->scrollToKeepItemVisible(selected);
            auto* viewport=tree->getViewport();
            const auto row=selected->getItemPosition(false);
            const auto left=std::max(0,row.getRight()-viewport->getMaximumVisibleWidth());
            const auto right=std::max(left,row.getX()-tree->getIndentSize());
            const auto x=std::clamp(viewport->getViewPositionX(),left,right);
            viewport->setViewPosition(x,viewport->getViewPositionY());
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
        child->setSelected(true,true,juce::dontSendNotification);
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
            chooser=std::make_unique<juce::FileChooser>("Save Wave As",initial,"*.wvp;*.wav");
            chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|
                juce::FileBrowserComponent::warnAboutOverwriting,
                [safe=juce::Component::SafePointer<Main>(this),wave](const auto& choice){
                    const auto file=choice.getResult();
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
        const juce::Component::SafePointer<Main> safe(this);
        instruments->populateMenu=[safe,document](auto& menu){
            menu.addItem(TRANS("Insert Instrument"),[safe,document]{
                if(!safe||std::ranges::find(safe->documents,document)==safe->documents.end())return;
                try{
                    if(dm::inspectDlsCatalog(document->root()).waves.empty()){
                        auto* dialog=new ProducerWarningDialog(*safe,"DLS Designer",
                            "Cannot create an instrument without any waves in the collection.\n"
                            "You can insert a wave into the collection by right clicking on the Waves folder\n"
                            "in the project tree or by dragging a wave into the Waves folder.",
                            {410,140,{62,14,336,70},{23,25}});
                        dialog->enterModalState(true,juce::ModalCallbackFunction::create([safe](int){
                            if(safe&&safe->tree.isShowing())safe->tree.grabKeyboardFocus();
                        }),true);
                        dialog->focusOK();
                        return;
                    }
                    std::size_t index=0;
                    document->apply("Add DLS Instrument",[&](auto& root){
                        index=dm::appendDefaultDlsInstrument(root,0,dm::DlsInstrumentDefaults::projectTree);
                    });
                    safe->refresh();safe->selectDlsTreeItem(document,0,index);
                    if(safe->tree.isShowing())safe->tree.grabKeyboardFocus();
                }catch(const std::exception& e){
                    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"DLS Designer",e.what(),{},safe.getComponent());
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
                if(safe->tree.isShowing())safe->tree.grabKeyboardFocus();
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
                    if(tree.isShowing())tree.grabKeyboardFocus();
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
                    if(tree.isShowing())tree.grabKeyboardFocus();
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
        entryDialog=std::make_unique<AppOwnedAlertWindow>("Add Project Wave","Choose a Wave to copy into the DLS collection.",
            juce::MessageBoxIconType::NoIcon,this);
        entryDialog->setLookAndFeel(&look);
        entryDialog->addComboBox("wave",names,"Wave:");
        entryDialog->getComboBoxComponent("wave")->setSelectedId(1,juce::dontSendNotification);
        entryDialog->addButton("Add",1,juce::KeyPress(juce::KeyPress::returnKey));
        entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [view=juce::Component::SafePointer<DlsEditor>(&editor),dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get()),sources=std::move(sources)](int result){
                if(!dialog)return;
                dialog->setVisible(false);
                if(!view||result!=1)return;
                const int at=dialog->getComboBoxComponent("wave")->getSelectedId()-1;
                if(at>=0&&static_cast<std::size_t>(at)<sources.size())view->addWave(sources[static_cast<std::size_t>(at)]->root());
            }),false);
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
        workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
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
    void attachWaveProperties(juce::Component& content,const juce::String& caption,bool focus){
        if(propertiesWindow&&propertiesWindow->isVisible())setViewVisible(showPropertySheet,false);
        const bool initial=!waveItemWindow;
        if(initial){
            waveItemWindow=std::make_unique<WaveItemPropertiesWindow>(*this);
            waveItemWindow->closeRequested=[this]{setViewVisible(showPropertySheet,false);};
            waveItemWindow->addKeyListener(commands.getKeyMappings());
        }
        waveItemWindow->display(content,ui(caption),getScreenBounds(),focus);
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
        waveTrackSheet->failure=[this](const auto& message){error(message,waveItemWindow.get());};
        waveTrackSheet->changed=[this]{refresh();};
        waveTrackSheet->refreshDocument();
        attachWaveProperties(*waveTrackSheet,"Wave Track Properties",focus);
    }
    void openWaveTrack(const std::shared_ptr<ProducerDocument>& document,std::size_t track,std::optional<dm::WaveAddress> selected={}){
        for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<WaveTrackEditor*>(workspace.getDocument(i));view&&view->document==document&&view->track==track){if(selected)view->selectEvent(*selected);workspace.setActiveDocument(view);activeChanged();return;}
        auto* view=new WaveTrackEditor(document,track);
        configureWaveTrack(*view,document);
        view->refreshDocument();
        if(selected)view->selectEvent(*selected);workspace.addDocument(view,juce::Colour(0xffc0c0c0),true);workspace.fitWindows();workspace.setActiveDocument(view);activeChanged();
    }
    void configureWaveTrack(WaveTrackEditor& editor,const std::shared_ptr<ProducerDocument>& document){
        auto* view=&editor;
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
        if(addWavePartDialog&&addWavePartDialog->isCurrentlyModal())return;
        std::set<std::uint32_t> occupied;
        for(const auto& part:dm::inspectWaveParts(owner->root()))if(part.address.track==track)occupied.insert(part.settings.pchannel);
        addWavePartDialog=std::make_unique<AddWavePartDialog>(*this,std::move(occupied),
            [this](auto channel){return projectChannelName(channel);},
            [this,owner,track](auto channel){
                dm::WavePartAddress inserted;
                owner->apply("Add Wave Part",[&](auto& root){
                    inserted=dm::addWavePart(root,track,{channel});
                });
                refresh();
                if(auto* view=viewFor(owner))view->revealWavePart(inserted);
            });
        auto* dialog=addWavePartDialog.get();
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<AddWavePartDialog>(dialog),owner](int){
                if(!dialog)return;
                dialog->setVisible(false);
                if(safe)if(auto* view=safe->viewFor(owner))view->focusEditor();
            }),false);
        dialog->focusChannel();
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
        if(dlsInstrumentDialog&&dlsInstrumentDialog->isCurrentlyModal())return;
        std::vector<std::shared_ptr<ProducerDocument>> collections;
        juce::StringArray names;
        for(const auto& document:documents)if(document->kind()==dm::Kind::dls){
            collections.push_back(document);
            names.add(juce::String(document->name()));
        }
        auto* parent=propertiesHasFocus()?static_cast<juce::Component*>(propertiesWindow.get()):this;
        juce::Component::SafePointer focus(juce::Component::getCurrentlyFocusedComponent());
        dlsInstrumentDialog=std::make_unique<DlsInstrumentDialog>(*parent,names,patch);
        auto* dialog=dlsInstrumentDialog.get();
        dialog->collectionChanged=[this,dialog,collections](int index){
            try {
                auto choices=index>=0?dm::inspectDls(collections.at(static_cast<std::size_t>(index))->root()).instruments
                    :std::vector<dm::DlsInstrument>{};
                dialog->setInstruments(std::move(choices));
            }catch(const std::exception& e){
                dialog->setInstruments({});
                error(e.what());
            }
        };
        dialog->collectionChanged(dialog->collectionIndex());
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<DlsInstrumentDialog>(dialog),
             focus,selected=std::move(selected),collections=std::move(collections)](int result){
                if(!dialog)return;
                dialog->setVisible(false);
                if(focus&&focus->isShowing())focus->grabKeyboardFocus();
                if(!safe||result!=1)return;
                const auto collection=dialog->collectionIndex();
                const auto instrument=dialog->selectedInstrument();
                if(collection<0||!instrument)return;
                try {
                    selected(collections.at(static_cast<std::size_t>(collection))->root(),*instrument);
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
        dialog->focusInitial();
    }
    void beginTreeRename(const std::shared_ptr<ProducerDocument>& document,bool physical){
        const auto found=treeDocuments.find(document.get());
        if(found==treeDocuments.end())return;
        auto* row=physical?static_cast<ProjectItem*>(found->second->getParentItem()):found->second;
        tree.scrollToKeepItemVisible(row);
        const auto session=std::weak_ptr(projectSession);
        tree.beginRename(row->renameBounds(),physical?documentFileName(*document):juce::String(document->name()),
            [safe=juce::Component::SafePointer<Main>(this),session,document,physical](const juce::String& name){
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
        entryDialog=std::make_unique<AppOwnedAlertWindow>("Rename","Enter a name for the selected item.",
            juce::MessageBoxIconType::NoIcon,this);
        auto* dialog=entryDialog.get();
        dialog->setLookAndFeel(&look);
        dialog->addTextEditor("name",name,"Name:");
        dialog->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
        dialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        const auto apply=documentMenuAction(document,[document,dialog,edit=std::move(edit)](Main& main){
            const auto value=dialog->getTextEditorContents("name").trim();
            if(value.isEmpty()){main.error("Enter a name");return;}
            try{
                if(document->apply("Rename Tree Item",[&](auto& root){edit(root,value.toStdString());}))main.refresh();
            }catch(const std::exception& e){main.error(e.what());}
        },document->revision());
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [window=juce::Component::SafePointer(dialog),apply](int result){
                if(!window)return;
                window->setVisible(false);
                if(result==1)apply();
            }),false);
        if(auto* field=dialog->getTextEditor("name")){
            field->grabKeyboardFocus();
            field->selectAll();
        }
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
    void populateTreeFileMenu(juce::PopupMenu& menu,const std::shared_ptr<ProducerDocument>& document,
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
    void addProjectCreationItems(juce::PopupMenu& menu,const juce::File& folder) {
        menu.addItem(TRANS("New..."),projectMenuAction([folder](Main& main){main.showNewFiles(folder);}));
        menu.addItem(TRANS("Insert Files..."),projectMenuAction([folder](Main& main){main.chooseInsertProjectFiles(folder);}));
        menu.addSeparator();
        menu.addItem(TRANS("New Folder"),projectMenuAction([folder](Main& main){main.createProjectFolder(folder);}));
        menu.addSeparator();
        juce::PopupMenu imports;
        imports.addItem(TRANS("MIDI File(s) as Segment(s)..."),projectMenuAction([folder](Main& main){main.chooseProjectImport(ProjectImport::midi,folder);}));
        imports.addItem(TRANS("Wave File(s) as Segment(s)..."),projectMenuAction([folder](Main& main){main.chooseProjectImport(ProjectImport::wave,folder);}));
        imports.addItem(TRANS("Wave File(s) as Segment Variation(s)..."),projectMenuAction([folder](Main& main){main.chooseProjectImport(ProjectImport::variations,folder);}));
        imports.addItem(TRANS("IMA Section File as Segment..."),false,false,{});
        menu.addSubMenu(TRANS("Import"),imports);
    }
    void addProjectSortAndProperties(juce::PopupMenu& menu) {
        juce::PopupMenu sort;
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
    void populateProjectMenu(juce::PopupMenu& menu) {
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
    void populateFolderMenu(juce::PopupMenu& menu,const juce::File& folder) {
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
                        juce::MessageManager::callAsync([safe=juce::Component::SafePointer<Main>(this),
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
                        if(isChordMap&&tree.isShowing())tree.grabKeyboardFocus();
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
            item->showProperties=[safe=juce::Component::SafePointer<Main>(this)]{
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
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::NoIcon,
                                "ToolGraph Properties",dm::documentName(*embedded),"OK",&main);
                    },document->revision());
                    parent->addSubItem(child);
                }
            };
            const auto newToolItem=[safe=juce::Component::SafePointer<Main>(this),document](auto& menu,GraphLocation place,juce::String label="New ToolGraph",bool enabled=true){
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
                item->populateMenu=[safe=juce::Component::SafePointer<Main>(this),document,
                        hasContainer,hasGraph,hasAudioPath,newToolItem](auto& menu){
                    const auto available=[safe,document]{
                        return safe&&std::ranges::find(safe->documents,document)!=safe->documents.end();
                    };
                    juce::PopupMenu create;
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
                    juce::PopupMenu create;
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
                        child->showProperties=[safe=juce::Component::SafePointer<Main>(this),document,i]{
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
                branch->populateMenu=[safe=juce::Component::SafePointer<Main>(this),reference](auto& menu){
                    menu.addItem(TRANS("Close Reference Project"),[safe,reference]{if(safe)safe->confirmReferenceProjectClose(reference);});
                };
                for(const auto& entry:reference->entries())if(entry.document&&entry.document->kind()==dm::Kind::segment){
                    auto open=[safe=juce::Component::SafePointer<Main>(this),reference,document=entry.document]{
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
                    child->setSelected(true,true,juce::dontSendNotification);
                    tree.scrollToKeepItemVisible(child);
                    break;
                }
        primary.dismissList();
        primary.clear(juce::dontSendNotification);
        if(!projectWasClosed)primary.addItem(TRANS("No primary"),1);
        primary.setTooltip(unresolvedBookmarkPrimary?missingBookmarkLabel(*unresolvedBookmarkPrimary):juce::String("Select Transport"));
        for(std::size_t i=0;i<documents.size();++i)if(documents[i]->kind()==dm::Kind::segment){
            primary.addItem(segmentChoiceName(*documents[i]),static_cast<int>(i)+2);
        }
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
            item->setSelected(true,true,notification);
        }
    }
    void selectStylePatternTree(const std::shared_ptr<ProducerDocument>& document,std::size_t index){
        const auto found=treeStylePatterns.find(document.get());
        if(found==treeStylePatterns.end()||index>=found->second.size())return;
        auto* item=found->second[index];
        for(auto* parent=item->getParentItem();parent;parent=parent->getParentItem())parent->setOpen(true);
        item->setSelected(true,true,juce::dontSendNotification);
        tree.scrollToKeepItemVisible(item);
        revealTreeItemHorizontally(*item);
    }
    void useProjectProperties() {
        setPropertyDocument({});
        projectPropertiesSelected=projectOpen;
    }
    void useEditorProperties() {
        if(auto document=active()){
            if(propertyDlsRegion&&propertyTarget.lock()==document&&tree.hasKeyboardFocus(true))return;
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
        auto* content=view?view->sequenceToolbar():nullptr;
        if(sequenceDock.content()!=content)
            sequenceDock.setContent(content,Timeline::sequenceToolbarHeightForWidth);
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
        verticalSegmentButton.setEnabled(isSegment);
        verticalSegmentButton.setToggleState(isSegment&&view->isVertical(),juce::dontSendNotification);
        verticalPlayback.setEnabled(isSegment&&view->isVertical());
        verticalPlayback.setSelectedId(isSegment&&view->verticalPages()?2:1,juce::dontSendNotification);
    }
    void activeChanged(){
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
        updateWindowTitle();refreshProperties();menuItemsChanged();inWindowMenuModel.menuItemsChanged();commands.commandStatusChanged();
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
        const auto index=bookmarkList.getSelectedId()-1;
        return index>=0&&static_cast<std::size_t>(index)<playbackBookmarks.size()?std::optional<std::size_t>(index):std::nullopt;
    }
    bool canRecallBookmark() const {
        return !audio.primaryClockRunning()&&!hasSecondaries()&&!recordTake&&transitionRequests.empty();
    }
    void updateBookmarkControls(){
        const bool available=bookmarkProblem.isEmpty();
        const bool hasBookmarks=available&&!playbackBookmarks.empty();
        const bool canRecall=canRecallBookmark();
        bookmarkList.setEnabled(hasBookmarks);
        bookmarkList.setTooltip(!available?bookmarkProblem:canRecall?"Go To Bookmark"
                                                                   :"Stop playback or recording to recall a bookmark");
        bookmarkAdd.setEnabled(available&&projectOpen);
        bookmarkDelete.setEnabled(selectedBookmark().has_value());
        bookmarkDeleteAll.setEnabled(hasBookmarks);
    }
    void refreshBookmarks(const juce::String& selected){
        bookmarkProblem.clear();
        try{playbackBookmarks=dm::inspectPlaybackBookmarks(projectSession->project().root());}
        catch(const std::exception& failure){playbackBookmarks.clear();bookmarkProblem=failure.what();}
        bookmarkList.dismissList();
        bookmarkList.clear(juce::dontSendNotification);
        for(std::size_t i=0;i<playbackBookmarks.size();++i){
            const auto name=juce::String(playbackBookmarks[i].name);
            const auto id=static_cast<int>(i+1);
            bookmarkList.addItem(name,id);
            if(name==selected)bookmarkList.setSelectedId(id,juce::dontSendNotification);
        }
        bookmarkAdd.setTooltip(bookmarkProblem.isEmpty()?"Create Bookmark":bookmarkProblem);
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
            bookmarkList.setSelectedId(id,juce::dontSendNotification);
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
        const auto name=bookmarkList.getText();
        juce::PopupMenu menu;
        menu.setLookAndFeel(&look);
        menu.addItem(1,TRANS("Update Bookmark with Current Settings"),selection.has_value());
        menu.showMenuAsync(juce::PopupMenu::Options{}.withTargetComponent(&bookmarkList),
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession,name](int result){
                if(result==1&&safe&&safe->projectSession==session&&safe->bookmarkList.getText()==name)
                    safe->changeSelectedBookmark(false);
            });
    }
    void confirmRemoveAllBookmarks(){
        if(playbackBookmarks.empty())return;
        entryDialog=std::make_unique<ProducerAlertWindow>("Remove All Bookmarks","Remove all bookmarks in this Project?",
            juce::MessageBoxIconType::WarningIcon,this);
        entryDialog->setLookAndFeel(&look);
        entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey),juce::KeyPress(juce::KeyPress::returnKey));
        entryDialog->addButton("Remove All",1);
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession,
             dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get())](int result){
                if(dialog)dialog->setVisible(false);
                if(result!=1||!safe||safe->projectSession!=session||safe->playbackBookmarks.empty())return;
                try{safe->saveBookmarks({},{});}
                catch(const std::exception& failure){safe->error(failure.what());}
            }),false);
    }
    void showNewBookmark(){
        auto name=primaryDocument?juce::String(primaryDocument->name()):juce::String("Bookmark");
        const auto base=name;
        for(int suffix=2;std::any_of(playbackBookmarks.begin(),playbackBookmarks.end(),[&](const auto& item){return item.name==name.toStdString();});++suffix)
            name=base+" "+juce::String(suffix);
        entryDialog=std::make_unique<ProducerAlertWindow>("Add Bookmark",juce::String{},juce::MessageBoxIconType::NoIcon,this);
        entryDialog->setLookAndFeel(&look);
        entryDialog->addTextEditor("name",name,"Name");
        entryDialog->addButton("Add",1,juce::KeyPress(juce::KeyPress::returnKey));
        entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession,
             dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get())](int result){
                if(dialog)dialog->setVisible(false);
                if(!safe||!dialog||result!=1||safe->projectSession!=session)return;
                try{
                    const auto chosen=dialog->getTextEditorContents("name").trim();
                    auto next=safe->playbackBookmarks;
                    next.push_back(safe->captureBookmark(chosen.toStdString()));
                    safe->saveBookmarks(std::move(next),chosen);
                }catch(const std::exception& failure){safe->error(failure.what());}
            }),false);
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
            if(messages.empty())window.append(prefix+"Called",true);
            else for(std::size_t index=0;index<messages.size();++index)
                window.append(prefix+juce::String(messages[index]),index+1==messages.size());
        }catch(const project::ScriptSyntaxError&){
            auto& window=scriptMessages();
            window.append("Script error in , line 0.");
            window.append("Error Code: 0x00000000",true);
        }catch(const std::exception& e){scriptMessages().append(prefix+juce::String(e.what()),true);}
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
                window.append(prefix+juce::String(summary));
            }else{
                const bool selectTrace=window.isVisible();
                for(std::size_t index=0;index<report.messages.size();++index)
                    window.append(prefix+juce::String(report.messages[index]),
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
        primary.setTooltip("Select Transport");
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
        transitionOptionsWindow=desktop::transitionOptionsDialog(*this,transitionOptions,names,bridgeId,
            [safe=juce::Component::SafePointer<Main>(this),bridges=std::move(bridges)](auto options,int id){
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
        entryDialog=std::make_unique<AppOwnedAlertWindow>(ui("Transition"),
            ui("Switch at a musical boundary or append to the Primary Queue. An optional bridge Segment plays once before the destination."),
            juce::MessageBoxIconType::NoIcon,this);
        entryDialog->setLookAndFeel(&look);
        entryDialog->addComboBox("target",targetNames,ui("Destination"));
        entryDialog->getComboBoxComponent("target")->setSelectedId(std::max(1,targetId),juce::dontSendNotification);
        juce::StringArray choices;
        for(const auto& label:launchChoices)choices.add(ui(label));
        entryDialog->addComboBox("boundary",choices,ui("Start"));
        entryDialog->getComboBoxComponent("boundary")->setSelectedId(targetId&&transitionRequests.empty()?3:primaryQueueChoice,juce::dontSendNotification);
        entryDialog->addComboBox("bridge",bridgeNames,ui("Bridge"));
        entryDialog->getComboBoxComponent("bridge")->setSelectedId(1,juce::dontSendNotification);
        choices.clear();
        for(const auto& label:invalidationChoices)choices.add(ui(label));
        entryDialog->addComboBox("invalidation",choices,ui("Invalidation"));
        entryDialog->getComboBoxComponent("invalidation")->setSelectedId(1,juce::dontSendNotification);
        entryDialog->addButton(ui("Queue"),1,juce::KeyPress(juce::KeyPress::returnKey));
        entryDialog->addButton(ui("Cancel"),0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get()),source,name,targets,bridges](int result){
                if(dialog)dialog->setVisible(false);
                if(!safe||!dialog||result!=1)return;
                if(!safe->canTransition()||safe->transportDocument()!=source||safe->diagnosticPrimaryName()!=name){safe->error("The source Segment has stopped or changed.");return;}
                try{
                    const auto target=targets.at(static_cast<std::size_t>(dialog->getComboBoxComponent("target")->getSelectedId()-1));
                    const auto boundaryId=dialog->getComboBoxComponent("boundary")->getSelectedId();
                    const auto [choice,alignment]=segmentLaunchChoice(static_cast<std::size_t>(boundaryId-1),source->segment(),target->segment());
                    const auto bridgeId=dialog->getComboBoxComponent("bridge")->getSelectedId()-2;
                    const auto bridge=bridgeId>=0?bridges.at(static_cast<std::size_t>(bridgeId)):nullptr;
                    const auto mode=dialog->getComboBoxComponent("invalidation")->getSelectedId();
                    const auto flags=mode==1?target->segment().resolution:mode==2?dm::triggerNoInvalidate:
                        mode==3?dm::triggerInvalidatePrimary:0;
                    safe->queueTransition(target,choice,bridge,alignment,desktop::segmentLaunchInvalidation(flags));
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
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
            if(state.sourceTick&&transportTools.playCursor.getToggleState())if(auto source=request.visibleSource.lock())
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
        refreshBookmarks(bookmarkList.getText());
        refreshTree();for(int i=0;i<workspace.getNumDocuments();++i)if(auto* view=dynamic_cast<DocumentEditor*>(workspace.getDocument(i))) {
            view->refreshDocument();workspace.getDocument(i)->setName(view->title());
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
    void bindFileProperties(const ProducerDocument& document){
        const auto& project=projectSession->project();
        juce::File design,runtime;
        juce::String runtimePath;
        if(!document.path().empty())design=juce::File(document.path().string());
        if(document.kind()==dm::Kind::container){
            runtime=runtimeDestination(document,projectSession->runtimeName(document));
            propertySheet.bindFile(ui("%s Container File Properties",documentFileName(document)),design,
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
        propertySheet.bindFile(ui("%s File Properties",label),design,runtimePath,runtime);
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
        else if(projectPropertiesSelected)propertySheet.bindProject(projectSession->name(),projectSession->project().path().string());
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
                pattern&&pattern->document==document&&!logicalProperties&&!tree.hasKeyboardFocus(true)&&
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
            if(!playback.soundFont)performanceOptions.synthesizer=Synth::builtIn;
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
        transportTools.metronome.setToggleState(metronomeOptions.enabled,juce::dontSendNotification);
    }
    void showMetronomeOptions(){
        auto* floating=toolbarWindows[optionsDockIndex].get();
        auto& owner=floating?static_cast<juce::Component&>(*floating):static_cast<juce::Component&>(*this);
        metronomeOptionsWindow=desktop::metronomeOptionsDialog(owner,metronomeOptions,
            [safe=juce::Component::SafePointer<Main>(this)](const auto& next){if(safe)safe->applyMetronomeOptions(next);});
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
        return !audio.playing()&&!audio.auditioning()&&!audio.motifAuditionPosition().active()&&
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
    void applyPerformanceOptions(const desktop::PerformanceOptions& next){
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
                return;
            }
        }
        performanceOptions=next;
        performanceNotice.clear();
        desktop::savePerformanceOptions(*viewSettings,next);
        commands.commandStatusChanged();
    }
    producer::formats::Bytes projectPluginState;
    bool preparingPluginExport=false;
    desktop::PluginInstruments& projectPluginInstruments(){
        if(!pluginInstruments)pluginInstruments=std::make_unique<desktop::PluginInstruments>(*this,audio,
            [this]{return canChangePerformanceAudio();},
            [this](auto state){
                projectSession->setPluginInstrumentState(state);
                projectPluginState=std::move(state);
                commands.commandStatusChanged();
            },[this](auto why){performanceNotice=juce::String(why);});
        return *pluginInstruments;
    }
    void restoreProjectInstruments(bool force=false){
        const auto* chunk=projectSession->project().root().find("pvst");
        const auto state=chunk?chunk->data:producer::formats::Bytes{};
        if(!force&&state==projectPluginState)return;
        projectPluginState=state;
        if(pluginInstruments||!state.empty())projectPluginInstruments().restore(projectPluginState);
    }
    bool storePluginInstruments(){
        try{if(pluginInstruments)pluginInstruments->store();return true;}
        catch(const std::exception& e){error(e.what());return false;}
    }
    void showMidiOptions(){
        const auto source=transportDocument();
        const auto* path=source?dm::enabledEmbeddedAudioPath(source->root()):nullptr;
        if(!path)path=playbackDefaultAudioPath();
        const auto name=path?juce::String(dm::documentName(*path)):
            juce::String(noDefaultAudioPath()?transportAudioPathNames.front():"Standard Stereo");
        performanceOptionsWindow=desktop::performanceOptionsDialog(*this,performanceOptions,audio.midi().inputs(),audio.midi().outputs(),
            audio.audioOutputs(),audio.stats(),name,canChangePerformanceAudio(),[safe=juce::Component::SafePointer<Main>(this)](const auto& next){
                if(safe)safe->applyPerformanceOptions(next);
            });
    }
    void showAddTracks(const std::shared_ptr<ProducerDocument>& document,bool initial=false,std::function<void()> finished={}) {
        addTracksDialog = desktop::segmentTracksDialog(*this, document->name(),
            [safe = juce::Component::SafePointer<Main>(this), document, initial, finished=std::move(finished)](auto selected) {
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
        newSegmentLengthDialog = desktop::segmentLengthDialog(*this,document->root(),
            [safe = juce::Component::SafePointer<Main>(this), document, finished=std::move(finished)](const auto& length) {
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
        newFileWindow = desktop::newFileDialog(*this,
            [safe = juce::Component::SafePointer<Main>(this),folder,session=std::weak_ptr(projectSession)](auto choices,bool useDefaultName) {
                if (safe&&session.lock()==safe->projectSession) safe->createNewFiles(std::move(choices),useDefaultName,folder);
            },folder==juce::File{});
    }
    void createNewFiles(std::vector<desktop::NewFileChoice> choices,bool useDefaultName,const juce::File& folder) {
        if(choices.empty())return;
        auto choice=std::move(choices.front());
        choices.erase(choices.begin());
        std::function<void()> remaining;
        if(!choices.empty())
            remaining=[safe=juce::Component::SafePointer<Main>(this),choices=std::move(choices),useDefaultName,folder]() mutable {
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
                if(tree.isShowing())tree.grabKeyboardFocus();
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
            auto window=std::make_unique<desktop::StylePlayerDialog>(*this,saved.has_value());
            auto* dialog=window.get();
            dialog->segmentName.setText(output?output->name():source->name()+" Arrangement",false);
            dialog->measures.setText(juce::String(settings.measures),false);
            dialog->motifStartMeasure.setText(juce::String(settings.motifMeasure),false);
            dialog->seed.setText(juce::String(settings.seed),false);
            dialog->style.addItemList(menuNames(styles,false),1);
            dialog->chordMap.addItemList(menuNames(maps,true),1);
            dialog->harmony.addItemList(menuNames(templates,true),1);
            const auto select=[](juce::ComboBox& box,int index){box.setSelectedId(index,juce::dontSendNotification);};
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
                const auto set=[](juce::ComboBox& box,const auto& selected){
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
            const auto choice=[](const juce::ComboBox& field){return field.getSelectedId()-1;};
            const auto readSettings=[dialog,parseNumber,choice]{
                const auto number=[parseNumber](const juce::TextEditor& field,std::uint32_t limit){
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
            entryDialog=std::move(window);
            dialog->enterModalState(true,juce::ModalCallbackFunction::create(
                [safe=juce::Component::SafePointer<Main>(this),window=juce::Component::SafePointer<desktop::StylePlayerDialog>(dialog),
                    readInputs,arrange,output](int result){
                    if(window){
                        window->stopLengthPreview();
                        window->stopMotifPreview();
                        window->setVisible(false);
                    }
                    if(!safe||!window||!result)return;
                    try{
                        const auto name=window->segmentName.getText().trim().toStdString();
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
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,"StylePlayer",message);
                        }
                    }catch(const std::exception& e){safe->error(e.what());}
                }),false);
        }catch(const std::exception& e){error(e.what(),this);}
    }
    void showComposeWarning(const juce::String& message,ProducerWarningDialog::Layout layout) {
        const juce::Component::SafePointer previousFocus(juce::Component::getCurrentlyFocusedComponent());
        auto* dialog=new ProducerWarningDialog(*this,"Signpost Track",message,layout);
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),focus=previousFocus](int) mutable{
                if(safe)safe->restoreWindowFocus(focus);
            }),true);
        dialog->focusOK();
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
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Signpost Track",
                "Unable to compose chords.\n"+reason,"OK",this);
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
                    {391,165,{63,20,311,86},{22,25},juce::Colours::white});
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
                    {391,126,{63,18,311,44},{22,24},juce::Colours::white});
                return;
            }
            if(map->nodes.empty()||dm::hasChordMapSignpostRoles(*map)){
                applyChordComposition(segment,track,map->nodes.empty()?0:nextChordPathSeed++);
                return;
            }
            entryDialog=std::make_unique<AppOwnedAlertWindow>("Compose Chords",
                "Replace the Chord Track in these groups using "+juce::String(map->name)+" and the selected Signpost Track?",
                juce::MessageBoxIconType::NoIcon,this);
            entryDialog->setLookAndFeel(&look);
            entryDialog->addTextEditor("seed","0","Seed (0–4294967295)");
            entryDialog->addButton("Compose",1,juce::KeyPress(juce::KeyPress::returnKey));
            entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
            entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
                [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get()),
                    segment,track](int result){
                    if(dialog)dialog->setVisible(false);
                    if(!safe||!dialog||result!=1)return;
                    try{
                        const auto text=dialog->getTextEditorContents("seed").trim().toStdString();
                        std::uint32_t seed=0;
                        const auto parsed=std::from_chars(text.data(),text.data()+text.size(),seed);
                        if(parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size())
                            throw std::runtime_error("Enter a seed from 0 to 4294967295");
                        safe->applyChordComposition(segment,track,seed);
                    }catch(const std::exception& e){safe->error(e.what());}
                }),false);
        }catch(const std::exception& e){warn(juce::String::fromUTF8(e.what()));}
    }
    void showNewProject(const juce::String& initialName = "Project1",std::function<void()> finished={}) {
        entryDialog=std::make_unique<AppOwnedAlertWindow>("New Project","Create a Project to own its documents.",juce::MessageBoxIconType::NoIcon,this);entryDialog->setLookAndFeel(&look);
        entryDialog->addTextEditor("name",initialName,"Name:");entryDialog->addButton("Create",1,juce::KeyPress(juce::KeyPress::returnKey));entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get()),
             finished=std::move(finished)](int result){
                if(dialog)dialog->setVisible(false);
                if(!safe||!dialog||result!=1)return;
                const auto name=dialog->getTextEditorContents("name").trim();
                if(name.isEmpty()){safe->error("Name must not be empty");return;}
                safe->replaceProject(std::make_shared<producer::project::Session>(name.toStdString()));
                if(finished)finished();
            }),false);
    }
    void chooseOpen(){
        chooser=std::make_unique<juce::FileChooser>("Open Producer document",juce::File{},"*.pro;*.sgp;*.sgt;*.stp;*.sty;*.bnp;*.bnd;*.dlp;*.dls;*.wav;*.wvp;*.cdp;*.cdm;*.aup;*.spp;*.cop;*.tgp;*.mid;*.midi");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe=juce::Component::SafePointer<Main>(this)](const auto& selected){if(safe&&selected.getResult().existsAsFile())safe->openPath(selected.getResult());});
    }
    void chooseReferenceProject(){
        if(confirmationPending)return;
        chooser=std::make_unique<juce::FileChooser>("Open Reference Project",juce::File{},"*.pro");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Main>(this)](const auto& selected){
                if(!safe||selected.getResult()==juce::File{})return;
                try{
                    const auto path=std::filesystem::canonical(selected.getResult().getFullPathName().toStdString());
                    auto session=std::make_shared<const project::Session>(project::Session::load(path));
                    if(safe->projectSession->attachReferenceProject(std::move(session)))safe->refresh();
                }catch(const std::exception& e){safe->error(e.what());}
            });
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
        workspace.addDocument(preview,juce::Colour(0xffc0c0c0),true);
        workspace.fitWindows();
        workspace.setActiveDocument(preview);
    }
    void confirmReferenceProjectClose(const std::shared_ptr<const project::Session>& reference) {
        if(confirmationPending)return;
        const auto files=projectSession->filesLinkedFrom(*reference);
        const auto close=[safe=juce::Component::SafePointer<Main>(this),reference,linked=!files.empty()]{
            if(!safe)return;
            if(linked&&safe->audio.playing())safe->stopMusic();
            safe->projectSession->detachReferenceProject(*reference);
            safe->workspace.closeProjectDocuments([&](const juce::Component& component){
                const auto* preview=dynamic_cast<const ReferenceSegmentPreview*>(&component);
                return !preview||preview->project!=reference;
            });
            safe->refresh();
        };
        if(files.empty()){close();return;}
        juce::String message="Closing this Reference Project makes these Segment Trigger links unavailable in the current Project.\n";
        for(const auto& file:files)message+="\n"+juce::String(file.string());
        confirmationPending=true;
        confirmation=juce::AlertWindow::showScopedAsync(juce::MessageBoxOptions()
            .withTitle("Close Reference Project "+juce::String(reference->name())).withMessage(message)
            .withIconType(juce::MessageBoxIconType::WarningIcon)
            .withButton(juce::MessageBoxButtonOptions("Yes",1))
            .withButton(juce::MessageBoxButtonOptions("No",0).withRole(juce::MessageBoxButtonRole::cancel).withPreferredAction())
            .withAssociatedComponent(this),[safe=juce::Component::SafePointer<Main>(this),close](int answer){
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
            saveProjectToFile([safe=juce::Component::SafePointer<Main>(this)](bool saved){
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
            [safe=juce::Component::SafePointer<Main>(this),session=std::weak_ptr(projectSession),folder](const auto& name){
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
    static juce::int64 clipboardRevision() {
#if JUCE_MAC
        return desktop::projectClipboardChangeCount();
#else
        return 0;
#endif
    }
    bool treeHasEditFocus() const {
        const auto* focused=getCurrentlyFocusedComponent();
        if(!focused)focused=menuReturnFocus.getComponent();
        return focused&&(focused==&tree||tree.isParentOf(focused))&&!dynamic_cast<const juce::TextEditor*>(focused);
    }
    static bool isTreeClipboardCommand(int command) {
        return command==editCut||command==editCopy||command==editPaste||command==editPasteOverwrite;
    }
    const ProjectItem* selectedProjectTreeItem() const {
        const auto* item=dynamic_cast<const ProjectItem*>(tree.getSelectedItem(0));
        return item&&item->getRowNumberInTree()>=0&&!item->unavailable?item:nullptr;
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
        return treeClipboard&&treeClipboard->clipboardRevision==clipboardRevision();
    }
    bool canPasteTreePath(const juce::File& folder) const {
        if(!canUseProjectFolder(folder))return false;
        if(!hasTreeClipboard())return !projectClipboardFiles().isEmpty();
        return treeClipboard->snapshot||
            (treeClipboard->session.lock()==projectSession&&canTransferTreePath(treeClipboard->source,folder,!treeClipboard->cut));
    }
    bool canEditTree(int command) const {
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
        if(!item||!canEditTree(command))return;
        if(item->motifOwner)editTreeMotif(command,item->motifOwner,item->motifIndex);
        else if(command==editPaste)pasteTreePath(*treePasteFolder(*item));
        else copyTreePath(item->dragDescription,command==editCut);
    }
    void copyTreePath(juce::var source,bool cut) {
        if(cut&&!canCutTreePath(source))return;
        if(!flushScripts())return;
        std::optional<project::DocumentSnapshot> snapshot;
        if(!cut)if(const auto document=treePathDocument(source))snapshot=document->snapshot();
        if(!snapshot&&!canCutTreePath(source))return;
        treeClipboard=TreeClipboard{std::move(snapshot),std::move(source),projectSession,clipboardRevision(),cut};
        clipboard={};
        commands.commandStatusChanged();
    }
    void addTreePasteItem(juce::PopupMenu& menu,const juce::File& folder) {
        menu.addItem(TRANS("Paste"),canPasteTreePath(folder),false,
            projectMenuAction([folder](Main& main){main.pasteTreePath(folder);}));
    }
    void pasteTreePath(const juce::File& folder) {
        if(!canPasteTreePath(folder))return;
        if(!hasTreeClipboard()){
            insertProjectPaths(projectClipboardFiles(),folder);
            return;
        }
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
            if(tree.isShowing())tree.grabKeyboardFocus();
            commands.commandStatusChanged();
            return true;
        }catch(const std::exception& e){error(e.what());return false;}
    }
    void confirmTreeAction(const juce::String& title,const juce::String& message,const juce::String& button,
            std::function<void(Main&)> action) {
        if(confirmationPending||afterTake||recordTake)return;
        entryDialog=std::make_unique<AppOwnedAlertWindow>(title,message,juce::MessageBoxIconType::WarningIcon,this);
        auto* dialog=entryDialog.get();
        dialog->setLookAndFeel(&look);
        dialog->addButton(button,1);
        dialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey),juce::KeyPress(juce::KeyPress::returnKey));
        confirmationPending=true;
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),window=juce::Component::SafePointer<juce::AlertWindow>(dialog),
             session=std::weak_ptr(projectSession),action=std::move(action)](int answer){
                if(window)window->setVisible(false);
                if(!safe)return;
                safe->confirmationPending=false;
                if(answer!=1||session.lock()!=safe->projectSession)return;
                try{action(*safe);}
                catch(const std::exception& e){safe->error(e.what());}
            }),false);
        if(auto* cancel=dialog->getButton("Cancel"))cancel->grabKeyboardFocus();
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
            main.workspace.closeProjectDocuments([&](const juce::Component& view){
                const auto* editor=dynamic_cast<const DocumentEditor*>(&view);
                return !editor||std::ranges::find(removed,editor->document)==removed.end();
            });
            main.refresh();
        });
    }
    void beginProjectRename() {
        if(!rootItem||!tree.isShowing())return;
        const auto previous=projectSession->project().path();
        tree.scrollToKeepItemVisible(rootItem);
        tree.beginRename(rootItem->renameBounds(),projectSession->name(),
            [safe=juce::Component::SafePointer<Main>(this),session=std::weak_ptr(projectSession),previous](const auto& name){
                if(!safe||session.lock()!=safe->projectSession)return;
                try {
                    safe->projectSession->renameProject(name.toStdString());
                    if(!previous.empty()&&previous!=safe->projectSession->project().path())
                        safe->recentProjects.removeFile(juce::File(previous.string()));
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
        chooser=std::make_unique<juce::FileChooser>("Duplicate "+juce::String(projectSession->name()),suggested.withFileExtension(".pro"),"*.pro");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession](const auto& selected){
                const auto file=selected.getResult();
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
        entryDialog=std::make_unique<AppOwnedAlertWindow>("Delete Project",message,juce::MessageBoxIconType::WarningIcon,this);
        entryDialog->setLookAndFeel(&look);
        if(path.empty())entryDialog->addButton("Delete",1);
        else {
#if JUCE_MAC
            entryDialog->addButton("Delete Design Files",2);
#endif
            entryDialog->addButton("Project File Only",1);
        }
        entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey),juce::KeyPress(juce::KeyPress::returnKey));
        confirmationPending=true;
        auto* dialog=entryDialog.get();
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),window=juce::Component::SafePointer<juce::AlertWindow>(dialog),
                session=projectSession,path](int answer){
                if(window)window->setVisible(false);
                if(!safe)return;
                safe->confirmationPending=false;
                if(answer==0||safe->projectSession!=session)return;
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
#if JUCE_MAC
                        desktop::trashProjectFiles(files);
#else
                        if(!projectFile.moveToTrash())throw std::runtime_error("Could not move the Project to Trash");
#endif
                        safe->recentProjects.removeFile(projectFile);
                        safe->saveRecentProjects();
                    }
                    safe->replaceProject(nullptr);
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
        if(auto* cancel=dialog->getButton("Cancel"))cancel->grabKeyboardFocus();
    }
    static constexpr const char* insertProjectFilter="*.sgp;*.sgt;*.stp;*.sty;*.bnp;*.bnd;*.dlp;*.dls;*.wvp;*.cdp;*.cdm;*.aup;*.spp;*.cop;*.tgp";
    juce::Array<juce::File> projectClipboardFiles() const {
        juce::Array<juce::File> files;
#if JUCE_MAC
        for(const auto& file:desktop::clipboardProjectFiles())
            if(file.existsAsFile()&&juce::WildcardFileFilter(insertProjectFilter,{},{}).isFileSuitable(file))files.add(file);
#endif
        return files;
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
            if(tree.isShowing())tree.grabKeyboardFocus();
        }catch(const std::exception& e){error(e.what());}
    }
    void chooseInsertProjectFiles(const juce::File& folder={}){
        if(!projectOpen)return;
        chooser=std::make_unique<juce::FileChooser>("Insert Files into Project",folder==juce::File{}?projectDirectory():folder,insertProjectFilter);
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles|
            juce::FileBrowserComponent::canSelectMultipleItems,
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession,folder](const auto& selected){
                if(safe&&safe->projectSession==session)safe->insertProjectPaths(selected.getResults(),folder);
            });
    }
    void chooseMediaImport(bool midi){
        chooser=std::make_unique<juce::FileChooser>(midi?"Import Standard MIDI File":"Import Wave File",
            juce::File{},midi?"*.mid;*.midi":"*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Main>(this)](const auto& selected){
                if(safe&&selected.getResult().existsAsFile())safe->openPath(selected.getResult());
            });
    }
    enum class ProjectImport { midi, wave, variations };
    void chooseProjectImport(ProjectImport mode,const juce::File& folder) {
        const auto title=mode==ProjectImport::midi?"Import MIDI Files as Segments":
            mode==ProjectImport::wave?"Import Wave Files as Segments":"Import Wave Files as Segment Variations";
        chooser=std::make_unique<juce::FileChooser>(title,folder==juce::File{}?projectDirectory():folder,mode==ProjectImport::midi?"*.mid;*.midi":"*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles|
            juce::FileBrowserComponent::canSelectMultipleItems,
            [safe=juce::Component::SafePointer<Main>(this),session=projectSession,mode,folder](const auto& chosen){
                if(safe&&safe->projectSession==session&&!chosen.getResults().isEmpty())
                    safe->importProjectFiles(chosen.getResults(),mode,folder);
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
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,"MIDI Import",notices.joinIntoString("\n"));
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
        if(exportJob&&sameOutputPath(destination,rangeExportFile.getFullPathName().toStdString()))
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
    bool waveCaptureUses(const std::filesystem::path& destination) const {
        return waveCapture&&std::any_of(waveCapture->destinations().begin(),waveCapture->destinations().end(),
            [&](const auto& path){return sameOutputPath(path,destination);});
    }
    void showWaveCaptureOptions(){
        if(fileOutputStartFailed)return;
        juce::PopupMenu menu;
        constexpr int cancelCapture=4;
        if(waveCapture)menu.addItem(cancelCapture,TRANS("Cancel WAV Capture"));
        else{
            menu.addSectionHeader("WAV Capture Source");
            menu.addItem(1,TRANS("Automatic"),true,waveCaptureSource==WaveCaptureSource::automatic);
            menu.addItem(2,TRANS("Mix Output"),true,waveCaptureSource==WaveCaptureSource::mix);
            menu.addItem(3,TRANS("AudioPath FileOutput"),true,waveCaptureSource==WaveCaptureSource::fileOutput);
        }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(waveCaptureButton),
            [safe=juce::Component::SafePointer<Main>(this)](int choice){
                if(!safe||!choice)return;
                if(choice==cancelCapture){
                    if(safe->waveCapture&&safe->waveCapture->cancel())safe->audio.setOutputCapture(nullptr);
                    return;
                }
                if(safe->waveCapture||safe->fileOutputStartFailed)return;
                safe->waveCaptureSource=static_cast<WaveCaptureSource>(choice);
                safe->updateWaveCaptureControls(safe->audio.stats().outputReady);
            });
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
        chooser=std::make_unique<juce::FileChooser>("Export to Wave: Set Filename",initial,"*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Main>(this)](const auto& chosen){
                const auto file=chosen.getResult();
                if(!safe||safe->waveCapture||file==juce::File{})return;
                if(!file.hasFileExtension("wav")){safe->error("Choose a .wav destination for WAV capture");return;}
                safe->waveCaptureFile=file;
                safe->waveCaptureName.setText(file.getFileName(),juce::dontSendNotification);
                safe->waveCaptureName.setTooltip(file.getFullPathName());
                safe->waveCaptureResult.clear();
                safe->updateWaveCaptureControls(safe->audio.stats().outputReady);
            });
    }
    void showFileOutputStartFailure(const std::filesystem::path& destination,const std::exception& failure){
        fileOutputStartFailed=true;
        waveCaptureResult="FileOutput capture could not start";
        updateWaveCaptureControls(audio.stats().outputReady);
        fileOutputWarning=std::make_unique<FileOutputWarning>(*this,
            juce::String::fromUTF8(destination.c_str()),juce::String::fromUTF8(failure.what()));
        auto* dialog=fileOutputWarning.get();
        dialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),window=juce::Component::SafePointer(dialog)](int){
                if(!safe||!window)return;
                window->setVisible(false);
                if(safe->waveCaptureButton.isShowing())safe->waveCaptureButton.grabKeyboardFocus();
            }),false);
        dialog->focusOK();
    }
    void clearWaveCaptureDestination(){
        waveCaptureFile=juce::File{};
        waveCaptureName.setText({},juce::dontSendNotification);
        waveCaptureName.setTooltip({});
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
        const auto start=[safe=juce::Component::SafePointer<Main>(this),file,layout]{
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
        juce::AlertWindow::showAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::WarningIcon)
            .withTitle("Replace "+format+" capture?").withMessage("Replace "+file.getFileName()+" when this capture is saved?")
            .withButton(juce::MessageBoxButtonOptions("Replace",1).withRole(juce::MessageBoxButtonRole::destroy))
            .withButton(juce::MessageBoxButtonOptions("Cancel",0).withRole(juce::MessageBoxButtonRole::cancel).withPreferredAction())
            .withAssociatedComponent(this),[start=std::move(start)](int result){if(result==1)start();});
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
        waveCaptureBrowse.setEnabled(!waveCapture&&!fileOutputStartFailed);
        waveCaptureButton.setButtonText(fileOutputStartFailed?"Clear failed WAV capture":
            !waveCapture?"Start WAV Capture":recording?"Stop WAV Capture":"Finalizing WAV...");
        waveCaptureButton.setEnabled(fileOutputStartFailed||(waveCapture?recording||finishing:outputReady&&waveCaptureFile!=juce::File{}));
        waveCaptureButton.setToggleState(recording||fileOutputStartFailed,juce::dontSendNotification);
        const auto source=waveCaptureSource==WaveCaptureSource::mix?"Mix Output":
            waveCaptureSource==WaveCaptureSource::fileOutput?"AudioPath FileOutput":"Automatic";
        if(fileOutputStartFailed)waveCaptureButton.setTooltip("Clear failed WAV capture");
        else if(recording)waveCaptureButton.setTooltip("Stop WAV capture (right-click to cancel)");
        else if(finishing)waveCaptureButton.setTooltip("Finalizing WAV (right-click to cancel)");
        else waveCaptureButton.setTooltip(juce::String("Start or stop export to WAV file. Right-click to change source (")+source+").");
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
        midiCaptureFileType.refreshColour();
        chooser=std::make_unique<juce::FileChooser>("Export to MIDI: Set Filename",initial,"*.mid;*.midi");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,
            [safe=juce::Component::SafePointer<Main>(this)](const auto& chosen){
                if(!safe)return;
                if(safe->midiCaptureBrowse.isShowing()&&safe->midiCaptureBrowse.isEnabled())
                    safe->midiCaptureBrowse.grabKeyboardFocus();
                const auto file=chosen.getResult();
                if(safe->midiCapture||file==juce::File{})return;
                if(!file.hasFileExtension("mid;midi")){safe->error("Choose a .mid or .midi destination for MIDI capture");return;}
                safe->midiCaptureFile=file;
                safe->midiCaptureName.setText(file.getFileName(),juce::dontSendNotification);
                safe->midiCaptureName.setTooltip(file.getFullPathName());
                safe->midiCaptureResult.clear();
                safe->updateMidiCaptureControls(safe->audio.stats().outputReady);
            }, &midiCaptureFileType);
    }
    void showMidiCaptureOptions(){
        if(midiCapture||midiCaptureFile==juce::File{}||(midiExportStartWindow&&midiExportStartWindow->isVisible()))return;
        midiExportStartWindow=desktop::midiExportStartDialog(*this,midiCaptureLeadIn,
            [safe=juce::Component::SafePointer<Main>(this)](std::optional<bool> leadIn){
                if(!safe)return;
                if(leadIn){
                    safe->midiCaptureLeadIn=*leadIn;
                    safe->viewSettings->setValue("midi-capture-lead-in",*leadIn);
                }
                if(safe->midiCaptureButton.isShowing()&&safe->midiCaptureButton.isEnabled())
                    safe->midiCaptureButton.grabKeyboardFocus();
            });
    }
    void startMidiCapture(){
        const auto file=midiCaptureFile;
        if(file==juce::File{}||midiCapture)return;
        const auto start=[safe=juce::Component::SafePointer<Main>(this),file]{
            if(!safe||safe->midiCapture||safe->midiCaptureFile!=file)return;
            try{
                const auto path=file.getFullPathName().toStdString();
                if((safe->exportJob&&sameOutputPath(path,safe->rangeExportFile.getFullPathName().toStdString()))||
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
        midiCaptureBrowse.setEnabled(!midiCapture);
        midiCaptureButton.setEnabled(midiCapture?armed||recording:outputReady&&!audio.midiPerformanceRunning()&&midiCaptureFile!=juce::File{});
        midiCaptureButton.setButtonText(!midiCapture?"Arm MIDI Capture":armed?"Cancel MIDI Wait":
            recording?"Stop MIDI Capture":"Finalizing MIDI...");
        midiCaptureButton.setToggleState(armed||recording,juce::dontSendNotification);
        midiCaptureButton.setTooltip(midiCapture?midiCaptureButton.getButtonText():
            juce::String("Start or stop export to MIDI file. Right-click to set start time."));
        midiCaptureCancel.setEnabled(recording||stage==Stage::finishing);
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
                midiCaptureName.setText({},juce::dontSendNotification);
                midiCaptureName.setTooltip({});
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
        entryDialog=std::make_unique<AppOwnedAlertWindow>("Export Audio","Render the selected timeline once as stereo 16-bit PCM. Transport speed, count-in and repeats are excluded.",juce::MessageBoxIconType::NoIcon,this);
        entryDialog->setLookAndFeel(&look);
        entryDialog->addTextEditor("begin","0","Start (ticks):");
        entryDialog->addTextEditor("end",juce::String(static_cast<juce::int64>(source->segment().length)),"End (exclusive ticks):");
        entryDialog->addComboBox("rate",{"44100","48000","96000"},"Sample rate:");
        entryDialog->getComboBoxComponent("rate")->setSelectedId(2,juce::dontSendNotification);
        entryDialog->addButton("Choose File...",1,juce::KeyPress(juce::KeyPress::returnKey));
        entryDialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        entryDialog->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<Main>(this),dialog=juce::Component::SafePointer<juce::AlertWindow>(entryDialog.get()),source](int result){
                if(dialog)dialog->setVisible(false);
                if(!safe||!dialog||result!=1)return;
                try {
                    const auto integer=[&](const char* field){
                        const auto text=dialog->getTextEditorContents(field).trim().toStdString();
                        std::size_t used=0;const auto value=std::stoll(text,&used);
                        if(used!=text.size())throw std::runtime_error("Enter whole tick values");
                        return value;
                    };
                    const auto begin=integer("begin"),end=integer("end");
                    if(begin<0||begin>=end||end>source->segment().length)throw std::runtime_error("Export range must be inside the Segment");
                    const auto rate=dialog->getComboBoxComponent("rate")->getText().getDoubleValue();
                    const auto folder=source->path().empty()?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):juce::File(source->path().string()).getParentDirectory();
                    safe->chooser=std::make_unique<juce::FileChooser>("Export Audio",folder.getChildFile(source->name()+".wav"),"*.wav");
                    safe->chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,
                        [safe,source,begin,end,rate](const auto& chosen){
                            const auto file=chosen.getResult();
                            if(!safe||safe->exportJob||safe->preparingPluginExport||file==juce::File{})return;
                            try {
                                if(!file.hasFileExtension("wav"))throw std::runtime_error("Choose a .wav destination for audio export");
                                if(safe->waveCaptureUses(file.getFullPathName().toStdString()))
                                    throw std::runtime_error("WAV capture is already using this destination");
                                if(safe->midiCapture&&sameOutputPath(file.getFullPathName().toStdString(),safe->midiCaptureFile.getFullPathName().toStdString()))
                                    throw std::runtime_error("MIDI capture is already using this destination");
                                safe->startRangeExport(safe->exportRequest(*source,file,begin,end,rate),file);
                            }catch(const std::exception& e){safe->error(e.what());}
                        });
                }catch(const std::exception& e){safe->error(e.what());}
            }),false);
    }
    void startRangeExport(desktop::AudioExportRequest request,const juce::File& file){
        const auto rate=request.sampleRate;
        preparingPluginExport=true;
        commands.commandStatusChanged();
        auto complete=[safe=juce::Component::SafePointer<Main>(this),session=projectSession,request=std::move(request),file]
            (auto rack,auto problem) mutable{
            if(!safe||safe->projectSession!=session)return;
            safe->preparingPluginExport=false;
            try{
                if(!problem.empty())throw std::runtime_error(problem);
                if(safe->waveCaptureUses(file.getFullPathName().toStdString()))
                    throw std::runtime_error("WAV capture is already using this destination");
                request.instruments=std::move(rack);
                safe->exportJob=std::make_unique<desktop::AudioExportJob>(std::move(request));
                safe->rangeExportFile=file;
                safe->exportName=file.getFileName();safe->exportResult.clear();
                safe->exportFraction=-1;
                safe->exportProgress.setTextToDisplay("Preparing audio...");
                safe->cancelExport.setEnabled(true);safe->resized();
            }catch(const std::exception& e){safe->error(e.what());}
            safe->commands.commandStatusChanged();
        };
        if(pluginInstruments)pluginInstruments->prepareExport(rate,std::move(complete));
        else complete(std::shared_ptr<engine::InstrumentRack>{},std::string{});
    }
    void pollExport(){
        if(!exportJob)return;
        using Stage=desktop::AudioExportJob::Stage;
        const auto stage=exportJob->stage();
        if(stage==Stage::preparing||stage==Stage::rendering||stage==Stage::cancelling||stage==Stage::publishing){
            exportFraction=exportJob->fraction();
            cancelExport.setEnabled(stage==Stage::preparing||stage==Stage::rendering);
            if(stage==Stage::cancelling){exportFraction=-1;exportProgress.setTextToDisplay("Cancelling...");}
            else if(stage==Stage::preparing)exportProgress.setTextToDisplay("Preparing audio...");
            else if(stage==Stage::publishing||exportFraction>=1)exportProgress.setTextToDisplay("Finalizing...");
            else exportProgress.setTextToDisplay("Exporting " + juce::String(static_cast<int>(std::max(0.0,exportFraction)*100)) + "%");
            return;
        }
        if(stage==Stage::succeeded)exportResult="Exported "+exportName;
        else if(stage==Stage::cancelled)exportResult="Audio export cancelled";
        else {
            exportResult="Audio export failed";
            try{exportJob->rethrowFailure();}catch(const std::exception& e){if(!quitAfterExport)error(e.what());}
            catch(...){if(!quitAfterExport)error("Unknown audio export failure");}
        }
        exportJob.reset();resized();
        completeQuitAfterExports();
    }
    void chooseMidiExport(){
        const auto document=target();if(!document||document->kind()!=dm::Kind::segment)return;
        try {
            auto output=std::make_shared<producer::formats::MidiExport>(producer::formats::exportMidi(document->root()));
            const auto folder=document->path().empty()?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):juce::File(document->path().string()).getParentDirectory();
            chooser=std::make_unique<juce::FileChooser>("Export Standard MIDI File",folder.getChildFile(document->name()+".mid"),"*.mid");
            chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,
                [safe=juce::Component::SafePointer<Main>(this),output](const auto& selected){if(!safe||selected.getResult()==juce::File{})return;try{
                    const auto path=selected.getResult().getFullPathName().toStdString();
                    if((safe->midiCapture&&sameOutputPath(path,safe->midiCaptureFile.getFullPathName().toStdString()))||
                        safe->waveCaptureUses(path))
                        throw std::runtime_error("A performance capture is already using this destination");
                    producer::formats::writeFileAtomic(path,output->bytes);
                    if(!output->notices.empty()){juce::String message;for(const auto& line:output->notices)message+=juce::String(line)+"\n";juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,"MIDI Export",message);}
                }catch(const std::exception& e){safe->error(e.what());}});
        }catch(const std::exception& e){error(e.what());}
    }
    void save(bool as){
        if(!flushScripts())return;
        if(const auto document=saveTarget())saveDocumentFromCommand(document,as);
    }
    void saveDocumentFromCommand(const std::shared_ptr<ProducerDocument>& document,bool as){
        auto* editor=dynamic_cast<ScriptEditor*>(rootEditor(document));
        if(!editor){saveDocument(document,as);return;}
        saveDocument(document,as,[safe=juce::Component::SafePointer<ScriptEditor>(editor)](bool saved){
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
        const auto commit=[safe=juce::Component::SafePointer<Main>(this),session=projectSession,document,segmentSaveAs,done=std::move(done)](const juce::File& file){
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
                    session->saveDocument(*document,file.getFullPathName().toStdString());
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
                    if(safe->tree.isShowing())safe->tree.grabKeyboardFocus();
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
        chooser=std::make_unique<juce::FileChooser>(segmentSaveAs?"Save Segment As":"Save Producer document",initial,segmentSaveAs?"*.sgp":"*");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,
            [commit](const auto& selected){commit(selected.getResult());});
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
        const auto commit=[safe=juce::Component::SafePointer<Main>(this),session=projectSession,done=std::move(done)](const juce::File& file) {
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
        chooser=std::make_unique<juce::FileChooser>("Save Project and child documents",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(projectSession->name()+".pro"),"*.pro");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,
            [commit](const auto& selected){commit(selected.getResult());});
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
        fromStartButton.setRetainIconColoursWhenDisabled(closedProject);
        playButton.setRetainIconColoursWhenDisabled(closedProject);
        recordButton.setRetainIconColoursWhenDisabled(closedProject);
        transportTransition.setPrimaryActionAvailable(canTransition());
        transportTransition.setEnabled(canConfigureTransition());
        const bool wavePlaying=waveTransportAuditioning();
        const bool showStop=playing||wavePlaying||showClosedProjectStop;
        fromStartButton.setIcon(showStop?ToolbarIcon::stop:ToolbarIcon::fromStart);
        fromStartButton.setButtonText(ui(showStop?"Stop Immediately":"Play From Start"));
        fromStartButton.setTooltip(ui(playing?"Stop Immediately. Ctrl+click to stop Primary only.":
            showStop?"Stop Immediately":"Play From Start"));
        fromStartButton.setEnabled(playing||showClosedProjectStop||(hasPlayableTransportTarget()&&!recordTake));
        playButton.setIcon(showStop?ToolbarIcon::stopAtBoundary:ToolbarIcon::play);
        playButton.setButtonText(ui(showStop?"Stop at Boundary":"Play"));
        playButton.setTooltip(ui(showStop?"Stop at Boundary":"Play (Space)"));
        playButton.setEnabled(playing||hasPlayableTransportTarget());
        const bool auxiliary=!playing&&!wavePlaying&&(audio.auditioning()||hasSecondaries()||pendingScriptPrimary.has_value());
        // The toolbar hides its children as a group. Panic's local visibility follows the Project.
        if(auxiliary!=showAuxiliaryStop||panicButton.isVisible()!=projectOpen){
            showAuxiliaryStop=auxiliary;
            resized();
        }
        stopBeatButton.setEnabled(playing);
        stopMeasureButton.setEnabled(playing);
    }
    void timerCallback() override {
        if(pluginInstruments)pluginInstruments->poll();
        commitLoopComposition();
        updateWaveAudition();
        pollExport();
        pollWaveCapture();
        pollMidiCapture();
        if(++midiPollTicks%30==0)audio.midi().poll();const auto midi=audio.midi().status();if(midi.disconnects!=seenDisconnects){seenDisconnects=midi.disconnects;audio.stop(true);}
        drainRecording();dispatchScriptTracks();audio.collectRetired();pollTransition();const bool scriptEnded=pollScriptPrimary();
        const auto timing=audio.transportPosition();const auto stats=audio.stats();
        if(const auto rate=dlsOutputRate(stats);rate!=dlsAuditionRate){
            dlsAuditionRate=rate;
            sequenceAuditionNotices.clear();
            refreshDlsAuditionNotices();
        }
        updateWaveCaptureControls(stats.outputReady);
        updateMidiCaptureControls(stats.outputReady);
        const bool showCursor=transportTools.playCursor.getToggleState(),soundingAudio=audio.playing();
        const bool playing=timing.active()&&timing.run!=handledTransportEnd;
        const auto root=audioDocument.lock();
        const auto ref=audio.referencedPrimary();const auto sounding=ref?referencedDocument(*ref):root;
        const auto replacedPrimary=showCursor&&timing.replacedPrimary?root:nullptr;
        const bool directSegment=!ref&&!playingStyle&&!scriptPrimary&&!pendingScriptPrimary;
        if(synthTools.isShowing())updateSynthStatus(stats);
        if(outputTools.isShowing())outputTools.update();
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
        elapsedStatus.setText(ui("Elapsed")+" "+formatTransportTime(elapsed),juce::dontSendNotification);
        offsetStatus.setText(ui("Offset %s",formatTransportOffset(offset,livePosition||cancelledCountIn)),juce::dontSendNotification);
        const auto* activeBand=dynamic_cast<BandEditor*>(workspace.getActiveDocument());
        const auto* dls=dynamic_cast<DlsEditor*>(workspace.getActiveDocument());
        if(dls&&dls->openedPoolWave()){
            elapsedStatus.setText(dls->waveZoomStatus(),juce::dontSendNotification);
            offsetStatus.setText(dls->waveFormatStatus(),juce::dontSendNotification);
        }else if(const auto* wave=dynamic_cast<WaveEditor*>(workspace.getActiveDocument())){
            elapsedStatus.setText(wave->zoomStatus(),juce::dontSendNotification);
            offsetStatus.setText(wave->formatStatus(),juce::dontSendNotification);
        }
        const bool showStatus=viewVisible(statusBar);
        const bool showPosition=showStatus&&!projectWasClosed&&!idleWorkspace&&!activeBand;
        offsetStatus.setVisible(showPosition&&!offsetStatus.getBounds().isEmpty());
        elapsedStatus.setVisible(showPosition&&!elapsedStatus.getBounds().isEmpty());
        bandMixStatus.setText(activeBand?activeBand->mixStatus():juce::String{},juce::dontSendNotification);
        bandMixStatus.setVisible(showStatus&&activeBand&&bandMixStatus.getText().isNotEmpty());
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
        noteStatus.setText(eventStatus,juce::dontSendNotification);
        noteStatus.setVisible(showPosition&&!noteStatus.getBounds().isEmpty()&&eventStatus.isNotEmpty());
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
        else if(auto hint=transportTools.hoverStatus();hint.isNotEmpty())label=hint;
        else if(transportTransition.isVisible()&&transportTransition.isEnabled()&&transportTransition.isMouseOver())label=transportTransition.getTooltip();
        else if(tempoModifierButton.isVisible()&&tempoModifierButton.isMouseOver())label=tempoModifierButton.getTooltip();
        else if(midiCaptureBrowse.isVisible()&&midiCaptureBrowse.isMouseOver())label=midiCaptureBrowse.getTooltip();
        status.setText(label,juce::dontSendNotification);
        recordButton.setIcon(recordTake?ToolbarIcon::stopRecording:ToolbarIcon::record);
        recordButton.setButtonText(ui(recordTake?"Stop MIDI Recording":"Record MIDI"));
        recordButton.setTooltip(ui(recordTake?"Stop MIDI Recording (Ctrl+R)":"Toggle MIDI Recording (Ctrl+R)"));
        recordButton.setEnabled(recordTake||(!primaryStyle&&waveTransport.document.expired()&&chordMapTransport.expired()&&
            transitionRequests.empty()&&transportDocument()&&midi.enabled&&midi.inputConnected));
        updateTransportButtons(playing);
        tempoModifierButton.setEnabled(transitionRequests.empty());
        transportTools.metronome.setEnabled(transitionRequests.empty());
        if(bookmarkList.isShowing())updateBookmarkControls();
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
            if(showCursor&&timing.phase==engine::TransportPhase::playing&&playing&&view->document==sounding)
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
        status.setTooltip(tooltip);
        updateTransportDisplay();commands.commandStatusChanged();
    }
    void updateSynthStatus(const engine::AudioStats& stats) {
        const auto& synth=stats.synth;
        const auto rate=stats.sampleRate;
        const auto percent=[](double value){return juce::String(value,1).paddedLeft('0',4)+"%";};
        synthTools.cpu.setText("CPU "+percent(synth.callbackPercent)+" Peak "+
            percent(synth.peakCallbackPercent)+" at "+formatTransportTime(synth.peakCallbackAtSeconds),juce::dontSendNotification);
        synthTools.voices.setText("Voices "+juce::String(synth.voices)+" Peak "+juce::String(synth.peakVoices)+
            " at "+formatTransportTime(synth.peakVoicesAtSeconds),juce::dontSendNotification);
        synthTools.memory.setText("Memory Use "+juce::String(static_cast<double>(synth.loadedPcmBytes)/1024,1)+" KiB",juce::dontSendNotification);
        synthTools.latency.setText(stats.outputReady&&rate>0
            ?"Latency "+juce::String(1000.0*synth.outputLatencySamples/rate,1)+" ms":"Latency —",juce::dontSendNotification);
        synthTools.latency.setTooltip("Output latency reported by the device. Callback buffer: "+juce::String(stats.bufferFrames)+" frames.");
        synthTools.reset.setEnabled(stats.outputReady);
    }
};

class Window final : public juce::DocumentWindow {
public:
    explicit Window(const juce::File& viewSettings, bool useAppKit)
        : DocumentWindow("DirectMusic Producer",juce::Colour(0xffc0c0c0),allButtons,!useAppKit) {
        setUsingNativeTitleBar(true);
        content=new Main(viewSettings);
        setContentOwned(content,true);
        setResizable(true,true);
        centreWithSize(1280,800);
        setResizeLimits(324,580,3200,2400);
        const auto state=content->mainWindowState();
#if JUCE_MAC
        if (useAppKit) {
            const bool fullScreen=state.startsWithIgnoreCase("fs ");
            if (state.isNotEmpty()) restoreWindowStateFromString(fullScreen ? state.substring(3) : state);
#if PRODUCER_DESKTOP_RESKIA
            if (desktop::appKitReskiaFrameRequested()) setLookAndFeel(&content->getLookAndFeel());
#endif
            const auto peerOptions=juce::DesktopWindowOptions().withStyleFlags(getDesktopWindowStyleFlags());
            appKit.emplace(*this,peerOptions,getBounds(),juce::Point<int>{324,580},juce::Point<int>{3200,2400},
                           [this] { closeButtonPressed(); },nullptr,std::function<void()>{},true);
            content->restoreFloatingToolbars();
            appKit->show(fullScreen);
            juce::Logger::writeToLog("Main window: AppKit");
        } else
#endif
        {
            if (state.isNotEmpty()) restoreWindowStateFromString(state);
            content->restoreFloatingToolbars();
            setVisible(true);
        }
#if PRODUCER_DESKTOP_RESKIA
        desktop::observeWindowBackingChanges(*this);
#endif
    }
    ~Window() override {
#if JUCE_MAC
        if (appKit) {
            content->rememberMainWindowState(appKit->windowState());
            setLookAndFeel(nullptr);
            content=nullptr;
            clearContentComponent();
            appKit.reset();
            return;
        }
#endif
        content->rememberMainWindowState(getWindowStateAsString());
    }
    Main* content=nullptr;
    void closeButtonPressed() override {juce::JUCEApplication::getInstance()->systemRequestedQuit();}
private:
#if JUCE_MAC
    std::optional<desktop::AppKitWindow> appKit;
#endif
    bool keyPressed(const juce::KeyPress& key) override {
        // Without a focused child JUCE sends the key directly to this window.
        if(key==juce::KeyPress(juce::KeyPress::F1Key,0,0))
            return content->perform(juce::ApplicationCommandTarget::InvocationInfo(helpContext));
        return juce::DocumentWindow::keyPressed(key);
    }
    void activeWindowStatusChanged() override {
        juce::DocumentWindow::activeWindowStatusChanged();
        if(isActiveWindow()&&content)content->focusOpenedProjectTree();
    }
};
class ProducerApplication final : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override {return "DirectMusic Producer";}
    const juce::String getApplicationVersion() override {return "0.1.0";}
    void initialise(const juce::String& commandLine) override {
        auto args=juce::StringArray::fromTokens(commandLine,true);
        const auto argument=[&](const char* flag){const auto i=args.indexOf(flag);return i>=0&&i+1<args.size()?args[i+1].unquoted():juce::String{};};
        const auto viewSettings=argument("--ui-settings");
        if(args.contains("--ui-settings")&&!juce::File::isAbsolutePath(viewSettings)){
            juce::Logger::writeToLog("--ui-settings requires an absolute file path");setApplicationReturnValue(1);quit();return;
        }
#if JUCE_MAC
        const auto useAppKit=desktop::appKitWindowsRequested();
#else
        constexpr bool useAppKit=false;
#endif
        desktop::setProducerDefaultLook(true);
        window=std::make_unique<Window>(viewSettings.isEmpty()?juce::File{}:juce::File(viewSettings),useAppKit);
        if(const auto file=argument("--open");file.isNotEmpty()){
            if(!window->content->openPath(juce::File(file),!args.contains("--quiet-import"),Main::ProjectOpenView::firstDocument))setApplicationReturnValue(1);
        } else {
            constexpr const char* independentRuns[]{"--smoke-test","--audio-probe","--performance-probe",
                "--dls-audition-probe","--wave-audition-probe","--document-audio-probe","--export-audio"};
            if(std::none_of(std::begin(independentRuns),std::end(independentRuns),[&](const auto flag){return args.contains(flag);}))
                window->content->restoreLastProject();
        }
        if(const auto output=argument("--export-audio");output.isNotEmpty()){const auto begin=argument("--export-begin").getLargeIntValue(),end=argument("--export-end").getLargeIntValue();window->content->exportAudioPath(juce::File(output),begin,end,argument("--export-rate").isEmpty()?48000:argument("--export-rate").getDoubleValue(),[this](bool ok){if(!ok)setApplicationReturnValue(1);});}
        const auto snapshot=argument("--snapshot");
        if(snapshot.isNotEmpty()){
#if PRODUCER_DESKTOP_RESKIA
            if(args.contains("--snapshot-reskia"))window->content->selectSequenceRendererForSnapshot();
#endif
            const auto delay = argument("--snapshot-delay-ms");
            const auto milliseconds = delay.isEmpty() ? 1000 : std::clamp(delay.getIntValue(), 1, 60000);
            juce::Timer::callAfterDelay(milliseconds,[this,snapshot]{if(window&&!window->content->snapshot(juce::File(snapshot)))setApplicationReturnValue(1);});
        }
        if(const auto probe=argument("--performance-probe");probe.isNotEmpty()){
            const auto seconds=argument("--seconds");
            performanceProbe(juce::File(probe),std::clamp(seconds.isEmpty()?10:seconds.getIntValue(),3,3600),
                             argument("--audio-device").toStdString());
        }
        else if(const auto probe=argument("--dls-audition-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),false,true,1);}
        else if(const auto probe=argument("--wave-audition-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),false,true,2,true);}
        else if(const auto probe=argument("--audio-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),true);}
        else if(const auto probe=argument("--monitor-probe");probe.isNotEmpty()){monitorProbe(juce::File(probe));}
        else if(const auto probe=argument("--document-audio-probe");probe.isNotEmpty()){audioProbe(juce::File(probe),false,false,(args.contains("--require-dls")?1u:0u)|(args.contains("--require-waves")?2u:0u)|(args.contains("--require-pcm")?4u:0u));}
        else if(args.contains("--smoke-test"))juce::Timer::callAfterDelay(2500,[]{juce::JUCEApplication::quit();});
    }
    void shutdown() override {
        loadTimer.reset();
        window.reset();
        desktop::setProducerDefaultLook(false);
    }
    void systemRequestedQuit() override {if(window)window->content->requestQuit([]{juce::JUCEApplication::quit();});else quit();}
private:
    std::unique_ptr<Window> window;
    producer::engine::AudioStats first;
    struct ProbeTimer : juce::Timer {std::function<void()> action;void timerCallback() override {if(action)action();}};
    std::unique_ptr<ProbeTimer> loadTimer;
    unsigned loadEdits=0,loadFailures=0;
    producer::engine::AudioStats loadBaseline;
    double loadBegan=0;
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
START_JUCE_APPLICATION(ProducerApplication)
