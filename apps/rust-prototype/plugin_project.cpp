#include "plugin_project.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <stdexcept>

namespace {
constexpr int offlineBlock = 8192;
}

class PrototypePluginProject::Load : public std::enable_shared_from_this<Load> {
public:
    Load(desktop::PluginFormats factory, desktop::PluginAssignments requested, double sampleRate,
         int frames, bool renderOffline, bool sync, std::optional<std::uint32_t> replacement = {})
        : formats(std::move(factory)), specs(std::move(requested)), rate(sampleRate),
          block(frames), offline(renderOffline), synchronous(sync), channel(replacement) {}

    void advance() {
        const auto next = last ? specs.upper_bound(*last) : specs.begin();
        if (next == specs.end()) {
            finished = true;
            return;
        }
        last = next->first;
        desktop::loadPluginVoice(formats, next->second, rate, block, offline,
            [weak = weak_from_this(), number = next->first](auto voice, auto error) {
                const auto self = weak.lock();
                if (!self) return;
                try {
                    if (voice) self->voices.emplace(number, std::move(voice));
                    else self->failures.emplace(number, error.empty() ? "Instrument could not be opened" : std::move(error));
                    self->advance();
                } catch (const std::exception& failure) {
                    self->error = failure.what();
                    self->finished = true;
                }
            }, synchronous);
    }

    desktop::PluginFormats formats;
    desktop::PluginAssignments specs;
    desktop::PluginRack::Voices voices;
    std::map<std::uint32_t, std::string> failures;
    std::string error;
    double rate;
    int block;
    bool offline, synchronous, finished = false;
    std::optional<std::uint32_t> channel, last;
};

class PrototypePluginProject::Editor : public juce::DocumentWindow {
public:
    Editor(juce::AudioProcessorEditor* content, const juce::String& title,
           void (*returnFocus)(void*), void* focusContext)
        : DocumentWindow(title, juce::Colour(0xffc0c0c0), DocumentWindow::closeButton),
          focus(returnFocus), context(focusContext) {
        setUsingNativeTitleBar(true);
        setContentOwned(content, true);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
    }
    void closeButtonPressed() override {
        setVisible(false);
        if (focus) focus(context);
    }
private:
    void (*focus)(void*);
    void* context;
};

PrototypePluginProject::PrototypePluginProject(producer::engine::AudioPlayer& player, bool sync)
    : audio(player), formats(desktop::makePluginFormats()), synchronous(sync) {}

PrototypePluginProject::~PrototypePluginProject() {
    loading.reset();
    editors.clear();
    audio.setInstrumentRack(nullptr);
}

void PrototypePluginProject::restore(producer::formats::ByteView bytes) {
    try {
        assignments = desktop::decodePluginAssignments(bytes);
        if (assignments.empty()) return;
        const auto current = audio.stats();
        loading = std::make_shared<Load>(formats, assignments, current.sampleRate > 0 ? current.sampleRate : 48000,
                                         static_cast<int>(std::max(1u, current.bufferFrames)), false, synchronous);
        loading->advance();
        status = "Loading Project instruments";
    } catch (const std::exception& error) {
        loading.reset();
        invalid = true;
        status = error.what();
    }
}

void PrototypePluginProject::poll(producer::project::Session& session) {
    if (!loading || !loading->finished) return;
    auto complete = std::exchange(loading, {});
    if (!complete->error.empty()) {
        status = complete->error;
        return;
    }
    if (complete->channel) {
        const auto channel = *complete->channel;
        auto result = complete->voices.find(channel);
        if (result == complete->voices.end()) {
            status = complete->failures.at(channel);
            return;
        }
        auto next = snapshot();
        auto assignment = std::move(complete->specs.at(channel));
        result->second->processor().fillInPluginDescription(assignment.description);
        result->second->processor().getStateInformation(assignment.state);
        next.insert_or_assign(channel, std::move(assignment));
        auto nextVoices = voices;
        nextVoices.insert_or_assign(channel, std::move(result->second));
        apply(session, std::move(next), std::move(nextVoices), channel);
    } else {
        auto next = complete->voices.empty() ? nullptr : std::make_shared<desktop::PluginRack>(complete->voices, complete->specs);
        audio.setInstrumentRack(next);
        rack = std::move(next);
        voices = std::move(complete->voices);
        failures = std::move(complete->failures);
        status = failures.empty() ? "Project instruments restored" : failures.begin()->second;
    }
}

void PrototypePluginProject::requireReady() const {
    if (pending()) throw std::runtime_error("Wait for Project instruments to finish loading");
}

