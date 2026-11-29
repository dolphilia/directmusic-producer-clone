#include "ReskiaDragImage.h"
#include "ProducerLook.h"
#include "ReskiaRaster.h"
#include <cmath>
#include <memory>
#if JUCE_MAC
#include "AppKitWindow.h"
#endif

namespace desktop {

#if JUCE_MAC && PRODUCER_DESKTOP_RESKIA
namespace {
void fadeFromPress(juce::Image& image, juce::Point<float> originPixels, float scale) {
    const auto fadeStart = 150.0f * scale;
    const auto fadeEnd = 400.0f * scale;
    const juce::Image::BitmapData pixels(image, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < image.getHeight(); ++y) {
        auto* row = reinterpret_cast<juce::PixelARGB*>(pixels.getLinePointer(y));
        for (int x = 0; x < image.getWidth(); ++x) {
            const auto delta = juce::Point<float>(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f) - originPixels;
            const auto squaredDistance = delta.getDistanceSquaredFromOrigin();
            if (squaredDistance > fadeStart * fadeStart) {
                const auto alpha = juce::jlimit(0.0f, 1.0f, (fadeEnd - std::sqrt(squaredDistance)) / (fadeEnd - fadeStart));
                row[x].multiplyAlpha(alpha);
            }
        }
    }
}

// JUCE creates a snapshot proxy when dismissing a visible drag image. Keep the
// controller and its drop callbacks, and animate the existing pixels in our view.
class DragDismissalImage final : public juce::Component {
public:
    explicit DragDismissalImage(const juce::ScaledImage& imageToDraw) : image(imageToDraw.getImage()) {
        setInterceptsMouseClicks(false, false);
        setAccessible(false);
        setAlwaysOnTop(true);
    }

private:
    void paint(juce::Graphics& output) override {
        if (!reported && isReskiaRaster(output)) {
            juce::Logger::writeToLog("Drag dismissal: AppKit backing raster");
            reported = true;
        }
        output.drawImage(image, getLocalBounds().toFloat());
    }

    const juce::Image image;
    bool reported = false;
};

class DragDismissal final : private juce::MouseListener, private juce::KeyListener, private juce::ComponentListener {
public:
    ~DragDismissal() override { detach(); }

    void attach(juce::Component& dragImage, juce::Component& source, const juce::var& description,
                const juce::ScaledImage& image, const juce::MouseInputSource& input) {
        detach();
        drag = &dragImage;
        dragSource = &source;
        dragDescription = description;
        dragPixels = image;
        dragInput = input;
        dragImage.addKeyListener(this);
        dragImage.addComponentListener(this);
        juce::Desktop::getInstance().addGlobalMouseListener(this);
    }

private:
    void detach() {
        if (drag != nullptr) {
            drag->removeKeyListener(this);
            drag->removeComponentListener(this);
            juce::Desktop::getInstance().removeGlobalMouseListener(this);
        }
        drag = nullptr;
        dragSource = nullptr;
        dragDescription = juce::var{};
        dragPixels = {};
        dragInput.reset();
    }

    void componentBeingDeleted(juce::Component&) override { detach(); }

    bool keyPressed(const juce::KeyPress& key, juce::Component*) override {
        if (key == juce::KeyPress::escapeKey)
            dismiss(true);
        return false;
    }

    void mouseUp(const juce::MouseEvent& event) override {
        if (drag && dragInput && event.source == *dragInput && event.originalComponent != drag.getComponent())
            dismiss(!hasDropTarget(event.getScreenPosition()));
    }

    bool hasDropTarget(juce::Point<int> screenPoint) const {
        auto find = [&](juce::Component& root) -> juce::Component* {
            if (auto* hit = root.getComponentAt(root.getLocalPoint(nullptr, screenPoint))) {
                const auto point = hit->getLocalPoint(nullptr, screenPoint);
                if (hit->hitTest(point.x, point.y))
                    return hit;
            }
            return nullptr;
        };

        auto* parent = drag->getParentComponent();
        auto* hit = parent ? find(*parent) : nullptr;
        if (!parent) {
            auto& desktop = juce::Desktop::getInstance();
            for (int i = desktop.getNumComponents(); --i >= 0 && !hit;)
                hit = find(*desktop.getComponent(i));
        }

        // The controller runs the drop after this listener. This query only chooses
        // whether the animation stays at the release point or returns to the source.
        const juce::DragAndDropTarget::SourceDetails details(dragDescription, dragSource.getComponent(), {});
        while (hit) {
            auto* target = dynamic_cast<juce::DragAndDropTarget*>(hit);
            if (target && target->isInterestedInDragSource(details))
                return true;
            hit = hit->getParentComponent();
        }
        return false;
    }

