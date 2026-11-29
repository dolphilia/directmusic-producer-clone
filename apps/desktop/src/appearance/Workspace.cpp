#include "Workspace.h"
#include "IconAssets.h"
#include "ProducerLook.h"
#include "ReskiaRaster.h"
#if JUCE_MAC
#include "AppKitWindow.h"
#include "AppKitWorkspaceView.h"
#endif

#include <algorithm>
#include <utility>

namespace desktop {
namespace {
constexpr int stripItemWidth=202,stripRowHeight=30;
constexpr auto normalButtons=juce::DocumentWindow::minimiseButton|juce::DocumentWindow::maximiseButton|juce::DocumentWindow::closeButton;
}

class Workspace::Window final : public juce::MultiDocumentPanelWindow, private juce::ComponentListener {
public:
    explicit Window(Workspace& owner)
        : MultiDocumentPanelWindow(juce::Colour(0xffc0c0c0)), workspace(owner) {
        // Keep focus in the active document when its title bar or border is used.
        setWantsKeyboardFocus(false);
        setTitleBarButtonsRequired(normalButtons,false);
    }
    void minimiseButtonPressed() override {workspace.minimise(*this);}
    void maximiseButtonPressed() override {workspace.maximise(*this);}
    void closeButtonPressed() override {workspace.closeDocumentAsync(getContentComponent(),true,{});}
    void fillWorkspace(bool fill) {
#if JUCE_MAC
        if(nativeParent){
            if(fill){
                floatingBounds=getBounds();
                normalTitleHeight=getTitleBarHeight();
            }
            nativeMaximised=fill;
            getProperties().set("producer-child-window-filled",fill);
            setTitleBarHeight(fill?0:normalTitleHeight);
            setTitleBarButtonsRequired(fill?0:normalButtons,false);
            setBounds(fill?workspace.getLocalBounds():floatingBounds);
            return;
        }
#endif
        if(fill){
            normalTitleHeight=getTitleBarHeight();
            setFullScreen(true);
            setTitleBarHeight(0);
            setTitleBarButtonsRequired(0,false);
            setResizable(false,false);
        } else {
            setTitleBarHeight(normalTitleHeight);
            setTitleBarButtonsRequired(normalButtons,false);
            setResizable(true,false);
            setFullScreen(false);
        }
    }
#if JUCE_MAC
    void attach(void* parent) {
        nativeParent=parent;
        // An embedded child must not create separate desktop windows for its shadow.
        setDropShadowEnabled(false);
        nativeStyle=getDesktopWindowStyleFlags();
        setLookAndFeel(&workspace.getLookAndFeel());
        getContentComponent()->addComponentListener(this);
#if PRODUCER_DESKTOP_RESKIA
        const auto reskiaFrame = appKitReskiaFrameRequested();
        if(reskiaFrame)setOpaque(false);
#endif
        addToDesktop(juce::DesktopWindowOptions().withStyleFlags(nativeStyle).withParentNSView(parent));
#if PRODUCER_DESKTOP_RESKIA
        if(reskiaFrame)selectAppKitReskiaFrame(*this,"Document window");
#endif
        setVisible(true);
    }
    void detach() {
        getContentComponent()->removeComponentListener(this);
        removeFromDesktop();
        nativeParent=nullptr;
        setLookAndFeel(nullptr);
    }
    void setNativeActive(bool active) {
        getProperties().set("producer-active-document-window",active);
        updateNativeButtons();
        repaint(getTitleBarArea());
    }
    void componentNameChanged(juce::Component& document) override { workspace.componentNameChanged(document); }
    void broughtToFront() override {
        MultiDocumentPanelWindow::broughtToFront();
        if(nativeParent&&isVisible())workspace.nativeWindowActivated(*this);
    }
    void mouseDown(const juce::MouseEvent& event) override {
        if(!nativeParent){MultiDocumentPanelWindow::mouseDown(event);return;}
        workspace.nativeWindowActivated(*this);
        if(!nativeMaximised&&event.eventComponent==this&&getTitleBarArea().contains(event.getPosition())){
            dragBounds=getBounds();
            dragStart=event.getScreenPosition();
            if(auto* document=getContentComponent())document->grabKeyboardFocus();
        }
    }
    void mouseDrag(const juce::MouseEvent& event) override {
        if(!nativeParent){MultiDocumentPanelWindow::mouseDrag(event);return;}
        if(dragBounds.isEmpty())return;
        setBounds(dragBounds.withPosition(dragBounds.getPosition()+event.getScreenPosition()-dragStart)
                            .constrainedWithin(workspace.getLocalBounds()));
    }
    void mouseUp(const juce::MouseEvent& event) override {
        dragBounds={};
        MultiDocumentPanelWindow::mouseUp(event);
    }
    void resized() override {
        MultiDocumentPanelWindow::resized();
        if(nativeMaximised)
            for(auto* child:getChildren())
                if(dynamic_cast<juce::ResizableBorderComponent*>(child))child->setVisible(false);
    }
protected:
    void activeWindowStatusChanged() override {
        MultiDocumentPanelWindow::activeWindowStatusChanged();
        if(nativeParent)updateNativeButtons();
    }
    juce::BorderSize<int> getBorderThickness() const override {
        return nativeMaximised?juce::BorderSize<int>(1):MultiDocumentPanelWindow::getBorderThickness();
    }
    int getDesktopWindowStyleFlags() const override {
        return nativeStyle?nativeStyle:MultiDocumentPanelWindow::getDesktopWindowStyleFlags();
    }
    void createDesktopWindow(const juce::DesktopWindowOptions& options) override {
        MultiDocumentPanelWindow::createDesktopWindow(nativeParent?options.withParentNSView(nativeParent):options);
    }
#endif
private:
    Workspace& workspace;
    int normalTitleHeight=24;
#if JUCE_MAC
    void updateNativeButtons() {
        const bool active=static_cast<bool>(getProperties()["producer-active-document-window"]);
        for(auto* button:{getMinimiseButton(),getMaximiseButton(),getCloseButton()})
            if(button)button->setEnabled(active);
    }
    void* nativeParent=nullptr;
    int nativeStyle=0;
    bool nativeMaximised=false;
    juce::Rectangle<int> floatingBounds,dragBounds;
    juce::Point<int> dragStart;
#endif
};

#if JUCE_MAC
struct Workspace::NativeDocuments {
    struct Entry {
        std::unique_ptr<juce::Component> ownedDocument;
        std::unique_ptr<Window> window;
    };
    explicit NativeDocuments(Workspace& workspace) : host(workspace,[&workspace](void* view){
        for(const auto& entry:workspace.native->documents){
            auto& window=*entry.window;
            if(window.getWindowHandle()==view&&!window.isCurrentlyBlockedByAnotherModalComponent()){
                auto* document=window.getContentComponent();
                if(document!=workspace.selectedDocument())workspace.selectDocument(document);
                return;
            }
        }
    }) {}
    AppKitWorkspaceView host;
    std::vector<Entry> documents;
    juce::Component::SafePointer<juce::Component> active;
    juce::Component::SafePointer<juce::Component> dropTarget;
};
#endif

class Workspace::MinimisedItem final : public juce::Component {
public:
    MinimisedItem(Workspace& workspace, Window& frame) : window(&frame), document(frame.getContentComponent()) {
        addAndMakeVisible(restore);
        addAndMakeVisible(close);
        const auto owner=juce::Component::SafePointer<Workspace>(&workspace);
        restore.onClick=[owner,target=document]{
            juce::MessageManager::callAsync([owner,target]{if(owner&&target)owner->setActiveDocument(target.getComponent());});
        };
        close.onClick=[owner,target=document]{
            juce::MessageManager::callAsync([owner,target]{if(owner&&target)owner->closeDocumentAsync(target.getComponent(),true,{});});
        };
        updateName();
    }
    void updateName() {
        const auto name=document?document->getName():juce::String{};
        restore.setButtonText(name);
        restore.setTitle("Restore "+name);
        restore.setTooltip("Restore "+name);
        close.setTitle("Close "+name);
        close.setTooltip("Close "+name);
    }
    void resized() override {
        auto area=getLocalBounds();
        close.setBounds(area.removeFromRight(24));
        restore.setBounds(area);
    }
    juce::Component::SafePointer<Window> window;
    juce::Component::SafePointer<juce::Component> document;
private:
    class RestoreButton final : public juce::TextButton {
        void paintButton(juce::Graphics& output, bool over, bool down) override {
            auto& look = getLookAndFeel();
            const auto face = findColour(getToggleState() ? buttonOnColourId : buttonColourId);
            look.drawButtonBackground(output, *this, face, over, down);
            paintClassicControl(output, getLocalBounds(), "Minimised document label", [&](juce::Graphics& g) {
                look.drawButtonText(g, *this, over, down);
            });
        }
    };
    class CloseButton final : public juce::TextButton {
        void paintButton(juce::Graphics& output, bool over, bool down) override {
            getLookAndFeel().drawButtonBackground(output, *this, findColour(buttonColourId), over, down);
            const auto centre = getLocalBounds().getCentre();
            paintClassicControl(output, getLocalBounds(), "Minimised document close icon", [&](juce::Graphics& g) {
                drawControlIcon(g, "minimised-close", centre.x - 12, centre.y - 15);
            });
        }
    };
    RestoreButton restore;
    CloseButton close;
};

Workspace::Workspace(bool maximiseOnOpen) : maximiseNextDocument(maximiseOnOpen) {
    setBackgroundColour(juce::Colour(0xffababab));
    setLayoutMode(FloatingWindows);
    strip.setViewedComponent(&stripContent,false);
    strip.setScrollBarThickness(ProducerLook::classicScrollbarThickness);
    strip.setScrollBarsShown(false,true);
    strip.setTitle("Minimised documents");
}

Workspace::~Workspace() {
#if JUCE_MAC
    if(native)closeNativeDocuments(false,{});
#endif
    strip.setViewedComponent(nullptr,false);
}

Workspace::Window* Workspace::windowFor(juce::Component* document) {
    return document?document->findParentComponentOfClass<Window>():nullptr;
}

juce::MultiDocumentPanelWindow* Workspace::createNewDocumentWindow() {return new Window(*this);}

void Workspace::paint(juce::Graphics& output) {
    paintClassicControl(output, getLocalBounds(), "Document workspace background", [this](juce::Graphics& g) {
        juce::MultiDocumentPanel::paint(g);
    });
}

bool Workspace::addDocument(juce::Component* document,juce::Colour colour,bool deleteWhenRemoved) {
#if JUCE_MAC
    if(!native&&appKitWindowsRequested()&&getWindowHandle()&&MultiDocumentPanel::getNumDocuments()==0){
        native=std::make_unique<NativeDocuments>(*this);
        juce::Logger::writeToLog("Document workspace: AppKit views");
    }
    if(native){
        if(!document||windowFor(document))return false;
        auto window=std::make_unique<Window>(*this);
        window->setResizable(true,false);
        window->setContentNonOwned(document,true);
        window->setName(document->getName());
        window->setBackgroundColour(colour);
        auto* previous=windowFor(getActiveDocument());
        const int offset=previous&&previous->getPosition()==juce::Point<int>{4,4}?20:4;
        window->setTopLeftPosition(offset,offset);
        auto* added=window.get();
        if(documentKeyMappings)added->addKeyListener(documentKeyMappings);
        native->documents.push_back({std::unique_ptr<juce::Component>(deleteWhenRemoved?document:nullptr),std::move(window)});
        added->attach(native->host.nativeView());
        selectDocument(document);
        resized();
        return true;
    }
#endif
    return MultiDocumentPanel::addDocument(document,colour,deleteWhenRemoved);
}

int Workspace::getNumDocuments() const noexcept {
#if JUCE_MAC
    if(native)return static_cast<int>(native->documents.size());
#endif
    return MultiDocumentPanel::getNumDocuments();
}

juce::Component* Workspace::getDocument(int index) const noexcept {
#if JUCE_MAC
    if(native)return juce::isPositiveAndBelow(index,getNumDocuments())
        ?native->documents[static_cast<std::size_t>(index)].window->getContentComponent():nullptr;
#endif
    return MultiDocumentPanel::getDocument(index);
}

juce::Component* Workspace::selectedDocument() const noexcept {
#if JUCE_MAC
    if(native)return native->active.getComponent();
#endif
    return MultiDocumentPanel::getActiveDocument();
}

void Workspace::selectDocument(juce::Component* document) {
#if JUCE_MAC
    if(native){
        if(auto* window=windowFor(document)){
            window->toFront(true);
            if(document->isShowing())document->grabKeyboardFocus();
        }
        return;
    }
#endif
    MultiDocumentPanel::setActiveDocument(document);
}

#if JUCE_MAC
void Workspace::nativeWindowActivated(Window& window) {
    auto* document=window.getContentComponent();
    if(!document||native->active==document)return;
    if(auto* previous=windowFor(native->active))previous->setNativeActive(false);
    native->active=document;
    window.setNativeActive(true);
    window.toFront(false);
    activeDocumentChanged();
}
#endif

int Workspace::stackingIndex(Window& window) const {
#if JUCE_MAC
    if(native)return native->host.stackingIndex(window);
#endif
    return getIndexOfChildComponent(&window);
}

juce::Component* Workspace::getActiveDocument() const noexcept {
    auto* document=selectedDocument();
    const auto* window=windowFor(document);
    return window&&window->isVisible()?document:nullptr;
}

bool Workspace::containsFocus(const juce::Component* focus) const {
    if(!focus)return false;
    for(int i=0;i<getNumDocuments();++i)
        if(const auto* window=windowFor(getDocument(i));window&&(window==focus||window->isParentOf(focus)))return true;
    return isParentOf(focus);
}

void Workspace::paintNativeDocuments(juce::Graphics& graphics) {
#if JUCE_MAC
    if(native){
        const auto order=documentsFrontToBack();
        for(auto it=order.rbegin();it!=order.rend();++it)
            if(auto* window=windowFor(*it);window&&window->isVisible()){
                const auto image=window->createComponentSnapshot(window->getLocalBounds());
                graphics.drawImageAt(image,window->getX(),window->getY());
            }
    }
#else
    juce::ignoreUnused(graphics);
#endif
}

bool Workspace::usesNativeDocumentViews() const noexcept {
#if JUCE_MAC
    return native != nullptr;
#else
    return false;
#endif
}

void Workspace::setNativeDragOverlay(juce::Rectangle<int> bounds, std::function<void(juce::Graphics&)> paint) {
#if JUCE_MAC
    if (native) native->host.setDragOverlay(bounds, std::move(paint));
#else
    juce::ignoreUnused(bounds, paint);
#endif
}

std::vector<juce::Component*> Workspace::documentsFrontToBack() const {
    std::vector<juce::Component*> documents;
    auto* active = getActiveDocument();
    if (active != nullptr)
        documents.push_back(active);

#if JUCE_MAC
    if(native){
        for(int i=0;i<getNumDocuments();++i)
            if(auto* document=getDocument(i);document!=active)documents.push_back(document);
        std::sort(documents.begin()+(active!=nullptr?1:0),documents.end(),[this](auto* left,auto* right){
            return stackingIndex(*windowFor(left))>stackingIndex(*windowFor(right));
        });
        return documents;
    }
#endif
    for (int i = getNumChildComponents(); --i >= 0;) {
        if (auto* window = dynamic_cast<Window*>(getChildComponent(i))) {
            auto* document = window->getContentComponent();
            if (document != nullptr && document != active)
                documents.push_back(document);
        }
    }
    return documents;
}

void Workspace::setActiveDocument(juce::Component* document) {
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

std::optional<juce::Rectangle<int>> Workspace::floatingDocumentBounds(juce::Component* document) const {
    const auto* window = windowFor(document);
    if (window == nullptr || window == maximised.getComponent()) return {};
    const auto actual = window->getBounds();
    const auto state = std::find_if(constrained.begin(), constrained.end(), [window, actual](const auto& entry) {
        return entry.window.getComponent() == window && entry.applied == actual;
    });
    return state == constrained.end() ? actual : state->preferred;
}

void Workspace::setFloatingDocumentBounds(juce::Component* document, juce::Rectangle<int> bounds) {
    if (auto* window = windowFor(document); window != nullptr && window != maximised.getComponent()) {
        window->setBounds(bounds);
        repaint();
    }
}

void Workspace::tryToCloseDocumentAsync(juce::Component* document,std::function<void(bool)> done) {
    if(confirmCloseDocument)confirmCloseDocument(document,std::move(done));
    else done(true);
}

#if JUCE_MAC
void Workspace::closeNativeDocument(juce::Component* document,bool check,std::function<void(bool)> done) {
    auto finish=[owner=juce::Component::SafePointer<Workspace>(this),
                 target=juce::Component::SafePointer<juce::Component>(document),done=std::move(done)](bool allowed){
        if(owner&&allowed&&target){
            auto& entries=owner->native->documents;
            const auto entry=std::find_if(entries.begin(),entries.end(),[&target](const auto& item){
                return item.window->getContentComponent()==target.getComponent();
            });
            if(entry!=entries.end()){
                const bool wasActive=owner->native->active==target.getComponent();
                entry->window->detach();
                entry->window->clearContentComponent();
                entries.erase(entry);
                if(wasActive){
                    owner->native->active=nullptr;
                    owner->activateFrontWindow();
                }
            }
        }
        if(owner&&!allowed&&target&&owner->getActiveDocument()==target.getComponent())
            owner->selectDocument(target.getComponent());
        if(done)done(allowed);
    };
    if(check&&document&&windowFor(document))tryToCloseDocumentAsync(document,std::move(finish));
    else finish(true);
}

void Workspace::closeNativeDocuments(bool check,std::function<void(bool)> done) {
    if(!check){
        while(getNumDocuments()>0)closeNativeDocument(getDocument(getNumDocuments()-1),false,{});
        if(done)done(true);
        return;
    }
    if(getNumDocuments()==0){if(done)done(true);return;}
    closeNativeDocument(getDocument(getNumDocuments()-1),true,
        [owner=juce::Component::SafePointer<Workspace>(this),done=std::move(done)](bool allowed){
            if(owner&&allowed)owner->closeNativeDocuments(true,std::move(done));
            else if(done)done(false);
        });
}
#endif

void Workspace::closeDocumentAsync(juce::Component* document,bool check,std::function<void(bool)> done) {
    const juce::Component::SafePointer<juce::Component> target(
        check&&document==getActiveDocument()&&returnTargetForClose?returnTargetForClose(document):nullptr);
    const bool restoreMaximised=target&&maximised==windowFor(document);
    auto after=[safe=juce::Component::SafePointer<Workspace>(this),target,restoreMaximised,done=std::move(done)](bool closed){
            if(safe&&closed){
                safe->afterClose();
                if(target){
                    safe->setActiveDocument(target);
                    if(auto* window=windowFor(target);restoreMaximised&&window&&safe->maximised!=window)
                        safe->maximise(*window);
                    target->grabKeyboardFocus();
                }
            }
            if(done)done(closed);
        };
#if JUCE_MAC
    if(native){closeNativeDocument(document,check,std::move(after));return;}
#endif
    MultiDocumentPanel::closeDocumentAsync(document,check,std::move(after));
}

void Workspace::closeAllDocumentsAsync(bool check,std::function<void(bool)> done) {
    auto after=[safe=juce::Component::SafePointer<Workspace>(this),done=std::move(done)](bool closed){
            if(safe)safe->afterClose();
            if(done)done(closed);
        };
#if JUCE_MAC
    if(native){closeNativeDocuments(check,std::move(after));return;}
#endif
    MultiDocumentPanel::closeAllDocumentsAsync(check,std::move(after));
}

void Workspace::closeProjectDocuments(const std::function<bool(const juce::Component&)>& keep) {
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

void Workspace::componentNameChanged(juce::Component& document) {
#if JUCE_MAC
    if(native){
        if(auto* window=windowFor(&document))window->setName(document.getName());
    }else
#endif
        MultiDocumentPanel::componentNameChanged(document);
    for(auto& item:minimised)if(item->document==&document)item->updateName();
}

bool Workspace::isMaximised() const noexcept {return maximised!=nullptr;}
bool Workspace::maximisesOnOpen() const noexcept {return isMaximised()||maximiseNextDocument;}

bool Workspace::isMinimised(juce::Component* document) const {
    return document&&std::any_of(minimised.begin(),minimised.end(),[document](const auto& item){return item->document==document;});
}

void Workspace::minimiseActive() {
    if(auto* window=windowFor(getActiveDocument()))minimise(*window);
}

void Workspace::toggleActiveSize() {
    if(auto* window=windowFor(getActiveDocument()))maximise(*window);
}

void Workspace::minimise(Window& window) {
    if(isMinimised(window.getContentComponent()))return;
    const bool wasActive=getActiveDocument()==window.getContentComponent();
    if(maximised==&window)leaveMaximised();
    auto item=std::make_unique<MinimisedItem>(*this,window);
    stripContent.addAndMakeVisible(*item);
    minimised.push_back(std::move(item));
    updateWindowVisibility();
    if(wasActive)activateFrontWindow();
    if(layoutChanged)layoutChanged();
    strip.setViewPosition(std::max(strip.getViewPositionX(),
        minimised.back()->getRight()-strip.getMaximumVisibleWidth()),0);
}

void Workspace::showRestored(Window& window) {
    std::erase_if(minimised,[&window](const auto& item){return item->window==&window;});
    window.setVisible(true);
    if(layoutChanged)layoutChanged();
    fitWindows();
}

void Workspace::activateFrontWindow() {
    juce::Component* front=nullptr;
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
        setWantsKeyboardFocus(true);
        grabKeyboardFocus();
        if(activeChanged)activeChanged();
    }
}

void Workspace::leaveMaximised() {
    if(auto* window=maximised.getComponent()){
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
    selectDocument(window.getContentComponent());
    if(layoutChanged)layoutChanged();
}

void Workspace::restoreActiveSize() {
    if(!maximised)return;
    auto* document=maximised->getContentComponent();
    leaveMaximised();
    updateWindowVisibility();
    fitWindows();
    if(layoutChanged)layoutChanged();
    selectDocument(document);
}

int Workspace::minimisedBarHeight(int width) const {
    if(minimised.empty())return 0;
    const auto contentWidth=4+stripItemWidth*static_cast<int>(minimised.size());
    return stripRowHeight+(contentWidth>width?strip.getScrollBarThickness():0);
}

void Workspace::layoutMinimisedBar(juce::Rectangle<int> bounds) {
    strip.setVisible(!minimised.empty());
    strip.setBounds(bounds);
    stripContent.setSize(std::max(bounds.getWidth(),4+stripItemWidth*static_cast<int>(minimised.size())),stripRowHeight);
    int x=4;
    for(auto& item:minimised){
        item->setBounds(x,3,stripItemWidth-4,stripRowHeight-6);
        x+=stripItemWidth;
    }
}

void Workspace::fitWindows() {
    if(getWidth()<=0||getHeight()<=0)return;
    std::erase_if(constrained,[](const auto& state){return !state.window;});
    for(int i=0;i<getNumDocuments();++i)if(auto* window=windowFor(getDocument(i));window&&window->isVisible()&&window!=maximised){
        const auto state=std::find_if(constrained.begin(),constrained.end(),[window](const auto& entry){return entry.window==window;});
        const auto actual=window->getBounds();
        const auto preferred=state!=constrained.end()&&actual==state->applied?state->preferred:actual;
        const auto w=std::min(getWidth(),preferred.getWidth()),h=std::min(getHeight(),preferred.getHeight());
        const juce::Rectangle<int> fitted(std::clamp(preferred.getX(),0,getWidth()-w),std::clamp(preferred.getY(),0,getHeight()-h),w,h);
        if(fitted!=preferred){
            if(state==constrained.end())constrained.push_back({window,preferred,fitted});
            else *state={window,preferred,fitted};
        } else if(state!=constrained.end())constrained.erase(state);
        window->setBounds(fitted);
    }
}

void Workspace::resized() {
    MultiDocumentPanel::resized();
#if JUCE_MAC
    if(native){
        native->host.updateFrame();
        if(maximised)maximised->setBounds(getLocalBounds());
    }
#endif
    if(!getActiveDocument())setWantsKeyboardFocus(true);
    fitWindows();
}

void Workspace::moved() {
#if JUCE_MAC
    if(native)native->host.updateFrame();
#endif
}

bool Workspace::isInterestedInDragSource(const SourceDetails&) {
#if JUCE_MAC
    return native!=nullptr;
#else
    return false;
#endif
}

#if JUCE_MAC
juce::Component* Workspace::nativeDropTarget(const SourceDetails& details) const {
    const auto screen=localPointToGlobal(details.localPosition);
    for(auto* document:documentsFrontToBack()){
        auto* window=windowFor(document);
        if(!window->isVisible())continue;
        const auto point=window->getLocalPoint(nullptr,screen);
        if(!window->getLocalBounds().contains(point))continue;
        for(auto* hit=window->getComponentAt(point);hit;hit=hit->getParentComponent())
            if(auto* target=dynamic_cast<juce::DragAndDropTarget*>(hit);target&&target->isInterestedInDragSource(details))
                return hit;
        break;
    }
    return nullptr;
}

Workspace::SourceDetails Workspace::nativeDropDetails(const SourceDetails& details,juce::Component& target) const {
    auto translated=details;
    translated.localPosition=target.getLocalPoint(this,details.localPosition);
    return translated;
}
#endif

void Workspace::itemDragMove(const SourceDetails& details) {
#if JUCE_MAC
    // The root JUCE peer can be first in its desktop list even when an AppKit
    // document subview is physically above it. Route drops by the workspace order.
    if(!native)return;
    const auto next=juce::Component::SafePointer<juce::Component>(nativeDropTarget(details));
    if(native->dropTarget!=next.getComponent()){
        itemDragExit(details);
        native->dropTarget=next;
        if(auto* target=dynamic_cast<juce::DragAndDropTarget*>(next.getComponent()))
            target->itemDragEnter(nativeDropDetails(details,*next));
    }
    if(auto* target=dynamic_cast<juce::DragAndDropTarget*>(next.getComponent()))
        target->itemDragMove(nativeDropDetails(details,*next));
#else
    juce::ignoreUnused(details);
#endif
}

void Workspace::itemDragExit(const SourceDetails& details) {
#if JUCE_MAC
    if(!native)return;
    auto* previous=native->dropTarget.getComponent();
    native->dropTarget=nullptr;
    if(auto* target=dynamic_cast<juce::DragAndDropTarget*>(previous))
        target->itemDragExit(nativeDropDetails(details,*previous));
#else
    juce::ignoreUnused(details);
#endif
}

void Workspace::itemDropped(const SourceDetails& details) {
#if JUCE_MAC
    if(!native)return;
    const auto next=juce::Component::SafePointer<juce::Component>(nativeDropTarget(details));
    if(native->dropTarget!=next.getComponent())itemDragExit(details);
    native->dropTarget=nullptr;
    if(auto* target=dynamic_cast<juce::DragAndDropTarget*>(next.getComponent()))
        target->itemDropped(nativeDropDetails(details,*next));
#else
    juce::ignoreUnused(details);
#endif
}

bool Workspace::shouldDrawDragImageWhenOver() {
#if JUCE_MAC
    if(native)
        if(auto* target=dynamic_cast<juce::DragAndDropTarget*>(native->dropTarget.getComponent()))
            return target->shouldDrawDragImageWhenOver();
#endif
    return true;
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
    for(int i=0;i<count;++i){
        auto& window=*windows[static_cast<std::size_t>(i)];
        if(arrangement==Arrangement::horizontal){
            const auto y=i*getHeight()/count;
            window.setBounds(0,y,getWidth(),(i+1)*getHeight()/count-y);
        } else if(arrangement==Arrangement::vertical){
            const auto x=i*getWidth()/count;
            window.setBounds(x,0,(i+1)*getWidth()/count-x,getHeight());
        } else {
            const auto offset=18*(i%5);
            window.setBounds(offset,offset,std::max(0,getWidth()-90),std::max(0,getHeight()-90));
        }
    }
    if(layoutChanged)layoutChanged();
    if(activeDocument)selectDocument(activeDocument);
}
}