desktop::PluginAssignments PrototypePluginProject::snapshot() {
    auto copy = assignments;
    audio.withAudioPaused([&] {
        for (auto& [channel, voice] : voices)
            voice->processor().getStateInformation(copy.at(channel).state);
    });
    return copy;
}

void PrototypePluginProject::store(producer::project::Session& session) {
    if (invalid || pending() || assignments.empty()) return;
    auto next = snapshot();
    session.setPluginInstrumentState(desktop::encodePluginAssignments(next));
    assignments = std::move(next);
}

void PrototypePluginProject::apply(producer::project::Session& session, desktop::PluginAssignments next,
                                  desktop::PluginRack::Voices nextVoices, std::uint32_t channel) {
    auto data = desktop::encodePluginAssignments(next);
    auto nextRack = nextVoices.empty() ? nullptr : std::make_shared<desktop::PluginRack>(nextVoices, next);
    audio.setInstrumentRack(nextRack);
    try {
        session.setPluginInstrumentState(std::move(data));
    } catch (...) {
        audio.setInstrumentRack(rack);
        throw;
    }
    editors.erase(channel);
    voices = std::move(nextVoices);
    assignments = std::move(next);
    rack = std::move(nextRack);
    failures.erase(channel);
    invalid = false;
    status = "Instrument assignments updated";
}

void PrototypePluginProject::scan() {
    requireReady();
    desktop::scanInstalledInstruments(formats, installed);
    status = std::to_string(installed.size()) + " instruments found";
}

void PrototypePluginProject::assign(std::uint32_t channel, std::size_t instrument) {
    requireReady();
    if (invalid) throw std::runtime_error("Repair the invalid Project instrument assignments before editing");
    if (channel >= 0xfffffffcu || instrument >= installed.size())
        throw std::runtime_error("Choose a PChannel and an installed instrument");
    if (assignments.size() >= desktop::maximumPluginAssignments && !assignments.contains(channel))
        throw std::runtime_error("This Project already has 64 plug-in instruments");
    desktop::PluginAssignments requested;
    requested.emplace(channel, desktop::PluginAssignment{channel, installed[instrument], {}, {}, {}});
    const auto current = audio.stats();
    auto request = std::make_shared<Load>(formats, std::move(requested), current.sampleRate > 0 ? current.sampleRate : 48000,
                                          static_cast<int>(std::max(1u, current.bufferFrames)), false, synchronous, channel);
    request->advance();
    loading = std::move(request);
    status = "Opening instrument";
}

void PrototypePluginProject::remove(producer::project::Session& session, std::uint32_t channel) {
    requireReady();
    if (!assignments.contains(channel)) return;
    auto next = snapshot();
    next.erase(channel);
    auto nextVoices = voices;
    nextVoices.erase(channel);
    apply(session, std::move(next), std::move(nextVoices), channel);
}

void PrototypePluginProject::edit(std::uint32_t channel, void (*returnFocus)(void*), void* context) {
    requireReady();
    if (auto found = editors.find(channel); found != editors.end() && found->second->isVisible()) {
        found->second->toFront(true);
        return;
    }
    editors.erase(channel);
    const auto voice = voices.find(channel);
    if (voice == voices.end()) throw std::runtime_error("The instrument is unavailable");
    auto& processor = voice->second->processor();
    auto* content = processor.hasEditor() ? processor.createEditorAndMakeActive() : nullptr;
    if (!content) content = new juce::GenericAudioProcessorEditor(processor);
    editors[channel] = std::make_unique<Editor>(content, assignments.at(channel).description.name, returnFocus, context);
}

std::shared_ptr<PrototypePluginProject::Load> PrototypePluginProject::prepareOffline(double rate, bool sync) {
    requireReady();
    if (voices.empty()) return {};
    auto requested = snapshot();
    std::erase_if(requested, [&](const auto& item) { return !voices.contains(item.first); });
    auto request = std::make_shared<Load>(formats, std::move(requested), rate, offlineBlock, true, sync || synchronous);
    request->advance();
    return request;
}

bool PrototypePluginProject::loadFinished(const Load& load) { return load.finished; }

std::shared_ptr<desktop::PluginRack> PrototypePluginProject::offlineRack(Load& load) {
    if (!load.error.empty()) throw std::runtime_error(load.error);
    if (!load.failures.empty()) {
        const auto& [channel, reason] = *load.failures.begin();
        throw std::runtime_error(load.specs.at(channel).description.name.toStdString() + ": " + reason);
    }
    auto result = std::make_shared<desktop::PluginRack>(load.voices, load.specs);
    result->prepare(load.rate, load.block);
    return result;
}
