#pragma once

#include "MenuModel.h"
#include "NativeAppKitWindow.h"

#include <juce_events/juce_events.h>

#include <functional>
#include <optional>
#include <vector>

namespace desktop {

class NativeApplicationCommands final : private juce::AsyncUpdater {
public:
    struct Shortcut {
        NativeAppKitWindow::KeyStroke key;
        juce::String caption, captionWithIcons;
        MenuModel::KeyEquivalent menuKey;
    };
    static Shortcut shortcutForKey(KeyStroke);

    struct Description {
        enum Flag { isDisabled = 1, isTicked = 2 };

        explicit Description(int id) : commandID(id) {}
        void setInfo(const juce::String& title, const juce::String& help, juce::StringRef category, int options);
        void setActive(bool active);
        void setTicked(bool ticked);
        void addDefaultKeypress(NativeAppKitWindow::KeyStroke);

        int commandID;
        int flags = 0;
        juce::String shortName;
        juce::String description;
        std::vector<Shortcut> defaultKeypresses;
    };

    struct Invocation {
        enum Method { direct, fromKeyPress, fromMenu, fromButton };
        explicit Invocation(int command, Method method = direct) : commandID(command), invocationMethod(method) {}
        int commandID;
        Method invocationMethod;
    };

    using Describe = std::function<void(int, Description&)>;
    using Perform = std::function<bool(const Invocation&)>;

    class Listener {
    public:
        virtual ~Listener() = default;
        virtual void commandStatusChanged() = 0;
    };

    ~NativeApplicationCommands() override;

    void registerCommands(const juce::Array<int>&, Describe, Perform, std::function<void()> statusChanged);
    void disconnect();
    void commandStatusChanged();
    bool invoke(const Invocation&, bool asynchronously);
    bool invokeDirectly(int id, bool asynchronously);
    bool keyPressed(NativeAppKitWindow::KeyStroke, bool alertOnDisabled = false);
    void addListener(Listener& listener) { listeners_.add(&listener); }
    void removeListener(Listener& listener) { listeners_.remove(&listener); }

    const std::vector<Description>& registeredCommands() const { return commands_; }
    const Description* registeredCommand(int id) const;
    std::optional<Description> commandInfo(int id) const;

private:
    void handleAsyncUpdate() override;
    bool canPerform(int id) const;

    std::vector<Description> commands_;
    juce::ListenerList<Listener> listeners_;
    Describe describe_;
    Perform perform_;
    std::function<void()> statusChanged_;
    JUCE_DECLARE_WEAK_REFERENCEABLE(NativeApplicationCommands)
};

}
