#pragma once

#include "DirectEditorPresentation.h"
#include <juce_events/juce_events.h>
#include <optional>
#include <vector>

namespace desktop {
class AppKitDocumentFrameInput;
class NativeMinimisedStrip;
struct ProjectTreeDropHit;
class Workspace final {
public:
    enum class Arrangement { cascade, horizontal, vertical };
    using Document = DirectEditorPresentation;
    using DocumentReference = juce::WeakReference<Document>;
    using DragOverlayPainter = std::function<void(sequence::Painter&)>;
    using Bounds = sequence::Rect;

    explicit Workspace(bool maximiseOnOpen = false, bool useDocumentBackdrops = false);
    ~Workspace();
    std::function<void()> activeChanged, layoutChanged;
    std::function<void(Document*,std::function<void(bool)>)> confirmCloseDocument;
    std::function<Document*(Document*)> returnTargetForClose;
    bool addDocument(Document*, std::uint32_t colour, bool deleteWhenRemoved);
    int getNumDocuments() const noexcept;
    Document* getDocument(int index) const noexcept;
    Document* getActiveDocument() const noexcept;
    juce::String documentTitle(const Document&) const;
    void setDocumentTitle(Document&, const juce::String&);
    bool usesNativeDocumentViews() const noexcept;
    void placeInWindow(void* layoutAnchor, void* layoutUnderlay, Bounds bounds);
    Bounds getBounds() const { return bounds_; }
    int getY() const { return static_cast<int>(bounds_.y); }
    ProjectTreeDropHit projectTreeDropAt(sequence::Point, const juce::var&) const;
    void nativeEditorFocusChanged(void* responder);
    void focusActiveDocument();
    void setNativeDragOverlay(Bounds bounds, DragOverlayPainter paint);
    std::vector<Document*> documentsFrontToBack() const;
    void setActiveDocument(Document*);
    std::optional<Bounds> floatingDocumentBounds(Document*) const;
    void setFloatingDocumentBounds(Document*, Bounds);
    void closeDocumentAsync(Document*, bool, std::function<void(bool)>);
    void closeAllDocumentsAsync(bool, std::function<void(bool)>);
    void closeProjectDocuments(const std::function<bool(const Document&)>& keep={});

    bool isMaximised() const noexcept;
    bool maximisesOnOpen() const noexcept;
    bool isMinimised(const Document*) const;
    void minimiseActive();
    void toggleActiveSize();
    void arrange(Arrangement);
    void fitWindows();

    int minimisedBarHeight(int width) const;
    void layoutMinimisedBar(Bounds bounds);

private:
    class Window;
    class MinimisedItem;
    using WindowReference = juce::WeakReference<Window>;
    using Reference = juce::WeakReference<Workspace>;
    struct ConstrainedWindow {
        WindowReference window;
        Bounds preferred, applied;
    };

    void syncMinimisedItems();
    std::unique_ptr<NativeMinimisedStrip> strip;
    std::vector<std::unique_ptr<MinimisedItem>> minimised;
    std::vector<ConstrainedWindow> constrained;
    WindowReference maximised;
    bool maximiseNextDocument=false;

    bool independentDocumentLayout_ = false;
    Bounds bounds_;
    Bounds getLocalBounds() const { return {0, 0, bounds_.width, bounds_.height}; }
    sequence::Point getPosition() const { return bounds_.origin(); }
    int getWidth() const { return static_cast<int>(bounds_.width); }
    int getHeight() const { return static_cast<int>(bounds_.height); }
    class Background;
    class DocumentBackdrops;
    std::unique_ptr<Background> background;
    std::unique_ptr<DocumentBackdrops> documentBackdrops;
    void* windowLayoutAnchor_ = nullptr;
    void* windowLayoutUnderlay_ = nullptr;
    bool windowPresented_ = false;
    struct FrameDrag {
        WindowReference window;
        Bounds bounds;
        sequence::Point position;
        unsigned hit;
    };
    std::unique_ptr<AppKitDocumentFrameInput> frameInput;
    std::optional<FrameDrag> frameDrag;
    bool isPresented() const;
    sequence::Point workspacePointFromScreen(sequence::Point) const;
    Window* frontWindowAt(sequence::Point workspacePoint) const;
    unsigned documentFrameAt(sequence::Point, int clickCount);
    std::vector<Window*> windowsBackToFront() const;
    void dragDocumentFrame(sequence::Point, bool finished);
    void paintChromeShadows(sequence::Painter&, const Window&, sequence::Rect) const;
    void placeBackground();
    void updateBackground();

    void activeDocumentChanged();
    void tryToCloseDocumentAsync(Document*, std::function<void(bool)>);
    void resized();
    void moved();

    Window* windowFor(const Document*) const;
    Document* selectedDocument() const noexcept;
    void selectDocument(Document*);
    int stackingIndex(Window&) const;
    void minimise(Window&);
    void maximise(Window&);
    void restoreActiveSize();
    void leaveMaximised();
    void updateWindowVisibility();
    void showRestored(Window&);
    void activateFrontWindow();
    void afterClose();
    struct ManagedDocuments;
    std::unique_ptr<ManagedDocuments> managed;
    void documentActivated(Window&);
    void closeManagedDocument(Document*, bool, std::function<void(bool)>);
    void closeManagedDocuments(bool, std::function<void(bool)>);
    JUCE_DECLARE_WEAK_REFERENCEABLE(Workspace)
};
}
