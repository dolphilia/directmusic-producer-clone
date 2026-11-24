#include "Workspace.h"
#include "IconAssets.h"

#include <algorithm>
#include <utility>

namespace desktop {
namespace {
constexpr int stripItemWidth=202,stripRowHeight=30;
constexpr auto normalButtons=juce::DocumentWindow::minimiseButton|juce::DocumentWindow::maximiseButton|juce::DocumentWindow::closeButton;
}

class Workspace::Window final : public juce::MultiDocumentPanelWindow {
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
private:
    Workspace& workspace;
    int normalTitleHeight=24;
};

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
    class CloseButton final : public juce::TextButton {
        void paintButton(juce::Graphics& g, bool over, bool down) override {
            getLookAndFeel().drawButtonBackground(g, *this, findColour(buttonColourId), over, down);
            const auto centre = getLocalBounds().getCentre();
            drawControlIcon(g, "minimised-close", centre.x - 12, centre.y - 15);
        }
    };
    juce::TextButton restore;
    CloseButton close;
};

Workspace::Workspace(bool maximiseOnOpen) : maximiseNextDocument(maximiseOnOpen) {
    setBackgroundColour(juce::Colour(0xffababab));
    setLayoutMode(FloatingWindows);
    strip.setViewedComponent(&stripContent,false);
    strip.setScrollBarsShown(false,true);
    strip.setTitle("Minimised documents");
}

Workspace::~Workspace() {strip.setViewedComponent(nullptr,false);}

Workspace::Window* Workspace::windowFor(juce::Component* document) {
    return document?document->findParentComponentOfClass<Window>():nullptr;
}

juce::MultiDocumentPanelWindow* Workspace::createNewDocumentWindow() {return new Window(*this);}

juce::Component* Workspace::getActiveDocument() const noexcept {
    auto* document=MultiDocumentPanel::getActiveDocument();
    const auto* window=windowFor(document);
    return window&&window->isVisible()?document:nullptr;
}

std::vector<juce::Component*> Workspace::documentsFrontToBack() const {
    std::vector<juce::Component*> documents;
    auto* active = getActiveDocument();
    if (active != nullptr)
        documents.push_back(active);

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
    const auto* previous=MultiDocumentPanel::getActiveDocument();
    if(wasMinimised)showRestored(*window);
    const bool keepMaximised=std::exchange(maximiseNextDocument,false)||maximised;
    if(keepMaximised&&maximised!=window)maximise(*window);
    else MultiDocumentPanel::setActiveDocument(document);
    if(wasMinimised&&previous==MultiDocumentPanel::getActiveDocument()&&activeChanged)activeChanged();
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

void Workspace::closeDocumentAsync(juce::Component* document,bool check,std::function<void(bool)> done) {
    const juce::Component::SafePointer<juce::Component> target(
        check&&document==getActiveDocument()&&returnTargetForClose?returnTargetForClose(document):nullptr);
    const bool restoreMaximised=target&&maximised==windowFor(document);
    MultiDocumentPanel::closeDocumentAsync(document,check,
        [safe=juce::Component::SafePointer<Workspace>(this),target,restoreMaximised,done=std::move(done)](bool closed){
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
        });
}

void Workspace::closeAllDocumentsAsync(bool check,std::function<void(bool)> done) {
    MultiDocumentPanel::closeAllDocumentsAsync(check,
        [safe=juce::Component::SafePointer<Workspace>(this),done=std::move(done)](bool closed){
            if(safe)safe->afterClose();
            if(done)done(closed);
        });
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
            MultiDocumentPanel::setActiveDocument(document);
            activeDocumentChanged();
        }
    }else if(getNumDocuments()>0)activateFrontWindow();
    if(layoutChanged)layoutChanged();
}

void Workspace::componentNameChanged(juce::Component& document) {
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
        if(window&&window->isVisible()&&getIndexOfChildComponent(window)>z){
            z=getIndexOfChildComponent(window);
            front=document;
        }
    }
    if(front)MultiDocumentPanel::setActiveDocument(front);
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
    MultiDocumentPanel::setActiveDocument(window.getContentComponent());
    if(layoutChanged)layoutChanged();
}

void Workspace::restoreActiveSize() {
    if(!maximised)return;
    auto* document=maximised->getContentComponent();
    leaveMaximised();
    updateWindowVisibility();
    fitWindows();
    if(layoutChanged)layoutChanged();
    MultiDocumentPanel::setActiveDocument(document);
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
    if(!getActiveDocument())setWantsKeyboardFocus(true);
    fitWindows();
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
    if(activeDocument)MultiDocumentPanel::setActiveDocument(activeDocument);
}
}
