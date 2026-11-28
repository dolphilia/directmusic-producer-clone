#pragma once

#include "PluginRack.h"
#include <producer/engine/audio_player.h>
#include <producer/project/session.h>

class PrototypePluginProject {
public:
    explicit PrototypePluginProject(producer::engine::AudioPlayer&, bool synchronous);
    ~PrototypePluginProject();

    void restore(producer::formats::ByteView);
    void poll(producer::project::Session&);
    void store(producer::project::Session&);
    void scan();
    void assign(std::uint32_t channel, std::size_t instrument);
    void remove(producer::project::Session&, std::uint32_t channel);
    void edit(std::uint32_t channel, void (*returnFocus)(void*), void* context);
    void requireReady() const;

    bool pending() const { return loading != nullptr; }
    std::string status;
    std::vector<juce::PluginDescription> installed;
    desktop::PluginAssignments assignments;
    std::map<std::uint32_t, std::string> failures;
    desktop::PluginRack::Voices voices;

    class Load;
    std::shared_ptr<Load> prepareOffline(double rate, bool synchronous = false);
    static bool loadFinished(const Load&);
    static std::shared_ptr<desktop::PluginRack> offlineRack(Load&);

private:
    class Editor;
    producer::engine::AudioPlayer& audio;
    desktop::PluginFormats formats;
    std::shared_ptr<Load> loading;
    std::shared_ptr<desktop::PluginRack> rack;
    std::map<std::uint32_t, std::unique_ptr<Editor>> editors;
    bool invalid = false;
    bool synchronous;

    void apply(producer::project::Session&, desktop::PluginAssignments,
               desktop::PluginRack::Voices, std::uint32_t channel);
    desktop::PluginAssignments snapshot();
};
