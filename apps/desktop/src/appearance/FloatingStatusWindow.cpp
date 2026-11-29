#include "FloatingStatusWindow.h"
#include "IconAssets.h"
#include "DragCursor.h"
#include "ProducerLook.h"
#include "ReskiaRaster.h"

namespace desktop {
namespace {

constexpr int classicFrameInset = 3;
constexpr int classicCaptionHeight = 17;
constexpr int classicCloseSize = 14;
const auto classicFace = juce::Colour(0xffc0c0c0);
const auto classicHighlight = juce::Colour(0xffdfdfdf);
const auto classicShadow = juce::Colour(0xff808080);

void paintClassicBevel(juce::Graphics& g, juce::Rectangle<int> bounds, bool pressed) {
    g.setColour(classicFace);
    g.fillRect(bounds);
    drawProducerBevelEdges(g, bounds, pressed ? juce::Colours::black : juce::Colours::white,
                    pressed ? juce::Colours::white : juce::Colours::black);
    drawProducerBevelEdges(g, bounds.reduced(1), pressed ? classicShadow : classicHighlight,
                    pressed ? classicHighlight : classicShadow);
}

class ClassicCloseButton final : public juce::TextButton {
public:
    explicit ClassicCloseButton(const juce::String& label) : TextButton(label) {}

private:
    void paintButton(juce::Graphics& output, bool, bool down) override {
        const auto bounds = getLocalBounds();
        paintClassicControl(output, bounds, "Floating palette close button", [&](juce::Graphics& g) {
            paintClassicBevel(g, bounds, down);
            const int x = bounds.getCentreX() - 3 + (down ? 1 : 0);
            const int y = bounds.getCentreY() - 3 + (down ? 1 : 0);
            drawControlIcon(g, "palette-close", x, y);
            if (hasKeyboardFocus(false)) drawProducerFocusDots(g, bounds.reduced(2));
        });
    }

    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::spaceKey) {
            triggerClick();
            return true;
        }
        return TextButton::keyPressed(key);
    }
};

}

juce::Point<int> FloatingStatusWindow::contentOrigin() noexcept {
    return {6, classicFrameInset + classicCaptionHeight + 2};
}

FloatingStatusWindow::FloatingStatusWindow(juce::Component& owner, const juce::String& title,
                                           juce::Component& toolbar, juce::Point<int> dropPoint,
                                           int toolbarWidth, std::function<int(int)> heightForWidth,
                                           juce::Point<int> dropGrip)
    : DocumentWindow(title, juce::Colour(0xffeeeeee), 0, false),
      toolbar_(toolbar), heightForWidth_(std::move(heightForWidth)),
      close_(std::make_unique<ClassicCloseButton>("Close " + title)) {
    setAssociatedComponent(&owner);
    setLookAndFeel(&owner.getLookAndFeel());
    setTitleBarHeight(classicCaptionHeight);
    setResizeLimits(116, contentOrigin().y + classicFrameInset + 1, 32768, 32768);
    setDropShadowEnabled(false);
    setAlwaysOnTop(true);
    close_->onClick = [this] { closeButtonPressed(); };
    juce::Component::addAndMakeVisible(*close_);
    setContentNonOwned(&toolbar_, false);
    setTopLeftPosition(dropPoint - dropGrip);
    fitToolbar(toolbarWidth);
    desktop::addAppOwnedWindowToDesktop(*this, "Floating palette");
}

FloatingStatusWindow::~FloatingStatusWindow() {
    removeKeyListener(this);
    clearContentComponent();
    removeChildComponent(close_.get());
    setLookAndFeel(nullptr);
}

void FloatingStatusWindow::fitToolbar(int toolbarWidth) {
    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto* display = displays.getDisplayForPoint(getScreenPosition().toFloat());
    const auto area = display ? display->userBounds.toNearestInt() : juce::Rectangle<int>{};
    const auto origin = contentOrigin();
    const int preferred = std::max(116, toolbarWidth + 2 * origin.x);
    const int width = display ? std::min(area.getWidth(), preferred) : preferred;
    const int height = heightForWidth_(width - 2 * origin.x) + origin.y + classicFrameInset;
    const juce::Rectangle<int> bounds(getX(), getY(), width, height);
    setBounds(display ? bounds.constrainedWithin(area) : bounds);
}

void FloatingStatusWindow::constrainToDisplay() {
    const auto& displays = juce::Desktop::getInstance().getDisplays();
    if (const auto* display = displays.getDisplayForRect(getBounds()))
        setBounds(getBounds().constrainedWithin(display->userBounds.toNearestInt()));
}

juce::Rectangle<int> FloatingStatusWindow::captionArea() const {
    return getLocalBounds().reduced(classicFrameInset).withHeight(classicCaptionHeight);
}

bool FloatingStatusWindow::canDragAt(juce::Point<int> position) const {
    const auto bounds = getLocalBounds();
    return captionArea().contains(position)
        || (dragFrame && bounds.contains(position) && !bounds.reduced(contentOrigin().x, 2).contains(position));
}

juce::MouseCursor FloatingStatusWindow::getMouseCursor() {
    if (titleDrag_) return closedHandCursor();
    if (titleDrop && canDragAt(getMouseXYRelative())) return juce::MouseCursor::DraggingHandCursor;
    return DocumentWindow::getMouseCursor();
}