    void dismiss(bool snapBack) {
        if (!drag || !drag->isVisible())
            return;

        auto fade = std::make_shared<DragDismissalImage>(dragPixels);
        auto destination = drag->getBounds();
        fade->setBounds(destination);
        fade->setAlpha(drag->getAlpha());
        if (snapBack && dragSource) {
            const auto target = dragSource->localPointToGlobal(dragSource->getLocalBounds().getCentre());
            destination += target - drag->localPointToGlobal(drag->getLocalBounds().getCentre());
        }

        if (auto* parent = drag->getParentComponent()) {
            parent->addChildComponent(fade.get());
        } else if (auto* peer = drag->getPeer()) {
            fade->addToDesktop(juce::DesktopWindowOptions()
                .withStyleFlags(peer->getStyleFlags() | juce::ComponentPeer::windowIgnoresKeyPresses)
                .withAssociatedComponent(dragSource.getComponent()));
            enableAppKitBackingForOwnedPeer(*fade, "Drag dismissal window");
        } else {
            return;
        }

        drag->setVisible(false);
        fade->setVisible(true);
        juce::Logger::writeToLog(snapBack ? "Drag dismissal: return to source" : "Drag dismissal: fade at drop target");
        auto& animator = juce::Desktop::getInstance().getAnimator();
        animator.animateComponent(fade.get(), destination, 0.0f, 120, false, 1.0, 1.0);
        juce::Timer::callAfterDelay(150, [fade] { fade->setVisible(false); });
    }

    juce::Component::SafePointer<juce::Component> drag, dragSource;
    juce::var dragDescription;
    juce::ScaledImage dragPixels;
    std::optional<juce::MouseInputSource> dragInput;
};
}
#endif

bool useReskiaDragImages() {
#if JUCE_MAC && PRODUCER_DESKTOP_RESKIA
    return appKitWindowsRequested() && appKitReskiaFrameRequested();
#else
    return false;
#endif
}

juce::ScaledImage makeReskiaDragImage(juce::Component& component, juce::Rectangle<int> bounds,
                                      float opacity, const char* surface, std::optional<juce::Point<int>> fadeOrigin) {
#if JUCE_MAC && PRODUCER_DESKTOP_RESKIA
    const auto visibleBounds = bounds.getIntersection(component.getLocalBounds());
    if (visibleBounds.isEmpty())
        return {};

    constexpr auto additionalScale = 2.0;
    const auto scale = juce::Component::getApproximateScaleFactorForComponent(&component) * additionalScale;
    juce::Image image;
    const auto* failure = rasteriseReskiaImage(image, visibleBounds, static_cast<float>(scale), [&](juce::Graphics& g) {
        g.beginTransparencyLayer(opacity);
        component.paintEntireComponent(g, true);
        g.endTransparencyLayer();
    });
    const auto status = failure ? juce::String(": using JUCE after Reskia failure: ") + failure
                                : juce::String(": Reskia drag image raster");
    juce::Logger::writeToLog(juce::String(surface) + status);
    if (!failure) {
        if (fadeOrigin)
            fadeFromPress(image, (*fadeOrigin - visibleBounds.getPosition()).toFloat() * static_cast<float>(scale),
                          static_cast<float>(scale));
        return {image, additionalScale};
    }
#else
    juce::ignoreUnused(component, bounds, opacity, surface, fadeOrigin);
#endif
    return {};
}

void presentReskiaDragImage(juce::Component& source, const juce::var& description, const juce::ScaledImage& image,
                            const juce::MouseInputSource& input, const char* surface, juce::Component* embeddedImage) {
#if JUCE_MAC && PRODUCER_DESKTOP_RESKIA
    static DragDismissal dismissal;
    if (embeddedImage) {
        dismissal.attach(*embeddedImage, source, description, image, input);
        return;
    }
    constexpr int dragWindowFlags = juce::ComponentPeer::windowIsTemporary | juce::ComponentPeer::windowIgnoresMouseClicks;
    for (int i = juce::ComponentPeer::getNumPeers(); --i >= 0;) {
        auto* peer = juce::ComponentPeer::getPeer(i);
        if (peer && peer->getAssociatedComponent() == &source && (peer->getStyleFlags() & dragWindowFlags) == dragWindowFlags) {
            auto& dragImage = peer->getComponent();
            enableAppKitBackingForOwnedPeer(dragImage, surface);
            dismissal.attach(dragImage, source, description, image, input);
            return;
        }
    }
    juce::Logger::writeToLog(juce::String(surface) + ": could not find the detached drag window");
#else
    juce::ignoreUnused(source, description, image, input, surface, embeddedImage);
#endif
}

}