void FloatingStatusWindow::paint(juce::Graphics& output) {
    const auto bounds = getLocalBounds();
    paintClassicControl(output, bounds, "Floating palette frame and caption", [&](juce::Graphics& g) {
        paintClassicBevel(g, bounds, false);
        const auto caption = captionArea();
        const bool active = isActiveWindow();
        const float y = static_cast<float>(caption.getY());
        g.setGradientFill(juce::ColourGradient(
            active ? juce::Colour(0xff000080) : classicShadow, static_cast<float>(caption.getX()), y,
            active ? juce::Colour(0xff1084d0) : classicFace,
            static_cast<float>(caption.getX()) + 0.91f * static_cast<float>(caption.getWidth()), y, false));
        g.fillRect(caption);
        g.setColour(active ? juce::Colours::white : juce::Colour(0xff151515));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(getName(), caption.withTrimmedLeft(4).withRight(close_->getX() - 3),
                   juce::Justification::centredLeft, true);
    });
}

void FloatingStatusWindow::resized() {
    DocumentWindow::resized();
    const auto origin = contentOrigin();
    toolbar_.setBounds(origin.x, origin.y, getWidth() - 2 * origin.x,
                       getHeight() - origin.y - classicFrameInset);
    const auto caption = captionArea();
    close_->setBounds(caption.getRight() - 2 - classicCloseSize,
                      caption.getY() + (caption.getHeight() - classicCloseSize) / 2,
                      classicCloseSize, classicCloseSize);
}

void FloatingStatusWindow::activeWindowStatusChanged() {
    DocumentWindow::activeWindowStatusChanged();
    repaint(captionArea());
}

void FloatingStatusWindow::visibilityChanged() {
    DocumentWindow::visibilityChanged();
    if (!isShowing()) cancelTitleDrag();
}

void FloatingStatusWindow::closeButtonPressed() {
    if (hide) hide();
}

void FloatingStatusWindow::preserveFocusOnTitleDrag() {
    preserveFocusOnTitleDrag_ = true;
    setMouseClickGrabsKeyboardFocus(false);
}

void FloatingStatusWindow::mouseDown(const juce::MouseEvent& event) {
    if (!event.mods.isLeftButtonDown() || event.mods.isPopupMenu()) return;
    if (!titleDrop) {
        DocumentWindow::mouseDown(event);
        return;
    }
    if (!canDragAt(event.getPosition())) return;
    titleDrag_ = TitleDrag{event.getScreenPosition(), getBounds(),
        preserveFocusOnTitleDrag_ ? getCurrentlyFocusedComponent() : nullptr};
    updateMouseCursor();
    // Cancel a drag before the window's command shortcuts handle Escape.
    addKeyListener(this);
    grabKeyboardFocus();
}

void FloatingStatusWindow::mouseDrag(const juce::MouseEvent& event) {
    if (!titleDrop) {
        DocumentWindow::mouseDrag(event);
        return;
    }
    if (!titleDrag_ || !event.mouseWasDraggedSinceMouseDown()) return;
    const auto screen = event.getScreenPosition();
    setBounds(titleDrag_->startBounds + (screen - titleDrag_->mouseDown));
    if (titleDragged) {
        const auto grip = titleDrag_->mouseDown - titleDrag_->startBounds.getPosition();
        titleDragged(screen, grip.x - toolbar_.getX(), toolbar_.getBounds().getCentreY() - grip.y);
    }
}

void FloatingStatusWindow::mouseUp(const juce::MouseEvent& event) {
    if (!titleDrop) {
        DocumentWindow::mouseUp(event);
        return;
    }
    const auto drag = finishTitleDrag();
    if (!drag) return;
    const auto screen = event.getScreenPosition();
    const auto offset = screen - drag->mouseDown;
    const bool moved = !offset.isOrigin() && event.mouseWasDraggedSinceMouseDown();
    setBounds(drag->startBounds + offset);
    if (drag->focusBeforeDrag && drag->focusBeforeDrag->isShowing()) drag->focusBeforeDrag->grabKeyboardFocus();
    if (moved) {
        const auto grip = drag->mouseDown - drag->startBounds.getPosition();
        titleDrop(screen, grip.x - toolbar_.getX(), toolbar_.getBounds().getCentreY() - grip.y);
    }
}

void FloatingStatusWindow::mouseDoubleClick(const juce::MouseEvent& event) {
    if (dock && event.mods.isLeftButtonDown() && !event.mods.isPopupMenu()
        && captionArea().contains(event.getPosition()))
        dock();
}

bool FloatingStatusWindow::keyPressed(const juce::KeyPress& key) {
    if (key == juce::KeyPress::escapeKey) {
        if (titleDrop) return DocumentWindow::keyPressed(key);
        if (dock) dock();
        return true;
    }
    return DocumentWindow::keyPressed(key);
}

bool FloatingStatusWindow::keyPressed(const juce::KeyPress& key, juce::Component*) {
    return key == juce::KeyPress::escapeKey && cancelTitleDrag();
}

std::optional<FloatingStatusWindow::TitleDrag> FloatingStatusWindow::finishTitleDrag() {
    auto drag = std::exchange(titleDrag_, std::nullopt);
    if (drag) {
        updateMouseCursor();
        removeKeyListener(this);
        if (titleDragEnded) titleDragEnded();
    }
    return drag;
}

bool FloatingStatusWindow::cancelTitleDrag() {
    const auto drag = finishTitleDrag();
    if (!drag) return false;
    setBounds(drag->startBounds);
    if (drag->focusBeforeDrag && drag->focusBeforeDrag->isShowing())
        drag->focusBeforeDrag->grabKeyboardFocus();
    return true;
}

}
