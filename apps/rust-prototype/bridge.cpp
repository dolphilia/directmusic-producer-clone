#include "bridge.h"

#include "AudioExport.h"
#include "BandInstruments.h"
#include "DlsPlayback.h"
#include "MidiPerformanceCapture.h"
#include "SegmentPlayback.h"
#include "SoundFontPlayback.h"
#include "ScriptTrackPlayback.h"
#include "StylePlayback.h"
#include "StylePlayer.h"
#include "WaveCapture.h"
#include "WavePlayback.h"
#include "plugin_project.h"
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <juce_events/juce_events.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/engine/audio_player.h>
#include <producer/engine/midi_take.h>
#include <producer/engine/output_status.h>
#include <producer/formats/audio_path.h>
#include <producer/formats/band.h>
#include <producer/formats/chord_map.h>
#include <producer/formats/command.h>
#include <producer/formats/container.h>
#include <producer/formats/cues.h>
#include <producer/formats/mute.h>
#include <producer/formats/midi_segment.h>
#include <producer/formats/param_control.h>
#include <producer/formats/script.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/segment_trigger.h>
#include <producer/formats/style.h>
#include <producer/formats/style_player.h>
#include <producer/formats/tool_graph.h>
#include <producer/formats/wave_edit.h>
#include <producer/formats/wave_track.h>
#include <producer/music/timeline_meter.h>
#include <producer/project/container_resolver.h>
#include <producer/project/references.h>
#include <producer/project/session.h>
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <new>
#include <numeric>
#include <ranges>
#include <set>
#include <stdexcept>
#include <thread>

namespace dm = producer::formats::directmusic;
namespace project = producer::project;
namespace engine = producer::engine;
namespace music = producer::music;

namespace {
class PluginProbe;
constexpr auto subjectField = "USBJ";

struct TriggerClipboard {
    std::filesystem::path owner;
    std::vector<dm::SegmentTrigger> events;
};

struct ScriptClipboard {
    std::filesystem::path owner;
    std::filesystem::path project;
    std::optional<music::Tick> wholeRowLength;
    std::vector<dm::ScriptTrackEvent> events;
};

struct ScriptPaste {
    ScriptClipboard clipboard;
    uint64_t document, track;
    uint64_t revision;
    music::Tick beat;
    std::vector<std::vector<size_t>> references;
    size_t next = 0;
    std::string chooserName;

    const dm::ObjectDescriptor& source() const {
        return *clipboard.events[references.at(next).front()].reference;
    }

    void assign(const std::optional<dm::ObjectDescriptor>& target) {
        for (const auto index : references.at(next)) clipboard.events[index].reference = target;
        ++next;
    }
};
}

struct ProducerPrototype {
    struct ScriptInstance {
        uint64_t context, token;
        project::PlayingSegment value;
        std::string alias;
        size_t slot;
        uint64_t document;
    };
    struct ScriptMessage {
        uint64_t sequence;
        music::Tick time;
        uint64_t frame;
        std::string text;
        bool error;
    };
    struct EarlierLoopEnd {
        uint64_t document, revision;
        music::Tick displayedStart;
    };
    struct PlayerPreview {
        std::shared_ptr<project::Document> document;
        std::optional<PrototypeStylePlayer> inputs;
        uint64_t run = 0, motifRun = 0;
        music::Tick length = 0;
    } playerPreview;
    std::optional<project::Session> session;
    std::shared_ptr<project::Document> document;
    std::map<uint64_t, std::weak_ptr<project::Document>> documents;
    uint64_t nextId = 1;
    uint64_t nextSecondaryToken = 1;
    std::array<engine::StopMode, engine::secondarySlotCapacity> secondaryStopModes{};
    std::array<bool, engine::secondarySlotCapacity> secondaryStopping{};
    uint64_t nextTransitionToken = 1;
    std::map<uint64_t, std::shared_ptr<const engine::PrimaryQueueStatus>> primaryQueue;
    std::map<uint64_t, std::optional<producer::formats::Chunk>> transitionAudioPaths;
    std::filesystem::path path;
    std::string name;
    std::string infoName, infoPath;
    std::vector<std::string> dlsNames;
    std::vector<std::string> timedNames;
    std::vector<std::string> timedReferenceNames;
    std::vector<std::string> paramTargetNames;
    std::array<std::string, 5> paramTrackPropertyText;
    std::vector<std::array<std::string, 3>> extensionLabels;
    std::vector<std::pair<std::string, std::string>> projectIssueLabels;
    std::vector<project::ScriptRoutine> scriptRoutines;
    std::vector<ScriptInstance> scriptInstances;
    desktop::ScriptTrackPlayback scriptPlayback;
    std::deque<ScriptMessage> scriptMessages;
    uint64_t nextScriptMessage = 1;
    std::string error;
    std::optional<dm::SequenceClipboard> sequenceClipboard;
    std::optional<producer::formats::Chunk> pcmClipboard;
    std::optional<TriggerClipboard> triggerClipboard;
    std::optional<ScriptClipboard> scriptClipboard;
    std::optional<ScriptPaste> scriptPaste;
    std::vector<std::size_t> pastedNotes;
    std::optional<EarlierLoopEnd> earlierLoopEnd;
    std::map<uint64_t, desktop::WaveVariationState> waveStates;
    std::optional<desktop::WaveVariations> playingWaveSelection;
    uint64_t playingWaveDocument = 0;
    uint8_t waveVariation = 0;
    std::map<std::pair<uint64_t, uint64_t>, desktop::StyleVariationState> styleVariations;
    std::string requestedJuceOutput;
    engine::PlaybackSettings performance;
    std::optional<producer::formats::Chunk> standardAudioPath, playingAudioPath;
    std::weak_ptr<project::Document> defaultAudioPathDocument;
    bool noDefaultAudioPath = false;
    std::vector<engine::MidiDevice> midiDevices;
    std::string waitingMidiInput, waitingMidiOutput;
    engine::MidiBackend midiBackend = engine::MidiBackend::juce;
    std::vector<engine::OutputChannelStatus> channelMeters;
    std::optional<juce::ScopedJuceInitialiser_GUI> juce;
    std::unique_ptr<desktop::MidiPerformanceCapture> midiCapture;
    std::filesystem::path midiCapturePath;
    std::unique_ptr<desktop::WaveCapture> waveCapture;
    std::unique_ptr<desktop::AudioExportJob> audioExport;
    std::optional<desktop::AudioExportRequest> pendingAudioExport;
    std::shared_ptr<PrototypePluginProject::Load> exportInstruments;
    bool pendingAudioExportCancelled = false;
    std::filesystem::path audioExportDestination;
    std::shared_ptr<PluginProbe> pluginProbe;
    std::shared_ptr<engine::AudioPlayer> audio;
    std::unique_ptr<PrototypePluginProject> plugins;
    std::vector<std::array<std::string, 3>> pluginLabels;
    bool externalAudio = false;
    bool recordMidiInput = false;
    struct MidiRecording {
        engine::MidiTake take;
        std::shared_ptr<project::Document> document;
        std::size_t track;
        std::uint64_t drops;
    };
    std::optional<MidiRecording> midiRecording;
    std::uint64_t nextMidiTake = 2;
    bool profileCallbacks = false;
    bool pluginCliLoading = false;
};

struct PrototypeExternalOutput {
    std::shared_ptr<engine::AudioPlayer> audio;
};

namespace {
template <class Action>
bool perform(ProducerPrototype* state, Action&& action) noexcept {
    if (!state) return false;
    state->error.clear();
    try {
        action(*state);
        return true;
    } catch (const std::exception& error) {
        try { state->error = error.what(); } catch (...) {}
    } catch (...) {
        try { state->error = "Unknown native error"; } catch (...) {}
    }
    return false;
}

project::Document& document(ProducerPrototype& state) {
    if (!state.document) throw std::runtime_error("Open a Project first");
    return *state.document;
}

project::Session& projectSession(ProducerPrototype& state) {
    if (!state.session) throw std::runtime_error("Open a Project first");
    return *state.session;
}

uint64_t documentId(ProducerPrototype& app, const std::shared_ptr<project::Document>& doc) {
    if (!doc) return 0;
    const auto found = std::ranges::find_if(app.documents, [&](const auto& entry) {
        return entry.second.lock() == doc;
    });
    if (found != app.documents.end()) return found->first;
    const auto id = app.nextId++;
    app.documents.emplace(id, doc);
    return id;
}

std::shared_ptr<project::Document> documentFor(ProducerPrototype& app, uint64_t id) {
    if (const auto found = app.documents.find(id); found != app.documents.end()) {
        if (auto doc = found->second.lock()) return doc;
    }
    throw std::runtime_error("The document is no longer in this Project");
}

void selectDocument(ProducerPrototype& app, std::shared_ptr<project::Document> doc) {
    auto name = doc ? doc->name() : std::string{};
    app.document = std::move(doc);
    app.name = std::move(name);
}

engine::AudioPlayer& audioPlayer(ProducerPrototype&);

void replaceProject(ProducerPrototype& app, std::optional<project::Session> session,
                    std::filesystem::path path, std::shared_ptr<project::Document> doc = {}) {
    if (app.midiRecording) throw std::runtime_error("Stop MIDI recording before replacing the Project");
    if (app.audio) app.audio->stop(true);
    app.plugins.reset();
    app.primaryQueue.clear();
    app.transitionAudioPaths.clear();
    app.standardAudioPath.reset();
    app.playingAudioPath.reset();
    app.defaultAudioPathDocument.reset();
    app.noDefaultAudioPath = false;
    app.documents.clear();
    app.scriptPaste.reset();
    app.earlierLoopEnd.reset();
    app.waveStates.clear();
    app.styleVariations.clear();
    app.playerPreview = {};
    app.scriptInstances.clear();
    app.scriptPlayback.clear();
    app.scriptMessages.clear();
    app.playingWaveDocument = 0;
    app.playingWaveSelection.reset();
    app.session = std::move(session);
    app.path = std::move(path);
    selectDocument(app, std::move(doc));
    if (app.session)
        if (const auto* chunk = app.session->project().root().find("pvst"); chunk && !chunk->data.empty()) {
            app.plugins = std::make_unique<PrototypePluginProject>(audioPlayer(app), app.pluginCliLoading);
            app.plugins->restore(chunk->data);
        }
}

std::filesystem::path requiredPath(const char* path) {
    if (!path || !*path) throw std::runtime_error("A file path is required");
    return path;
}

engine::AudioPlayer& audioPlayer(ProducerPrototype& app) {
    if (!app.juce) app.juce.emplace();
    if (!app.audio) {
        app.audio = std::make_shared<engine::AudioPlayer>(engine::AudioPlayer::OutputBackend::juce, app.midiBackend);
        app.audio->setCallbackProfiling(app.profileCallbacks);
    }
    return *app.audio;
}

PrototypePluginProject& projectPlugins(ProducerPrototype& app) {
    (void)projectSession(app);
    if (!app.plugins) app.plugins = std::make_unique<PrototypePluginProject>(audioPlayer(app), app.pluginCliLoading);
    return *app.plugins;
}

void requirePluginChangesAllowed(const ProducerPrototype& app) {
    if ((app.audio && app.audio->playing()) || app.midiCapture || app.waveCapture)
        throw std::runtime_error("Stop playback or capture before changing instruments");
}

void storePlugins(ProducerPrototype& app) {
    if (app.plugins) {
        app.plugins->poll(projectSession(app));
        app.plugins->store(projectSession(app));
    }
}

bool outputReady(const ProducerPrototype& app, const engine::AudioStats& status) {
    return status.outputReady && (app.externalAudio || app.requestedJuceOutput.empty() ||
                                  status.device == app.requestedJuceOutput);
}

const producer::formats::Chunk* defaultAudioPath(const ProducerPrototype& app) {
    if (const auto doc = app.defaultAudioPathDocument.lock()) return &doc->root();
    return app.standardAudioPath ? &*app.standardAudioPath : nullptr;
}

const producer::formats::Chunk* activeAudioPath(const ProducerPrototype& app) {
    if (app.audio && app.audio->primaryClockRunning())
        return app.playingAudioPath ? &*app.playingAudioPath : nullptr;
    return defaultAudioPath(app);
}

bool defaultAudioPathDisabled(const ProducerPrototype& app) {
    return app.noDefaultAudioPath && app.defaultAudioPathDocument.expired();
}

bool sameOutputPath(const std::filesystem::path& first, const std::filesystem::path& second) {
    if (first.empty() || second.empty()) return false;
    std::error_code error;
    if (std::filesystem::equivalent(first, second, error)) return true;
    error.clear();
    const auto left = std::filesystem::weakly_canonical(first, error);
    if (error) return false;
    const auto right = std::filesystem::weakly_canonical(second, error);
    return !error && left == right;
}

void validateOutputPath(ProducerPrototype& app, const std::filesystem::path& path) {
    if ((app.midiCapture && sameOutputPath(app.midiCapturePath, path)) ||
        ((app.audioExport || app.pendingAudioExport) && sameOutputPath(app.audioExportDestination, path)) ||
        (app.waveCapture && std::ranges::any_of(app.waveCapture->destinations(),
            [&](const auto& destination) { return sameOutputPath(destination, path); })))
        throw std::runtime_error("Another export is already using this destination");
    const auto protect = [&](const auto& source) {
        if (sameOutputPath(source, path))
            throw std::runtime_error("Choose an output path outside the Project's source files");
    };
    if (!app.session) return;
    protect(app.session->project().path());
    for (const auto& entry : app.session->entries()) {
        if (!entry.document) continue;
        const auto& doc = *entry.document;
        protect(doc.path());
        if (doc.kind() != dm::Kind::segment || doc.path().empty()) continue;
        for (const auto& item : dm::inspectWaveItems(doc.root())) {
            if (item.reference.filename.empty()) continue;
            const auto reference = project::resolveReference(doc.path(), item.reference.filename);
            if (reference.path) protect(*reference.path);
        }
    }
}

std::vector<project::DocumentSnapshot> catalog(const project::Session& session) {
    std::vector<project::DocumentSnapshot> result;
    result.reserve(session.entries().size() + 1);
    for (const auto& entry : session.entries()) {
        if (entry.document) result.push_back(entry.document->snapshot());
    }
    result.push_back(session.project().snapshot());
    return result;
}

uint64_t waveDocumentId(ProducerPrototype& app, const project::Document& doc) {
    const auto& entries = projectSession(app).entries();
    const auto entry = std::ranges::find_if(entries, [&](const auto& row) { return row.document.get() == &doc; });
    return entry == entries.end() ? 0 : documentId(app, entry->document);
}

std::optional<uint32_t> waveMask(uint8_t variation) {
    return variation ? std::optional{uint32_t{1} << (variation - 1)} : std::nullopt;
}

void refreshWaveAuditionVisibility(ProducerPrototype& app, uint64_t id, const project::Document& doc) {
    if (app.waveVariation || !app.audio || !app.audio->playing() || !app.playingWaveSelection
        || app.playingWaveDocument != id || !app.playingWaveSelection->auditionedPart)
        return;
    const auto parts = dm::inspectWaveParts(doc.root());
    const auto part = std::ranges::find(parts, *app.playingWaveSelection->auditionedPart, &dm::WavePart::address);
    if (part != parts.end())
        app.audio->setWaveAuditionVisibility(part->view.visibleVariations.value_or(UINT32_MAX)
                                             & part->settings.variations);
}

struct WaveStart {
    uint64_t id;
    desktop::WaveVariationState next;
    desktop::WaveVariations selection;
};

WaveStart prepareWaveStart(ProducerPrototype& app, const project::Document& doc, uint8_t choice,
                           std::optional<desktop::WavePartAudition> audition = std::nullopt) {
    const auto id = waveDocumentId(app, doc);
    const auto saved = app.waveStates.find(id);
    auto next = saved == app.waveStates.end() ? desktop::WaveVariationState{} : saved->second;
    auto selection = next.advance(doc.root(), waveMask(choice), audition);
    return {id, std::move(next), std::move(selection)};
}

desktop::WaveVariations waveForExport(ProducerPrototype& app, const project::Document& doc) {
    if (app.audio && app.audio->playing() && app.playingWaveSelection
        && app.playingWaveDocument == waveDocumentId(app, doc)) {
        if (const auto mask = waveMask(app.waveVariation))
            return {*mask, app.playingWaveSelection->randomizationSeed};
        return *app.playingWaveSelection;
    }
    return prepareWaveStart(app, doc, app.waveVariation).selection;
}

}

ProducerPrototype* prototype_create() {
    return new (std::nothrow) ProducerPrototype;
}

void prototype_destroy(ProducerPrototype* state) {
    delete state;
}

const char* prototype_error(const ProducerPrototype* state) {
    if (state && !state->error.empty()) return state->error.c_str();
    return "Native operation failed";
}

bool prototype_open(ProducerPrototype* state, const char* path, const char* segment) {
    return perform(state, [&](auto& app) {
        if (!path || !segment) throw std::runtime_error("Project path and Segment name are required");
        auto source = std::filesystem::path(path);
        if (app.session) app.session->saveFileChangesOnDiscard();
        auto session = project::Session::load(source);
        const auto selected = std::ranges::find_if(session.entries(), [&](const auto& entry) {
            if (!entry.document || entry.document->kind() != dm::Kind::segment) return false;
            return !*segment || entry.document->path().stem() == segment || entry.document->name() == segment;
        });
        if (selected == session.entries().end()) throw std::runtime_error("Segment not found in Project");
        auto doc = selected->document;
        session.openSegmentIdentity(*doc);
        doc->segment();
        replaceProject(app, std::move(session), std::move(source), std::move(doc));
    });
}

bool prototype_open_project(ProducerPrototype* state, const char* path) {
    return perform(state, [&](auto& app) {
        auto source = requiredPath(path);
        if (app.session) app.session->saveFileChangesOnDiscard();
        auto session = project::Session::load(source);
        replaceProject(app, std::move(session), std::move(source));
    });
}

namespace {
uint64_t openAsset(ProducerPrototype& app, const std::filesystem::path& path, bool segmentOnly) {
    const auto source = std::filesystem::canonical(path);
    if (app.session) {
        for (const auto& entry : app.session->entries()) {
            if (entry.document && sameOutputPath(entry.document->path(), source)) {
                if (segmentOnly) (void)entry.document->segment();
                return documentId(app, entry.document);
            }
        }
    }
    auto doc = std::make_shared<project::Document>(project::Document::load(source));
    if (segmentOnly) (void)doc->segment();
    if (doc->kind() == dm::Kind::project || doc->kind() == dm::Kind::unknown)
        throw std::runtime_error("Choose a supported Producer document");
    if (app.session) {
        const std::array candidates{source};
        const auto recovered = app.session->recoverReferences(candidates);
        if (!recovered.empty()) return documentId(app, recovered.front());
        app.session->add(doc);
    } else {
        project::Session session;
        session.add(doc);
        replaceProject(app, std::move(session), {});
    }
    return documentId(app, doc);
}
}

bool prototype_open_segment(ProducerPrototype* state, const char* path, uint64_t* id) {
    return perform(state, [&](auto& app) {
        if (!id) throw std::runtime_error("A document handle output is required");
        *id = openAsset(app, requiredPath(path), true);
    });
}

bool prototype_open_asset(ProducerPrototype* state, const char* path, uint64_t* id) {
    return perform(state, [&](auto& app) {
        if (!id) throw std::runtime_error("A document handle output is required");
        *id = openAsset(app, requiredPath(path), false);
    });
}

bool prototype_project_issues(ProducerPrototype* state, PrototypeProjectIssue* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Project reference count is required");
        const auto& entries = projectSession(app).entries();
        const auto unresolved = [](const auto& entry) { return !entry.document && entry.reference.has_value(); };
        *count = std::ranges::count_if(entries, unresolved);
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Project reference list changed");
        app.projectIssueLabels.clear();
        app.projectIssueLabels.reserve(*count);
        for (const auto& entry : entries | std::views::filter(unresolved)) {
            const auto& label = app.projectIssueLabels.emplace_back(entry.storedReference, entry.problem);
            *output++ = {*entry.reference, label.first.c_str(), label.second.c_str()};
        }
    });
}

bool prototype_project_retry(ProducerPrototype* state, uint64_t reference, uint64_t* id) {
    return perform(state, [&](auto& app) {
        if (!id) throw std::runtime_error("A document handle output is required");
        auto& session = projectSession(app);
        if (const auto doc = session.retryReference(reference)) {
            *id = documentId(app, doc);
            return;
        }
        const auto& entries = session.entries();
        const auto entry = std::ranges::find(entries, std::optional(static_cast<size_t>(reference)), &project::ProjectEntry::reference);
        if (entry == entries.end()) throw std::runtime_error("The reference is no longer in the Project");
        throw std::runtime_error(entry->storedReference + ": " + entry->problem);
    });
}

bool prototype_new_project(ProducerPrototype* state, const char* name) {
    return perform(state, [&](auto& app) {
        if (!name || !*name) throw std::runtime_error("A Project name is required");
        if (app.session) app.session->saveFileChangesOnDiscard();
        replaceProject(app, project::Session{name}, {});
    });
}

bool prototype_close_project(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        if (app.session) app.session->saveFileChangesOnDiscard();
        replaceProject(app, std::nullopt, {});
    });
}

bool prototype_project_dirty(const ProducerPrototype* state) {
    try { return state && state->session && state->session->dirty(); }
    catch (...) { return true; }
}

const char* prototype_project_name(ProducerPrototype* state) {
    if (!perform(state, [](auto& app) { app.infoName = projectSession(app).name(); })) return nullptr;
    return state->infoName.c_str();
}

size_t prototype_document_count(const ProducerPrototype* state) {
    return state && state->session ? state->session->entries().size() : 0;
}

bool prototype_document_info(ProducerPrototype* state, size_t offset, PrototypeDocumentInfo* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A document info output is required");
        const auto& entry = projectSession(app).entries().at(offset);
        if (const auto& doc = entry.document) {
            app.infoName = doc->name();
            app.infoPath = doc->path().string();
            *output = {documentId(app, doc), app.infoName.c_str(), app.infoPath.c_str(),
                       doc->kind() == dm::Kind::segment, doc->dirty(), doc->canUndo(), doc->canRedo(),
                       static_cast<uint8_t>(doc->kind())};
        } else {
            app.infoName = entry.storedReference + " (Unavailable)";
            *output = {0, app.infoName.c_str(), "", false, false, false, false, static_cast<uint8_t>(dm::Kind::unknown)};
        }
    });
}

bool prototype_audio_path_guid(ProducerPrototype* state, uint64_t id, uint8_t guid[16], bool* present) {
    return perform(state, [&](auto& app) {
        if (!guid || !present) throw std::runtime_error("An AudioPath GUID output is required");
        const auto doc = documentFor(app, id);
        if (doc->kind() != dm::Kind::audioPath) throw std::runtime_error("Choose an AudioPath document");
        const auto identity = dm::objectIdentity(doc->root());
        *present = identity.has_value();
        if (identity) std::ranges::copy(*identity, guid);
    });
}

bool prototype_select_default_audio_path(ProducerPrototype* state, uint8_t preset, uint64_t id) {
    return perform(state, [&](auto& app) {
        if (id) {
            const auto doc = documentFor(app, id);
            if (doc->kind() != dm::Kind::audioPath) throw std::runtime_error("Choose an AudioPath document");
            std::vector<std::string> notices;
            (void)desktop::prepareAudioPath(doc->root(), notices);
            app.defaultAudioPathDocument = doc;
            return;
        }
        std::optional<producer::formats::Chunk> path;
        switch (preset) {
            case 1: case 4: break;
            case 2: path = dm::standardAudioPath(dm::StandardAudioPath::dry3d, "Standard 3D (Dry)"); break;
            case 3: path = dm::standardAudioPath(dm::StandardAudioPath::mono, "Standard Mono"); break;
            case 5: path = dm::standardAudioPath(dm::StandardAudioPath::stereoReverb, "Standard Stereo & Reverb"); break;
            default: throw std::runtime_error("Unknown default AudioPath preset");
        }
        app.standardAudioPath = std::move(path);
        app.defaultAudioPathDocument.reset();
        app.noDefaultAudioPath = preset == 1;
    });
}

uint64_t prototype_active_document(ProducerPrototype* state) {
    uint64_t id = 0;
    perform(state, [&](auto& app) { id = documentId(app, app.document); });
    return id;
}

bool prototype_activate_document(ProducerPrototype* state, uint64_t id, bool opening) {
    return perform(state, [&](auto& app) {
        if (!id) {
            selectDocument(app, {});
            return;
        }
        auto doc = documentFor(app, id);
        static_assert(static_cast<uint8_t>(dm::Kind::script) == PROTOTYPE_DOCUMENT_SCRIPT);
        if (doc->kind() == dm::Kind::script) {
            selectDocument(app, std::move(doc));
            return;
        }
        auto& session = projectSession(app);
        if (opening) {
            session.reopenSegmentLinks(*doc);
            session.reloadReplacedSegment(*doc);
            doc->normalizeScriptTrackGroupsForEditing();
        }
        doc->segment();
        session.openSegmentIdentity(*doc);
        selectDocument(app, std::move(doc));
    });
}

namespace {
dm::BandAddress bandAddress(PrototypeBandAddress address) {
    if (address.scope > static_cast<uint8_t>(dm::BandScope::motif))
        throw std::runtime_error("Invalid Band scope");
    return {address.track, address.event, static_cast<dm::BandScope>(address.scope)};
}

void updateBandInstrument(project::Document& doc, PrototypeBandAddress address, uint32_t pchannel,
                          const char* label, const auto& update) {
    doc.apply(label, [&](auto& root) {
        auto& band = dm::bandAt(root, bandAddress(address));
        const auto view = dm::inspectBand(band);
        const auto row = std::ranges::find(view.instruments, pchannel, &dm::BandInstrument::pchannel);
        if (row == view.instruments.end()) throw std::runtime_error("The PChannel was removed");
        auto instrument = *row;
        update(instrument);
        dm::changeBandInstrument(band, static_cast<std::size_t>(row - view.instruments.begin()), instrument);
    });
}
}

size_t prototype_band_event_count(ProducerPrototype* state, uint64_t id) {
    size_t count = 0;
    perform(state, [&](auto& app) { count = documentFor(app, id)->segment().bands.size(); });
    return count;
}

bool prototype_dls_instruments(ProducerPrototype* state, uint64_t id, PrototypeDlsInstrument* output,
                               size_t capacity, size_t* total) {
    return perform(state, [&](auto& app) {
        if (!total || (!output && capacity)) throw std::runtime_error("A DLS instrument output is required");
        const auto list = dm::inspectDlsCatalog(documentFor(app, id)->root());
        *total = list.instruments.size();
        const auto size = std::min(*total, capacity);
        app.dlsNames.clear();
        app.dlsNames.reserve(size);
        for (size_t i = 0; i < size; ++i) {
            const auto& instrument = list.instruments[i];
            app.dlsNames.push_back(instrument.name);
            output[i] = {instrument.index, instrument.bank, instrument.program, app.dlsNames.back().c_str()};
        }
    });
}

bool prototype_new_dls(ProducerPrototype* state, const char* name, uint64_t* id) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !id) throw std::runtime_error("A Collection name and output are required");
        auto doc = std::make_shared<project::Document>(dm::newDls(name), true);
        projectSession(app).add(doc);
        *id = documentId(app, doc);
    });
}

bool prototype_dls_waves(ProducerPrototype* state, uint64_t id, const char** output,
                          size_t capacity, size_t* total) {
    return perform(state, [&](auto& app) {
        if (!total || (!output && capacity)) throw std::runtime_error("A Wave pool output is required");
        app.dlsNames = dm::inspectDlsCatalog(documentFor(app, id)->root()).waves;
        *total = app.dlsNames.size();
        for (size_t offset = 0; offset < std::min(*total, capacity); ++offset) output[offset] = app.dlsNames[offset].c_str();
    });
}

bool prototype_dls_import_wave(ProducerPrototype* state, uint64_t id, const char* path, uint64_t* wave) {
    return perform(state, [&](auto& app) {
        if (!wave) throw std::runtime_error("A Wave index output is required");
        const auto source = requiredPath(path);
        const auto pcm = producer::formats::Chunk::parse(producer::formats::readFile(source));
        documentFor(app, id)->apply("Insert DLS Wave", [&](auto& root) {
            *wave = dm::appendDlsWave(root, pcm, source.stem().string());
        });
    });
}

bool prototype_dls_add_instrument(ProducerPrototype* state, uint64_t id, uint64_t wave,
                                   bool fromTree, uint64_t* instrument) {
    return perform(state, [&](auto& app) {
        if (!instrument) throw std::runtime_error("An Instrument output is required");
        documentFor(app, id)->apply("Add DLS Instrument", [&](auto& root) {
            const auto defaults = fromTree ? dm::DlsInstrumentDefaults::projectTree : dm::DlsInstrumentDefaults::editor;
            *instrument = dm::appendDefaultDlsInstrument(root, wave, defaults);
        });
    });
}

bool prototype_dls_regions(ProducerPrototype* state, uint64_t id, uint64_t instrument,
                           uint32_t auditionRate, PrototypeDlsRegion* output, size_t capacity, size_t* total) {
    return perform(state, [&](auto& app) {
        if (!total || (!output && capacity)) throw std::runtime_error("A DLS Region output is required");
        const auto stats = app.audio ? app.audio->stats() : engine::AudioStats{};
        const auto queries = desktop::softwareDlsQueries(auditionRate ? auditionRate : stats.outputReady ? stats.sampleRate : 48000);
        const auto view = dm::inspectDls(documentFor(app, id)->root(), &queries);
        auto regions = view.regions | std::views::filter([&](const auto& row) { return row.instrument == instrument; });
        *total = static_cast<size_t>(std::ranges::distance(regions));
        app.dlsNames.clear();
        app.dlsNames.reserve(std::min(*total, capacity));
        size_t offset = 0;
        for (const auto& region : regions) {
            if (offset == capacity) break;
            app.dlsNames.push_back(view.waves.at(region.wave).name);
            output[offset++] = {region.index, region.wave, static_cast<uint32_t>(region.condition), region.loopStart, region.loopLength,
                region.keyLow, region.keyHigh, region.velocityLow, region.velocityHigh,
                region.unityNote, region.options, region.keyGroup, app.dlsNames.back().c_str()};
        }
    });
}

namespace {
void changeDlsRegion(project::Document& doc, uint64_t instrument, uint64_t index, const char* label,
                     const auto& update) {
    const auto view = dm::inspectDls(doc.root());
    const auto row = std::ranges::find_if(view.regions, [&](const auto& region) {
        return region.instrument == instrument && region.index == index;
    });
    if (row == view.regions.end()) throw std::runtime_error("Choose a DLS Region");
    auto region = *row;
    update(region);
    doc.apply(label, [&](auto& root) { dm::changeDlsRegion(root, instrument, index, region); });
}
}

bool prototype_dls_edit_regions(ProducerPrototype* state, uint64_t id, uint64_t instrument,
                                 uint8_t operation, uint64_t target, uint64_t* selected) {
    return perform(state, [&](auto& app) {
        if (!selected || operation > 2) throw std::runtime_error("A DLS Region operation is required");
        constexpr std::array labels{"Add DLS Region", "Duplicate DLS Region", "Delete DLS Region"};
        documentFor(app, id)->apply(labels[operation], [&](auto& root) {
            switch (operation) {
                case 0: *selected = dm::appendDlsRegion(root, instrument, target); break;
                case 1: *selected = dm::duplicateDlsRegion(root, instrument, target); break;
                case 2: dm::removeDlsRegion(root, instrument, target); *selected = UINT64_MAX; break;
            }
        });
    });
}

bool prototype_dls_set_range(ProducerPrototype* state, uint64_t id, uint64_t instrument, uint64_t index,
                             uint16_t keyLow, uint16_t keyHigh, uint16_t velocityLow, uint16_t velocityHigh) {
    return perform(state, [&](auto& app) {
        changeDlsRegion(*documentFor(app, id), instrument, index, "Edit DLS Region", [&](auto& region) {
            region.keyLow = keyLow;
            region.keyHigh = keyHigh;
            region.velocityLow = velocityLow;
            region.velocityHigh = velocityHigh;
        });
    });
}

bool prototype_dls_set_loop(ProducerPrototype* state, uint64_t id, uint64_t instrument, uint64_t index,
                            uint32_t start, uint32_t length) {
    return perform(state, [&](auto& app) {
        changeDlsRegion(*documentFor(app, id), instrument, index, "Edit DLS Sample / Loop", [&](auto& region) {
            region.loopStart = start;
            region.loopLength = length;
        });
    });
}

bool prototype_dls_audition(ProducerPrototype* state, uint64_t id, uint64_t instrument,
                            const uint64_t* region, uint8_t pitch, uint32_t auditionRate, bool* sounding) {
    return perform(state, [&](auto& app) {
        if (!sounding || pitch > 127) throw std::runtime_error("Choose a MIDI key");
        auto& audio = audioPlayer(app);
        const auto status = audio.stats();
        if (!outputReady(app, status))
            throw std::runtime_error(status.error.empty() ? "Audio output is unavailable" : status.error);
        const auto queries = desktop::softwareDlsQueries(auditionRate ? auditionRate : status.sampleRate);
        auto samples = desktop::auditionDls(documentFor(app, id)->root(), instrument,
                                          region ? std::optional<size_t>(*region) : std::nullopt, &queries);
        *sounding = std::ranges::any_of(samples, [&](const auto& sample) {
            return pitch >= sample.keyLow && pitch <= sample.keyHigh && 96 >= sample.velocityLow && 96 <= sample.velocityHigh;
        });
        if (*sounding) audio.audition({{0,768,0,pitch,96}}, std::move(samples), 1536);
        else audio.stopAudition();
    });
}

bool prototype_stop_audition(ProducerPrototype* state) {
    return perform(state, [&](auto& app) { if (app.audio) app.audio->stopAudition(); });
}

bool prototype_document_undo(ProducerPrototype* state, uint64_t id, bool redo) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, id);
        if (!(redo ? doc->redo() : doc->undo())) throw std::runtime_error(redo ? "Nothing to redo" : "Nothing to undo");
        refreshWaveAuditionVisibility(app, id, *doc);
    });
}

namespace {
const producer::formats::Chunk& pcmRoot(const project::Document& doc, const uint64_t* poolWave) {
    if (poolWave) return dm::dlsWaveAt(doc.root(), *poolWave);
    if (doc.kind() != dm::Kind::wave) throw std::runtime_error("Choose a Wave document");
    return doc.root();
}

std::vector<dm::WaveItem> referringWaves(const project::Session& session, const project::Document& wave) {
    std::vector<dm::WaveItem> result;
    const auto identity = dm::objectIdentity(wave.root());
    for (const auto& entry : session.entries()) {
        if (!entry.document || entry.document->kind() != dm::Kind::segment) continue;
        for (const auto& item : dm::inspectWaveItems(entry.document->root())) {
            if (item.reference.identity) {
                if (item.reference.identity == identity) result.push_back(item);
            } else if (!entry.document->path().empty() && !wave.path().empty() && !item.reference.filename.empty()) {
                const auto resolved = project::resolveReference(entry.document->path(), item.reference.filename);
                if (resolved.path && *resolved.path == wave.path()) result.push_back(item);
            }
        }
    }
    return result;
}
}

bool prototype_wave_info(ProducerPrototype* state, uint64_t id, const uint64_t* pool,
                         PrototypeWaveInfo* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Wave information output is required");
        const auto& root = pcmRoot(*documentFor(app, id), pool);
        const auto info = dm::inspectPcm(root);
        const auto loop = dm::dlsSamplePlayback(root, info.frames);
        *output = {info.frames, info.sampleRate, loop.start, loop.length, info.channels, info.bits};
    });
}

bool prototype_wave_get_streaming(ProducerPrototype* state, uint64_t id, PrototypeWaveStreaming* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("Wave streaming settings output is required");
        const auto doc = documentFor(app, id);
        if (doc->kind() != dm::Kind::wave) throw std::runtime_error("Select a Wave document");
        const auto settings = dm::waveStreaming(doc->root());
        *output = {settings.readAhead, settings.enabled, settings.noPreroll};
    });
}

bool prototype_wave_set_streaming(ProducerPrototype* state, uint64_t id, PrototypeWaveStreaming value) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, id);
        if (doc->kind() != dm::Kind::wave) throw std::runtime_error("Select a Wave document");
        if (value.read_ahead < 0) throw std::runtime_error("Read-ahead must be zero or greater");
        doc->apply("Wave Streaming", [&](auto& root) {
            dm::setWaveStreaming(root, {value.read_ahead, value.streaming, value.no_preroll});
        });
    });
}

bool prototype_wave_plot(ProducerPrototype* state, uint64_t id, const uint64_t* pool,
                         uint64_t begin, uint64_t end, PrototypeWavePoint* output, size_t count) {
    return perform(state, [&](auto& app) {
        if (!count) return;
        if (!output) throw std::runtime_error("A Waveform output is required");
        const auto samples = dm::decodePcmAudio(pcmRoot(*documentFor(app, id), pool));
        if (begin >= end || end > samples.left.size()) throw std::runtime_error("Waveform range is outside the PCM");
        const auto extrema = [](const auto& data, size_t first, size_t last) {
            const auto [low, high] = std::minmax_element(data.begin() + first, data.begin() + last);
            return std::pair{*low, *high};
        };
        for (size_t i = 0; i < count; ++i) {
            const auto frameAt = [&](size_t offset) {
                return static_cast<size_t>(begin + (end - begin) * (double(offset) / double(count)));
            };
            const auto first = std::min(frameAt(i), static_cast<size_t>(end - 1));
            const auto last = std::max(first + 1, frameAt(i + 1));
            const auto left = extrema(samples.left, first, last);
            const auto right = samples.right.empty() ? left : extrema(samples.right, first, last);
            output[i] = {left.first, left.second, right.first, right.second};
        }
    });
}

bool prototype_dls_extract_wave(ProducerPrototype* state, uint64_t id, uint64_t pool,
                                uint64_t* destination) {
    return perform(state, [&](auto& app) {
        if (!destination) throw std::runtime_error("A Wave document output is required");
        auto doc = std::make_shared<project::Document>(dm::extractDlsWave(documentFor(app, id)->root(), pool), true);
        projectSession(app).add(doc);
        *destination = documentId(app, doc);
    });
}

bool prototype_wave_import(ProducerPrototype* state, const char* path, uint64_t* destination) {
    return perform(state, [&](auto& app) {
        if (!destination) throw std::runtime_error("A Wave document output is required");
        const auto source = requiredPath(path);
        const auto pcm = producer::formats::Chunk::parse(producer::formats::readFile(source));
        auto doc = std::make_shared<project::Document>(dm::makeWaveDocument(pcm, source.stem().string()), true);
        projectSession(app).add(doc);
        *destination = documentId(app, doc);
    });
}

bool prototype_wave_edit_pcm(ProducerPrototype* state, uint64_t id, const uint64_t* pool,
                             const uint32_t* percent, uint64_t begin, uint64_t end) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, id);
        pcmRoot(*doc, pool);
        const auto validate = [&] {
            return pool || percent ? std::vector<dm::WaveItem>{} : referringWaves(projectSession(app), *doc);
        }();
        doc->apply(percent ? "Scale PCM" : "Trim PCM", [&](auto& root) {
            if (pool) {
                if (percent) dm::scaleDlsWave(root, *pool, *percent);
                else dm::trimDlsWave(root, *pool, begin, end);
            } else if (percent) dm::scalePcmWave(root, *percent);
            else {
                dm::trimPcmWave(root, begin, end);
                desktop::validateWavePlacements(root, validate);
            }
        });
    });
}

bool prototype_wave_pcm_can_paste(ProducerPrototype* state, uint64_t id, const uint64_t* pool) {
    bool compatible = false;
    perform(state, [&](auto& app) {
        if (!app.pcmClipboard) return;
        const auto& pcm = pcmRoot(*documentFor(app, id), pool);
        compatible = dm::matchingPcmFormats(dm::inspectPcm(pcm), dm::inspectPcm(*app.pcmClipboard));
    });
    return compatible;
}

bool prototype_wave_pcm_clipboard(ProducerPrototype* state, uint64_t id, const uint64_t* pool,
                                   uint8_t operation, uint64_t begin, uint64_t end) {
    return perform(state, [&](auto& app) {
        if (operation > 3) throw std::runtime_error("A PCM clipboard operation is required");
        const auto doc = documentFor(app, id);
        const auto& pcm = pcmRoot(*doc, pool);
        enum { copy, cut, paste, erase };
        std::optional<producer::formats::Chunk> copied;
        if (operation == copy || operation == cut) copied = dm::copyPcmFrames(pcm, begin, end);
        if (operation != copy) {
            if (operation == paste && !app.pcmClipboard) throw std::runtime_error("Copy PCM before pasting");
            const auto references = pool ? std::vector<dm::WaveItem>{} : referringWaves(projectSession(app), *doc);
            constexpr std::array labels{"Copy PCM", "Cut PCM", "Paste PCM", "Delete PCM"};
            doc->apply(labels[operation], [&](auto& root) {
                if (pool) {
                    if (operation == paste) dm::insertDlsWaveFrames(root, *pool, begin, *app.pcmClipboard);
                    else dm::eraseDlsWaveFrames(root, *pool, begin, end);
                } else {
                    if (operation == paste) dm::insertPcmFrames(root, begin, *app.pcmClipboard);
                    else dm::erasePcmFrames(root, begin, end);
                    desktop::validateWavePlacements(root, references);
                }
            });
        }
        if (copied) {
            app.pcmClipboard = std::move(copied);
            app.triggerClipboard.reset();
            app.scriptClipboard.reset();
        }
    });
}

bool prototype_wave_copy_to_dls(ProducerPrototype* state, uint64_t source, uint64_t destination, uint64_t* pool) {
    return perform(state, [&](auto& app) {
        if (!pool) throw std::runtime_error("A Wave pool output is required");
        const auto wave = documentFor(app, source);
        const auto& pcm = pcmRoot(*wave, nullptr);
        documentFor(app, destination)->apply("Copy Wave to DLS", [&](auto& root) {
            *pool = dm::appendDlsWave(root, pcm, wave->name());
        });
    });
}

bool prototype_wave_set_loop(ProducerPrototype* state, uint64_t id, uint64_t begin, uint64_t end) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, id);
        pcmRoot(*doc, nullptr);
        doc->apply("Wave Loop", [&](auto& root) { dm::setPcmWaveLoop(root, begin, end); });
    });
}

bool prototype_wave_snap(ProducerPrototype* state, uint64_t id, const uint64_t* pool, uint64_t* begin, uint64_t* end) {
    return perform(state, [&](auto& app) {
        if (!begin || !end) throw std::runtime_error("A Wave selection is required");
        const auto& pcm = pcmRoot(*documentFor(app, id), pool);
        const auto first = dm::snapWaveSelectionFrame(pcm, *begin);
        const auto last = dm::snapWaveSelectionFrame(pcm, *end);
        *begin = std::min(first, last);
        *end = std::max(first, last);
    });
}

bool prototype_wave_loop_tool(ProducerPrototype* state, uint64_t id, uint8_t operation, uint64_t begin, uint64_t end) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        (void)pcmRoot(*doc, nullptr);
        if (operation == 0) {
            doc->apply("Find Best Loop End", [&](auto& pcm) {
                const auto best = dm::bestWaveLoopEnd(pcm, begin, end);
                dm::setPcmWaveLoop(pcm, dm::waveParameters(pcm).loopStart, best);
            });
        } else if (operation == 1) {
            const auto references = referringWaves(projectSession(app), *doc);
            doc->cloneWaveLoop([&](const auto& edited) { desktop::validateWavePlacements(edited, references); });
        } else if (operation == 2) {
            doc->apply("Clear Sample Loop", [&](auto& pcm) { dm::setPcmWaveLoop(pcm, 0, 0); });
        } else throw std::runtime_error("Unknown Wave loop operation");
    });
}

bool prototype_wave_audition(ProducerPrototype* state, uint64_t id, const uint64_t* pool,
                             uint64_t begin, uint64_t end, bool loop) {
    return perform(state, [&](auto& app) {
        auto& audio = audioPlayer(app);
        const auto status = audio.stats();
        if (!outputReady(app, status))
            throw std::runtime_error(status.error.empty() ? "Audio output is unavailable" : status.error);
        auto clip = desktop::auditionWave(pcmRoot(*documentFor(app, id), pool), begin, end, loop);
        engine::SegmentPlayback preview;
        preview.settings.clockTime = true;
        preview.settings.referenceLength = static_cast<uint64_t>(clip.duration);
        if (clip.loopLength) {
            preview.settings.referenceLoopStart = std::llround(clip.loopStart * 10000000.0 / clip.sampleRate);
            preview.settings.referenceLoopEnd = std::llround((uint64_t(clip.loopStart) + clip.loopLength) * 10000000.0 / clip.sampleRate);
            preview.settings.repeats = UINT32_MAX;
        }
        preview.waves.push_back(std::move(clip));
        audio.audition(std::move(preview));
    });
}

namespace {
dm::WavePartAddress wavePart(PrototypeWavePartAddress address) { return {address.track, address.part}; }
dm::WaveAddress waveAddress(PrototypeWaveAddress address) {
    return {address.part.track, address.part.part, address.item};
}
PrototypeWaveAddress nativeWaveAddress(dm::WaveAddress address) {
    return {{address.track, address.part}, address.item};
}

void validateWaveEdit(const project::Session& session, const project::Document& owner,
                      const producer::formats::Chunk& root) {
    auto sources = catalog(session);
    auto waves = desktop::segmentWaves(root, owner.path(), sources, UINT32_MAX);
    const auto segment = dm::inspectSegment(root);
    (void)engine::RenderPlan::compile({}, music::TempoMap(segment.tempos), segment.length,
                                     48000, {}, {}, {}, {}, std::move(waves.clips));
}
}

bool prototype_wave_parts(ProducerPrototype* state, uint64_t id, PrototypeWavePart* output,
                          size_t capacity, size_t* total) {
    return perform(state, [&](auto& app) {
        if (!total) throw std::runtime_error("A Wave part count is required");
        const auto rows = dm::inspectWaveParts(documentFor(app, id)->root());
        *total = rows.size();
        if (!output) return;
        if (capacity < rows.size()) throw std::runtime_error("The Wave part list changed");
        for (const auto& row : rows)
            *output++ = {{row.address.track, row.address.part}, row.settings.pchannel,
                         row.settings.variations, row.layers, row.clockTime};
    });
}

bool prototype_wave_part_views(ProducerPrototype* state, uint64_t id, PrototypeWavePartView* output,
                               size_t capacity, size_t* total) {
    return perform(state, [&](auto& app) {
        if (!total) throw std::runtime_error("A Wave part count is required");
        const auto rows = dm::inspectWaveParts(documentFor(app, id)->root());
        *total = rows.size();
        if (!output) return;
        if (capacity < rows.size()) throw std::runtime_error("The Wave part list changed");
        for (const auto& row : rows)
            *output++ = {{row.address.track, row.address.part}, row.settings.pchannel,
                         row.settings.variations, row.layers, row.clockTime,
                         row.view.visibleVariations.value_or(UINT32_MAX) & row.settings.variations};
    });
}

bool prototype_wave_part_set_visibility(ProducerPrototype* state, uint64_t id,
                                        PrototypeWaveAudition audition) {
    return perform(state, [&](auto& app) {
        auto owner = documentFor(app, id);
        const auto parts = dm::inspectWaveParts(owner->root());
        const auto row = std::ranges::find(parts, wavePart(audition.part), &dm::WavePart::address);
        if (row == parts.end()) throw std::runtime_error("Choose a Wave Part");
        const auto mask = audition.visible_variations & row->settings.variations;
        if (mask == (row->view.visibleVariations.value_or(UINT32_MAX) & row->settings.variations)) return;
        const dm::WavePartVisibility visibility{row->address, mask, row->view.expanded.value_or(true)};
        owner->setWavePartVisibility({&visibility, 1});
        refreshWaveAuditionVisibility(app, id, *owner);
    });
}

bool prototype_wave_events(ProducerPrototype* state, uint64_t id, PrototypeWaveEvent* output,
                           size_t capacity, size_t* total) {
    return perform(state, [&](auto& app) {
        if (!total) throw std::runtime_error("A Wave event count is required");
        const auto doc = documentFor(app, id);
        const auto rows = dm::inspectWaveItems(doc->root());
        *total = rows.size();
        if (!output) return;
        if (capacity < rows.size()) throw std::runtime_error("The Wave event list changed");
        const music::TempoMap tempo(doc->segment().tempos);
        for (const auto& row : rows) {
            const auto [start, end] = dm::waveDisplaySpan(row, tempo);
            *output = {nativeWaveAddress(row.address), start, end, row.layer, row.variations, {}};
            auto name = std::filesystem::path(row.reference.filename).stem().string();
            if (row.reference.identity) {
                const auto& entries = projectSession(app).entries();
                const auto source = std::ranges::find_if(entries, [&](const auto& entry) {
                    return entry.document && entry.document->kind() == dm::Kind::wave
                        && dm::objectIdentity(entry.document->root()) == row.reference.identity;
                });
                if (source != entries.end()) name = source->document->name();
            }
            const auto copied = std::min(name.size(), sizeof output->name - 1);
            std::copy_n(name.begin(), copied, output->name);
            ++output;
        }
    });
}

bool prototype_wave_place(ProducerPrototype* state, uint64_t id, uint64_t source,
                          const PrototypeWavePartAddress* target, uint32_t layer, uint32_t variations,
                          int64_t position, uint64_t begin, uint64_t end, bool fromTree,
                          PrototypeWaveAddress* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Wave placement output is required");
        auto owner = documentFor(app, id);
        auto wave = documentFor(app, source);
        const auto& pcm = pcmRoot(*wave, nullptr);
        const auto info = dm::inspectPcm(pcm);
        if (begin >= end || end > info.frames) throw std::runtime_error("Select a nonempty Wave frame range");
        const auto loop = begin == 0 && end == info.frames ? dm::waveSourceLoop(pcm) : std::nullopt;
        const auto segment = owner->segment();
        const music::TempoMap tempo(segment.tempos);
        const auto tick = std::clamp<music::Tick>(position, 0, segment.length);
        owner->apply("Insert Wave", [&](auto& root) {
            auto parts = dm::inspectWaveParts(root);
            if (!target && parts.empty()) {
                dm::addWaveTrack(root);
                parts = dm::inspectWaveParts(root);
            }
            const auto part = target ? std::ranges::find(parts, wavePart(*target), &dm::WavePart::address) : parts.begin();
            if (part == parts.end()) throw std::runtime_error("Choose a Wave Part before inserting an event");
            const auto at = part->address;
            const auto secondsEnd = tempo.seconds(tick) + (end - begin) / double(info.sampleRate);
            dm::WavePlacement placement;
            placement.time = part->clockTime ? tempo.sample(tick, 10000000) : tick;
            placement.offset = std::llround(begin * 10000000.0 / info.sampleRate);
            placement.duration = part->clockTime ? std::llround((end - begin) * 10000000.0 / info.sampleRate)
                : std::max<music::Tick>(1, tempo.ticks(secondsEnd) - tick);
            const auto mask = part->settings.variations;
            if (!variations) {
                variations = mask & waveMask(app.waveVariation).value_or(0);
                if (!variations) variations = mask & (0u - mask);
            }
            if ((mask & variations) != variations) throw std::runtime_error("Choose variations enabled for this Wave Part");
            std::optional<int32_t> logical;
            if (fromTree && !part->clockTime) {
                const auto beat = dm::trackMeter(segment, at.track).boundaryAtOrBefore(tick, music::Pulse::beat);
                logical = static_cast<int32_t>(std::clamp<music::Tick>(beat, 0, INT32_MAX));
            }
            const dm::WaveAddress inserted{at.track, at.part,
                dm::insertWaveItem(root, at.track, at.part, pcm, placement, variations, loop, logical)};
            if (layer) dm::setWaveItemLayer(root, inserted, layer);
            auto length = tempo.ticks(secondsEnd);
            if (tempo.seconds(length) < secondsEnd) ++length;
            if (length > segment.length)
                dm::setSegmentSettings(root, {length, segment.start, segment.loopStart, segment.loopEnd, segment.repeats});
            validateWaveEdit(projectSession(app), *owner, root);
            *output = nativeWaveAddress(inserted);
        });
    });
}

bool prototype_wave_add_part(ProducerPrototype* state, uint64_t id, uint64_t track, uint32_t pchannel) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Add Wave Part", [&](auto& root) { dm::addWavePart(root, track, {pchannel}); });
    });
}

bool prototype_wave_add_layer(ProducerPrototype* state, uint64_t id, PrototypeWavePartAddress part, uint32_t layer) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Insert Wave Layer", [&](auto& root) { dm::insertWaveLayer(root, wavePart(part), layer); });
    });
}

bool prototype_wave_move(ProducerPrototype* state, uint64_t id, PrototypeWaveAddress address,
                         PrototypeWavePartAddress destination, uint32_t layer, int64_t tick, bool resize,
                         bool preserveSubtick, PrototypeWaveAddress* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Wave placement output is required");
        auto owner = documentFor(app, id);
        const auto events = dm::inspectWaveItems(owner->root());
        const auto source = std::ranges::find(events, waveAddress(address), &dm::WaveItem::address);
        if (source == events.end()) throw std::runtime_error("Choose a Wave placement");
        const auto segment = owner->segment();
        const music::TempoMap tempo(segment.tempos);
        auto placement = dm::wavePlacementAt(*source, tempo, tick, resize, preserveSubtick);
        std::optional<int32_t> logical;
        if (!source->clockTime && !resize)
            logical = dm::waveLogicalTimeAfterMove(*source, dm::trackMeter(segment, source->address.track), tick);
        owner->apply(resize ? "Resize Wave" : "Move Wave", [&](auto& root) {
            const auto at = resize ? dm::WavePartAddress{source->address.track, source->address.part} : wavePart(destination);
            auto moved = source->address;
            if (at == dm::WavePartAddress{source->address.track, source->address.part}) {
                const dm::WavePosition position{source->address, placement.time, placement.duration, logical};
                dm::placeWavesOnTimeline(root, std::span{&position, 1});
                if (!resize && layer != source->layer) dm::setWaveItemLayer(root, source->address, layer);
            } else {
                const auto parts = dm::inspectWaveParts(root);
                const auto dest = std::ranges::find(parts, at, &dm::WavePart::address);
                if (dest == parts.end()) throw std::runtime_error("Choose a Wave Part");
                if (source->clockTime != dest->clockTime) {
                    const auto [start, end] = dm::waveTimelineSpan(*source, tempo);
                    if (dest->clockTime) {
                        placement.time = tempo.sample(tick, 10000000);
                        placement.duration = tempo.sample(tick + (end - start), 10000000) - placement.time;
                        logical.reset();
                    } else {
                        const auto time = tempo.seconds(tick) + source->placement.duration / 10000000.0;
                        placement.time = tick;
                        placement.duration = std::max<music::Tick>(1, tempo.ticks(time) - tick);
                        logical = static_cast<int32_t>(dm::trackMeter(segment, at.track).boundaryAtOrBefore(tick, music::Pulse::beat));
                    }
                }
                moved = dm::moveWaveToPart(root, source->address, at, layer, placement, logical);
            }
            validateWaveEdit(projectSession(app), *owner, root);
            *output = nativeWaveAddress(moved);
        });
    });
}

bool prototype_wave_delete(ProducerPrototype* state, uint64_t id, PrototypeWaveAddress address) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Delete Wave", [&](auto& root) { dm::deleteWaveItem(root, waveAddress(address)); });
    });
}

bool prototype_wave_item_settings(ProducerPrototype* state, uint64_t id, PrototypeWaveAddress address,
                                  PrototypeWaveItemSettings* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Wave Properties output is required");
        const auto owner = documentFor(app, id);
        const auto items = dm::inspectWaveItems(owner->root());
        const auto event = std::ranges::find(items, waveAddress(address), &dm::WaveItem::address);
        if (event == items.end()) throw std::runtime_error("Choose a Wave event");
        const auto& entries = projectSession(app).entries();
        const auto source = std::ranges::find_if(entries, [&](const auto& entry) {
            if (!entry.document || entry.document->kind() != dm::Kind::wave) return false;
            if (event->reference.identity) return dm::objectIdentity(entry.document->root()) == event->reference.identity;
            if (event->reference.filename.empty() || owner->path().empty()) return false;
            const auto resolved = project::resolveReference(owner->path(), event->reference.filename);
            return resolved.path == entry.document->path();
        });
        const auto& at = event->placement;
        const auto [start, end] = dm::waveDisplaySpan(*event, music::TempoMap(owner->segment().tempos));
        const auto duration = event->clockTime ? at.duration : end - start;
        *output = {source == entries.end() ? 0 : documentId(app, source->document), at.time, duration, at.offset,
                   event->logicalTime, at.volume, at.pitch, event->loopStart, event->loopEnd, event->variations,
                   event->partVariations, event->flags, event->volumeRange, event->pitchRange, event->clockTime};
    });
}

bool prototype_wave_set_item_settings(ProducerPrototype* state, uint64_t id, PrototypeWaveAddress address,
                                      const PrototypeWaveItemSettings* input) {
    return perform(state, [&](auto& app) {
        if (!input) throw std::runtime_error("Wave Properties are required");
        const auto owner = documentFor(app, id);
        const auto items = dm::inspectWaveItems(owner->root());
        const auto at = waveAddress(address);
        const auto event = std::ranges::find(items, at, &dm::WaveItem::address);
        if (event == items.end()) throw std::runtime_error("Choose a Wave event");
        const auto& value = *input;
        const bool replacement = value.source && (!event->reference.identity ||
            dm::objectIdentity(documentFor(app, value.source)->root()) != event->reference.identity);
        const auto active = value.variations & event->partVariations;
        if (!active) throw std::runtime_error("Select at least one allowed Variation");
        const auto variations = active == (event->variations & event->partVariations) ? event->variations : active;
        auto duration = value.duration;
        if (!event->clockTime && event->hasSource() && event->placement.offset > 0) {
            const music::TempoMap tempo(owner->segment().tempos);
            const auto [start, end] = dm::waveDisplaySpan(*event, tempo);
            if (value.start == start && duration == end - start) {
                duration = event->placement.duration;
            } else {
                if (value.start < 0 || value.start > INT32_MAX || duration < 0 || duration > INT32_MAX - value.start)
                    throw std::runtime_error("Music Time exceeds the supported range");
                duration = tempo.ticks(tempo.seconds(value.start + duration) +
                                       event->placement.offset / 10000000.0) - value.start;
            }
        }
        const dm::WavePlacement placement{value.start, value.offset, duration, value.volume, value.pitch};
        std::optional<int32_t> logical;
        if (!event->clockTime) {
            logical = value.logical;
            if (logical == event->logicalTime && value.start != event->placement.time)
                logical = dm::waveLogicalTimeAfterMove(*event, dm::trackMeter(owner->segment(), at.track), value.start);
        }
        if ((value.loop_start || value.loop_end) && value.loop_end <= value.loop_start)
            throw std::runtime_error("The Wave loop must include at least two samples");
        owner->apply(replacement ? "Change Wave Source" : "Wave Placement", [&](auto& root) {
            dm::placeWaveOnTimeline(root, at, placement.time, placement.duration);
            if (replacement) {
                const auto wave = documentFor(app, value.source);
                auto updated = *event;
                updated.placement = placement;
                updated.loopStart = value.loop_start;
                updated.loopEnd = value.loop_end;
                desktop::validateWavePlacements(pcmRoot(*wave, nullptr), {&updated, 1});
                dm::assignWaveItemSource(root, at, wave->root());
            }
            dm::changeWaveItem(root, at, placement, value.loop_start, value.loop_end, variations,
                dm::WaveRandomization{value.volume_range, value.pitch_range}, logical);
            if (value.loop_start || value.loop_end) dm::setWaveItemDesignLoop(root, at, {value.loop_start, value.loop_end});
            else if (!replacement && event->clockTime && (event->loopStart || event->loopEnd))
                dm::setWaveItemDesignLoop(root, at, {event->loopStart, event->loopEnd});
            dm::setWaveItemInvalidation(root, at, (value.flags & dm::waveItemIgnoreLoops) != 0,
                                                 (value.flags & dm::waveItemNoInvalidate) != 0);
            dm::setWaveItemStreaming(root, at, (value.flags & dm::waveItemStreaming) != 0);
            validateWaveEdit(projectSession(app), *owner, root);
        });
    });
}

namespace {
constexpr int64_t waveReferenceRate = 10000000;

music::Tick readWaveMusicFields(const music::MeterMap& meter, const int64_t fields[4], bool distance) {
    const int origin = distance ? 1 : 0;
    if (fields[0] < INT32_MIN || fields[0] > INT32_MAX ||
        fields[1] < 1 - origin || fields[1] > 255 - origin ||
        fields[2] < 1 - origin || fields[2] > 3072 - origin ||
        fields[3] < -3071 || fields[3] > 3071)
        throw std::runtime_error("Music Time is outside the supported range");
    const auto tick = meter.gridTime({fields[0] + origin, static_cast<int>(fields[1]) + origin,
                                      static_cast<int>(fields[2]) + origin, 0}) + fields[3];
    if (tick < INT32_MIN || tick > INT32_MAX)
        throw std::runtime_error("Music Time is outside the supported range");
    return tick;
}

void writeWaveMusicFields(const music::MeterMap& meter, music::Tick tick, int64_t fields[4], bool distance) {
    auto position = meter.gridPosition(tick);
    if (position.tick > 0 && tick < INT64_MAX - 3072) {
        const auto next = meter.boundaryAtOrAfter(tick, music::Pulse::grid);
        if (next - tick < position.tick) {
            position = meter.gridPosition(next);
            position.tick = tick - next;
        }
    }
    const int origin = distance ? 1 : 0;
    fields[0] = position.measure - origin;
    fields[1] = position.beat - origin;
    fields[2] = position.grid - origin;
    fields[3] = position.tick;
}
}

bool prototype_wave_music_time(ProducerPrototype* state, uint64_t id, uint64_t track, bool distance,
                               bool offset, int64_t fields[4], bool write, int64_t* value) {
    return perform(state, [&](auto& app) {
        if (!fields || !value) throw std::runtime_error("Wave time fields are required");
        const auto segment = documentFor(app, id)->segment();
        const auto meter = dm::trackMeter(segment, track);
        if (write) {
            const auto tick = readWaveMusicFields(meter, fields, distance);
            *value = offset ? music::TempoMap(segment.tempos).sample(tick, waveReferenceRate) : tick;
        } else {
            const auto tick = offset ? music::TempoMap(segment.tempos).ticks(*value / double(waveReferenceRate)) : *value;
            writeWaveMusicFields(meter, tick, fields, distance);
        }
    });
}

bool prototype_wave_step_music_time(ProducerPrototype* state, uint64_t id, uint64_t track, bool distance,
                                    bool logical, int64_t fields[4], uint8_t column, bool increase) {
    return perform(state, [&](auto& app) {
        if (!fields || column > 3 || (logical && column > 1))
            throw std::runtime_error("Wave time column is unavailable");
        const auto meter = dm::trackMeter(documentFor(app, id)->segment(), track);
        const auto tick = readWaveMusicFields(meter, fields, distance);
        if (column == 3) {
            writeWaveMusicFields(meter, std::clamp<music::Tick>(tick + (increase ? 1 : -1), 0, INT32_MAX),
                                 fields, distance);
            return;
        }
        constexpr std::array pulses{music::Pulse::measure, music::Pulse::beat, music::Pulse::grid};
        const auto pulse = pulses[column];
        const auto anchor = logical ? tick : tick - fields[3];
        const auto boundary = meter.boundaryAtOrBefore(anchor, pulse);
        const auto next = increase ? meter.boundaryAtOrAfter(boundary + 1, pulse)
                                   : meter.boundaryAtOrBefore(boundary - 1, pulse);
        auto result = next;
        if (!logical) {
            const auto following = meter.boundaryAtOrAfter(next + 1, pulse);
            result += std::min(anchor - boundary, following - next - 1) + (tick - anchor);
            result = std::clamp<music::Tick>(result, 0, INT32_MAX);
        } else if (column == 0) {
            const auto nextMeasure = meter.boundaryAtOrAfter(next + 1, music::Pulse::measure);
            const auto lastBeat = meter.boundaryAtOrBefore(nextMeasure - 1, music::Pulse::beat);
            result = std::min(next + (meter.position(tick).beat - 1) * meter.beatLength(next), lastBeat);
        }
        if (result >= INT32_MIN && result <= INT32_MAX)
            writeWaveMusicFields(meter, result, fields, distance);
    });
}

bool prototype_wave_loop_music_time(ProducerPrototype* state, uint64_t id, uint64_t track,
                                    int64_t start, uint32_t first, uint32_t rate,
                                    uint8_t field, int64_t fields[4], bool write, int64_t* samples) {
    return perform(state, [&](auto& app) {
        if (!fields || !samples || field > PROTOTYPE_WAVE_LOOP_LENGTH || !rate || start < 0 || start > INT32_MAX)
            throw std::runtime_error("Wave loop time fields are required");
        const auto segment = documentFor(app, id)->segment();
        const auto meter = dm::trackMeter(segment, track);
        const music::TempoMap tempo(segment.tempos);
        const bool length = field == PROTOTYPE_WAVE_LOOP_LENGTH;
        const bool inclusive = field == PROTOTYPE_WAVE_LOOP_END;
        const auto referenceAt = [rate](int64_t count) {
            return (count * waveReferenceRate + rate / 2) / rate;
        };
        const auto tickAt = [&](int64_t reference) {
            return tempo.ticks(tempo.seconds(start) + reference / double(waveReferenceRate));
        };
        const auto atStart = tempo.sample(start, waveReferenceRate);
        const auto firstReference = length ? referenceAt(first) : 0;
        const auto firstTick = length ? tickAt(firstReference) : 0;
        if (write) {
            const auto input = readWaveMusicFields(meter, fields, length);
            if (input < (length ? 0 : start))
                throw std::runtime_error("Wave loop point precedes the placement");
            const auto reference = tempo.sample(input + firstTick, waveReferenceRate) - atStart - firstReference;
            const auto count = std::round(reference * static_cast<long double>(rate) / waveReferenceRate);
            if (count > int64_t{UINT32_MAX} + 1 || count < 0)
                throw std::runtime_error("Wave loop exceeds the supported range");
            *samples = std::max<int64_t>(0, static_cast<int64_t>(count) - inclusive);
        } else {
            if (*samples < 0 || *samples > int64_t{UINT32_MAX} + 1)
                throw std::runtime_error("Wave loop exceeds the supported range");
            const auto reference = referenceAt(*samples + (length ? first : 0) + inclusive);
            auto tick = tickAt(reference);
            if ((inclusive || length) && tempo.sample(tick, waveReferenceRate) - atStart < reference)
                ++tick;
            writeWaveMusicFields(meter, tick - firstTick, fields, length);
        }
    });
}

bool prototype_wave_length_reference(ProducerPrototype* state, uint64_t id, int64_t start,
                                     int64_t duration, int64_t* reference) {
    return perform(state, [&](auto& app) {
        if (!reference || start < 0 || start > INT32_MAX || duration < 0 || duration > INT32_MAX - start)
            throw std::runtime_error("Music Time is outside the supported range");
        const music::TempoMap tempo(documentFor(app, id)->segment().tempos);
        *reference = tempo.sample(start + duration, 10000000.0) - tempo.sample(start, 10000000.0);
    });
}

bool prototype_wave_select_variation(ProducerPrototype* state, uint8_t choice, uint64_t sounding) {
    return perform(state, [&](auto& app) {
        if (choice > 32) throw std::runtime_error("Choose Wave Variation Auto or 1–32");
        if (choice == app.waveVariation) return;
        if (sounding && app.audio && app.audio->playing()) {
            const auto doc = documentFor(app, sounding);
            const bool continuing = app.playingWaveSelection && app.playingWaveDocument == sounding;
            const bool resumeAuto = !choice && continuing && app.playingWaveSelection->automatic;
            auto wave = resumeAuto ? WaveStart{sounding, desktop::WaveVariationState{}, *app.playingWaveSelection}
                                   : prepareWaveStart(app, *doc, choice);
            if (continuing) wave.selection.randomizationSeed = app.playingWaveSelection->randomizationSeed;
            auto prepared = desktop::prepareSegment(doc->snapshot(), catalog(projectSession(app)), app.performance,
                wave.selection, activeAudioPath(app), app.audio->stats().sampleRate);
            app.audio->setMusic(std::move(prepared.playback), true);
            if (resumeAuto && wave.selection.auditionedPart) {
                const auto parts = dm::inspectWaveParts(doc->root());
                const auto part = std::ranges::find(parts, *wave.selection.auditionedPart, &dm::WavePart::address);
                if (part != parts.end())
                    app.audio->setWaveAuditionVisibility(part->view.visibleVariations.value_or(UINT32_MAX));
            }
            if (!choice && !resumeAuto) app.waveStates.insert_or_assign(wave.id, std::move(wave.next));
            if (!choice || !continuing) {
                app.playingWaveDocument = wave.id;
                app.playingWaveSelection = std::move(wave.selection);
            }
        }
        app.waveVariation = choice;
    });
}

namespace {
const producer::formats::Chunk& styleRoot(const project::Document& doc, PrototypeStyleSource source) {
    if (source.embedded_track != UINT64_MAX) return dm::patternTrackAt(doc.root(), source.embedded_track);
    if (doc.kind() != dm::Kind::style) throw std::runtime_error("Choose a Style document");
    return doc.root();
}

void copyDisplayName(char (&output)[256], const std::string& name) {
    const auto size = std::min(name.size(), sizeof output - 1);
    std::copy_n(name.begin(), size, output);
    output[size] = 0;
}

void editStylePart(ProducerPrototype& state, PrototypeStyleSource source, uint64_t pattern, uint64_t reference,
                   const char* label, const std::function<void(producer::formats::Chunk&, size_t)>& edit) {
    auto doc = documentFor(state, source.document);
    if (source.embedded_track != UINT64_MAX) {
        if (pattern != 0) throw std::runtime_error("Choose the embedded Pattern");
        doc->apply(label, [&](auto& root) { dm::editEmbeddedPatternPart(dm::patternTrackAt(root, source.embedded_track), reference, edit); });
    } else {
        const auto style = dm::inspectStyle(styleRoot(*doc, source));
        const auto part = style.patterns.at(pattern).parts.at(reference).part;
        doc->apply(label, [&](auto& root) { edit(root, part); });
    }
}
}

bool prototype_style_tracks(ProducerPrototype* state, uint64_t id, uint64_t* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Pattern Track list size is required");
        const auto& view = documentFor(app, id)->segment();
        *count = std::ranges::count(view.tracks, dm::patternTrackClass, &dm::TrackInfo::classId);
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Pattern Track list changed");
        for (const auto& track : view.tracks)
            if (track.classId == dm::patternTrackClass) *output++ = track.index;
    });
}

bool prototype_style_patterns(ProducerPrototype* state, PrototypeStyleSource source,
                               PrototypeStylePattern* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Pattern list size is required");
        const auto style = dm::inspectStyle(styleRoot(*documentFor(app, source.document), source));
        *count = style.patterns.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Pattern list changed");
        for (size_t index = 0; index < *count; ++index) {
            const auto& row = style.patterns[index];
            output[index] = {index, row.settings.measures, row.settings.grooveLow, row.settings.grooveHigh,
                static_cast<uint32_t>(row.parts.size()), row.isMotif(), {}};
            copyDisplayName(output[index].name, row.name);
        }
    });
}

bool prototype_style_parts(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern,
                             PrototypeStylePart* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Pattern Part list size is required");
        const auto style = dm::inspectStyle(styleRoot(*documentFor(app, source.document), source));
        const auto& references = style.patterns.at(pattern).parts;
        *count = references.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Part list changed");
        std::map<size_t, size_t> memberships;
        for (const auto& row : style.patterns)
            for (const auto& ref : row.parts) ++memberships[ref.part];
        for (size_t index = 0; index < *count; ++index) {
            const auto& ref = references[index];
            const auto& part = style.parts.at(ref.part);
            const auto colours = ref.displays.empty() ? ref.noteColours : ref.displays.front().noteColours;
            output[index] = {index, ref.part, ref.pchannel.value_or(ref.logicalPart), part.measures,
                part.meter.beats, part.meter.denominator, part.meter.grids, colours.unselected,
                colours.selected, {}, {}, memberships[ref.part] > 1, {}};
            std::ranges::copy(part.variationChoices, output[index].choices);
            std::ranges::copy(part.identity, output[index].identity);
            copyDisplayName(output[index].name, ref.name.value_or(part.name));
        }
    });
}

bool prototype_style_displays(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern,
                              uint64_t reference, PrototypeStyleDisplay* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Pattern Display count is required");
        const auto style = dm::inspectStyle(styleRoot(*documentFor(app, source.document), source));
        const auto& ref = style.patterns.at(pattern).parts.at(reference);
        *count = std::max<std::size_t>(1, ref.displays.size());
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Pattern Display list changed");
        if (ref.displays.empty()) {
            output[0] = {ref.noteColours.unselected, ref.noteColours.selected, UINT32_MAX};
            return;
        }
        std::ranges::transform(ref.displays, output, [](const auto& display) {
            return PrototypeStyleDisplay{display.noteColours.unselected, display.noteColours.selected,
                                          display.variations};
        });
    });
}

bool prototype_pattern_add_display(ProducerPrototype* state, PrototypeStyleSource source,
                                   uint64_t reference, uint32_t variations) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, source.document);
        doc->apply("Add Pattern Part Display", [&](auto& root) {
            dm::addEmbeddedPatternDisplay(dm::patternTrackAt(root, source.embedded_track), reference, variations);
        });
    });
}

bool prototype_pattern_remove_display(ProducerPrototype* state, PrototypeStyleSource source,
                                      uint64_t reference, uint64_t display) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, source.document);
        const auto style = dm::inspectStyle(styleRoot(*doc, source));
        const auto multiple = style.patterns.at(0).parts.at(reference).displays.size() > 1;
        doc->apply(multiple ? "Delete Pattern Part Display" : "Delete Pattern Part", [&](auto& root) {
            dm::deleteEmbeddedPatternDisplay(dm::patternTrackAt(root, source.embedded_track), reference, display);
        });
    });
}

bool prototype_style_set_note_colour(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern,
                                     uint64_t reference, uint64_t display, bool selected, uint32_t rgb) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, source.document);
        const auto target = selected ? dm::StyleNoteColour::selected : dm::StyleNoteColour::unselected;
        doc->apply(selected ? "Pattern Track Selected Note Color" : "Pattern Track Unselected Note Color",
            [&](auto& root) {
                auto& style = source.embedded_track == UINT64_MAX ? root : dm::patternTrackAt(root, source.embedded_track);
                dm::setStylePartNoteColour(style, pattern, reference, target, rgb, display);
            });
    });
}

bool prototype_style_notes(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern, uint64_t reference,
                             PrototypeStyleNote* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Pattern note list size is required");
        const auto style = dm::inspectStyle(styleRoot(*documentFor(app, source.document), source));
        const auto& ref = style.patterns.at(pattern).parts.at(reference);
        const auto& part = style.parts.at(ref.part);
        *count = part.notes.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Pattern note list changed");
        const auto& harmony = dm::stylePatternCompositionHarmony();
        for (size_t index = 0; index < *count; ++index) {
            const auto& note = part.notes[index];
            const auto pitch = dm::styleNotePitch(part, note, ref.subChordLevel, harmony);
            output[index] = {index, dm::styleGridTime(part.meter, note.grid) + note.offset, note.duration,
                             note.variations, pitch.value_or(UINT8_MAX), note.velocity};
        }
    });
}

bool prototype_style_create(ProducerPrototype* state, const char* name, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !output) throw std::runtime_error("Enter a Style name");
        auto doc = std::make_shared<project::Document>(dm::newAuthoringStyle(name), true);
        projectSession(app).add(doc);
        *output = documentId(app, doc);
    });
}

bool prototype_style_add_pattern(ProducerPrototype* state, uint64_t id, const char* name, bool motif, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !output) throw std::runtime_error("Enter a Pattern or Motif name");
        auto doc = documentFor(app, id);
        styleRoot(*doc, {id, UINT64_MAX});
        doc->apply(motif ? "Add Motif" : "Add Pattern", [&](auto& root) { *output = dm::addStylePattern(root, name, 0, motif); });
    });
}

bool prototype_style_unshare_part(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern, uint64_t reference) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, source.document);
        doc->apply("Make Part Unique", [&](auto& root) {
            if (source.embedded_track != UINT64_MAX) {
                if (pattern) throw std::runtime_error("Choose the embedded Pattern");
                dm::unlinkEmbeddedPatternPart(dm::patternTrackAt(root, source.embedded_track), reference);
            } else dm::unshareStylePart(root, pattern, reference);
        });
    });
}

bool prototype_style_set_variation(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern,
                                    uint64_t reference, uint8_t row, uint32_t choices) {
    return perform(state, [&](auto& app) {
        if (row >= 32) throw std::runtime_error("Choose a Variation from 1 to 32");
        editStylePart(app, source, pattern, reference, "Variation Choices", [&](auto& root, size_t part) {
            dm::setStylePartVariation(root, part, row, choices);
        });
    });
}

bool prototype_style_update_note(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern,
                                  uint64_t reference, uint8_t operation, const PrototypeStyleNote* value,
                                  bool snap, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!value || !output || operation > 2) throw std::runtime_error("A Pattern note edit is required");
        constexpr std::array labels{"Insert Pattern Note", "Edit Pattern Note", "Delete Pattern Note"};
        const auto owner = documentFor(app, source.document);
        const auto authored = dm::inspectStyle(styleRoot(*owner, source));
        const auto& ref = authored.patterns.at(pattern).parts.at(reference);
        const auto& part = authored.parts.at(ref.part);
        if (operation == 2) {
            editStylePart(app, source, pattern, reference, labels[operation], [&](auto& root, size_t part) {
                dm::deleteStyleNote(root, part, value->index);
            });
            *output = UINT64_MAX;
            return;
        }
        if (value->tick < INT32_MIN || value->tick > INT32_MAX || value->pitch > 127 ||
            value->duration <= 0 || !value->variations || value->velocity > 127)
            throw std::runtime_error("Pattern pitch, timing or Variation is invalid");
        auto note = operation == 1 ? part.notes.at(value->index) : dm::StyleNote{};
        const auto previousTick = dm::styleGridTime(part.meter, note.grid) + note.offset;
        if (operation == 0 || value->tick != previousTick) {
            auto grid = dm::nearestStyleGrid(part.meter, value->tick);
            if (snap && dm::styleGridTime(part.meter, grid) > value->tick) --grid;
            note.grid = grid;
            const auto offset = snap ? 0 : value->tick - dm::styleGridTime(part.meter, grid);
            if (offset < INT16_MIN || offset > INT16_MAX) throw std::runtime_error("Pattern note offset exceeds its range");
            note.offset = static_cast<int16_t>(offset);
        }
        const auto mode = note.playMode == dm::stylePlayFromPart ? part.playMode : note.playMode;
        if (operation == 0 || dm::styleNotePitch(part, note, ref.subChordLevel, dm::stylePatternCompositionHarmony()) != value->pitch) {
            const auto& harmony = dm::stylePatternCompositionHarmony();
            const auto tick = dm::styleGridTime(part.meter, note.grid) + note.offset;
            const auto pitch = music::pitchMusicValue(value->pitch, mode, ref.subChordLevel, harmony.key, harmony.at(tick));
            if (!pitch) throw std::runtime_error("The Part Play Mode cannot encode this pitch");
            note.musicValue = *pitch;
        }
        note.duration = value->duration;
        note.variations = value->variations;
        note.velocity = value->velocity;
        editStylePart(app, source, pattern, reference, labels[operation], [&](auto& root, size_t part) {
            if (operation == 0) *output = dm::insertStyleNote(root, part, note);
            else {
                dm::changeStyleNote(root, part, value->index, note);
                *output = value->index;
            }
        });
    });
}

bool prototype_style_drag_timing(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern,
                                 uint64_t reference, uint64_t index, int64_t delta, uint8_t edge,
                                 bool freeLength, int64_t* tick, int32_t* duration) {
    return perform(state, [&](auto& app) {
        if (!tick || !duration || edge > 2 || delta < INT32_MIN || delta > INT32_MAX)
            throw std::runtime_error("A valid Pattern drag is required");
        const auto owner = documentFor(app, source.document);
        const auto authored = dm::inspectStyle(styleRoot(*owner, source));
        const auto& ref = authored.patterns.at(pattern).parts.at(reference);
        const auto& part = authored.parts.at(ref.part);
        const auto& note = part.notes.at(index);
        const auto gridAt = dm::styleGridTime(part.meter, note.grid);
        const auto start = gridAt + note.offset;
        const auto target = dm::nearestStyleGrid(part.meter, gridAt + delta);
        const auto first = std::min<int32_t>(-int32_t(part.meter.grids), note.grid);
        const auto last = std::max<int32_t>(std::min<int64_t>(
            int64_t(part.measures) * part.meter.beats * part.meter.grids - 1, INT32_MAX), note.grid);
        *tick = start;
        *duration = note.duration;
        if (edge == 0) {
            *tick = dm::styleGridTime(part.meter, std::clamp(target, first, last)) + note.offset;
            return;
        }
        const auto shift = freeLength ? delta : dm::styleGridTime(part.meter, target) - gridAt;
        if (edge == 1) {
            const auto min = std::max<int64_t>(int64_t(note.duration) - INT32_MAX,
                std::min<int64_t>(0, dm::styleGridTime(part.meter, first) - start));
            const auto max = std::min<int64_t>(int64_t(note.duration) - 1,
                std::max<int64_t>(0, dm::styleGridTime(part.meter, last) - start));
            const auto adjusted = std::clamp(shift, min, max);
            *tick = start + adjusted;
            *duration = static_cast<int32_t>(note.duration - adjusted);
        } else {
            *duration = static_cast<int32_t>(std::clamp<int64_t>(int64_t(note.duration) + shift, 1, INT32_MAX));
        }
    });
}

bool prototype_style_audition(ProducerPrototype* state, PrototypeStyleSource source, uint64_t pattern,
                               uint8_t variation, bool loop) {
    return perform(state, [&](auto& app) {
        if (variation > 32) throw std::runtime_error("Choose a Variation from Auto or 1 to 32");
        auto& audio = audioPlayer(app);
        const auto device = audio.stats();
        if (!outputReady(app, device)) throw std::runtime_error("Audio output is unavailable");
        const auto doc = documentFor(app, source.document);
        const auto snapshot = doc->snapshot();
        const auto style = dm::inspectStyle(styleRoot(*doc, source));
        auto options = desktop::StylePreviewOptions{};
        options.variation = variation;
        options.loopPattern = loop;
        options.embeddedPattern = source.embedded_track != UINT64_MAX;
        auto variations = desktop::StyleVariationState{};
        const auto queries = desktop::softwareDlsQueries(device.sampleRate);
        auto sources = catalog(projectSession(app));
        auto preview = [&] {
            if (!options.embeddedPattern)
                return desktop::previewStylePattern(snapshot, style, pattern, sources, options, variations, {}, &queries);
            const auto& segment = doc->segment();
            options.harmony = dm::segmentHarmony(segment, 0);
            const auto track = std::ranges::find(segment.tracks, source.embedded_track, &dm::TrackInfo::index);
            if (track != segment.tracks.end()) options.groups = track->groups;
            auto result = desktop::stylePhrase(style, pattern, options, variations);
            const auto band = std::ranges::find_if(segment.bands, [&](const auto& event) {
                return event.physical <= 0 && (event.groups & options.groups);
            });
            if (band != segment.bands.end()) desktop::applyStyleBand(result, *band, doc->path(), sources, {}, &queries);
            return result;
        }();
        preview.playback.settings.soundFont = app.performance.soundFont;
        preview.playback.settings.voiceLimit = app.performance.voiceLimit;
        const auto* path = options.embeddedPattern ? dm::enabledEmbeddedAudioPath(doc->root()) : nullptr;
        if (!path) path = activeAudioPath(app);
        if (path) preview.playback.audioPath = desktop::prepareAudioPath(*path, preview.notices);
        audio.audition(std::move(preview.playback));
    });
}

bool prototype_style_bands(ProducerPrototype* state, uint64_t id, PrototypeStyleBand* output,
                           size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Style Band count is required");
        const auto doc = documentFor(app, id);
        const auto all = dm::inspectStyleBands(styleRoot(*doc, {id, UINT64_MAX}));
        auto bands = all | std::views::filter([](const auto& band) { return band.address.scope == dm::BandScope::style; });
        *count = static_cast<size_t>(std::ranges::distance(bands));
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Style Band list changed");
        for (const auto& band : bands) {
            *output = {band.address.event, {}};
            copyDisplayName(output->name, band.name);
            ++output;
        }
    });
}

namespace {
dm::StyleMotifSettings motifTiming(const project::Document& doc, uint64_t pattern) {
    const auto view = dm::inspectStyle(styleRoot(doc, {0, UINT64_MAX}));
    const auto& item = view.patterns.at(pattern);
    if (!item.isMotif()) throw std::runtime_error("Choose a Motif");
    return item.motif.value_or(dm::StyleMotifSettings{});
}
}

bool prototype_style_motif_timing(ProducerPrototype* state, uint64_t id, uint64_t pattern, PrototypeMotifTiming* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Motif timing output is required");
        const auto value = motifTiming(*documentFor(app, id), pattern);
        *output = {value.start, value.loopStart, value.loopEnd, value.repeats, value.resolution};
    });
}

bool prototype_style_set_motif_timing(ProducerPrototype* state, uint64_t id, uint64_t pattern, PrototypeMotifTiming input) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        auto value = motifTiming(*doc, pattern);
        value.start = input.start;
        value.loopStart = input.loop_start;
        value.loopEnd = input.loop_end;
        value.repeats = input.repeats;
        doc->apply("Motif Start and Loop", [&](auto& root) { dm::changeStyleMotifSettings(root, pattern, value); });
    });
}

bool prototype_style_set_motif_boundary(ProducerPrototype* state, uint64_t id, uint64_t pattern, uint8_t mode) {
    return perform(state, [&](auto& app) {
        constexpr std::array modes{0u, dm::triggerGrid, dm::triggerBeat, dm::triggerBar, dm::triggerSegmentEnd};
        const auto doc = documentFor(app, id);
        auto value = motifTiming(*doc, pattern);
        value.resolution = (value.resolution & ~(dm::segmentBoundaryMask | dm::triggerAlign | dm::validStartMask)) | modes.at(mode);
        doc->apply("Motif Boundary", [&](auto& root) { dm::changeStyleMotifSettings(root, pattern, value); });
    });
}

bool prototype_style_add_band(ProducerPrototype* state, uint64_t id, const char* name, PrototypeBandAddress* output) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !output) throw std::runtime_error("A Band name and output are required");
        const auto doc = documentFor(app, id);
        styleRoot(*doc, {id, UINT64_MAX});
        doc->apply("New Style Band", [&](auto& root) {
            const auto band = dm::addStyleBand(root, name, true);
            *output = {band.track, band.event, static_cast<uint8_t>(band.scope)};
        });
    });
}

bool prototype_style_default_band(ProducerPrototype* state, uint64_t id, uint64_t band) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        styleRoot(*doc, {id, UINT64_MAX});
        doc->apply("Set Default Style Band", [&](auto& root) { dm::setDefaultStyleBand(root, dm::BandAddress::styleBand(band)); });
    });
}

const char* prototype_owned_band_name(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address) {
    if (!perform(state, [&](auto& app) {
        app.infoName = dm::inspectBand(dm::bandAt(documentFor(app, id)->root(), bandAddress(address))).name;
    })) return nullptr;
    return state->infoName.c_str();
}

bool prototype_style_set_groove(ProducerPrototype* state, PrototypeStyleSource source, uint64_t index,
                                uint32_t low, uint32_t high) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, source.document);
        const auto view = dm::inspectStyle(styleRoot(*doc, source));
        const auto& pattern = view.patterns.at(index);
        auto settings = pattern.settings;
        settings.grooveLow = low;
        settings.grooveHigh = high;
        doc->apply("Pattern Groove Range", [&](auto& root) {
            auto& target = source.embedded_track == UINT64_MAX ? root : dm::patternTrackAt(root, source.embedded_track);
            dm::changeStylePattern(target, index, pattern.name, settings);
        });
    });
}

namespace {
std::shared_ptr<project::Document> stylePlayerSource(ProducerPrototype& app, dm::Kind kind,
                                                    const project::Document& owner, const dm::StylePlayerSource& source) {
    std::shared_ptr<project::Document> found;
    for (const auto& entry : projectSession(app).entries()) {
        if (!entry.document || entry.document->kind() != kind) continue;
        const auto& doc = *entry.document;
        bool matches = source.identity && source.identity == dm::objectIdentity(doc.root());
        if (!source.identity && !source.filename.empty()) {
            const auto resolved = project::resolveReference(owner.path(), source.filename);
            matches = resolved.path ? *resolved.path == doc.path() : doc.path().filename() == source.filename;
        }
        if (!matches) continue;
        if (found) throw std::runtime_error("More than one Project document matches " + source.name);
        found = entry.document;
    }
    if (!found) throw std::runtime_error("Open the saved StylePlayer source in this Project: " + source.name);
    return found;
}
}

bool prototype_style_player_settings(ProducerPrototype* state, uint64_t selected, PrototypeStylePlayer* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A StylePlayer settings output is required");
        const auto owner = selected ? documentFor(app, selected) : nullptr;
        auto selectedStyle = owner && owner->kind() == dm::Kind::style ? selected : 0;
        uint64_t outputId = 0, chordMap = 0, harmony = 0;
        dm::StylePlayerSettings settings;
        settings.measures = 12;
        settings.shape = dm::StyleShape::song;
        settings.intro = settings.ending = true;
        if (owner && owner->kind() == dm::Kind::segment) {
            if (const auto recipe = dm::stylePlayerRecipe(owner->root())) {
                if (recipe->rule != dm::stylePlayerRuleVersion)
                    throw std::runtime_error("This StylePlayer rule version is unavailable");
                outputId = selected;
                settings = recipe->settings;
                selectedStyle = documentId(app, stylePlayerSource(app, dm::Kind::style, *owner, recipe->style));
                if (recipe->chordMap) chordMap = documentId(app, stylePlayerSource(app, dm::Kind::chordMap, *owner, *recipe->chordMap));
                if (recipe->segment) harmony = documentId(app, stylePlayerSource(app, dm::Kind::segment, *owner, *recipe->segment));
            } else {
                const auto& segment = owner->segment();
                if (!segment.chords.empty() || !segment.signposts.empty() || !segment.commands.empty()) harmony = selected;
            }
        }
        if (!selectedStyle) {
            const auto& entries = projectSession(app).entries();
            const auto first = std::ranges::find_if(entries, [](const auto& row) { return row.document && row.document->kind() == dm::Kind::style; });
            if (first == entries.end()) throw std::runtime_error("Open a Style in this Project first");
            selectedStyle = documentId(app, first->document);
        }
        *output = {selectedStyle, chordMap, harmony, outputId, settings.band.value_or(UINT64_MAX),
                   settings.motif.value_or(UINT64_MAX), settings.seed, settings.measures, settings.motifMeasure,
                   static_cast<uint8_t>(settings.shape), settings.activity, settings.variation, settings.intro, settings.ending};
    });
}

namespace {
void playStylePlayerPreview(ProducerPrototype& app, std::shared_ptr<project::Document> preview,
                            std::optional<PrototypeStylePlayer> inputs) {
    auto& audio = audioPlayer(app);
    const auto device = audio.stats();
    if (!outputReady(app, device)) throw std::runtime_error("Audio output is unavailable");
    const auto sources = catalog(projectSession(app));
    auto prepared = desktop::prepareSegment(preview->snapshot(), sources, app.performance, {}, defaultAudioPath(app), device.sampleRate);
    const auto run = audio.auditionPosition().run + 1;
    const auto length = prepared.playback.length;
    audio.audition(std::move(prepared.playback));
    app.playerPreview.document = std::move(preview);
    app.playerPreview.inputs = inputs;
    app.playerPreview.run = run;
    app.playerPreview.length = length;
}

bool previewRunning(const engine::TransportPosition& position, uint64_t run) {
    return run && (position.run < run || (position.run == run && position.active()));
}
}

bool prototype_style_player_compose(ProducerPrototype* state, const char* name, const PrototypeStylePlayer* input,
                                     bool audition, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!input || !output || !name || !*name) throw std::runtime_error("A Segment name and StylePlayer settings are required");
        const auto style = documentFor(app, input->style);
        styleRoot(*style, {input->style, UINT64_MAX});
        const auto map = input->chord_map ? documentFor(app, input->chord_map) : nullptr;
        if (map && map->kind() != dm::Kind::chordMap) throw std::runtime_error("Choose a ChordMap document");
        const auto harmony = input->harmony ? documentFor(app, input->harmony) : nullptr;
        if (harmony && harmony->kind() != dm::Kind::segment) throw std::runtime_error("Choose a Segment template");
        const auto owner = input->output ? documentFor(app, input->output) : nullptr;
        if (owner && (owner->kind() != dm::Kind::segment || owner == harmony))
            throw std::runtime_error("Choose a different Segment template from the output");
        const auto identity = owner ? dm::objectIdentity(owner->root()) : std::nullopt;
        const auto mapSnapshot = map ? std::optional(map->snapshot()) : std::nullopt;
        const auto harmonySnapshot = harmony ? std::optional(harmony->snapshot()) : std::nullopt;
        const bool hasBand = input->band != UINT64_MAX, hasMotif = input->motif != UINT64_MAX;
        const dm::StylePlayerSettings settings{input->seed, input->measures, static_cast<dm::StyleShape>(input->shape),
            input->activity, input->variation, input->intro, input->ending,
            hasBand ? std::optional(input->band) : std::nullopt, hasMotif ? std::optional(input->motif) : std::nullopt,
            input->motif_measure};
        auto sources = catalog(projectSession(app));
        auto arrangement = desktop::composeStylePlayer(name, style->snapshot(), mapSnapshot ? &*mapSnapshot : nullptr,
            harmonySnapshot ? &*harmonySnapshot : nullptr, settings, sources, identity);
        if (audition) {
            playStylePlayerPreview(app, std::make_shared<project::Document>(std::move(arrangement.segment), false), *input);
            *output = 0;
        } else if (owner) {
            owner->apply("Recompose StylePlayer", [&](auto& root) { root = std::move(arrangement.segment); });
            *output = input->output;
        } else {
            auto doc = std::make_shared<project::Document>(std::move(arrangement.segment), true);
            projectSession(app).add(doc);
            *output = documentId(app, doc);
        }
    });
}

bool prototype_style_player_replay(ProducerPrototype* state, uint64_t saved) {
    return perform(state, [&](auto& app) {
        if (app.playerPreview.document) {
            playStylePlayerPreview(app, app.playerPreview.document, app.playerPreview.inputs);
        } else {
            playStylePlayerPreview(app, documentFor(app, saved), std::nullopt);
        }
    });
}

bool prototype_style_player_motif_preview(ProducerPrototype* state, uint64_t id, uint64_t index, uint64_t band) {
    return perform(state, [&](auto& app) {
        auto& audio = audioPlayer(app);
        const auto device = audio.stats();
        if (!outputReady(app, device)) throw std::runtime_error("Audio output is unavailable");
        const auto doc = documentFor(app, id);
        const auto style = dm::inspectStyle(styleRoot(*doc, {id, UINT64_MAX}));
        const auto& motif = style.patterns.at(index);
        if (!motif.isMotif()) throw std::runtime_error("Choose a Motif");
        desktop::StylePreviewOptions options;
        const auto position = audio.auditionPosition();
        const auto& preview = app.playerPreview;
        if (preview.document && position.run == preview.run && position.active()) {
            options.harmony = dm::segmentHarmony(preview.document->segment(), position.tick);
            if (preview.inputs && preview.inputs->style == id) band = preview.inputs->band;
        }
        if (!motif.hasBand && band != UINT64_MAX) options.band = dm::BandAddress::styleBand(band);
        const auto queries = desktop::softwareDlsQueries(device.sampleRate);
        auto sources = catalog(projectSession(app));
        auto& variations = app.styleVariations[{id, index}];
        auto phrase = desktop::previewStylePattern(doc->snapshot(), style, index, sources, options, variations, {}, &queries);
        auto& material = phrase.playback;
        material.settings.voiceLimit = app.performance.voiceLimit;
        material.settings.soundFont = app.performance.soundFont;
        material.settings.speed = app.performance.speed;
        const auto run = audio.motifAuditionPosition().run + 1;
        audio.auditionMotif(std::move(material));
        app.playerPreview.motifRun = run;
    });
}

bool prototype_style_player_stop_preview(ProducerPrototype* state, bool motif, bool clear) {
    return perform(state, [&](auto& app) {
        auto& preview = app.playerPreview;
        if (app.audio) {
            if ((motif || clear) && previewRunning(app.audio->motifAuditionPosition(), preview.motifRun))
                app.audio->stopMotifAudition();
            if ((!motif || clear) && previewRunning(app.audio->auditionPosition(), preview.run))
                app.audio->stopAudition();
        }
        if (clear) preview = {};
        else if (motif) preview.motifRun = 0;
        else preview.run = 0;
    });
}

bool prototype_style_player_preview_status(ProducerPrototype* state, PrototypeStylePlayerPreview* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A StylePlayer preview status output is required");
        *output = {};
        if (!app.audio) return;
        const auto& preview = app.playerPreview;
        const auto position = app.audio->auditionPosition();
        *output = {position.run == preview.run ? position.tick : 0, preview.length,
                   previewRunning(position, preview.run),
                   previewRunning(app.audio->motifAuditionPosition(), preview.motifRun)};
    });
}

namespace {
struct SecondaryLaunchChoice {
    engine::LaunchBoundary boundary = engine::LaunchBoundary::immediate;
    std::optional<engine::LaunchAlignment> alignment;
    engine::StopMode stop = engine::StopMode::immediate;
};

SecondaryLaunchChoice secondaryLaunchChoice(const PrototypeSecondaryOptions& options, uint32_t resolution,
                                            bool running, bool hasMarker) {
    using Boundary = engine::LaunchBoundary;
    if (options.valid_start > static_cast<uint8_t>(engine::ValidStart::measure) || options.cut_off > 2)
        throw std::runtime_error("Invalid Secondary Audition Options");
    const auto valid = static_cast<engine::ValidStart>(options.valid_start);
    SecondaryLaunchChoice launch;
    const bool saved = options.boundary == PROTOTYPE_SECONDARY_SAVED;
    switch (options.boundary) {
        case PROTOTYPE_SECONDARY_SAVED:
            launch.alignment = desktop::segmentLaunchAlignment(resolution);
            if (!launch.alignment) launch.boundary = desktop::segmentLaunchBoundary(resolution);
            break;
        case PROTOTYPE_SECONDARY_IMMEDIATE: break;
        case PROTOTYPE_SECONDARY_GRID: launch.boundary = Boundary::grid; break;
        case PROTOTYPE_SECONDARY_BEAT: launch.boundary = Boundary::beat; break;
        case PROTOTYPE_SECONDARY_MEASURE: launch.boundary = Boundary::measure; break;
        case PROTOTYPE_SECONDARY_END: launch.boundary = Boundary::end; break;
        case PROTOTYPE_SECONDARY_ALIGN_BEAT: launch.alignment = engine::LaunchAlignment{Boundary::beat, valid}; break;
        case PROTOTYPE_SECONDARY_ALIGN_MEASURE: launch.alignment = engine::LaunchAlignment{Boundary::measure, valid}; break;
        case PROTOTYPE_SECONDARY_ALIGN_END: launch.alignment = engine::LaunchAlignment{Boundary::end, valid}; break;
        case PROTOTYPE_SECONDARY_QUEUE: launch.boundary = Boundary::queue; break;
        default: throw std::runtime_error("Unknown Secondary launch boundary");
    }
    if (launch.boundary == Boundary::queue)
        throw std::runtime_error("End of Segment Queue needs a preceding Secondary playback instance. Choose another boundary in Audition Options.");
    switch (launch.alignment ? launch.alignment->anchor : launch.boundary) {
        case Boundary::grid: launch.stop = engine::StopMode::grid; break;
        case Boundary::beat: launch.stop = engine::StopMode::beat; break;
        case Boundary::measure: launch.stop = engine::StopMode::measure; break;
        case Boundary::end: launch.stop = engine::StopMode::end; break;
        default: break;
    }
    if (!running) return {Boundary::immediate, {}, launch.stop};
    const bool marker = saved ? options.marker || (resolution & dm::triggerMarker) : options.marker && !launch.alignment;
    if (hasMarker && marker) {
        if (launch.alignment) launch.alignment->playMarker = true;
        else launch.boundary = Boundary::playMarker;
    }
    return launch;
}

std::optional<engine::LaunchInvalidation> secondaryCutOff(const PrototypeSecondaryOptions& options) {
    using Cut = engine::LaunchInvalidation;
    constexpr std::array modes{Cut::cutAll, Cut::cutPrimary, Cut::preserve};
    return options.controlling ? std::optional(modes[options.cut_off]) : std::nullopt;
}

bool launchMotif(ProducerPrototype* state, uint64_t id, uint64_t index, uint64_t host,
                 int64_t cursor, uint8_t variation, uint64_t* token,
                 std::optional<size_t> slot, const PrototypeSecondaryOptions* settings) {
    return perform(state, [&](auto& app) {
        if (!token || variation > 32) throw std::runtime_error("Choose a Motif and Variation");
        auto& audio = audioPlayer(app);
        const auto device = audio.stats();
        if (!outputReady(app, device)) throw std::runtime_error("Audio output is unavailable");
        const auto doc = documentFor(app, id);
        const auto style = dm::inspectStyle(styleRoot(*doc, {id, UINT64_MAX}));
        const auto& pattern = style.patterns.at(index);
        if (!pattern.isMotif()) throw std::runtime_error("Choose a Motif");
        if (slot && *slot >= engine::secondarySlotCapacity) throw std::runtime_error("Invalid Secondary slot");
        if (!slot) {
            for (size_t i = 0; i < engine::secondarySlotCapacity; ++i) {
                const auto status = audio.secondaryStatus(i);
                if (!status.active && status.launch.phase != engine::LaunchPhase::waiting) { slot = i; break; }
            }
        }
        if (!slot) throw std::runtime_error("Stop a Secondary before starting another Motif");
        auto options = desktop::StylePreviewOptions{};
        options.variation = variation;
        options.followPerformanceHarmony = audio.primaryClockRunning();
        const auto source = host ? documentFor(app, host) : nullptr;
        const bool running = source && options.followPerformanceHarmony;
        const auto resolution = dm::motifPlaybackResolution(pattern.motif.value_or(dm::StyleMotifSettings{}).resolution,
            running ? source->segment().resolution : 0);
        SecondaryLaunchChoice choice;
        if (settings) {
            const bool marker = running && !dm::markerTimes(source->segment(), dm::MarkerKind::play).empty();
            choice = secondaryLaunchChoice(*settings, resolution, running, marker);
        } else if (running) {
            choice.alignment = desktop::segmentLaunchAlignment(resolution);
            choice.boundary = desktop::segmentLaunchBoundary(resolution);
            if (choice.boundary == engine::LaunchBoundary::queue) choice.boundary = engine::LaunchBoundary::end;
        }
        if (source) {
            const auto& segment = source->segment();
            auto origin = running ? audio.position() : cursor;
            if (running) origin = desktop::styleHarmonyOrigin(segment, origin,
                choice.alignment ? choice.alignment->anchor : choice.boundary, device.loops);
            options.harmony = dm::segmentHarmony(segment, origin);
        }
        const auto key = std::pair{id, index};
        const auto previous = app.styleVariations.find(key);
        auto next = previous == app.styleVariations.end() ? desktop::StyleVariationState{} : previous->second;
        if (pattern.resetVariationOnPlay) next.resetOrder();
        const auto queries = desktop::softwareDlsQueries(device.sampleRate);
        auto prepared = desktop::previewStylePattern(*doc, index, catalog(projectSession(app)), options, next, &queries);
        prepared.playback.settings.soundFont = app.performance.soundFont;
        prepared.playback.settings.voiceLimit = app.performance.voiceLimit;
        const auto* path = source ? dm::enabledEmbeddedAudioPath(source->root()) : nullptr;
        if (!path) path = activeAudioPath(app);
        if (path) prepared.playback.audioPath = desktop::prepareAudioPath(*path, prepared.notices);
        const auto launch = app.nextSecondaryToken++;
        audio.launchSecondary(*slot, std::move(prepared.playback), prepared.start, choice.boundary, launch,
            choice.alignment, settings && settings->prepare, settings ? secondaryCutOff(*settings) : std::nullopt);
        app.secondaryStopModes[*slot] = choice.stop;
        app.secondaryStopping[*slot] = false;
        app.styleVariations.insert_or_assign(key, std::move(next));
        *token = launch;
    });
}
}

bool prototype_motif_launch(ProducerPrototype* state, uint64_t id, uint64_t index, uint64_t host,
                            int64_t cursor, uint8_t variation, uint64_t* token) {
    return launchMotif(state, id, index, host, cursor, variation, token, std::nullopt, nullptr);
}

bool prototype_secondary_motif(ProducerPrototype* state, uint64_t id, uint64_t index, uint64_t host,
                               int64_t cursor, size_t slot, const PrototypeSecondaryOptions* options, uint64_t* token) {
    if (!options) return false;
    return launchMotif(state, id, index, host, cursor, 0, token, slot, options);
}

bool prototype_motif_stop(ProducerPrototype* state, uint64_t token) {
    return perform(state, [&](auto& app) {
        if (!app.audio || !token) return;
        for (size_t slot = 0; slot < engine::secondarySlotCapacity; ++slot) {
            if (app.audio->secondaryStatus(slot).launch.token == token) {
                app.audio->stopSecondary(slot);
                return;
            }
        }
    });
}

namespace {
constexpr std::array harmonyClasses{dm::chordTrackClass, dm::signpostTrackClass, dm::chordMapTrackClass, dm::styleTrackClass};

std::optional<size_t> optionalIndex(uint64_t index) { return index == UINT64_MAX ? std::nullopt : std::optional<size_t>{index}; }

music::SubChord subChord(PrototypeSubChord value) {
    return {value.chord, value.scale, value.inversions, value.levels, value.root, value.scale_root};
}
PrototypeSubChord nativeSubChord(music::SubChord value) {
    return {value.chord, value.scale, value.inversions, value.levels, value.root, value.scaleRoot};
}

const dm::TrackInfo& harmonyTrack(const dm::SegmentView& view, PrototypeHarmonyTrack row) {
    const auto track = std::ranges::find(view.tracks, row.index, &dm::TrackInfo::index);
    if (track == view.tracks.end() || row.kind >= harmonyClasses.size() || track->classId != harmonyClasses[row.kind])
        throw std::runtime_error("Choose a Harmony Track");
    return *track;
}
}

bool prototype_harmony_tracks(ProducerPrototype* state, uint64_t id, PrototypeHarmonyTrack* output,
                               size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Harmony Track list size is required");
        std::vector<PrototypeHarmonyTrack> rows;
        for (const auto& track : documentFor(app, id)->segment().tracks) {
            const auto kind = std::ranges::find(harmonyClasses, track.classId);
            if (kind == harmonyClasses.end()) continue;
            rows.push_back({track.index, static_cast<uint8_t>(kind - harmonyClasses.begin())});
        }
        *count = rows.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Harmony Track list changed");
        std::ranges::copy(rows, output);
    });
}

bool prototype_harmony_events(ProducerPrototype* state, uint64_t id, PrototypeHarmonyTrack row,
                               PrototypeHarmonyEvent* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Harmony event list size is required");
        const auto doc = documentFor(app, id);
        const auto& view = doc->segment();
        harmonyTrack(view, row);
        std::vector<PrototypeHarmonyEvent> rows;
        const auto append = [&](uint64_t index, int64_t tick, uint32_t mask, const std::string& name) {
            rows.push_back({index, tick, mask, {}});
            copyDisplayName(rows.back().name, name);
        };
        if (row.kind == PROTOTYPE_HARMONY_CHORD) {
            const auto track = std::ranges::find(view.chords, row.index, &dm::ChordTrack::index);
            if (track != view.chords.end())
                for (size_t i = 0; i < track->events.size(); ++i) append(i, track->events[i].time, 0, track->events[i].name);
        } else if (row.kind == PROTOTYPE_HARMONY_SIGNPOST) {
            const auto track = std::ranges::find(view.signposts, row.index, &dm::SignpostTrack::index);
            if (track != view.signposts.end())
                for (size_t i = 0; i < track->events.size(); ++i) {
                    const auto& event = track->events[i];
                    append(i, event.time, event.chords, (event.chords & dm::signpostCadence ? "^" : "") + dm::signpostGroups(event.chords));
                }
        } else {
            const auto kind = row.kind == PROTOTYPE_HARMONY_MAP ? dm::Kind::chordMap : dm::Kind::style;
            for (const auto& event : dm::inspectStyleReferences(doc->root(), kind))
                if (event.track == row.index) append(event.index, event.time, 0,
                    event.source.assigned() ? (event.source.name.empty() ? event.source.filename : event.source.name) : "Empty");
        }
        *count = rows.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Harmony event list changed");
        std::ranges::copy(rows, output);
    });
}

bool prototype_harmony_chord(ProducerPrototype* state, uint64_t id, uint64_t track, uint64_t event,
                              uint8_t level, PrototypeSubChord* output) {
    return perform(state, [&](auto& app) {
        if (!output || level >= 4) throw std::runtime_error("A SubChord level is required");
        const auto doc = documentFor(app, id);
        const auto& view = doc->segment();
        harmonyTrack(view, {track, PROTOTYPE_HARMONY_CHORD});
        music::SubChord value;
        if (event != UINT64_MAX) {
            const auto lane = std::ranges::find(view.chords, track, &dm::ChordTrack::index);
            if (lane == view.chords.end()) throw std::runtime_error("Choose a Chord Track");
            const auto& harmony = lane->events.at(event).harmony;
            if (const auto found = music::subChordForLevel(harmony, level)) value = harmony.subChords.at(*found);
        }
        *output = nativeSubChord(value);
    });
}

bool prototype_harmony_edit_chord(ProducerPrototype* state, uint64_t id, uint64_t track, uint64_t event,
                                   int64_t time, const char* name, const PrototypeSubChord* levels, uint8_t changed) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !levels || (changed & ~0xf)) throw std::runtime_error("Enter a Chord name and a SubChord level");
        const auto doc = documentFor(app, id);
        const auto before = doc->segment();
        harmonyTrack(before, {track, PROTOTYPE_HARMONY_CHORD});
        const auto lane = std::ranges::find(before.chords, track, &dm::ChordTrack::index);
        dm::ChordEvent chord;
        if (event != UINT64_MAX) {
            if (lane == before.chords.end()) throw std::runtime_error("Choose a Chord Track");
            chord = lane->events.at(event);
        }
        chord.time = time;
        chord.name = name;
        if (event == UINT64_MAX) {
            auto layer = subChord(levels[0]);
            layer.levels = 15;
            chord.harmony.subChords = {layer};
        }
        doc->apply("Chord Properties", [&](auto& root) {
            const auto index = dm::setChordEvent(root, track, optionalIndex(event), chord);
            for (unsigned level = 0; level < 4; ++level)
                if (changed & (1u << level)) dm::setChordLevel(root, track, index, level, subChord(levels[level]));
            dm::preserveEmbeddedPatternPitches(root, before, track);
        });
    });
}

bool prototype_harmony_signpost(ProducerPrototype* state, uint64_t id, uint64_t track, uint64_t event,
                                int64_t time, uint32_t mask) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        harmonyTrack(doc->segment(), {track, PROTOTYPE_HARMONY_SIGNPOST});
        doc->apply("Signpost Properties", [&](auto& root) { dm::setSignpost(root, track, optionalIndex(event), {time, mask}); });
    });
}

bool prototype_harmony_assign(ProducerPrototype* state, uint64_t id, PrototypeHarmonyTrack row,
                              uint64_t event, int64_t time, uint64_t source) {
    return perform(state, [&](auto& app) {
        if (row.kind != PROTOTYPE_HARMONY_MAP && row.kind != PROTOTYPE_HARMONY_STYLE)
            throw std::runtime_error("Choose a ChordMap or Style Track");
        const auto owner = documentFor(app, id);
        harmonyTrack(owner->segment(), row);
        const auto map = row.kind == PROTOTYPE_HARMONY_MAP;
        const auto doc = source ? documentFor(app, source) : nullptr;
        if (doc && doc->kind() != (map ? dm::Kind::chordMap : dm::Kind::style))
            throw std::runtime_error(map ? "Choose a ChordMap" : "Choose a Style");
        dm::StylePlayerSource reference;
        if (doc) {
            const auto name = owner->path().empty() ? doc->path().filename() : doc->path().lexically_relative(owner->path().parent_path());
            reference = dm::stylePlayerSource(doc->root(), name.empty() ? doc->path().string() : name.string());
        }
        owner->apply(map ? "Assign ChordMap" : "Assign Style", [&](auto& root) {
            if (map) {
                const auto selected = event == UINT64_MAX ? dm::insertChordMapReference(root, row.index) : event;
                if (doc) dm::setChordMapReference(root, row.index, selected, reference);
            } else if (doc) {
                const auto band = desktop::defaultStyleBand(doc->root(), 1);
                const auto chunk = band ? std::optional(dm::bandAt(doc->root(), band->address)) : std::nullopt;
                dm::assignStyleReference(root, row.index, reference, time, optionalIndex(event),
                    dm::inspectStyle(doc->root()).settings.tempo, chunk);
            } else if (event == UINT64_MAX) dm::insertStyleReference(root, row.index, time);
        });
    });
}

bool prototype_harmony_delete(ProducerPrototype* state, uint64_t id, PrototypeHarmonyTrack row, uint64_t event) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        const auto before = doc->segment();
        harmonyTrack(before, row);
        doc->apply("Delete Harmony Event", [&](auto& root) {
            switch (row.kind) {
                case PROTOTYPE_HARMONY_CHORD:
                    dm::deleteChordEvent(root, row.index, event);
                    dm::preserveEmbeddedPatternPitches(root, before, row.index);
                    break;
                case PROTOTYPE_HARMONY_SIGNPOST: dm::deleteSignpost(root, row.index, event); break;
                case PROTOTYPE_HARMONY_MAP: dm::deleteChordMapReference(root, row.index, event); break;
                case PROTOTYPE_HARMONY_STYLE: dm::deleteStyleReference(root, row.index, event); break;
            }
        });
    });
}

bool prototype_harmony_compose(ProducerPrototype* state, uint64_t id, uint64_t track, uint32_t seed) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        try {
            desktop::composeSegmentChords(*doc, catalog(projectSession(app)), track, seed);
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(std::string("Unable to compose chords. ") + error.what());
        }
    });
}

bool prototype_style_track_seed(ProducerPrototype* state, uint64_t id, uint64_t track, bool enabled, uint32_t seed) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        harmonyTrack(doc->segment(), {track, PROTOTYPE_HARMONY_STYLE});
        doc->apply("Style Track Seed", [&](auto& root) { dm::setStyleTrackSeed(root, track, {enabled, seed}); });
    });
}

bool prototype_chordmap_new(ProducerPrototype* state, const char* name, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !output) throw std::runtime_error("Enter a ChordMap name");
        auto doc = std::make_shared<project::Document>(dm::newChordMap(name), true);
        projectSession(app).add(doc);
        *output = documentId(app, doc);
    });
}

bool prototype_chordmap_nodes(ProducerPrototype* state, uint64_t id, PrototypeChordMapNode* output,
                              size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A ChordMap node count is required");
        const auto view = dm::inspectChordMap(documentFor(app, id)->root());
        *count = view.nodes.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The ChordMap node list changed");
        for (const auto& node : view.nodes) {
            const auto position = node.position.value_or(dm::ChordMapPosition{});
            *output = {node.id, node.flags, position.x, position.y, node.position.has_value(), {}};
            copyDisplayName(output->name, node.chord.name);
            ++output;
        }
    });
}

bool prototype_chordmap_edges(ProducerPrototype* state, uint64_t id, uint16_t from,
                              PrototypeChordMapEdge* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A ChordMap connection count is required");
        const auto view = dm::inspectChordMap(documentFor(app, id)->root());
        const auto node = std::ranges::find(view.nodes, from, &dm::ChordMapNode::id);
        if (node == view.nodes.end()) throw std::runtime_error("Choose a ChordMap node");
        *count = node->connections.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The ChordMap connection list changed");
        for (const auto& connection : node->connections)
            *output++ = {connection.destination, connection.weight, connection.minBeats, connection.maxBeats, connection.flags};
    });
}

bool prototype_chordmap_add_node(ProducerPrototype* state, uint64_t id, uint16_t palette, uint16_t* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A ChordMap node output is required");
        documentFor(app, id)->apply("Add ChordMap Node", [&](auto& root) {
            *output = palette == UINT16_MAX ? dm::addDefaultChordMapNode(root) : dm::addChordMapNode(root, palette);
        });
    });
}

bool prototype_chordmap_move_node(ProducerPrototype* state, uint64_t id, uint16_t node, int32_t x, int32_t y) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Move ChordMap Node", [&](auto& root) { dm::setChordMapNodePosition(root, node, {x, y}); });
    });
}

bool prototype_chordmap_delete_node(ProducerPrototype* state, uint64_t id, uint16_t node) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Delete ChordMap Node", [&](auto& root) { dm::deleteChordMapNode(root, node); });
    });
}

bool prototype_chordmap_set_edge(ProducerPrototype* state, uint64_t id, uint16_t from,
                                  uint64_t index, PrototypeChordMapEdge value) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("ChordMap Connection", [&](auto& root) {
            dm::setChordMapConnection(root, from, optionalIndex(index),
                {value.flags, value.weight, value.min_beats, value.max_beats, value.target});
        });
    });
}

bool prototype_chordmap_delete_edge(ProducerPrototype* state, uint64_t id, uint16_t from, uint64_t index) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Delete ChordMap Connection", [&](auto& root) { dm::deleteChordMapConnection(root, from, index); });
    });
}

bool prototype_chordmap_signpost(ProducerPrototype* state, uint64_t id, uint16_t node, uint32_t groups,
                                 const uint16_t* cadence, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A ChordMap signpost output is required");
        documentFor(app, id)->apply("ChordMap Signpost", [&](auto& root) {
            *output = dm::addChordMapSignpost(root, node, groups);
            if (cadence) dm::addChordMapCadence(root, *output, *cadence);
        });
    });
}

namespace {
constexpr std::array timedClasses{dm::commandTrackClass, dm::lyricTrackClass, dm::markerTrackClass, dm::muteTrackClass,
    dm::segmentTriggerClass, dm::scriptTrackClass};

void requireTimedTrack(const dm::SegmentView& segment, PrototypeTimedTrack row) {
    const auto track = std::ranges::find(segment.tracks, row.index, &dm::TrackInfo::index);
    if (track == segment.tracks.end() || row.kind >= timedClasses.size() || track->classId != timedClasses[row.kind])
        throw std::runtime_error("Choose a timed event Track");
}

template <class Reference>
uint64_t timedReference(ProducerPrototype& app, const project::Document& owner, dm::Kind kind,
                        const Reference& reference) {
    const auto entries = projectSession(app).entries();
    const auto found = std::ranges::find_if(entries, [&](const auto& entry) {
        const auto& target = entry.document;
        if (!target || target->kind() != kind) return false;
        if constexpr (requires { reference.projectFileId(); }) {
            if (const auto id = reference.projectFileId()) {
                return target->projectFileId() == id && (!reference.identity
                    || dm::objectIdentity(target->root()) == reference.identity
                    || target->snapshot().duplicateSegmentGuid() == reference.identity);
            }
        }
        if (reference.identity) return dm::objectIdentity(target->root()) == reference.identity;
        if (!reference.filename.empty() && !target->path().empty())
            return (owner.path().parent_path() / reference.filename).lexically_normal() == target->path().lexically_normal();
        return reference.filename.empty() && target->name() == reference.name;
    });
    return found == entries.end() ? UINT64_MAX : documentId(app, found->document);
}

std::string referenceFilename(const project::Document& owner, const project::Document& target) {
    if (target.path().empty()) return {};
    return owner.path().empty() ? target.path().filename().generic_string()
        : target.path().lexically_relative(owner.path().parent_path()).generic_string();
}
}

bool prototype_timed_tracks(ProducerPrototype* state, uint64_t id, PrototypeTimedTrack* output,
                             size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Track list size is required");
        std::vector<PrototypeTimedTrack> rows;
        for (const auto& track : documentFor(app, id)->segment().tracks) {
            const auto kind = std::ranges::find(timedClasses, track.classId);
            if (kind == timedClasses.end()) continue;
            rows.push_back({track.index, static_cast<uint8_t>(kind - timedClasses.begin())});
        }
        *count = rows.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The timed Track list changed");
        std::ranges::copy(rows, output);
    });
}

bool prototype_timed_events(ProducerPrototype* state, uint64_t id, PrototypeTimedTrack row,
                             PrototypeTimedEvent* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("An event count is required");
        const auto doc = documentFor(app, id);
        const auto& view = doc->segment();
        requireTimedTrack(view, row);
        std::vector<PrototypeTimedEvent> events;
        app.timedNames.clear();
        app.timedReferenceNames.clear();
        const auto referenced = [&](const auto& event, dm::Kind kind, uint32_t flags, uint32_t item, const std::string& text) {
            const auto id = event.reference ? timedReference(app, *doc, kind, *event.reference) : 0;
            events.push_back({events.size(), event.time, event.logical, flags, item, 0, 0, nullptr, id, nullptr});
            app.timedNames.push_back(text);
            app.timedReferenceNames.push_back(event.reference ? event.reference->name : std::string{});
        };
        switch(row.kind) {
            case PROTOTYPE_TIMED_COMMAND: {
                const auto track = std::ranges::find(view.commands, row.index, &dm::CommandTrack::index);
                if (track != view.commands.end()) for (const auto& event : track->events) {
                    events.push_back({events.size(), event.time, event.time, static_cast<uint32_t>(event.command),
                        event.groove, event.range, event.repeat, nullptr, 0, nullptr});
                    app.timedNames.emplace_back(dm::commandName(event.command));
                }
                break;
            }
            case PROTOTYPE_TIMED_LYRIC: {
                const auto track = std::ranges::find(view.lyrics, row.index, &dm::LyricTrack::index);
                if (track != view.lyrics.end()) for (const auto& event : track->events) {
                    events.push_back({events.size(), event.time, event.logical, event.timing, 0, 0, 0, nullptr, 0, nullptr});
                    app.timedNames.push_back(event.text);
                }
                break;
            }
            case PROTOTYPE_TIMED_MARKER: {
                const auto track = std::ranges::find(view.markers, row.index, &dm::MarkerTrack::index);
                if (track != view.markers.end()) for (const auto& event : track->events) {
                    events.push_back({events.size(), event.time, event.time, static_cast<uint32_t>(event.kind), 0, 0, 0, nullptr, 0, nullptr});
                    app.timedNames.emplace_back(event.kind == dm::MarkerKind::play ? "Play Marker" : "Enter Switch Point");
                }
                break;
            }
            case PROTOTYPE_TIMED_MUTE: {
                const auto track = std::ranges::find(view.mutes, row.index, &dm::MuteTrack::index);
                if (track != view.mutes.end()) for (const auto& event : track->events) {
                    events.push_back({events.size(), event.time, event.time, event.channel, event.target, 0, 0, nullptr, 0, nullptr});
                    const auto text = event.target == music::mutedChannel ? "X" : std::to_string(uint64_t(event.target) + 1);
                    app.timedNames.push_back(std::to_string(uint64_t(event.channel) + 1) + " → " + text);
                }
                break;
            }
            case PROTOTYPE_TIMED_TRIGGER: {
                const auto track = std::ranges::find(view.triggers, row.index, &dm::SegmentTriggerTrack::index);
                if (track != view.triggers.end()) for (const auto& event : track->events) {
                    const auto kind = event.itemFlags & dm::triggerMotif ? dm::Kind::style : dm::Kind::segment;
                    referenced(event, kind, event.playFlags, event.itemFlags, event.motif);
                }
                break;
            }
            case PROTOTYPE_TIMED_SCRIPT: {
                const auto track = std::ranges::find(view.scripts, row.index, &dm::ScriptTrack::index);
                if (track != view.scripts.end()) for (const auto& event : track->events)
                    referenced(event, dm::Kind::script, event.timing, 0, event.routine);
                break;
            }
        }
        *count = events.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The timed event list changed");
        const auto meter = dm::trackMeter(view, row.index);
        for (size_t index = 0; index < events.size(); ++index) {
            output[index] = events[index];
            auto& item = output[index];
            if (row.kind == PROTOTYPE_TIMED_SCRIPT) item.anchor = dm::scriptStartBeat(meter, item.time, view.length);
            else if (row.kind == PROTOTYPE_TIMED_TRIGGER) item.anchor = meter.boundaryAtOrBefore(item.time, music::Pulse::beat);
            else item.anchor = item.time;
            output[index].text = app.timedNames[index].c_str();
            if (!app.timedReferenceNames.empty())
                output[index].referenceName = app.timedReferenceNames[index].c_str();
        }
    });
}

bool prototype_timed_place(ProducerPrototype* state, uint64_t id, PrototypeTimedTrack row,
                           uint64_t* indices, size_t count, int64_t delta, bool copy, bool* changed) {
    return perform(state, [&](auto& app) {
        if (!indices || !count || !changed) throw std::runtime_error("Select timed events to move");
        *changed = false;
        const auto doc = documentFor(app, id);
        const auto& view = doc->segment();
        requireTimedTrack(view, row);
        if (!delta || delta <= -view.length || delta >= view.length) return;
        const auto meter = dm::trackMeter(view, row.index);
        const bool script = row.kind == PROTOTYPE_TIMED_SCRIPT;
        const auto anchor = [&](music::Tick time) {
            return script ? dm::scriptStartBeat(meter, time, view.length)
                          : meter.boundaryAtOrBefore(time, music::Pulse::beat);
        };
        struct Item { music::Tick time, logical, beat; };
        std::vector<Item> items;
        const auto collect = [&](const auto& source) {
            for (const auto& event : source.events)
                items.push_back({event.time, event.logical, anchor(event.time)});
        };
        if (script) {
            const auto source = std::ranges::find(view.scripts, row.index, &dm::ScriptTrack::index);
            if (source == view.scripts.end()) return;
            collect(*source);
        } else if (row.kind == PROTOTYPE_TIMED_TRIGGER) {
            const auto source = std::ranges::find(view.triggers, row.index, &dm::SegmentTriggerTrack::index);
            if (source == view.triggers.end()) return;
            collect(*source);
        } else throw std::runtime_error("Select a Script or Segment Trigger Track");

        const auto fits = [&](const Item& item, music::Tick offset) {
            const auto inside = [&](music::Tick time) { return time + offset >= 0 && time + offset < view.length; };
            return inside(item.time) && inside(item.logical);
        };
        std::vector<dm::TimedTrackPlacement> placements;
        std::map<music::Tick, music::Tick> origins;
        std::set<size_t> selected;
        for (auto index : std::span(indices, count)) {
            if (index >= items.size() || !selected.insert(index).second) return;
            const auto& item = items[index];
            if (!fits(item, delta)) return;
            origins.try_emplace(anchor(item.time + delta), item.beat);
            placements.push_back({index, delta});
        }
        for (const auto& [destination, origin] : origins) {
            std::optional<size_t> occupant;
            for (size_t index = 0; index < items.size(); ++index) {
                if (items[index].beat == destination && (copy || !selected.contains(index)) &&
                    (!occupant || items[index].time < items[*occupant].time)) occupant = index;
            }
            if (!occupant) continue;
            if (copy) return;
            auto vacated = origin;
            for (size_t depth = 0; origins.contains(vacated); ++depth) {
                if (depth >= count) return;
                vacated = origins.at(vacated);
            }
            const auto offset = vacated - destination;
            if (!fits(items[*occupant], offset)) return;
            placements.push_back({*occupant, offset});
        }
        const char* label = script ? (copy ? "Copy Routine(s)" : "Move Routine(s)")
                                   : (copy ? "Copy Segment Trigger(s)" : "Move Segment Trigger(s)");
        std::vector<size_t> placed;
        *changed = doc->apply(label, [&](auto& root) { placed = dm::placeTimedTrackEvents(root, row.index, placements, copy); });
        if (*changed) std::copy_n(placed.begin(), count, indices);
    });
}

namespace {
const dm::SegmentTriggerTrack& triggerTrack(const project::Document& doc, uint64_t track) {
    const auto& tracks = doc.segment().triggers;
    const auto lane = std::ranges::find(tracks, track, &dm::SegmentTriggerTrack::index);
    if (lane == tracks.end() || !lane->issue.empty())
        throw std::runtime_error("Select an editable Segment Trigger Track");
    return *lane;
}

template <class Clipboard>
bool timedClipboardFits(const std::optional<Clipboard>& clipboard, music::Tick beat, music::Tick length) {
    const auto fits = [length](music::Tick time) { return time >= 0 && time < length; };
    if (!clipboard || !fits(beat)) return false;
    return std::ranges::all_of(clipboard->events, [&](const auto& event) {
        return fits(beat + event.time) && fits(beat + event.logical);
    });
}

const dm::ScriptTrack& editableScriptTrack(const project::Document& doc, uint64_t track) {
    const auto& tracks = doc.segment().scripts;
    const auto lane = std::ranges::find(tracks, track, &dm::ScriptTrack::index);
    if (lane == tracks.end() || lane->referenceTime || !lane->issue.empty())
        throw std::runtime_error("Select an editable Music Time Script Track");
    return *lane;
}
}

bool prototype_copy_triggers(ProducerPrototype* state, uint64_t id, uint64_t track,
                             const uint64_t* events, size_t count, bool cut) {
    return perform(state, [&](auto& app) {
        if (!events || !count) throw std::runtime_error("Select one or more Segment Triggers");
        const auto doc = documentFor(app, id);
        const auto& lane = triggerTrack(*doc, track);
        std::set<size_t> selected;
        for (auto index : std::span(events, count)) {
            if (index >= lane.events.size() || !lane.events[index].issue.empty())
                throw std::runtime_error("The selection contains a Segment Trigger that cannot be copied");
            selected.insert(index);
        }
        TriggerClipboard copied{doc->path(), {}};
        copied.events.reserve(selected.size());
        for (auto index : selected) copied.events.push_back(lane.events[index]);
        const auto origin = std::ranges::min_element(copied.events, {}, &dm::SegmentTrigger::logical)->logical;
        for (auto& event : copied.events) {
            event.time -= origin;
            event.logical -= origin;
        }
        if (cut && !doc->apply("Cut Segment Trigger", [&](auto& root) {
            for (auto index : selected | std::views::reverse) dm::deleteSegmentTrigger(root, track, index);
        })) return;
        app.triggerClipboard = std::move(copied);
        app.scriptClipboard.reset();
        app.sequenceClipboard.reset();
        app.pcmClipboard.reset();
    });
}

size_t prototype_trigger_paste_count(ProducerPrototype* state, uint64_t id, uint64_t track, int64_t beat) {
    size_t count = 0;
    if (!state || !state->triggerClipboard) return count;
    perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        triggerTrack(*doc, track);
        beat = dm::trackMeter(doc->segment(), track).boundaryAtOrBefore(beat, music::Pulse::beat);
        if (timedClipboardFits(app.triggerClipboard, beat, doc->segment().length))
            count = app.triggerClipboard->events.size();
    });
    return count;
}

bool prototype_paste_triggers(ProducerPrototype* state, uint64_t id, uint64_t track, int64_t beat,
                              bool overwrite, uint64_t* events, size_t capacity) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        const auto& lane = triggerTrack(*doc, track);
        const auto& view = doc->segment();
        const auto meter = dm::trackMeter(view, track);
        beat = meter.boundaryAtOrBefore(beat, music::Pulse::beat);
        if (!timedClipboardFits(app.triggerClipboard, beat, view.length))
            throw std::runtime_error("Place the copied Segment Trigger(s) inside the Segment");
        auto pasted = app.triggerClipboard->events;
        if (!events || capacity < pasted.size()) throw std::runtime_error("A paste selection buffer is required");
        const auto source = app.triggerClipboard->owner.parent_path();
        const auto destination = doc->path().parent_path();
        std::map<music::Tick, std::set<music::Tick>> beats;
        for (auto& event : pasted) {
            event.time += beat;
            event.logical = meter.boundaryAtOrBefore(beat + event.logical, music::Pulse::beat);
            if (event.reference && source != destination)
                event.reference->filename = project::rebaseRelativeReference(source, destination, event.reference->filename);
            beats[event.logical].insert(event.time);
        }
        std::vector<size_t> replaced;
        for (size_t index = 0; index < lane.events.size(); ++index) {
            const auto& event = lane.events[index];
            const auto found = beats.find(meter.boundaryAtOrBefore(event.logical, music::Pulse::beat));
            if (found != beats.end() && (overwrite || found->second.contains(event.time)))
                replaced.push_back(index);
        }
        doc->apply(overwrite ? "Paste Segment Trigger (Overwrite)" : "Paste Segment Trigger (Merge)", [&](auto& root) {
            for (auto index : replaced | std::views::reverse) dm::deleteSegmentTrigger(root, track, index);
            for (size_t index = 0; index < pasted.size(); ++index)
                events[index] = dm::setSegmentTrigger(root, track, {}, pasted[index]);
        });
    });
}

bool prototype_copy_script_routines(ProducerPrototype* state, uint64_t id, uint64_t track,
                                    const uint64_t* events, size_t count, bool wholeRow) {
    return perform(state, [&](auto& app) {
        if (!events || !count) throw std::runtime_error("Select one or more Script routines");
        const auto doc = documentFor(app, id);
        const auto& lane = editableScriptTrack(*doc, track);
        const auto& view = doc->segment();
        ScriptClipboard copied{doc->path(), projectSession(app).project().path(),
            wholeRow ? std::optional(view.length) : std::nullopt, {}};
        copied.events.reserve(count);
        std::set<uint64_t> unique;
        for (auto index : std::span(events, count)) {
            if (!unique.insert(index).second) continue;
            const auto& event = lane.events.at(index);
            if (!event.issue.empty() || !dm::supportedScriptTiming(event.timing)
                || (event.reference && event.routine.empty()))
                throw std::runtime_error("The selection contains a Script routine that cannot be copied");
            copied.events.push_back(event);
        }
        const auto meter = dm::trackMeter(view, track);
        const auto first = std::ranges::min_element(copied.events, {}, &dm::ScriptTrackEvent::time);
        const auto origin = dm::scriptStartBeat(meter, first->time, view.length);
        for (auto& event : copied.events) {
            event.time -= origin;
            event.logical -= origin;
        }
        app.scriptClipboard = std::move(copied);
        app.scriptPaste.reset();
        app.triggerClipboard.reset();
        app.sequenceClipboard.reset();
        app.pcmClipboard.reset();
    });
}

size_t prototype_script_paste_count(ProducerPrototype* state, uint64_t id, uint64_t track, int64_t beat) {
    size_t count = 0;
    if (!state || !state->scriptClipboard) return count;
    perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        editableScriptTrack(*doc, track);
        beat = dm::trackMeter(doc->segment(), track).boundaryAtOrBefore(beat, music::Pulse::beat);
        if (timedClipboardFits(app.scriptClipboard, beat, doc->segment().length))
            count = app.scriptClipboard->events.size();
    });
    return count;
}

namespace {
bool scriptPasteCrossesProjects(const ScriptClipboard& copied, const project::Session& session) {
    const auto& project = session.project().path();
    return !copied.project.empty() && !project.empty() && !sameOutputPath(copied.project, project);
}

ScriptPaste prepareScriptPaste(const ScriptClipboard& copied, uint64_t id, uint64_t track,
                               uint64_t revision, music::Tick beat, const project::Session& session) {
    ScriptPaste paste{copied, id, track, revision, beat, {}, 0, {}};
    if (!scriptPasteCrossesProjects(copied, session)) return paste;
    for (size_t index = 0; index < copied.events.size(); ++index) {
        const auto& reference = copied.events[index].reference;
        if (!reference) continue;
        const auto group = std::ranges::find_if(paste.references, [&](const auto& indices) {
            return copied.events[indices.front()].reference == reference;
        });
        if (group == paste.references.end()) paste.references.push_back({index});
        else group->push_back(index);
    }
    return paste;
}

dm::ObjectDescriptor pastedScriptReference(const project::Document& owner, const project::Document& script) {
    return {dm::objectIdentity(script.root()), referenceFilename(owner, script), script.name()};
}

const char* advanceScriptPaste(ScriptPaste& paste, const project::Document& owner, const project::Session& session) {
    while (paste.next < paste.references.size()) {
        const auto& source = paste.source();
        const auto name = juce::String(source.name);
        const auto& entries = session.entries();
        const auto match = name.isEmpty() ? entries.end() : std::ranges::find_if(entries, [&](const auto& entry) {
            return entry.document && entry.document->kind() == dm::Kind::script &&
                name.equalsIgnoreCase(juce::String(entry.document->name()));
        });
        if (match == entries.end()) {
            paste.chooserName = source.name.empty() ? std::filesystem::path(source.filename).stem().string() : source.name;
            return paste.chooserName.c_str();
        }
        paste.assign(pastedScriptReference(owner, *match->document));
    }
    return nullptr;
}
}

bool prototype_prepare_script_paste(ProducerPrototype* state, uint64_t id, uint64_t track, int64_t beat,
                                    const char** missing) {
    return perform(state, [&](auto& app) {
        app.scriptPaste.reset();
        if (!missing) throw std::runtime_error("A missing Script output is required");
        const auto owner = documentFor(app, id);
        editableScriptTrack(*owner, track);
        beat = dm::trackMeter(owner->segment(), track).boundaryAtOrBefore(beat, music::Pulse::beat);
        if (!timedClipboardFits(app.scriptClipboard, beat, owner->segment().length))
            throw std::runtime_error("Place the copied Script routine(s) inside the Segment");
        const auto& session = projectSession(app);
        app.scriptPaste.emplace(prepareScriptPaste(*app.scriptClipboard, id, track, owner->revision(), beat, session));
        *missing = advanceScriptPaste(*app.scriptPaste, *owner, session);
    });
}

bool prototype_resolve_script_paste(ProducerPrototype* state, const char* path, uint64_t* imported,
                                    const char** missing) {
    return perform(state, [&](auto& app) {
        if (!imported || !missing) throw std::runtime_error("Script paste outputs are required");
        *imported = 0;
        if (!app.scriptPaste || app.scriptPaste->next == app.scriptPaste->references.size())
            throw std::runtime_error("There is no missing Script to resolve");
        auto& paste = *app.scriptPaste;
        const auto owner = documentFor(app, paste.document);
        if (owner->revision() != paste.revision) throw std::runtime_error("The destination Segment changed");
        auto& session = projectSession(app);
        std::optional<dm::ObjectDescriptor> target;
        if (path) {
            const auto& source = paste.source();
            const auto selected = requiredPath(path);
            auto identity = source.identity;
            if (identity && !paste.clipboard.owner.empty()) {
                const auto original = project::resolveReference(paste.clipboard.owner, source.filename);
                if (original.path && !sameOutputPath(*original.path, selected)) identity.reset();
            }
            const auto script = session.importScript(selected, identity);
            *imported = documentId(app, script);
            target = pastedScriptReference(*owner, *script);
        }
        paste.assign(target);
        *missing = advanceScriptPaste(paste, *owner, session);
    });
}

bool prototype_paste_script_routines(ProducerPrototype* state, uint64_t id, uint64_t track, int64_t beat,
                                     bool overwrite, uint64_t* events, size_t capacity) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        const auto& lane = editableScriptTrack(*doc, track);
        const auto& view = doc->segment();
        const auto meter = dm::trackMeter(view, track);
        beat = meter.boundaryAtOrBefore(beat, music::Pulse::beat);
        if (!timedClipboardFits(app.scriptClipboard, beat, view.length))
            throw std::runtime_error("Place the copied Script routine(s) inside the Segment");
        if (!events || capacity < app.scriptClipboard->events.size())
            throw std::runtime_error("A paste selection buffer is required");
        const auto& session = projectSession(app);
        auto paste = app.scriptPaste ? std::move(*app.scriptPaste) :
            prepareScriptPaste(*app.scriptClipboard, id, track, doc->revision(), beat, session);
        app.scriptPaste.reset();
        if (paste.document != id || paste.track != track || paste.revision != doc->revision() || paste.beat != beat)
            throw std::runtime_error("The destination Segment changed");
        if (const auto* missing = advanceScriptPaste(paste, *doc, session))
            throw std::runtime_error(std::string("Choose the referenced Script before pasting: ") + missing);
        const auto& copied = paste.clipboard;
        auto pasted = std::move(paste.clipboard.events);
        const auto source = copied.owner.parent_path();
        const auto destination = doc->path().parent_path();
        const bool crossProject = scriptPasteCrossesProjects(copied, session);
        std::set<music::Tick> times;
        for (auto& event : pasted) {
            event.time += beat;
            event.logical += beat;
            times.insert(event.time);
            if (event.reference && !crossProject && source != destination) {
                event.reference->filename = project::rebaseRelativeReference(source, destination, event.reference->filename);
            }
        }
        const auto displayBeat = [&](music::Tick time) { return dm::scriptStartBeat(meter, time, view.length); };
        const auto first = copied.wholeRowLength ? beat : displayBeat(*times.begin());
        const auto last = displayBeat(*times.rbegin());
        std::vector<size_t> replaced;
        for (size_t index = 0; index < lane.events.size(); ++index) {
            const auto& event = lane.events[index];
            if (!event.issue.empty()) continue;
            const auto cell = displayBeat(event.time);
            const auto inRange = cell >= first &&
                (copied.wholeRowLength ? cell < beat + *copied.wholeRowLength : cell <= last);
            if (overwrite ? inRange : times.contains(event.time)) replaced.push_back(index);
        }
        doc->apply("Paste Script Routine(s)", [&](auto& root) {
            for (auto index : replaced | std::views::reverse) dm::deleteScriptTrackEvent(root, track, index);
            for (size_t index = 0; index < pasted.size(); ++index)
                events[index] = dm::setScriptTrackEvent(root, track, {}, pasted[index]);
        });
    });
}

bool prototype_timed_edit(ProducerPrototype* state, uint64_t id, PrototypeTimedTrack track, const PrototypeTimedEvent* input) {
    return perform(state, [&](auto& app) {
        if (!input) throw std::runtime_error("An event is required");
        const auto doc = documentFor(app, id);
        const auto& view = doc->segment();
        requireTimedTrack(view, track);
        const auto event = *input;
        const auto index = optionalIndex(event.index);
        constexpr std::array labels{"Groove Properties", "Lyric Properties", "Marker Properties", "Mute Properties",
            "Segment Trigger Properties", "Script Routine Properties"};
        doc->apply(labels[track.kind], [&](auto& root) {
            switch(track.kind) {
                case PROTOTYPE_TIMED_COMMAND: {
                    const auto time = index ? event.time : dm::trackMeter(view, track.index).boundaryAtOrBefore(event.time, music::Pulse::measure);
                    if (std::max({event.a, event.b, event.c, event.d}) > UINT8_MAX)
                        throw std::runtime_error("Groove fields exceed the format range");
                    dm::setCommandEvent(root, track.index, index, {time, 0, 0, static_cast<dm::StyleCommand>(event.a),
                        static_cast<uint8_t>(event.b), static_cast<uint8_t>(event.c), static_cast<uint8_t>(event.d)});
                    break;
                }
                case PROTOTYPE_TIMED_LYRIC:
                    dm::setLyricEvent(root, track.index, index, {event.time, event.logical, event.a, event.text ? event.text : ""});
                    break;
                case PROTOTYPE_TIMED_MARKER:
                    dm::setMarkerEvent(root, track.index, index, {event.time, event.a ? dm::MarkerKind::enter : dm::MarkerKind::play});
                    break;
                case PROTOTYPE_TIMED_MUTE: dm::setMuteEvent(root, track.index, index, {event.time, event.a, event.b}); break;
                case PROTOTYPE_TIMED_TRIGGER: {
                    dm::SegmentTrigger value;
                    if (index) {
                        const auto lane = std::ranges::find(view.triggers, track.index, &dm::SegmentTriggerTrack::index);
                        if (lane == view.triggers.end()) throw std::runtime_error("The Segment Trigger Track has changed");
                        value = lane->events.at(*index);
                    }
                    const auto oldKind = value.itemFlags & dm::triggerMotif ? dm::Kind::style : dm::Kind::segment;
                    const auto kind = event.b & dm::triggerMotif ? dm::Kind::style : dm::Kind::segment;
                    const auto prior = value.reference && kind == oldKind
                        ? timedReference(app, *doc, kind, *value.reference) : 0;
                    if (!event.reference) value.reference.reset();
                    else if (prior != event.reference) {
                        const auto target = documentFor(app, event.reference);
                        if (target->kind() != kind) throw std::runtime_error("Choose a Segment or Style with a Motif");
                        value.reference = kind == dm::Kind::segment
                            ? projectSession(app).segmentTriggerReferenceFor(*doc, *target, value.reference.value_or(dm::SegmentTriggerReference{}))
                            : dm::SegmentTriggerReference{dm::objectIdentity(target->root()), referenceFilename(*doc, *target), target->name()};
                    }
                    value.time = event.time;
                    value.logical = event.logical;
                    value.playFlags = event.a;
                    value.itemFlags = event.b;
                    value.motif = kind == dm::Kind::style && event.text ? event.text : "";
                    if (kind == dm::Kind::style && value.reference && value.motif.empty())
                        throw std::runtime_error("Choose a Motif");
                    if (kind == dm::Kind::style && event.reference != 0 && event.reference != UINT64_MAX) {
                        const auto target = documentFor(app, event.reference);
                        const auto patterns = dm::inspectStyle(target->root()).patterns;
                        if (std::ranges::none_of(patterns, [&](const auto& pattern) {
                            return pattern.isMotif() && pattern.name == value.motif;
                        })) throw std::runtime_error("The selected Style has no Motif with that name");
                    }
                    dm::setSegmentTrigger(root, track.index, index, value);
                    break;
                }
                case PROTOTYPE_TIMED_SCRIPT: {
                    dm::ScriptTrackEvent value;
                    if (index) {
                        const auto lane = std::ranges::find(view.scripts, track.index, &dm::ScriptTrack::index);
                        if (lane == view.scripts.end()) throw std::runtime_error("The Script Track has changed");
                        value = lane->events.at(*index);
                    }
                    const auto prior = value.reference ? timedReference(app, *doc, dm::Kind::script, *value.reference) : 0;
                    if (!event.reference) value.reference.reset();
                    else if (prior != event.reference) {
                        const auto target = documentFor(app, event.reference);
                        if (target->kind() != dm::Kind::script) throw std::runtime_error("Choose a Script");
                        value.reference = dm::ObjectDescriptor{dm::objectIdentity(target->root()),
                            referenceFilename(*doc, *target), target->name()};
                    }
                    value.time = event.time;
                    value.logical = event.logical;
                    value.timing = event.a;
                    value.routine = value.reference && event.text ? event.text : "";
                    if (value.reference && value.routine.empty()) throw std::runtime_error("Choose a Script routine");
                    const auto meter = dm::trackMeter(view, track.index);
                    dm::setScriptTrackEvent(root, track.index, index, value, &meter);
                    break;
                }
            }
        });
    });
}

bool prototype_timed_delete(ProducerPrototype* state, uint64_t id, PrototypeTimedTrack track, uint64_t event) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        requireTimedTrack(doc->segment(), track);
        doc->apply("Delete Timed Event", [&](auto& root) {
            switch (track.kind) {
                case PROTOTYPE_TIMED_COMMAND: dm::deleteCommandEvent(root, track.index, event); break;
                case PROTOTYPE_TIMED_LYRIC: dm::deleteLyricEvent(root, track.index, event); break;
                case PROTOTYPE_TIMED_MARKER: dm::deleteMarkerEvent(root, track.index, event); break;
                case PROTOTYPE_TIMED_MUTE: dm::deleteMuteEvent(root, track.index, event); break;
                case PROTOTYPE_TIMED_TRIGGER: dm::deleteSegmentTrigger(root, track.index, event); break;
                case PROTOTYPE_TIMED_SCRIPT: dm::deleteScriptTrackEvent(root, track.index, event); break;
            }
        });
    });
}

bool prototype_marker_range(ProducerPrototype* state, uint64_t id, uint64_t track, bool enter,
                             int64_t begin, int64_t end, uint8_t pulse, bool mark) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        requireTimedTrack(doc->segment(), {track, PROTOTYPE_TIMED_MARKER});
        constexpr std::array pulses{music::Pulse::grid, music::Pulse::beat, music::Pulse::measure};
        doc->apply(mark ? "Mark Range" : "Unmark Range", [&](auto& root) {
            dm::setMarkerRange(root, track, enter ? dm::MarkerKind::enter : dm::MarkerKind::play, begin, end, pulses.at(pulse), mark);
        });
    });
}

bool prototype_mute_interval(ProducerPrototype* state, uint64_t id, uint64_t track,
                              uint32_t channel, int64_t begin, int64_t end, uint32_t target) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        requireTimedTrack(doc->segment(), {track, PROTOTYPE_TIMED_MUTE});
        doc->apply("Mute or Remap Range", [&](auto& root) { dm::setMuteInterval(root, track, channel, begin, end, target); });
    });
}

bool prototype_lyric_status(ProducerPrototype* state, int64_t* time, const char** text) {
    return perform(state, [&](auto& app) {
        if (!time || !text) throw std::runtime_error("A Lyric status output is required");
        const auto lyric = app.audio ? app.audio->latestLyric() : std::nullopt;
        *time = lyric ? lyric->time : 0;
        app.infoName = lyric ? lyric->text : std::string{};
        *text = lyric ? app.infoName.c_str() : nullptr;
    });
}

namespace {
music::ParameterCurve paramCurve(PrototypeParamCurve value) {
    return {value.start, value.end, value.from, value.to, static_cast<music::ParameterShape>(value.shape), value.flags};
}

dm::ParamAddress paramAddress(PrototypeParamAddress value) {
    return {value.track, value.object, value.parameter};
}

const dm::ParamTrack& paramTrack(const dm::SegmentView& view, uint64_t track) {
    const auto row = std::ranges::find(view.parameters, track, &dm::ParamTrack::index);
    if (row == view.parameters.end()) throw std::runtime_error("Choose a Parameter Control Track");
    if (!row->issue.empty()) throw std::runtime_error(row->issue);
    return *row;
}
}

bool prototype_param_lanes(ProducerPrototype* state, uint64_t id, PrototypeParamLane* output,
                           size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Parameter Control lane count is required");
        std::vector<PrototypeParamLane> rows;
        const auto doc = documentFor(app, id);
        for (const auto& track : doc->segment().parameters) {
            auto flags = dm::trackPlayEnabled;
            try { flags = dm::trackFlags(doc->root(), track.index); }
            catch (const std::runtime_error&) {} // Keep retained tracks visible when their flags cannot be read.
            const bool clock = (flags & dm::trackClockTime) != 0;
            const bool playing = (flags & dm::trackPlayEnabled) != 0;
            rows.push_back({{track.index, UINT64_MAX, UINT64_MAX}, 0, 0, 0, 0, false, clock, playing});
            for (size_t object = 0; object < track.objects.size(); ++object) {
                const auto& instance = track.objects[object];
                const auto& target = instance.target;
                const auto first = rows.size();
                for (size_t index = 0; index < instance.parameters.size(); ++index) {
                    const auto& lane = instance.parameters[index];
                    const bool wavesInGain = target.stage == dm::paramBufferDmo &&
                        target.objectClass == dm::wavesReverbClass && lane.index == 0;
                    const auto kind = dm::velocityParameter(target, lane) ? 1u : dm::echoParameter(target, lane) ? 2u :
                        wavesInGain ? 4u : 3u;
                    rows.push_back({{track.index, object, index}, target.stage, target.channel, lane.index,
                        static_cast<uint8_t>(kind), target.timeFormat == dm::paramTimeReference, clock, playing});
                }
                std::stable_sort(rows.begin() + first, rows.end(), [](const auto& a, const auto& b) {
                    if (a.kind == 2 && b.kind == 2) return a.parameterIndex > b.parameterIndex;
                    return a.kind == 2 && b.kind != 2;
                });
            }
        }
        *count = rows.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Parameter Control lane list changed");
        std::ranges::copy(rows, output);
    });
}

bool prototype_param_track_flag(ProducerPrototype* state, uint64_t id, uint64_t track,
                                bool clockTime, bool enabled) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        (void)paramTrack(doc->segment(), track);
        doc->apply("Parameter Control Track Flags", [&](auto& root) {
            dm::setTrackFlag(root, track, clockTime ? dm::trackClockTime : dm::trackPlayEnabled, enabled);
        });
    });
}

bool prototype_param_track_properties(ProducerPrototype* state, uint64_t id, PrototypeParamAddress address,
                                      PrototypeParamTrackProperties* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Parameter Control properties output is required");
        const auto doc = documentFor(app, id);
        const auto& segment = doc->segment();
        const auto track = std::ranges::find(segment.parameters, address.track, &dm::ParamTrack::index);
        const auto header = std::ranges::find(segment.tracks, address.track, &dm::TrackInfo::index);
        if (track == segment.parameters.end() || header == segment.tracks.end())
            throw std::runtime_error("Choose a Parameter Control Track");
        auto& [object, channels, location, timeFormat, issue] = app.paramTrackPropertyText;
        app.paramTrackPropertyText = {};
        issue = track->issue;
        uint32_t flags = 0;
        try { flags = dm::trackFlags(doc->root(), address.track); }
        catch (const std::runtime_error& error) { if (issue.empty()) issue = error.what(); }
        if (issue.empty() && address.object < track->objects.size()) {
            const auto& target = track->objects[address.object].target;
            const auto channel = target.channel == dm::paramAllChannels ? "All" : std::to_string(uint64_t{target.channel} + 1);
            if (target.stage == dm::paramBufferDmo && target.objectClass == dm::echoEffectClass) {
                try {
                    if (const auto* embedded = dm::enabledEmbeddedAudioPath(doc->root())) {
                        if (const auto path = dm::inspectAudioPath(*embedded); const auto* effect = dm::parameterBufferEffect(path, target)) {
                            object = effect->name.empty() ? "Echo" : effect->name;
                            channels = channel;
                        }
                    }
                } catch (const std::runtime_error&) {} // The saved target may refer to a missing effect.
            } else if (target.stage == dm::paramBufferDmo && target.objectClass == dm::wavesReverbClass) {
                object = "WavesReverb";
            } else {
                object = target.objectClass == dm::velocityToolClass ? "Velocity Tool" :
                    ("Class " + juce::String::toHexString(target.objectClass.data(), static_cast<int>(target.objectClass.size()), 0)).toStdString();
                channels = channel;
                location = ("0x" + juce::String::toHexString(target.stage)).toStdString() +
                    " / " + std::to_string(target.buffer) + " / " + std::to_string(target.index);
                timeFormat = target.timeFormat == dm::paramTimeMusic ? "Music" :
                    target.timeFormat == dm::paramTimeReference ? "Reference" : "Unknown";
            }
        }
        *output = {header->groups, (flags & dm::trackPlayEnabled) != 0, (flags & dm::trackClockTime) != 0,
            object.c_str(), channels.c_str(), location.c_str(), timeFormat.c_str(), issue.c_str()};
    });
}

bool prototype_param_track_group(ProducerPrototype* state, uint64_t id, uint64_t track, uint32_t group) {
    return perform(state, [&](auto& app) {
        if (group < 1 || group > 32) throw std::runtime_error("Choose a Track Group from 1 to 32");
        const auto doc = documentFor(app, id);
        (void)paramTrack(doc->segment(), track);
        doc->apply("Track Groups", [&](auto& root) { dm::setTrackGroups(root, track, uint32_t{1} << (group - 1)); });
    });
}

bool prototype_param_targets(ProducerPrototype* state, uint64_t id, PrototypeParamDestination* output,
                             size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A parameter target count is required");
        const auto doc = documentFor(app, id);
        const auto& segment = doc->root();
        const auto* path = dm::enabledEmbeddedAudioPath(segment);
        std::vector<PrototypeParamDestination> rows;
        app.paramTargetNames.clear();
        const auto append = [&](PrototypeParamDestination row, std::string name) {
            rows.push_back(row);
            app.paramTargetNames.push_back(std::move(name));
        };
        for (const auto stage : {dm::paramSegmentTool, dm::paramAudioPathTool}) {
            const auto* owner = stage == dm::paramSegmentTool ? &segment : path;
            const auto* graph = owner ? dm::embeddedToolGraph(*owner) : nullptr;
            if (!graph) continue;
            const auto tools = dm::inspectToolGraph(*graph);
            for (size_t index = 0; index < tools.size(); ++index) {
                const auto& tool = tools[index];
                const bool velocity = tool.classId == dm::velocityToolClass;
                const auto channel = tool.channels.size() == 1 ? tool.channels.front() : dm::paramAllChannels;
                const auto title = tool.name.empty() ? (velocity ? "Velocity Tool" : "Unregistered Tool") : tool.name;
                append({stage, channel, 0, static_cast<uint32_t>(index), 0,
                    static_cast<uint8_t>(velocity && tool.enabled ? 1 : 3), nullptr}, title + (velocity ? " / Gain" : ""));
            }
        }
        append({dm::paramAudioPathTool, 0, 0, 0, 0, 0, nullptr}, "New Velocity Tool / Gain");
        if (path) {
            const auto view = dm::inspectAudioPath(*path);
            const auto unavailable = [&](const dm::AudioPathEffect& effect, uint32_t channel, uint32_t buffer) {
                if (effect.classId == dm::audioSendClass || effect.classId == dm::fileOutputClass) return;
                const auto waves = effect.classId == dm::wavesReverbClass;
                const auto title = effect.name.empty() ? (waves ? "Waves Reverb" : "Unregistered DMO") : effect.name;
                append({dm::paramBufferDmo, channel, buffer, 0, 0, 3, nullptr}, title + (waves ? " / InGain" : ""));
            };
            std::vector<bool> routed(view.buffers.size());
            for (const auto& port : view.ports) for (const auto& route : port.routes)
                for (size_t buffer = 0; buffer < route.buffers.size(); ++buffer) {
                    const auto resolved = route.buffers[buffer];
                    const auto& effects = view.buffers.at(resolved).effects;
                    routed[resolved] = true;
                    uint32_t echoIndex = 0;
                    for (const auto& effect : effects) {
                        if (effect.classId == dm::echoEffectClass) {
                            const auto title = effect.name.empty() ? "Echo" : effect.name;
                            append({dm::paramBufferDmo, route.base, static_cast<uint32_t>(buffer), echoIndex, 0, 2, nullptr}, title + " / WetDryMix");
                            append({dm::paramBufferDmo, route.base, static_cast<uint32_t>(buffer), echoIndex++, 1, 2, nullptr}, title + " / Feedback");
                        } else unavailable(effect, route.base, static_cast<uint32_t>(buffer));
                    }
                }
            for (size_t index = 0; index < view.buffers.size(); ++index)
                if (!routed[index]) for (const auto& effect : view.buffers[index].effects)
                    unavailable(effect, dm::paramAllChannels, static_cast<uint32_t>(index));
        }
        if (const auto* performancePath = activeAudioPath(app)) {
            if (const auto target = dm::standardWavesReverbTarget(dm::inspectAudioPath(*performancePath))) {
                append({target->stage, target->channel, target->buffer, target->index, 0, 4, nullptr},
                    "WavesReverb / InGain");
            }
        }
        *count = rows.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The parameter target list changed");
        for (size_t index = 0; index < rows.size(); ++index) {
            output[index] = rows[index];
            output[index].name = app.paramTargetNames[index].c_str();
        }
    });
}

bool prototype_param_add(ProducerPrototype* state, uint64_t id, uint64_t track, PrototypeParamDestination target) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        (void)paramTrack(doc->segment(), track);
        doc->apply("Add Parameter", [&](auto& root) {
            if (target.kind == 0) dm::addVelocityTarget(root, track, target.channel);
            else if (target.kind == 1) dm::addVelocityParameter(root, track, target.stage, target.index, target.channel);
            else if (target.kind == 2) {
                dm::ParamTarget echo;
                echo.stage = dm::paramBufferDmo;
                echo.objectClass = dm::echoEffectClass;
                echo.channel = target.channel;
                echo.buffer = target.buffer;
                echo.index = target.index;
                dm::addEchoParameter(root, track, echo, target.parameter);
            } else if (target.kind == 4 && target.parameter == 0) {
                dm::ParamTarget waves;
                waves.stage = target.stage;
                waves.objectClass = dm::wavesReverbClass;
                waves.channel = target.channel;
                waves.buffer = target.buffer;
                waves.index = target.index;
                dm::addPerformanceWavesInGain(root, track, waves, activeAudioPath(app));
            } else throw std::runtime_error("The selected parameter cannot be automated");
        });
    });
}

bool prototype_param_delete_lane(ProducerPrototype* state, uint64_t id, PrototypeParamAddress address) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Delete Parameter(s)", [&](auto& root) {
            dm::deleteParamLane(root, paramAddress(address));
        });
    });
}

bool prototype_param_default_curve(ProducerPrototype* state, uint64_t id, uint64_t track,
                                   int64_t tick, PrototypeParamCurve* output) {
    return perform(state, [&](auto& app) {
        const auto& view = documentFor(app, id)->segment();
        if (!output || view.length <= 0) throw std::runtime_error("Choose a position inside the Segment");
        (void)paramTrack(view, track);
        const auto start = std::clamp<int64_t>(tick, 0, view.length - 1);
        const auto end = std::min(view.length, start + dm::trackMeter(view, track).beatLength(start));
        *output = {UINT64_MAX, start, end, 1, 1, static_cast<uint32_t>(music::ParameterShape::linear), 0};
    });
}

bool prototype_param_curves(ProducerPrototype* state, uint64_t id, PrototypeParamAddress address,
                            PrototypeParamCurve* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A parameter curve count is required");
        const auto& track = paramTrack(documentFor(app, id)->segment(), address.track);
        const auto& curves = track.objects.at(address.object).parameters.at(address.parameter).curves;
        *count = curves.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The curve list changed");
        for (size_t index = 0; index < curves.size(); ++index) {
            const auto& curve = curves[index];
            output[index] = {index, curve.start, curve.end, curve.from, curve.to, static_cast<uint32_t>(curve.shape), curve.flags};
        }
    });
}

bool prototype_param_set_curve(ProducerPrototype* state, uint64_t id, PrototypeParamAddress address, PrototypeParamCurve value) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply(value.index == UINT64_MAX ? "Draw Parameter Curve" : "Edit Parameter Curve",
            [&](auto& root) { dm::setParamCurve(root, paramAddress(address), optionalIndex(value.index), paramCurve(value)); });
    });
}

bool prototype_param_delete_curve(ProducerPrototype* state, uint64_t id, PrototypeParamAddress address, uint64_t index) {
    return perform(state, [&](auto& app) {
        documentFor(app, id)->apply("Delete Parameter Curve",
            [&](auto& root) { dm::deleteParamCurve(root, paramAddress(address), index); });
    });
}

PrototypeParamMove prototype_preview_echo_move(PrototypeParamCurve* curves, size_t count, PrototypeParamMove move) {
    if (!curves || !count) return {};
    try {
        const auto entries = std::span(curves, count);
        std::vector<music::ParameterCurve> originals;
        originals.reserve(count);
        std::ranges::transform(entries, std::back_inserter(originals), paramCurve);
        const auto bounded = dm::clampEchoParamMove(originals, {move.ticks, move.value});
        for (size_t i = 0; i < count; ++i) {
            const auto shifted = dm::shiftedParamCurve(originals[i], bounded);
            auto& out = curves[i];
            out.start = shifted.start;
            out.end = shifted.end;
            out.from = shifted.from;
            out.to = shifted.to;
        }
        return {bounded.ticks, bounded.value};
    } catch (const std::exception&) {
        return {};
    }
}

bool prototype_move_echo_curves(ProducerPrototype* state, uint64_t id, PrototypeParamAddress address,
                                const size_t* indices, size_t count, PrototypeParamMove move, bool copy) {
    return perform(state, [&](auto& app) {
        if (!indices || !count) throw std::runtime_error("Select at least one Echo curve");
        const auto* label = copy ? "Duplicate Parameter Curves" :
            count == 1 ? "Move Parameter Curve" : "Move Parameter Curves";
        documentFor(app, id)->apply(label, [&](auto& root) {
            dm::moveEchoParamCurves(root, paramAddress(address), {move.ticks, move.value},
                std::span(indices, count), copy);
        });
    });
}

bool prototype_edit_echo_group(ProducerPrototype* state, uint64_t id, PrototypeParamAddress address,
                               const size_t* indices, size_t count, uint8_t operation) {
    return perform(state, [&](auto& app) {
        if (!indices || count < 2) throw std::runtime_error("Select two or more Echo curves");
        if (operation > 2) throw std::runtime_error("Unknown Echo curve operation");
        const auto selected = std::span(indices, count);
        const auto lane = paramAddress(address);
        const auto* label = operation == 0 ? "Flip Parameter Curves Vertically" : "Start From Current";
        documentFor(app, id)->apply(label, [&](auto& root) {
            if (operation == 0) dm::flipEchoParamCurvesVertically(root, lane, selected);
            else dm::setEchoParamStartFromCurrent(root, lane, selected, operation == 2);
        });
    });
}

double prototype_param_value(PrototypeParamCurve value, double fraction) {
    return music::parameterValue(paramCurve(value), fraction);
}

namespace {
void scriptMessage(ProducerPrototype& app, std::string text, bool error = false,
                   music::Tick time = 0, uint64_t frame = 0) {
    if (app.scriptMessages.size() >= 512) app.scriptMessages.pop_front();
    app.scriptMessages.push_back({app.nextScriptMessage++, time, frame, std::move(text), error});
}

bool scriptInstanceActive(engine::AudioPlayer& audio, const ProducerPrototype::ScriptInstance& instance) {
    if (instance.slot != SIZE_MAX) {
        const auto status = audio.secondaryStatus(instance.slot);
        return status.launch.token == instance.token && (status.active || status.launch.phase == engine::LaunchPhase::waiting);
    }
    const auto launch = audio.transitionStatus();
    return launch.token == instance.token && (launch.phase == engine::LaunchPhase::waiting
        || launch.phase == engine::LaunchPhase::bridge || (launch.phase == engine::LaunchPhase::started && audio.playing()));
}

bool scriptIsPlaying(ProducerPrototype& app, uint64_t context, project::PlayingSegment requested) {
    return app.audio && std::ranges::any_of(app.scriptInstances, [&](const auto& instance) {
        return instance.context == context && instance.value == requested && scriptInstanceActive(*app.audio, instance);
    });
}

std::vector<std::string> performScript(ProducerPrototype& app, const project::DocumentSnapshot& source,
    desktop::PlaybackCatalog sources, uint64_t context, const std::vector<project::ScriptAction>& actions,
    std::optional<engine::ScriptLaunchPosition> position = {}) {
    auto& audio = audioPlayer(app);
    project::ContainerResolver resolver(sources);
    std::erase_if(app.scriptInstances, [&](const auto& instance) { return !scriptInstanceActive(audio, instance); });
    std::array<bool, engine::secondarySlotCapacity> occupied{};
    for (size_t index = 0; index < occupied.size(); ++index) {
        const auto status = audio.secondaryStatus(index);
        occupied[index] = status.active || status.launch.phase == engine::LaunchPhase::waiting;
    }
    struct Dispatch {
        size_t line;
        ProducerPrototype::ScriptInstance instance;
        engine::LaunchBoundary boundary;
        std::optional<desktop::PreparedScriptSegment> prepared;
        std::optional<engine::ScriptLaunchPosition> position;
    };
    auto remainingInstances = app.scriptInstances;
    std::vector<Dispatch> commands;
    std::vector<std::string> messages;
    bool primaryPlanned = false;
    for (auto remaining = std::span(actions); !remaining.empty(); remaining = remaining.subspan(1)) {
        const auto& action = remaining.front();
        try {
            if (action.kind == project::ScriptActionKind::trace) {
                messages.push_back(action.text);
            } else if (action.kind == project::ScriptActionKind::load) {
                (void)resolver.alias(source, action.text);
                messages.push_back("Loaded " + action.text);
            } else if (action.kind == project::ScriptActionKind::stop) {
                if (!action.instance.id && resolver.alias(source, action.text).kind() != dm::Kind::segment)
                    throw std::runtime_error("Stop requires a Segment alias");
                std::erase_if(remainingInstances, [&](const auto& instance) {
                    if (instance.context != context) return false;
                    const auto match = action.instance.id ? action.instance == instance.value
                        : dm::sameContainerAlias(action.text, instance.alias);
                    if (match) commands.push_back({action.line, instance, engine::LaunchBoundary::immediate, {}, {}});
                    return match;
                });
                messages.push_back("Stop " + (action.instance.id ? project::scriptValueText(action.instance) : action.text));
            } else if (action.kind == project::ScriptActionKind::play) {
                const auto stats = audio.stats();
                if (!outputReady(app, stats)) throw std::runtime_error("Audio output is unavailable");
                auto slot = SIZE_MAX;
                if (action.secondary) {
                    const auto free = std::ranges::find(occupied, false);
                    if (free == occupied.end()) throw std::runtime_error("No free Secondary slot for Script playback");
                    *free = true;
                    slot = static_cast<size_t>(free - occupied.begin());
                } else if (primaryPlanned || audio.transitionStatus().phase == engine::LaunchPhase::waiting) {
                    throw std::runtime_error("A pending Primary launch must finish before another Script Primary starts");
                }
                const auto playing = action.ending ? audio.activePrimaryMaterial() : std::nullopt;
                const auto reference = playing ? audio.referencedPrimary() : std::nullopt;
                const auto location = audio.transportPosition();
                const auto prior = playing ? std::optional(desktop::ScriptTransitionSource{*playing, location.tick,
                    location.loops, reference ? std::string_view(reference->key) : std::string_view{}}) : std::nullopt;
                auto prepared = desktop::prepareScriptSegment(source, action, sources, app.performance, activeAudioPath(app), {}, stats.sampleRate,
                    prior, remaining.subspan(1));
                if (prepared.content == desktop::ScriptLaunchContent::cancelled) continue;
                uint64_t target = 0;
                for (const auto& entry : projectSession(app).entries()) {
                    if (entry.document && entry.document->kind() == dm::Kind::segment &&
                        desktop::playbackDocumentKey(entry.document->root(), entry.document->path()) == prepared.target.playback.sourceKey) {
                        target = documentId(app, entry.document);
                        break;
                    }
                }
                auto boundary = desktop::scriptLaunchBoundary(action.boundary);
                if (!audio.primaryClockRunning() && !primaryPlanned) boundary = engine::LaunchBoundary::immediate;
                if (!action.secondary) primaryPlanned = true;
                const auto token = action.secondary ? app.nextSecondaryToken++ : app.nextTransitionToken++;
                ProducerPrototype::ScriptInstance instance{context, token, action.instance, action.text, slot, target};
                if (prepared.content == desktop::ScriptLaunchContent::endingOnly) { instance.value = {}; instance.alias.clear(); }
                remainingInstances.push_back(instance);
                const auto at = action.secondary && action.boundary == project::ScriptBoundary::immediate ? position : std::nullopt;
                commands.push_back({action.line, std::move(instance), boundary, std::move(prepared), at});
                messages.push_back("Play " + action.text + (action.secondary ? " (Secondary)" : " (Primary)"));
            }
        } catch (const std::exception& error) { throw project::ScriptError(action.line, error.what()); }
    }
    for (auto& command : commands) {
        try {
            const auto& instance = command.instance;
            if (!command.prepared) {
                if (instance.slot == SIZE_MAX) audio.stopPrimaryLaunch(instance.token);
                else audio.stopSecondary(instance.slot);
            } else if (instance.slot == SIZE_MAX) {
                auto& prepared = *command.prepared;
                const auto retainMarker = command.boundary == engine::LaunchBoundary::playMarker
                    && prepared.content == desktop::ScriptLaunchContent::endingOnly;
                if (!audio.primaryClockRunning()) {
                    const auto* path = defaultAudioPath(app);
                    app.playingAudioPath = path ? std::optional(*path) : std::nullopt;
                }
                audio.queueTransition(std::move(prepared.target.playback), std::nullopt, command.boundary,
                    instance.token, std::move(prepared.transition), {}, prepared.invalidation, false, false, retainMarker);
            } else {
                audio.launchSecondary(instance.slot, std::move(command.prepared->target.playback), std::nullopt,
                    command.boundary, instance.token, {}, false, {}, command.position);
                app.secondaryStopModes[instance.slot] = engine::StopMode::immediate;
                app.secondaryStopping[instance.slot] = false;
            }
        } catch (const std::exception& error) { throw project::ScriptError(command.line, error.what()); }
    }
    app.scriptInstances = std::move(remainingInstances);
    return messages;
}

void dispatchScripts(ProducerPrototype& app) {
    if (!app.audio) return;
    const auto pending = app.audio->takeScriptCalls();
    const auto reports = app.scriptPlayback.dispatch(pending,
        [&](const auto& target, auto context, const auto& actions, auto position) {
            auto messages = performScript(app, target.source, *target.catalog, context, actions, position);
            std::vector<std::string> traces;
            for (const auto& action : actions)
                if (action.kind == project::ScriptActionKind::trace) traces.push_back(action.text);
            return traces.empty() ? std::move(messages) : std::move(traces);
        }, [&](auto context, auto instance) { return scriptIsPlaying(app, context, instance); });
    for (const auto& report : reports) {
        const auto prefix = "Script Track / " + report.sourceName + " / " + report.routine + " — ";
        if (!report.error.empty()) scriptMessage(app, prefix + report.error, true, report.time, report.outputFrame);
        else if (report.messages.empty()) scriptMessage(app, prefix + "Called", false, report.time, report.outputFrame);
        else for (const auto& message : report.messages) scriptMessage(app, prefix + message, false, report.time, report.outputFrame);
    }
}
}

bool prototype_script_create(ProducerPrototype* state, const char* name, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !output) throw std::runtime_error("Enter a Script name");
        auto doc = std::make_shared<project::Document>(dm::newScript(name), true);
        projectSession(app).add(doc);
        *output = documentId(app, doc);
    });
}

bool prototype_script_source(ProducerPrototype* state, uint64_t id, const char** output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Script source output is required");
        const auto view = dm::inspectScript(documentFor(app, id)->root());
        app.infoName = view.source.value_or(std::string{});
        *output = app.infoName.c_str();
    });
}

bool prototype_script_set_source(ProducerPrototype* state, uint64_t id, const char* source) {
    return perform(state, [&](auto& app) {
        if (!source) throw std::runtime_error("Script source is required");
        documentFor(app, id)->apply("Script Source", [&](auto& root) { dm::setScriptSource(root, source); });
    });
}

bool prototype_script_routines(ProducerPrototype* state, uint64_t id, PrototypeScriptRoutine* output,
                                size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Script routine count is required");
        const auto view = dm::inspectScript(documentFor(app, id)->root());
        app.scriptRoutines = project::ScriptSession(view.language, view.source.value_or(std::string{})).routines();
        *count = app.scriptRoutines.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The routine list changed");
        for (const auto& routine : app.scriptRoutines)
            *output++ = {routine.name.c_str(), routine.issue.c_str(), routine.line};
    });
}

bool prototype_script_call(ProducerPrototype* state, uint64_t id, const char* routine) {
    return prototype_script_call_with_transport(state, id, routine, nullptr);
}

bool prototype_script_call_with_transport(ProducerPrototype* state, uint64_t id, const char* routine, bool* queuedPrimary) {
    return perform(state, [&](auto& app) {
        if (queuedPrimary) *queuedPrimary = false;
        if (!routine || !*routine) throw std::runtime_error("Choose a Script routine");
        const auto doc = documentFor(app, id);
        const auto source = doc->snapshot();
        const auto sources = catalog(projectSession(app));
        const auto prefix = "Script Designer / " + doc->name() + " / " + routine + " — ";
        try {
            const auto nextToken = app.nextTransitionToken;
            const auto messages = app.scriptPlayback.callManually(source, routine, [&](auto context, const auto& actions) {
                return performScript(app, source, sources, context, actions);
            }, [&](auto context, auto instance) { return scriptIsPlaying(app, context, instance); });
            if (queuedPrimary) {
                *queuedPrimary = std::ranges::any_of(app.scriptInstances, [&](const auto& instance) {
                    return instance.slot == SIZE_MAX && instance.token >= nextToken;
                });
            }
            if (messages.empty()) scriptMessage(app, prefix + "Called");
            else for (const auto& message : messages) scriptMessage(app, prefix + message);
        } catch (const std::exception& error) { scriptMessage(app, prefix + error.what(), true); }
    });
}

bool prototype_script_messages(ProducerPrototype* state, PrototypeScriptMessage* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Script message count is required");
        *count = app.scriptMessages.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The message list changed");
        for (const auto& message : app.scriptMessages)
            *output++ = {message.sequence, message.time, message.frame, message.text.c_str(), message.error};
    });
}

void prototype_clear_script_messages(ProducerPrototype* state) {
    if (state) state->scriptMessages.clear();
}

bool prototype_script_primary(ProducerPrototype* state, uint64_t* token, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!token || !output) throw std::runtime_error("A Script transport output is required");
        *token = *output = 0;
        if (!app.audio) return;
        const auto launch = app.audio->transitionStatus();
        if (launch.phase != engine::LaunchPhase::started || !app.audio->playing()) return;
        const auto instance = std::ranges::find_if(app.scriptInstances, [&](const auto& entry) {
            return entry.slot == SIZE_MAX && entry.token == launch.token;
        });
        if (instance != app.scriptInstances.end()) { *token = launch.token; *output = instance->document; }
    });
}

namespace {
const producer::formats::Chunk* extensionRoot(const producer::formats::Chunk& root, uint8_t scope, dm::Kind kind) {
    if (scope == 0) return dm::kind(root) == kind ? &root : nullptr;
    if (scope == 2 && kind == dm::Kind::toolGraph) {
        const auto* path = dm::embeddedAudioPath(root);
        return path ? dm::embeddedToolGraph(*path) : nullptr;
    }
    if (scope != 1) return nullptr;
    if (kind == dm::Kind::container) return dm::embeddedContainer(root);
    if (kind == dm::Kind::toolGraph) return dm::embeddedToolGraph(root);
    if (kind == dm::Kind::audioPath) return dm::embeddedAudioPath(root);
    return nullptr;
}

const auto& requireExtension(const producer::formats::Chunk& root, uint8_t scope, dm::Kind kind) {
    const auto* extension = extensionRoot(root, scope, kind);
    if (!extension) throw std::runtime_error("The selected document no longer contains this editor's object");
    return *extension;
}

producer::formats::Chunk& editExtension(producer::formats::Chunk& root, uint8_t scope, dm::Kind kind) {
    return const_cast<producer::formats::Chunk&>(requireExtension(root, scope, kind));
}

producer::formats::Chunk newExtension(dm::Kind kind, const std::string& name) {
    switch (kind) {
        case dm::Kind::container: return dm::newContainer(name);
        case dm::Kind::toolGraph: return dm::newToolGraph(name);
        case dm::Kind::audioPath: return dm::newAudioPath(name);
        default: throw std::runtime_error("Choose Container, ToolGraph, or AudioPath");
    }
}
}

bool prototype_extension_create(ProducerPrototype* state, uint8_t type, const char* name, uint64_t* output) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !output) throw std::runtime_error("Enter a document name");
        auto doc = std::make_shared<project::Document>(newExtension(static_cast<dm::Kind>(type), name), true);
        projectSession(app).add(doc);
        *output = documentId(app, doc);
    });
}

bool prototype_extension_embed(ProducerPrototype* state, PrototypeExtensionAddress dest, uint8_t type, uint64_t source) {
    return perform(state, [&](auto& app) {
        const auto kind = static_cast<dm::Kind>(type);
        const auto owner = documentFor(app, dest.document);
        auto input = source ? documentFor(app, source) : std::shared_ptr<project::Document>{};
        if (input && input->kind() != kind) throw std::runtime_error("Choose a matching Project document");
        auto copy = input ? input->root() : newExtension(kind, kind == dm::Kind::container ? "Container"
            : kind == dm::Kind::toolGraph ? "ToolGraph" : "AudioPath");
        if (input && !input->path().empty()) project::Document::rewriteReferenceFiles(copy, [&](const auto&, const auto& stored) {
            if (!owner->path().empty()) return project::rebaseRelativeReference(input->path().parent_path(), owner->path().parent_path(), stored);
            const auto resolved = project::resolveReference(input->path(), stored);
            return resolved.path ? resolved.path->generic_string() : stored;
        });
        owner->apply("Assign Embedded Object", [&](auto& root) {
            if (dest.scope == 2 && kind == dm::Kind::toolGraph) {
                dm::setEmbeddedToolGraph(editExtension(root, 1, dm::Kind::audioPath), copy);
            } else if (dest.scope == 1 && kind == dm::Kind::toolGraph
                       && (owner->kind() == dm::Kind::segment || owner->kind() == dm::Kind::audioPath)) {
                dm::setEmbeddedToolGraph(root, copy);
            } else if (dest.scope == 1 && kind == dm::Kind::container
                       && (owner->kind() == dm::Kind::segment || owner->kind() == dm::Kind::script)) {
                dm::setEmbeddedContainer(root, copy);
            } else if (dest.scope == 1 && kind == dm::Kind::audioPath && owner->kind() == dm::Kind::segment) {
                dm::setEmbeddedAudioPath(root, &copy);
            } else throw std::runtime_error("This document cannot own the selected object");
        });
    });
}

bool prototype_extension_exists(ProducerPrototype* state, PrototypeExtensionAddress address, uint8_t kind) {
    bool result = false;
    perform(state, [&](auto& app) {
        result = extensionRoot(documentFor(app, address.document)->root(), address.scope, static_cast<dm::Kind>(kind)) != nullptr;
    });
    return result;
}

bool prototype_export_runtime(ProducerPrototype* state, uint64_t id, const char* path) {
    return perform(state, [&](auto& app) {
        const auto output = requiredPath(path);
        validateOutputPath(app, output);
        const auto doc = documentFor(app, id)->snapshot();
        const auto sources = catalog(projectSession(app));
        const auto content = [&]() {
            switch (doc.kind()) {
                case dm::Kind::container: return project::runtimeContainer(doc, sources, output);
                case dm::Kind::script: return project::runtimeScript(doc, sources, output);
                case dm::Kind::segment: return project::runtimeSegment(doc, sources, output);
                case dm::Kind::toolGraph: return dm::runtimeToolGraph(doc.root());
                default: throw std::runtime_error("This document cannot be exported in a runtime format");
            }
        }();
        producer::formats::writeFileAtomic(output, content.encode());
    });
}

bool prototype_container_entries(ProducerPrototype* state, PrototypeExtensionAddress address,
                                  PrototypeContainerEntry* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Container entry count is required");
        const auto doc = documentFor(app, address.document);
        const auto view = dm::inspectContainer(requireExtension(doc->root(), address.scope, dm::Kind::container));
        *count = view.objects.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Container list changed");
        app.extensionLabels.clear();
        app.extensionLabels.reserve(*count);
        const auto& entries = projectSession(app).entries();
        for (size_t index = 0; index < *count; ++index) {
            const auto& object = view.objects[index];
            const auto source = std::ranges::find_if(entries, [&](const auto& row) {
                return row.document && project::containerObjectMatchesDocument(object, *row.document);
            });
            std::string name = object.reference ? object.reference->name : source != entries.end() ? source->document->name() : "";
            if (name.empty()) name = object.alias;
            const auto& label = app.extensionLabels.emplace_back(std::array{
                name, object.alias, object.reference ? object.reference->filename : std::string{}});
            output[index] = {index, source == entries.end() ? 0 : documentId(app, source->document),
                label[0].c_str(), label[1].c_str(), label[2].c_str(), static_cast<uint8_t>(object.type),
                object.referenceAtRuntime, object.payload != nullptr, (object.flags & dm::containedKeep) != 0};
        }
    });
}

bool prototype_container_edit(ProducerPrototype* state, PrototypeExtensionAddress address,
                               const PrototypeContainerChange* changes, size_t count) {
    return perform(state, [&](auto& app) {
        if (!changes && count) throw std::runtime_error("Container edits are required");
        const auto doc = documentFor(app, address.document);
        doc->apply("Edit Container Membership", [&](auto& root) {
            auto& target = editExtension(root, address.scope, dm::Kind::container);
            for (const auto& change : std::span(changes, count)) {
                if (change.operation == 0 || change.operation == 3) {
                    const auto source = documentFor(app, change.source);
                    if (source == doc) throw std::runtime_error("A Container cannot contain its own document");
                    if (change.operation == 3) {
                        dm::embedContainedCopy(target, change.index, source->root());
                    } else {
                        const auto scriptContent = doc->kind() == dm::Kind::script;
                        if (project::containsContainerDocument(target, *source, change.reference, scriptContent))
                            throw std::runtime_error("This file already belongs to that Container folder");
                        const auto index = project::addContainerDesignLink(target, *doc, *source, change.reference);
                        if ((change.alias && *change.alias) || change.keep) {
                            const auto object = dm::inspectContainer(target).objects.at(index);
                            dm::setContainedProperties(target, index, change.alias && *change.alias ? change.alias : object.alias,
                                change.keep, change.reference);
                        }
                    }
                } else if (change.operation == 1 && change.alias) {
                    dm::setContainedProperties(target, change.index, change.alias, change.keep, change.reference);
                } else if (change.operation == 2) {
                    dm::removeContainedObject(target, change.index);
                } else throw std::runtime_error("Unknown Container edit");
            }
        });
    });
}

bool prototype_container_resolve(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t index) {
    return perform(state, [&](auto& app) {
        const auto owner = documentFor(app, address.document)->snapshot();
        (void)requireExtension(owner.root(), address.scope, dm::Kind::container);
        const auto sources = catalog(projectSession(app));
        project::ContainerResolver resolver(sources);
        const auto& found = resolver.entry(owner, index);
        app.infoName = found.path().filename().generic_string();
    });
}

bool prototype_container_play(ProducerPrototype* state, PrototypeExtensionAddress address, const char* alias) {
    return perform(state, [&](auto& app) {
        if (!alias || !*alias) throw std::runtime_error("Choose a Segment alias");
        auto& audio = audioPlayer(app);
        const auto status = audio.stats();
        if (!outputReady(app, status)) throw std::runtime_error("Audio output is unavailable");
        const auto owner = documentFor(app, address.document)->snapshot();
        (void)requireExtension(owner.root(), address.scope, dm::Kind::container);
        auto prepared = desktop::prepareContainerAlias(owner, alias, catalog(projectSession(app)), {}, nullptr,
            {1, static_cast<uint32_t>(app.nextSecondaryToken)}, status.sampleRate, true);
        for (size_t slot = 0; slot < engine::secondarySlotCapacity; ++slot) {
            const auto occupied = audio.secondaryStatus(slot);
            if (occupied.active || occupied.launch.phase == engine::LaunchPhase::waiting) continue;
            audio.launchSecondary(slot, std::move(prepared.playback), std::nullopt, engine::LaunchBoundary::immediate, app.nextSecondaryToken++);
            app.secondaryStopModes[slot] = engine::StopMode::immediate;
            app.secondaryStopping[slot] = false;
            return;
        }
        throw std::runtime_error("Stop a Secondary before starting an audition");
    });
}

namespace {
dm::ToolPChannelGroups displayedToolGroups(const producer::formats::Chunk& graph, std::span<const dm::ToolInstance> tools) {
    auto groups = dm::toolPChannelGroups(graph, tools);
    if (!groups.empty()) return groups;
    std::set<uint32_t> channels;
    for (const auto& tool : tools) channels.insert(tool.channels.begin(), tool.channels.end());
    for (const auto channel : channels) groups.push_back({channel});
    return groups;
}

template <class Edit>
void editTools(ProducerPrototype& app, PrototypeExtensionAddress address, const char* label, Edit mutation) {
    const auto doc = documentFor(app, address.document);
    doc->apply(label, [&](auto& root) {
        auto& graph = editExtension(root, address.scope, dm::Kind::toolGraph);
        const auto previous = dm::inspectToolGraph(graph);
        std::vector<size_t> remap(previous.size());
        std::iota(remap.begin(), remap.end(), 0);
        mutation(graph, previous, remap);
        if (doc->kind() == dm::Kind::segment && address.scope) {
            const auto current = dm::inspectToolGraph(graph);
            dm::remapToolTargets(root, address.scope == 2 ? dm::paramAudioPathTool : dm::paramSegmentTool,
                previous, current, remap);
        }
    });
}

std::vector<uint32_t> channelList(const uint32_t* input, size_t count) {
    if (!input && count) throw std::runtime_error("A PChannel list is required");
    if (!count) return {};
    return {input, input + count};
}
}

bool prototype_tool_graph(ProducerPrototype* state, PrototypeExtensionAddress address, PrototypeTool* output,
                           size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Tool count is required");
        const auto tools = dm::inspectToolGraph(requireExtension(documentFor(app, address.document)->root(), address.scope, dm::Kind::toolGraph));
        *count = tools.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The ToolGraph changed");
        app.extensionLabels.clear();
        app.extensionLabels.reserve(*count);
        for (size_t index = 0; index < *count; ++index) {
            const auto& tool = tools[index];
            const auto velocity = tool.classId == dm::velocityToolClass;
            auto gain = 1.0f;
            if (velocity) {
                try { gain = dm::velocityToolGain(tool); }
                catch (const std::exception&) { gain = std::numeric_limits<float>::quiet_NaN(); }
            }
            const auto title = tool.name.empty() ? (velocity ? "Velocity Tool" : "Unregistered Tool") : tool.name;
            const auto& row = app.extensionLabels.emplace_back(std::array{title, std::string{}, std::string{}});
            output[index] = {index, row[0].c_str(), gain, velocity && std::isfinite(gain), tool.enabled};
        }
    });
}

bool prototype_tool_channels(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t index, uint64_t group,
                              uint32_t* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A PChannel count is required");
        const auto& graph = requireExtension(documentFor(app, address.document)->root(), address.scope, dm::Kind::toolGraph);
        const auto tools = dm::inspectToolGraph(graph);
        const auto groups = group == UINT64_MAX ? dm::ToolPChannelGroups{} : displayedToolGroups(graph, tools);
        if (group == UINT64_MAX - 1) { *count = groups.size(); return; }
        const auto& rows = group == UINT64_MAX ? tools.at(index).channels : groups.at(group);
        *count = rows.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The PChannel list changed");
        std::ranges::copy(rows, output);
    });
}

bool prototype_tool_groups(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t group,
                            const uint32_t* input, size_t count) {
    return perform(state, [&](auto& app) {
        editTools(app, address, "Edit PChannel Groups", [&](auto& graph, const auto& tools, auto&) {
            auto groups = displayedToolGroups(graph, tools);
            auto channels = channelList(input, count);
            std::ranges::sort(channels);
            if (group == UINT64_MAX && !channels.empty()) {
                groups.push_back(std::move(channels));
                dm::setToolPChannelGroups(graph, groups);
                return;
            }
            if (group >= groups.size()) throw std::runtime_error("Choose a PChannel Group");
            const auto prior = groups[group];
            if (channels.empty()) groups.erase(groups.begin() + group);
            else groups[group] = channels;
            dm::setToolPChannelGroups(graph, groups);
            for (size_t index = 0; index < tools.size(); ++index) {
                const auto& tool = tools[index];
                if (!tool.enabled || tool.channels.empty()) continue;
                auto routes = tool.channels;
                const auto full = std::ranges::all_of(prior, [&](auto channel) {
                    return std::ranges::find(routes, channel) != routes.end();
                });
                std::erase_if(routes, [&](auto channel) {
                    return std::ranges::binary_search(prior, channel)
                        && (full || !std::ranges::binary_search(channels, channel));
                });
                if (full) for (const auto channel : channels)
                    if (std::ranges::find(routes, channel) == routes.end()) routes.push_back(channel);
                if (routes != tool.channels) dm::setToolChannels(graph, index, routes, !routes.empty());
            }
        });
    });
}

bool prototype_tool_assign(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t index,
                            const uint32_t* input, size_t count, bool enabled) {
    return perform(state, [&](auto& app) {
        editTools(app, address, "Tool PChannel Assignment", [&](auto& graph, const auto& tools, auto&) {
            dm::setToolPChannelGroups(graph, displayedToolGroups(graph, tools));
            dm::setToolChannels(graph, index, channelList(input, count), enabled);
        });
    });
}

bool prototype_tool_add(ProducerPrototype* state, PrototypeExtensionAddress address, const uint32_t* input, size_t count) {
    return perform(state, [&](auto& app) {
        editTools(app, address, "Insert Velocity Tool", [&](auto& graph, const auto&, auto& order) {
            dm::appendVelocityTool(graph, channelList(input, count));
            order.push_back(SIZE_MAX);
        });
    });
}

bool prototype_tool_edit(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t index, const char* name,
                          const float* gain) {
    return perform(state, [&](auto& app) {
        editTools(app, address, "Tool Properties", [&](auto& graph, const auto&, auto&) {
            if (name) dm::setToolName(graph, index, name);
            if (gain) dm::setVelocityToolGain(graph, index, *gain);
        });
    });
}

bool prototype_tool_move(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t from, uint64_t to) {
    return perform(state, [&](auto& app) {
        editTools(app, address, "Move Tool", [&](auto& graph, const auto&, auto& order) {
            dm::moveTool(graph, from, to);
            if (from == to) return;
            const auto previous = order.at(from);
            order.erase(order.begin() + from);
            order.insert(order.begin() + to, previous);
        });
    });
}

bool prototype_tool_remove(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t index) {
    return perform(state, [&](auto& app) {
        editTools(app, address, "Delete Tool", [&](auto& graph, const auto&, auto& order) {
            dm::removeTool(graph, index);
            order.erase(order.begin() + index);
        });
    });
}

namespace {
dm::AudioPathView pathView(ProducerPrototype& app, PrototypeExtensionAddress address) {
    return dm::inspectAudioPath(requireExtension(documentFor(app, address.document)->root(), address.scope, dm::Kind::audioPath));
}

uint8_t effectKind(const dm::AudioPathEffect& effect) {
    if (effect.classId == dm::wavesReverbClass) return 1;
    if (effect.classId == dm::echoEffectClass) return 2;
    if (effect.classId == dm::fileOutputClass) return 3;
    return effect.classId == dm::audioSendClass ? 4 : 0;
}

const char* effectName(uint8_t kind) {
    constexpr std::array names{"Saved Effect", "Waves Reverb", "Echo", "FileOutput", "Send"};
    return names.at(kind);
}
}

bool prototype_audio_path_buffers(ProducerPrototype* state, PrototypeExtensionAddress address, PrototypePathBuffer* output,
                                   size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Buffer count is required");
        const auto view = pathView(app, address);
        *count = view.buffers.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Buffer list changed");
        app.extensionLabels.clear();
        app.extensionLabels.reserve(*count);
        for (size_t i = 0; i < *count; ++i) {
            const auto& buffer = view.buffers[i];
            const auto name = buffer.name.empty() ? "Buffer " + std::to_string(i + 1) : buffer.name;
            const auto& label = app.extensionLabels.emplace_back(std::array{name, std::string{}, std::string{}});
            output[i] = {i, buffer.port.value_or(SIZE_MAX), label[0].c_str(),
                buffer.channels, buffer.flags, buffer.volume, buffer.pan};
        }
    });
}

bool prototype_audio_path_routes(ProducerPrototype* state, PrototypeExtensionAddress address, PrototypePathRoute* output,
                                  size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Route count is required");
        const auto view = pathView(app, address);
        std::vector<PrototypePathRoute> rows;
        for (size_t p = 0; p < view.ports.size(); ++p) {
            const auto& port = view.ports[p];
            rows.push_back({p, UINT64_MAX, port.base, port.count});
            for (size_t r = 0; r < port.routes.size(); ++r)
                rows.push_back({p, r, port.routes[r].base, port.routes[r].count});
        }
        *count = rows.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Route list changed");
        std::ranges::copy(rows, output);
    });
}

bool prototype_audio_path_effects(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t index,
                                   PrototypePathEffect* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("An Effect count is required");
        const auto view = pathView(app, address);
        const auto& effects = view.buffers.at(index).effects;
        *count = effects.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Effect list changed");
        app.extensionLabels.clear();
        app.extensionLabels.reserve(*count);
        for (size_t i = 0; i < *count; ++i) {
            const auto& effect = effects[i];
            const auto type = effectKind(effect);
            const auto target = type == 4 ? dm::audioPathDestination(view, index, effect.sendTo) : std::nullopt;
            const std::string title = effect.name.empty() ? effectName(type) : effect.name;
            const auto& label = app.extensionLabels.emplace_back(std::array{title, std::string{}, std::string{}});
            output[i] = {i, target.value_or(SIZE_MAX), label[0].c_str(), effect.attenuation.value_or(0), type};
        }
    });
}

bool prototype_audio_path_indices(ProducerPrototype* state, PrototypeExtensionAddress address, uint64_t buffer,
                                   uint64_t port, uint64_t route, uint32_t* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Bus or Buffer index count is required");
        const auto view = pathView(app, address);
        auto values = buffer == UINT64_MAX ? std::vector<uint32_t>{} : dm::audioPathInputBuses(view.buffers.at(buffer));
        if (buffer == UINT64_MAX) for (auto index : view.ports.at(port).routes.at(route).buffers)
            values.push_back(static_cast<uint32_t>(index));
        *count = values.size();
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The AudioPath layout changed");
        std::ranges::copy(values, output);
    });
}

bool prototype_audio_path_edit(ProducerPrototype* state, PrototypeExtensionAddress address, PrototypeAudioPathChange value) {
    return perform(state, [&](auto& app) {
        documentFor(app, address.document)->apply("Edit AudioPath", [&](auto& root) {
            auto& path = editExtension(root, address.scope, dm::Kind::audioPath);
            const auto name = value.name ? value.name : "";
            switch (value.operation) {
                case PROTOTYPE_PATH_ADD_BUFFER:
                    if (value.first == 0) dm::addEnvironmentalAudioBuffer(path);
                    else dm::addAudioPathBuffer(path, static_cast<unsigned>(value.first), value.second != 0);
                    break;
                case PROTOTYPE_PATH_DELETE_BUFFER: dm::deleteAudioPathBuffer(path, value.index); break;
                case PROTOTYPE_PATH_LEVELS: dm::setAudioPathBufferLevels(path, value.index, value.first, value.second); break;
                case PROTOTYPE_PATH_BUSES:
                    dm::setAudioPathBufferBuses(path, value.index, static_cast<unsigned>(value.first), channelList(value.indices, value.count));
                    break;
                case PROTOTYPE_PATH_ADD_PORT: dm::addAudioPathPort(path, value.first, value.second); break;
                case PROTOTYPE_PATH_PORT_RANGE: dm::setAudioPathPortRange(path, value.index, value.first, value.second); break;
                case PROTOTYPE_PATH_ROUTE: {
                    dm::AudioPathRoute route;
                    if (value.item != UINT64_MAX) route = dm::inspectAudioPath(path).ports.at(value.index).routes.at(value.item);
                    route.base = static_cast<uint32_t>(value.first);
                    route.count = static_cast<uint32_t>(value.second);
                    const auto buffers = channelList(value.indices, value.count);
                    route.buffers.assign(buffers.begin(), buffers.end());
                    dm::setAudioPathRoute(path, value.index, optionalIndex(value.item), route);
                    break;
                }
                case PROTOTYPE_PATH_DELETE_ROUTE: dm::deleteAudioPathRoute(path, value.index, value.item); break;
                case PROTOTYPE_PATH_INSERT_EFFECT: {
                    constexpr std::array types{dm::wavesReverbClass, dm::echoEffectClass, dm::fileOutputClass};
                    if (value.first < 1 || value.first > 3) throw std::runtime_error("Choose an Effect");
                    const auto end = dm::inspectAudioPath(path).buffers.at(value.index).effects.size();
                    dm::insertAudioPathEffect(path, value.index, value.item == UINT64_MAX ? end : value.item,
                        types.at(static_cast<size_t>(value.first - 1)), name);
                    break;
                }
                case PROTOTYPE_PATH_EFFECT_NAME: dm::setAudioPathEffectName(path, value.index, value.item, name); break;
                case PROTOTYPE_PATH_MOVE_EFFECT: dm::moveAudioPathEffect(path, value.index, value.item, value.target); break;
                case PROTOTYPE_PATH_DELETE_EFFECT: dm::deleteAudioPathEffect(path, value.index, value.item); break;
                case PROTOTYPE_PATH_NEW_SEND: dm::addAudioPathSend(path, value.index, value.target, value.first); break;
                case PROTOTYPE_PATH_SET_SEND: dm::setAudioPathSend(path, value.index, value.item, value.target, value.first); break;
                default: throw std::runtime_error("Unknown AudioPath edit");
            }
        });
    });
}

bool prototype_band_event(ProducerPrototype* state, uint64_t id, size_t offset, PrototypeBandEvent* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Band event output is required");
        const auto& event = documentFor(app, id)->segment().bands.at(offset);
        app.infoName = event.band.name;
        *output = {{event.address.track, event.address.event, static_cast<uint8_t>(event.address.scope)},
                   event.logical, event.physical, event.groups, app.infoName.c_str()};
    });
}

size_t prototype_band_instrument_count(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address) {
    size_t count = 0;
    perform(state, [&](auto& app) {
        count = dm::inspectBand(dm::bandAt(documentFor(app, id)->root(), bandAddress(address))).instruments.size();
    });
    return count;
}

bool prototype_band_instrument(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address,
                               size_t offset, PrototypeBandInstrument* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Band instrument output is required");
        const auto owner = documentFor(app, id);
        const auto band = dm::inspectBand(dm::bandAt(owner->root(), bandAddress(address)));
        const auto& instrument = band.instruments.at(offset);
        app.infoName = desktop::bandPatchName(instrument).toStdString();
        if (instrument.collection) {
            const auto reference = dm::bandCollection(*instrument.collection);
            const auto documents = catalog(projectSession(app));
            project::ContainerResolver resolver(documents);
            if (const auto* source = resolver.dependency(owner->snapshot(), dm::Kind::dls,
                    {reference.identity, reference.filename, {}}, owner->path())) {
                const auto info = dm::inspectDlsCatalog(source->root());
                const auto bank = (instrument.patch & 0x80000000u) | ((instrument.patch >> 8) & 0x7f7fu);
                const auto program = instrument.patch & 127u;
                const auto found = std::ranges::find_if(info.instruments, [&](const auto& row) {
                    return row.bank == bank && row.program == program;
                });
                if (found != info.instruments.end()) app.infoName = found->name;
            }
        }
        *output = {instrument.patch, instrument.pchannel, instrument.flags, instrument.priority.value_or(0),
                   {}, instrument.transpose.value_or(0), instrument.pan, instrument.volume, app.infoName.c_str()};
        std::ranges::copy(instrument.keys, output->keys);
    });
}

bool prototype_band_set_mix(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address,
                            uint32_t channel, uint8_t pan, uint8_t volume) {
    return perform(state, [&](auto& app) {
        if (pan > 127 || volume > 127) throw std::runtime_error("Pan and Volume must be in 0–127");
        updateBandInstrument(*documentFor(app, id), address, channel, "Band Pan / Volume", [&](auto& instrument) {
            instrument.pan = pan;
            instrument.volume = volume;
            instrument.flags |= 0x60u;
        });
    });
}

bool prototype_band_set_channels(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address,
                                 const uint32_t* channels, size_t count) {
    return perform(state, [&](auto& app) {
        if (!channels && count) throw std::runtime_error("A PChannel list is required");
        documentFor(app, id)->apply("Add/Remove Band PChannels", [&](auto& root) {
            dm::setBandPChannels(dm::bandAt(root, bandAddress(address)), {channels, count});
        });
    });
}

bool prototype_band_set_keys(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address,
                             uint32_t channel, const uint32_t keys[4]) {
    return perform(state, [&](auto& app) {
        if (!keys) throw std::runtime_error("A Band key mask is required");
        updateBandInstrument(*documentFor(app, id), address, channel, "Band Download Keys", [&](auto& instrument) {
            std::copy_n(keys, instrument.keys.size(), instrument.keys.begin());
            instrument.flags |= 0x10;
        });
    });
}

bool prototype_band_assign_dls(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address,
                               uint32_t channel, uint64_t collection, uint64_t instrument) {
    return perform(state, [&](auto& app) {
        const auto source = documentFor(app, collection);
        if (source->kind() != dm::Kind::dls) throw std::runtime_error("Choose a DLS Collection");
        documentFor(app, id)->apply("Assign DLS Instrument", [&](auto& root) {
            auto& band = dm::bandAt(root, bandAddress(address));
            const auto view = dm::inspectBand(band);
            const auto row = std::ranges::find(view.instruments, channel, &dm::BandInstrument::pchannel);
            if (row == view.instruments.end()) throw std::runtime_error("The PChannel was removed");
            dm::assignBandCollection(band, static_cast<std::size_t>(row - view.instruments.begin()), source->root(), instrument);
        });
    });
}

bool prototype_band_set_patch(ProducerPrototype* state, uint64_t id, PrototypeBandAddress address,
                              uint32_t channel, uint32_t patch) {
    return perform(state, [&](auto& app) {
        updateBandInstrument(*documentFor(app, id), address, channel, "Choose Band Instrument", [&](auto& instrument) {
            desktop::setStandardBandPatch(instrument, patch);
        });
    });
}

const char* prototype_band_patch_name(ProducerPrototype* state, uint32_t patch) {
    if (!state) return nullptr;
    dm::BandInstrument instrument;
    instrument.patch = patch;
    state->infoName = desktop::bandPatchName(instrument).toStdString();
    return state->infoName.c_str();
}

bool prototype_new_segment(ProducerPrototype* state, const char* name, uint64_t* id) {
    return perform(state, [&](auto& app) {
        if (!name || !*name || !id) throw std::runtime_error("A Segment name and output are required");
        auto& session = projectSession(app);
        auto doc = std::make_shared<project::Document>(dm::newBlankSegment(name), true);
        session.add(doc);
        *id = documentId(app, doc);
    });
}

bool prototype_save_project(ProducerPrototype* state, const char* path) {
    return perform(state, [&](auto& app) {
        auto destination = path ? requiredPath(path) : app.path;
        if (destination.empty()) throw std::runtime_error("Choose a Project file path");
        storePlugins(app);
        projectSession(app).save(destination);
        app.path = std::move(destination);
    });
}

bool prototype_save_document(ProducerPrototype* state, uint64_t id, const char* path) {
    return perform(state, [&](auto& app) {
        auto& session = projectSession(app);
        auto doc = documentFor(app, id);
        if (session.needsCoordinatedSave(*doc)) {
            if (app.path.empty()) throw std::runtime_error("Save Project first");
            storePlugins(app);
            session.save(app.path);
            return;
        }
        auto destination = path ? requiredPath(path) : doc->path();
        if (destination.empty()) throw std::runtime_error("Choose a document file path");
        session.saveDocument(*doc, destination);
    });
}

bool prototype_save_segment_copy(ProducerPrototype* state, uint64_t id, const char* path,
                                 bool replace, uint64_t* copyId) {
    return perform(state, [&](auto& app) {
        if (!copyId) throw std::runtime_error("A document handle output is required");
        auto& session = projectSession(app);
        auto source = documentFor(app, id);
        if (session.needsCoordinatedSave(*source))
            throw std::runtime_error("Save Project to commit the related references before using Save As");
        auto copy = session.saveSegmentCopy(*source, requiredPath(path), replace);
        *copyId = documentId(app, copy);
    });
}

bool prototype_discard_document(ProducerPrototype* state, uint64_t id) {
    return perform(state, [&](auto& app) {
        auto doc = documentFor(app, id);
        const bool draft = doc->path().empty();
        projectSession(app).discardDocumentChanges(*doc);
        if (draft) {
            app.documents.erase(id);
            if (doc == app.document) selectDocument(app, {});
        } else if (doc == app.document) {
            app.name = doc->name();
        }
    });
}

const char* prototype_document_subject(ProducerPrototype* state, uint64_t id) {
    if (!perform(state, [&](auto& app) {
        app.infoName = dm::segmentInfo(documentFor(app, id)->root(), subjectField);
    })) return nullptr;
    return state->infoName.c_str();
}

bool prototype_set_document_field(ProducerPrototype* state, uint64_t id, bool subject, const char* text) {
    return perform(state, [&](auto& app) {
        if (!text) throw std::runtime_error("A field value is required");
        auto doc = documentFor(app, id);
        if (subject) {
            if (dm::segmentInfo(doc->root(), subjectField) != text)
                doc->apply("Edit Subject", [&](auto& root) { dm::setSegmentInfo(root, subjectField, text); });
        } else {
            if (!*text) throw std::runtime_error("A Segment name is required");
            doc->renameSegment(text);
            if (doc == app.document) app.name = doc->name();
        }
    });
}

namespace {
music::Tick propertyGridTime(const music::MeterMap& map, const std::array<music::Tick, 4>& values,
                         music::Tick last) {
    const auto bar = std::clamp<music::Tick>(values[0], 1, map.gridPosition(last).measure);
    const auto barStart = map.gridTime({bar, 1, 1, 0});
    const auto barLast = std::min(last, map.boundaryAtOrAfter(barStart+1, music::Pulse::measure)-1);
    const auto beat = static_cast<int>(std::clamp<music::Tick>(values[1], 1, map.gridPosition(barLast).beat));
    const auto beatStart = map.gridTime({bar, beat, 1, 0});
    const auto beatLast = std::min(barLast, map.boundaryAtOrAfter(beatStart+1, music::Pulse::beat)-1);
    const auto grid = static_cast<int>(std::clamp<music::Tick>(values[2], 1, map.gridPosition(beatLast).grid));
    const auto gridStart = map.gridTime({bar, beat, grid, 0});
    const auto gridLast = std::min(beatLast, map.boundaryAtOrAfter(gridStart+1, music::Pulse::grid)-1);
    return gridStart + std::clamp<music::Tick>(values[3], 0, gridLast-gridStart);
}

music::Tick displayedLoopStart(ProducerPrototype& app, uint64_t id, uint64_t revision, music::Tick saved) {
    const auto& earlier = app.earlierLoopEnd;
    return earlier && earlier->document == id && earlier->revision == revision ? earlier->displayedStart : saved;
}

enum LoopField : uint8_t { repeat = 8, clockStart, clockEnd, clockMode, resetLoop };
}

bool prototype_segment_loop(ProducerPrototype* state, uint64_t id, PrototypeSegmentLoop* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Loop result is required");
        const auto doc = documentFor(app, id);
        const auto& segment = doc->segment();
        const auto loop = dm::segmentLoop(segment);
        const auto map = dm::segmentPropertyMeter(segment);
        const auto start = displayedLoopStart(app, id, doc->revision(), loop.start);
        const auto end = !loop.end && loop.repeats ? segment.length : loop.end;
        const auto s = map.gridPosition(start), e = map.gridPosition(end);
        *output = {{s.measure, s.beat, s.grid, s.tick, e.measure, e.beat, e.grid, e.tick},
                   {loop.clockStart, loop.clockEnd}, doc->saveSerial(), loop.repeats, loop.clock};
    });
}

bool prototype_edit_segment_loop(ProducerPrototype* state, uint64_t id, uint8_t field, int64_t value) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        const auto& segment = doc->segment();
        auto loop = dm::segmentLoop(segment);
        if (field > resetLoop || value < -1) throw std::runtime_error("Invalid Loop edit");
        std::optional<music::Tick> earlierStart;
        if (field < repeat) {
            if (loop.clock || !loop.repeats || segment.length <= 0)
                throw std::runtime_error("Music Time Looping is disabled");
            const bool editingEnd = field >= 4;
            const auto map = dm::segmentPropertyMeter(segment);
            const auto end = loop.end ? loop.end : segment.length;
            const auto current = editingEnd ? end : displayedLoopStart(app, id, doc->revision(), loop.start);
            const auto p = map.gridPosition(current);
            std::array<music::Tick, 4> values{p.measure, p.beat, p.grid, p.tick};
            values[field % 4] = value;
            const auto time = propertyGridTime(map, values, segment.length - (editingEnd ? 0 : 1));
            if (time == current) return;
            if (editingEnd) {
                loop.end = time;
                if (time <= loop.start) {
                    const auto previousTick = std::max<music::Tick>(0, time - 1);
                    const auto cellEnd = std::min(map.boundaryAtOrAfter(time+1, music::Pulse::grid), segment.length);
                    if (time > 0 && time < loop.start && map.gridPosition(time).tick == 0 && cellEnd > time+1) {
                        loop.start = cellEnd - 1;
                        earlierStart = previousTick;
                    } else {
                        loop.start = previousTick;
                    }
                    loop.end = std::max<music::Tick>(1, time);
                }
            } else {
                loop.start = time;
                if (time >= end) loop.end = time + 1;
            }
        } else if (field == repeat) {
            if (value != UINT32_MAX && (value < 0 || value > 32767))
                throw std::runtime_error("Repeat must be between 0 and 32767");
            loop.repeats = static_cast<uint32_t>(value);
            if (!loop.repeats && segment.repeats) loop.start = loop.end = 0;
        } else if (field == clockMode) {
            loop.clock = value != 0;
        } else if (field == resetLoop) {
            if (!loop.repeats) return;
            loop.start = 0;
            loop.end = segment.length;
        } else {
            if (!loop.clock || !loop.repeats || value < 0)
                throw std::runtime_error("Enter a nonnegative Clock Time");
            (field == clockStart ? loop.clockStart : loop.clockEnd) = static_cast<uint64_t>(value);
        }
        doc->apply("Segment Loop", [&](auto& root) { dm::setSegmentLoop(root, loop); });
        if (earlierStart) app.earlierLoopEnd = ProducerPrototype::EarlierLoopEnd{id, doc->revision(), *earlierStart};
    });
}

void prototype_clear_loop_confirmation(ProducerPrototype* state) {
    if (state) state->earlierLoopEnd.reset();
}

namespace {
music::GridPosition displayedSegmentStart(const dm::SegmentView& segment, const music::MeterMap& map) {
    const auto p = map.gridPosition(segment.start);
    if (segment.referenceLength || segment.length <= 0 || segment.start < segment.length) return p;
    return map.gridPosition(propertyGridTime(map, {p.measure, p.beat, p.grid, p.tick}, segment.length - 1));
}

dm::SegmentLengthChoice lengthChoice(const PrototypeSegmentLength& value) {
    return {value.measures, value.clock_length ? std::optional(value.length_ms) : std::nullopt,
            value.extension_bars >= 0 ? std::optional(static_cast<uint32_t>(value.extension_bars)) : std::nullopt,
            value.display_pickup >= 0 ? std::optional(value.display_pickup != 0) : std::nullopt};
}
}

bool prototype_segment_timing(ProducerPrototype* state, uint64_t id, PrototypeSegmentTiming* output, bool lengthDetails) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Segment timing result is required");
        const auto doc = documentFor(app, id);
        const auto& segment = doc->segment();
        const auto meter = dm::segmentPropertyMeter(segment);
        const auto start = displayedSegmentStart(segment, meter);
        const dm::SegmentLengthModel model(segment);
        const auto& initial = model.initial();
        int32_t extension = 0;
        bool pickup = false;
        const auto includeBars = [&](uint32_t count, bool showPickup) {
            pickup |= showPickup;
            if (!count || extension < 0) return;
            extension = !extension || extension == static_cast<int32_t>(count) ? static_cast<int32_t>(count) : -1;
        };
        if (lengthDetails) {
            for (const auto& part : dm::inspectSequenceParts(doc->root(), segment))
                includeBars(part.extensionBars, part.pickupBars != 0);
            for (const auto& track : segment.tracks)
                if (track.classId == dm::patternTrackClass)
                    for (const auto& part : dm::inspectStyle(dm::patternTrackAt(doc->root(), track.index)).parts)
                        includeBars(part.extraBars.extension, part.extraBars.pickup);
        }
        *output = {{start.measure, start.beat, start.grid, start.tick}, music::TempoMap(segment.tempos).bpmAt(0),
                   initial.measures, segment.propertyMeterGroup, initial.milliseconds.value_or(0), extension,
                   initial.milliseconds.has_value(), segment.extendPrimaryTimeSignature,
                   dm::embeddedAudioPath(doc->root()) != nullptr, dm::enabledEmbeddedAudioPath(doc->root()) != nullptr, pickup};
    });
}

bool prototype_edit_segment_start(ProducerPrototype* state, uint64_t id, uint8_t column,
                                  int64_t value, int32_t delta) {
    return perform(state, [&](auto& app) {
        const auto doc = documentFor(app, id);
        const auto& segment = doc->segment();
        if (delta < -1 || delta > 1) throw std::runtime_error("Invalid Start field change");
        if (column == 4) {
            if (value < 1 || value > 32) throw std::runtime_error("Track Group must be between 1 and 32");
            const auto group = static_cast<unsigned>(std::clamp<int64_t>(value + delta, 1, 32));
            doc->apply("Segment Time Signature Track Group", [&](auto& root) { dm::setSegmentPropertyMeterGroup(root, group); });
            return;
        }
        if (column == 5) {
            doc->apply("Extend Primary Time Signature", [&](auto& root) { dm::setExtendPrimaryTimeSignature(root, value != 0); });
            return;
        }
        if (column == 6) {
            doc->apply("Use Embedded AudioPath", [&](auto& root) { dm::setEmbeddedAudioPathEnabled(root, value != 0); });
            return;
        }
        if (column > 3 || value < 0 || value > 9999999999LL)
            throw std::runtime_error("Value is outside the allowed range");
        if (segment.length <= 0) throw std::runtime_error("Start must be within the Segment");
        const auto map = dm::segmentPropertyMeter(segment);
        const auto position = displayedSegmentStart(segment, map);
        auto start = segment.start;
        if (column == 3 && delta && value == position.tick && !segment.referenceLength && start >= segment.length) {
            start += std::clamp<music::Tick>(delta, -map.gridPosition(start).tick, 0);
        } else {
            std::array<music::Tick, 4> values{position.measure, position.beat, position.grid, position.tick};
            values[column] = value + delta;
            start = propertyGridTime(map, values, dm::segmentStartLimit(segment, map));
            if (delta && start == map.gridTime(position)) start = segment.start;
        }
        if (start != segment.start)
            doc->apply("Segment Start", [&](auto& root) { dm::setSegmentStart(root, start); });
    });
}

bool prototype_preview_segment_length(ProducerPrototype* state, uint64_t id, const PrototypeSegmentLength* input,
                                      PrototypeSegmentLength* output, bool apply) {
    return perform(state, [&](auto& app) {
        if (!input || !output) throw std::runtime_error("Segment Length values are required");
        const auto doc = documentFor(app, id);
        const auto value = lengthChoice(*input);
        const auto preview = dm::SegmentLengthModel(doc->segment()).preview(value);
        if (apply)
            doc->apply("Segment Length", [&](auto& root) { dm::setSegmentLength(root, value); });
        *output = {preview.measures, input->extension_bars, preview.milliseconds.value_or(0),
                   input->display_pickup, preview.milliseconds.has_value()};
    });
}

namespace {
constexpr std::array boundaryModes{0u, dm::triggerGrid, dm::triggerBeat, dm::triggerBar,
    dm::triggerAlign | dm::triggerBeat, dm::triggerAlign | dm::triggerBar,
    dm::triggerAlign | dm::triggerSegmentEnd, dm::triggerSegmentEnd, dm::triggerQueue};
constexpr std::array boundaryStarts{dm::triggerValidTick, dm::triggerValidGrid,
    dm::triggerValidBeat, dm::triggerValidBar};
constexpr auto boundaryModeMask = dm::segmentBoundaryMask | dm::triggerAlign;

template<class Choices>
int32_t boundaryChoice(const Choices& choices, uint32_t flags) {
    const auto found = std::ranges::find(choices, flags);
    return found == choices.end() ? -1 : static_cast<int32_t>(found - choices.begin());
}

PrototypeSegmentBoundary segmentBoundary(uint32_t flags) {
    const auto mode = flags & (boundaryModeMask | dm::unsupportedSegmentBoundaryMask);
    const auto validStart = flags & dm::validStartMask;
    const auto alignment = (flags & dm::triggerAlign) != 0;
    const auto editable = !(flags & dm::unsupportedSegmentBoundaryMask) && dm::validQueueTiming(flags) &&
        std::popcount(mode & dm::segmentBoundaryMask) <= 1;
    constexpr std::array cutOffs{dm::triggerNoInvalidate, dm::triggerInvalidatePrimary, 0u};
    return {mode, boundaryChoice(boundaryModes, mode), boundaryChoice(boundaryStarts, validStart),
            boundaryChoice(cutOffs, flags & dm::segmentInvalidationMask), alignment,
            (flags & dm::triggerMarker) != 0, (flags & dm::triggerAfterPrepare) != 0,
            (flags & dm::triggerDefault) != 0, editable,
            editable && !alignment && !(mode & dm::triggerQueue),
            editable && alignment && (validStart == 0 || boundaryChoice(boundaryStarts, validStart) >= 0)};
}
}

bool prototype_segment_boundary(ProducerPrototype* state, uint64_t id, PrototypeSegmentBoundary* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Segment Boundary result is required");
        *output = segmentBoundary(documentFor(app, id)->segment().resolution);
    });
}

bool prototype_edit_segment_boundary(ProducerPrototype* state, uint64_t id, uint8_t field, uint8_t choice) {
    return perform(state, [&](auto& app) {
        const auto document = documentFor(app, id);
        const auto resolution = document->segment().resolution;
        const auto current = segmentBoundary(resolution);
        auto flags = resolution & dm::segmentTimingMask;
        if (field == 0 && current.mode_editable && choice < boundaryModes.size()) {
            const auto mode = boundaryModes[choice];
            if ((mode & dm::triggerAlign) && !current.align)
                flags = (flags & ~dm::validStartMask) | dm::triggerValidTick;
            flags = (flags & ~boundaryModeMask) | mode;
            if (mode & (dm::triggerAlign | dm::triggerQueue)) flags &= ~dm::triggerMarker;
            if (!(mode & dm::triggerAlign)) flags &= ~dm::validStartMask;
        } else if (field == 1 && current.marker_editable && choice <= 1) {
            flags = (flags & ~dm::triggerMarker) | (choice ? dm::triggerMarker : 0);
        } else if (field == 2 && current.valid_start_editable && choice < boundaryStarts.size()) {
            flags = (flags & ~dm::validStartMask) | boundaryStarts[choice];
        } else if (field == 3 && choice <= 1) {
            flags = (flags & ~dm::triggerAfterPrepare) | (choice ? dm::triggerAfterPrepare : 0);
        } else if (field == 4 && current.cut_off >= 0 && choice < 3) {
            using CutOff = dm::SegmentInvalidation;
            constexpr std::array choices{CutOff::preserve, CutOff::cutPrimary, CutOff::cutAll};
            document->apply("Segment Invalidation", [&](auto& root) { dm::setSegmentInvalidation(root, choices[choice]); });
            return;
        } else {
            throw std::runtime_error("This Segment Boundary choice is unavailable");
        }
        document->apply("Segment Boundary", [&](auto& root) { dm::setSegmentTiming(root, flags); });
    });
}

const char* prototype_name(const ProducerPrototype* state) {
    return state ? state->name.c_str() : "";
}

bool prototype_rename(ProducerPrototype* state, const char* name) {
    return perform(state, [&](auto& app) {
        if (!name || !*name) throw std::runtime_error("A Segment name is required");
        auto& doc = document(app);
        doc.renameSegment(name);
        app.name = doc.name();
    });
}

int64_t prototype_length(const ProducerPrototype* state) {
    if (!state || !state->document) return 0;
    try { return state->document->segment().length; } catch (...) { return 0; }
}

size_t prototype_note_count(const ProducerPrototype* state) {
    if (!state || !state->document) return 0;
    try { return state->document->segment().notes.size(); } catch (...) { return 0; }
}

bool prototype_note(const ProducerPrototype* state, size_t offset, PrototypeNote* output) {
    if (!state || !state->document || !output) return false;
    try {
        const auto& note = state->document->segment().notes.at(offset);
        *output = {note.note.time, note.note.duration, note.track, note.index,
                   note.note.channel, note.note.pitch, note.note.velocity};
        return true;
    } catch (...) {
        return false;
    }
}

bool prototype_sequence_parts(ProducerPrototype* state, PrototypeSequencePart* output,
                              size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Sequence Part count is required");
        *count = 0;
        if (!app.document) return;
        const auto& doc = *app.document;
        const auto parts = dm::inspectSequenceParts(doc.root(), doc.segment());
        *count = parts.size();
        if (!output) return;
        if (capacity < parts.size()) throw std::runtime_error("The Sequence Part list changed");
        std::ranges::transform(parts, output, [](const auto& part) {
            return PrototypeSequencePart{part.track, part.channel, part.groups};
        });
    });
}

bool prototype_timeline_track_order(ProducerPrototype* state, uint64_t id, uint64_t* output,
                                    size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Timeline track count is required");
        const auto& tracks = documentFor(app, id)->segment().tracks;
        *count = tracks.size();
        if (!output) return;
        if (capacity < tracks.size()) throw std::runtime_error("The Timeline track list changed");
        constexpr std::array typeOrder{
            dm::tempoTrackClass, dm::meterTrackClass, dm::chordMapTrackClass, dm::signpostTrackClass,
            dm::chordTrackClass, dm::segmentTriggerClass, dm::commandTrackClass, dm::styleTrackClass,
            dm::patternTrackClass, dm::sequenceTrackClass, dm::bandTrackClass, dm::waveTrackClass,
            dm::scriptTrackClass, dm::paramTrackClass, dm::muteTrackClass, dm::lyricTrackClass, dm::markerTrackClass};
        std::vector<const dm::TrackInfo*> order;
        for (const auto& track : tracks) order.push_back(&track);
        std::ranges::sort(order, {}, [&](const auto* track) {
            const auto rank = std::ranges::find(typeOrder, track->classId) - typeOrder.begin();
            const auto group = std::countr_zero(track->groups);
            const auto index = track->classId == dm::scriptTrackClass ? SIZE_MAX - track->index : track->index;
            return std::tuple{group, rank, index};
        });
        std::ranges::transform(order, output, [](const auto* track) { return track->index; });
    });
}

bool prototype_add_sequence_part(ProducerPrototype* state, uint32_t groups, uint32_t channel,
                                 PrototypeSequencePart* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Sequence Part result is required");
        auto& doc = document(app);
        std::size_t track = 0;
        doc.apply("Add Sequence Part", [&](auto& root) {
            track = dm::addSequencePart(root, groups, channel);
        });
        *output = {track, channel, groups};
    });
}

bool prototype_sequence_controllers(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                    PrototypeController* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A controller count is required");
        const auto& doc = document(app);
        const auto parts = dm::inspectSequenceParts(doc.root(), doc.segment());
        const auto part = std::ranges::find_if(parts, [&](const auto& entry) {
            return entry.track == track && entry.channel == channel;
        });
        *count = part == parts.end() ? 0 : part->controllers.size();
        if (!output || part == parts.end()) return;
        if (capacity < *count) throw std::runtime_error("The controller list changed");
        std::ranges::transform(part->controllers, output, [](const auto& controller) {
            return PrototypeController{controller.type, controller.data, controller.parameter};
        });
    });
}

bool prototype_add_sequence_controller(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                       PrototypeController controller) {
    return perform(state, [&](auto& app) {
        document(app).apply("Add CC Track", [&](auto& root) {
            dm::addSequenceControllerLane(root, track, channel, {controller.type, controller.data, controller.parameter});
        });
    });
}

bool prototype_sequence_curves(ProducerPrototype* state, uint64_t track, uint32_t channel,
                               PrototypeCurve* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Curve count is required");
        *count = 0;
        for (const auto& ref : document(app).segment().curves) {
            if (ref.track != track || ref.curve.channel != channel) continue;
            const auto& c = ref.curve;
            if (output) {
                if (*count >= capacity) throw std::runtime_error("The Curve list changed");
                output[*count] = {ref.track, ref.index, c.time, c.duration, c.resetDuration, c.channel,
                    {c.controller.type, c.controller.data, c.controller.parameter}, c.start, c.end,
                    c.reset, c.offset, c.shape, c.flags, c.merge, ref.supported};
            }
            ++*count;
        }
    });
}

bool prototype_write_sequence_curve(ProducerPrototype* state, PrototypeCurve* output, bool insert) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A Sequence Curve is required");
        auto& doc = document(app);
        music::Curve curve;
        curve.time = output->tick;
        curve.duration = output->length;
        curve.resetDuration = output->reset_length;
        curve.channel = output->channel;
        curve.start = output->start;
        curve.end = output->end;
        curve.reset = output->reset;
        curve.offset = output->offset;
        curve.controller = {output->controller.type, output->controller.data, output->controller.parameter};
        curve.shape = output->shape;
        curve.flags = output->flags;
        curve.merge = output->merge;
        auto index = static_cast<std::size_t>(output->index);
        doc.apply(insert ? "Insert Controller" : "Edit Controller", [&](auto& root) {
            index = insert ? dm::insertCurve(root, output->track, curve)
                           : dm::changeCurve(root, output->track, index, curve);
        });
        output->index = index;
        output->supported = true;
    });
}

bool prototype_curve_time_fields(ProducerPrototype* state, const PrototypeCurve* curve, uint8_t row,
                                 int64_t fields[4], bool write, int64_t* tick) {
    return perform(state, [&](auto& app) {
        if (!curve || !fields || !tick || row > 3)
            throw std::runtime_error("Invalid Curve time field");
        auto meter = dm::trackMeter(document(app).segment(), curve->track);
        if (row >= 2) {
            auto signature = meter.at(curve->tick);
            signature.time = 0;
            meter = music::MeterMap({signature});
        }
        const int origin = row >= 2 ? 1 : 0;
        if (write) {
            *tick = meter.gridTime({fields[0] + origin, static_cast<int>(fields[1]) + origin,
                                   static_cast<int>(fields[2]) + origin, 0}) + fields[3];
            return;
        }
        const auto time = row == 0 ? curve->tick : row == 1 ? curve->tick + curve->length
                        : row == 2 ? curve->length : curve->reset_length;
        auto position = meter.gridPosition(time);
        if (position.tick > 0) {
            const auto next = meter.boundaryAtOrAfter(time + 1, music::Pulse::grid);
            if (next - time < position.tick) {
                position = meter.gridPosition(next);
                position.tick = time - next;
            }
        }
        fields[0] = position.measure - origin;
        fields[1] = position.beat - origin;
        fields[2] = position.grid - origin;
        fields[3] = position.tick;
    });
}

bool prototype_add_tracks(ProducerPrototype* state, uint32_t choices) {
    return perform(state, [&](auto& app) {
        if (!choices || (choices & ~(PROTOTYPE_ADD_SEQUENCE | PROTOTYPE_ADD_TEMPO | PROTOTYPE_ADD_METER | PROTOTYPE_ADD_WAVE | PROTOTYPE_ADD_PATTERN |
            PROTOTYPE_ADD_CHORD | PROTOTYPE_ADD_SIGNPOST | PROTOTYPE_ADD_CHORDMAP | PROTOTYPE_ADD_STYLE |
            PROTOTYPE_ADD_COMMAND | PROTOTYPE_ADD_LYRIC | PROTOTYPE_ADD_MARKER | PROTOTYPE_ADD_MUTE |
            PROTOTYPE_ADD_TRIGGER | PROTOTYPE_ADD_SCRIPT | PROTOTYPE_ADD_PARAM)))
            throw std::runtime_error("Choose at least one available Track");
        document(app).apply("Add Tracks", [&](auto& root) {
            if (choices & PROTOTYPE_ADD_SEQUENCE) dm::addTrack(root, dm::TrackType::sequence);
            if (choices & PROTOTYPE_ADD_TEMPO) dm::addTrack(root, dm::TrackType::tempo, UINT32_MAX);
            if (choices & PROTOTYPE_ADD_METER) dm::addTrack(root, dm::TrackType::meter);
            if (choices & PROTOTYPE_ADD_WAVE) dm::addWaveTrack(root, false);
            if (choices & PROTOTYPE_ADD_PATTERN) dm::addTrack(root, dm::TrackType::patterns);
            if (choices & PROTOTYPE_ADD_CHORD) dm::addTrack(root, dm::TrackType::chords);
            if (choices & PROTOTYPE_ADD_SIGNPOST) dm::addTrack(root, dm::TrackType::signposts);
            if (choices & PROTOTYPE_ADD_CHORDMAP) dm::addTrack(root, dm::TrackType::chordMaps);
            if (choices & PROTOTYPE_ADD_STYLE) dm::addTrack(root, dm::TrackType::styles);
            if (choices & PROTOTYPE_ADD_COMMAND) dm::addTrack(root, dm::TrackType::commands);
            if (choices & PROTOTYPE_ADD_LYRIC) dm::addTrack(root, dm::TrackType::lyrics);
            if (choices & PROTOTYPE_ADD_MARKER) dm::addTrack(root, dm::TrackType::markers);
            if (choices & PROTOTYPE_ADD_MUTE) dm::addTrack(root, dm::TrackType::mutes);
            if (choices & PROTOTYPE_ADD_TRIGGER) dm::addTrack(root, dm::TrackType::segmentRefs);
            if (choices & PROTOTYPE_ADD_SCRIPT) dm::addTrack(root, dm::TrackType::scripts);
            if (choices & PROTOTYPE_ADD_PARAM) dm::addTrack(root, dm::TrackType::parameters);
        });
    });
}

bool prototype_tempo_entries(ProducerPrototype* state, PrototypeTempoEntry* output,
                             size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Tempo entry count is required");
        *count = 0;
        if (!app.document) return;
        const auto& view = app.document->segment();
        *count = view.tempoEvents.size() + std::ranges::count(view.tracks, dm::tempoTrackClass, &dm::TrackInfo::classId);
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The Tempo Track list changed");
        for (const auto& track : view.tracks) {
            if (track.classId != dm::tempoTrackClass) continue;
            *output++ = {track.index, -1, 0, 1, 0, 120.0, track.groups, 1};
            const auto meter = dm::trackMeter(view, track.index);
            for (const auto& event : view.tempoEvents) {
                if (event.track != track.index) continue;
                const auto pos = meter.position(event.tempo.time);
                *output++ = {track.index, static_cast<int64_t>(event.index), event.tempo.time, pos.measure,
                             pos.tick, event.tempo.bpm, track.groups, pos.beat};
            }
        }
    });
}

bool prototype_insert_tempo(ProducerPrototype* state, uint64_t track, int64_t time, int64_t* index) {
    return perform(state, [&](auto& app) {
        auto& doc = document(app);
        const auto& view = doc.segment();
        if (!index || time < 0 || time >= view.length) throw std::runtime_error("Place the Tempo inside the Segment");
        const auto meter = dm::trackMeter(view, track);
        const auto at = meter.boundaryAtOrBefore(time, music::Pulse::beat);
        const auto found = std::ranges::find_if(view.tempoEvents, [&](const auto& event) {
            return event.track == track && meter.boundaryAtOrBefore(event.tempo.time, music::Pulse::beat) == at;
        });
        if (found != view.tempoEvents.end()) {
            *index = static_cast<int64_t>(found->index);
            return;
        }
        doc.apply("Insert Tempo", [&](auto& root) {
            *index = static_cast<int64_t>(dm::setTempoEvent(root, track, {}, {at, 120.0}));
        });
    });
}

bool prototype_edit_tempo(ProducerPrototype* state, const PrototypeTempoEntry* entry) {
    return perform(state, [&](auto& app) {
        if (!entry || entry->index < 0) throw std::runtime_error("Choose a Tempo event");
        auto& doc = document(app);
        const auto& view = doc.segment();
        const auto meter = dm::trackMeter(view, entry->track);
        const auto at = meter.time({entry->measure, entry->beat, entry->tick});
        if (meter.position(at).measure != entry->measure || meter.position(at).beat != entry->beat ||
            meter.position(at).tick != entry->tick || at < 0 || at >= view.length)
            throw std::runtime_error("Place the Tempo inside the Segment");
        doc.apply("Tempo", [&](auto& root) {
            dm::setTempoEvent(root, entry->track, static_cast<std::size_t>(entry->index), {at, entry->bpm});
        });
    });
}

bool prototype_meter_entries(ProducerPrototype* state, PrototypeMeterEntry* output,
                             size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Time Signature entry count is required");
        *count = 0;
        if (!app.document) return;
        const auto& view = app.document->segment();
        *count = view.meterEvents.size() + std::ranges::count(view.tracks, dm::meterTrackClass, &dm::TrackInfo::classId);
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The TimeSig Track list changed");
        for (const auto& track : view.tracks) {
            if (track.classId != dm::meterTrackClass) continue;
            *output++ = {track.index, -1, 0, 1, track.groups, 4, 4, 4};
            const auto meter = dm::trackMeter(view, track.index);
            for (const auto& event : view.meterEvents) {
                if (event.track != track.index) continue;
                const auto& value = event.meter;
                *output++ = {track.index, static_cast<int64_t>(event.index), value.time,
                             meter.position(value.time).measure, track.groups, value.beats,
                             value.denominator, value.grids};
            }
        }
    });
}

bool prototype_insert_meter(ProducerPrototype* state, uint64_t track, int64_t time, int64_t* index) {
    return perform(state, [&](auto& app) {
        auto& doc = document(app);
        const auto& view = doc.segment();
        if (!index || time < 0 || time >= view.length)
            throw std::runtime_error("Place the Time Signature inside the Segment");
        const auto meter = dm::trackMeter(view, track);
        auto value = meter.at(time);
        value.time = meter.measureStart(time);
        const auto findEvent = [&](const auto& entries) {
            return std::ranges::find_if(entries, [&](const auto& event) {
                return event.track == track && event.meter.time == value.time;
            });
        };
        const auto found = findEvent(view.meterEvents);
        if (found != view.meterEvents.end()) {
            *index = static_cast<int64_t>(found->index);
            return;
        }
        doc.apply("Insert Time Signature", [&](auto& root) {
            dm::changeMeterAtMeasure(root, track, {}, value);
        });
        const auto& entries = doc.segment().meterEvents;
        const auto added = findEvent(entries);
        if (added == entries.end()) throw std::runtime_error("The Time Signature was not saved");
        *index = static_cast<int64_t>(added->index);
    });
}

bool prototype_edit_meter(ProducerPrototype* state, const PrototypeMeterEntry* entry) {
    return perform(state, [&](auto& app) {
        if (!entry || entry->index < 0) throw std::runtime_error("Choose a Time Signature");
        auto& doc = document(app);
        const auto& view = doc.segment();
        const auto meter = dm::trackMeter(view, entry->track);
        const auto at = meter.position(entry->time).measure == entry->measure
            ? entry->time : meter.time({entry->measure, 1, 0});
        if (at < 0 || at >= view.length) throw std::runtime_error("Place the Time Signature inside the Segment");
        doc.apply("Time Signature", [&](auto& root) {
            dm::changeMeterAtMeasure(root, entry->track, static_cast<std::size_t>(entry->index),
                {at, entry->beats, entry->denominator, entry->grids});
        });
    });
}

namespace {
std::vector<ProducerMeterRegion> timelineMeter(const dm::SegmentView& view, uint64_t track) {
    const auto selected = dm::trackMeter(view, track);
    std::vector<ProducerMeterRegion> regions;
    regions.reserve(selected.events().size());
    for (const auto& event : selected.events())
        regions.push_back({event.time, event.beats, event.denominator, event.grids, 0});
    if (!producer_meter_prepare(regions.data(), regions.size())) throw std::runtime_error("Invalid meter");
    return regions;
}

music::Tick timelineBoundary(const std::vector<ProducerMeterRegion>& meter, music::Tick tick,
                             ProducerMeterPulse pulse, bool atOrAfter) {
    music::Tick boundary;
    if (!producer_meter_boundary(meter.data(), meter.size(), tick, pulse, atOrAfter, &boundary))
        throw std::runtime_error("Tick addition overflow");
    return boundary;
}
}

bool prototype_grid_lines(ProducerPrototype* state, uint64_t id, uint64_t track, int64_t begin, int64_t end,
                          int64_t minimum_gap, PrototypeGridLine* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count || !output || minimum_gap < 1 || begin < 0 || end < begin || end > INT32_MAX)
            throw std::runtime_error("Invalid Timeline viewport");
        const auto doc = documentFor(app, id);
        const auto meter = timelineMeter(doc->segment(), track);
        *count = 0;
        auto tick = timelineBoundary(meter, begin, PRODUCER_METER_GRID, true);
        while (tick < end && *count < capacity) {
            const auto position = producer_meter_position(meter.data(), meter.size(), tick);
            const uint8_t level = position.tick_in_beat != 0 ? 0 : position.beat == 1 ? 2 : 1;
            output[(*count)++] = {tick, position.measure, level};
            const auto pulse = position.beat_length < minimum_gap ? PRODUCER_METER_MEASURE
                : position.grid_length < minimum_gap ? PRODUCER_METER_BEAT : PRODUCER_METER_GRID;
            const auto delta = pulse == PRODUCER_METER_MEASURE && position.measure_length < minimum_gap
                ? minimum_gap : 1;
            if (delta >= end - tick) break;
            tick = timelineBoundary(meter, tick + delta, pulse, true);
        }
    });
}

namespace {
std::optional<music::Pulse> sequencePulse(uint8_t snap) {
    switch (snap) {
        case PROTOTYPE_SNAP_NONE: return {};
        case PROTOTYPE_SNAP_GRID: return music::Pulse::grid;
        case PROTOTYPE_SNAP_BEAT: return music::Pulse::beat;
        case PROTOTYPE_SNAP_BAR: return music::Pulse::measure;
        default: return {};
    }
}

music::Tick sequenceInterval(uint8_t snap) {
    switch (snap) {
        case PROTOTYPE_SNAP_NONE: case PROTOTYPE_SNAP_GRID:
        case PROTOTYPE_SNAP_BEAT: case PROTOTYPE_SNAP_BAR: return 0;
        case PROTOTYPE_SNAP_QUARTER: return 768;
        case PROTOTYPE_SNAP_EIGHTH: return 384;
        case PROTOTYPE_SNAP_SIXTEENTH: return 192;
        case PROTOTYPE_SNAP_THIRTY_SECOND: return 96;
        case PROTOTYPE_SNAP_EIGHTH_TRIPLET: return 256;
        default: throw std::runtime_error("Invalid Sequence Snap mode");
    }
}
}

bool prototype_insert_sequence_note(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                    int64_t tick, uint8_t pitch, uint8_t snap,
                                    int64_t* next_tick, uint64_t* index) {
    return perform(state, [&](auto& app) {
        auto& doc = document(app);
        const auto& view = doc.segment();
        if (tick < 0 || tick >= view.length || pitch >= 128 || !next_tick || !index)
            throw std::runtime_error("The note is outside the Segment");
        const auto parts = dm::inspectSequenceParts(doc.root(), view);
        const auto part = std::ranges::find_if(parts, [&](const auto& entry) {
            return entry.track == track && entry.channel == channel;
        });
        if (part == parts.end()) throw std::runtime_error("The Sequence Part no longer exists");
        const auto meter = dm::trackMeter(view, part->track);
        const auto pulse = sequencePulse(snap);
        const auto mode = pulse.value_or(music::Pulse::grid);
        const auto boundary = meter.boundaryAtOrBefore(tick, mode);
        const auto span = meter.boundaryAtOrAfter(tick + 1, mode) - boundary;
        const auto interval = sequenceInterval(snap);
        const auto start = std::clamp(pulse ? boundary : music::snapTime(tick, interval), music::Tick{0}, view.length - 1);
        const auto duration = interval ? std::max<music::Tick>(192, interval)
                                       : std::max<music::Tick>(1, pulse ? span - 1 : span / 2);
        music::Note note{start, duration, channel, pitch, 100};
        if (snap == PROTOTYPE_SNAP_NONE) note.offset = static_cast<int16_t>(tick - boundary);
        const auto after = std::min(view.length, tick + (pulse ? span : meter.gridLength(tick)));
        doc.apply("Insert Note", [&](auto& root) { *index = dm::insertNote(root, part->track, note); });
        *next_tick = after;
    });
}

bool prototype_move_note(ProducerPrototype* state, uint64_t track, uint64_t index, int64_t tick, uint64_t* new_index) {
    return perform(state, [&](auto& app) {
        if (!new_index) throw std::runtime_error("A note selection output is required");
        auto& doc = document(app);
        const auto& view = doc.segment();
        if (tick < 0 || tick >= view.length) throw std::runtime_error("Note position is outside the Segment");
        const auto source = std::ranges::find_if(view.notes, [&](const auto& entry) {
            return entry.track == track && entry.index == index;
        });
        if (source == view.notes.end()) throw std::runtime_error("Selected note no longer exists");
        auto note = source->note;
        note.time = tick;
        *new_index = index;
        doc.apply("Move Note", [&](auto& root) {
            const auto moved = dm::changeNotes(root, static_cast<std::size_t>(track),
                                             {{static_cast<std::size_t>(index), note, {}}});
            *new_index = moved.at(0);
        });
    });
}

bool prototype_snap_sequence(ProducerPrototype* state, uint64_t track, int64_t tick, uint8_t snap, int64_t* snapped) {
    static_assert(static_cast<int>(music::Pulse::grid) == PRODUCER_METER_GRID &&
                  static_cast<int>(music::Pulse::beat) == PRODUCER_METER_BEAT &&
                  static_cast<int>(music::Pulse::measure) == PRODUCER_METER_MEASURE);
    return perform(state, [&](auto& app) {
        if (!snapped) throw std::runtime_error("A snapped Timeline position is required");
        const auto pulse = sequencePulse(snap);
        const auto meter = timelineMeter(document(app).segment(), track);
        if (pulse) {
            *snapped = timelineBoundary(meter, tick, static_cast<ProducerMeterPulse>(*pulse), false);
        } else if (!producer_snap_fixed_grid(tick, sequenceInterval(snap), snapped)) {
            throw std::runtime_error("Snap time overflow");
        }
    });
}

bool prototype_change_sequence_notes(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                     PrototypeNote* changes, size_t count) {
    return perform(state, [&](auto& app) {
        if (!changes || !count) throw std::runtime_error("Select at least one note");
        auto& doc = document(app);
        const auto& view = doc.segment();
        std::map<std::size_t, music::Note> originals;
        for (const auto& ref : view.notes)
            if (ref.track == track && ref.note.channel == channel) originals.emplace(ref.index, ref.note);
        std::vector<dm::NoteChange> edit;
        edit.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            const auto& change = changes[i];
            const auto index = static_cast<std::size_t>(change.index);
            const auto original = originals.find(index);
            if (original == originals.end() || change.tick < 0 || change.tick >= view.length ||
                change.pitch >= 128 || change.velocity == 0 || change.velocity >= 128 || change.length < 1)
                throw std::runtime_error("The edited note is outside the Part");
            auto note = original->second;
            note.time = change.tick;
            note.duration = change.length;
            note.pitch = change.pitch;
            note.velocity = change.velocity;
            edit.push_back({index, note, {}});
        }
        std::vector<std::size_t> edited;
        doc.apply("Edit Notes", [&](auto& root) { edited = dm::changeNotes(root, track, edit); });
        for (size_t i = 0; i < count; ++i) changes[i].index = edited.at(i);
    });
}

namespace {
dm::SequenceSelection noteSelection(const project::Document& doc, uint64_t track, uint32_t channel,
                                    const uint64_t* indices, size_t count) {
    if (!indices || !count) throw std::runtime_error("Select at least one note");
    dm::SequenceSelection selection;
    selection.notes.reserve(count);
    for (size_t i = 0; i < count; ++i) selection.notes.push_back(static_cast<std::size_t>(indices[i]));
    std::ranges::sort(selection.notes);
    selection.notes.erase(std::unique(selection.notes.begin(), selection.notes.end()), selection.notes.end());
    const auto valid = std::ranges::count_if(doc.segment().notes, [&](const auto& note) {
        return note.track == track && note.note.channel == channel &&
            std::ranges::binary_search(selection.notes, note.index);
    });
    if (static_cast<size_t>(valid) != selection.notes.size())
        throw std::runtime_error("A selected note is no longer in this Part");
    return selection;
}
}

bool prototype_clipboard_can_paste(const ProducerPrototype* state) {
    return state && state->sequenceClipboard.has_value();
}

const char* prototype_text_clipboard_read(ProducerPrototype* state) {
    const auto ok = perform(state, [](auto& app) {
        app.infoName = juce::SystemClipboard::getTextFromClipboard().toStdString();
    });
    return ok ? state->infoName.c_str() : nullptr;
}

bool prototype_text_clipboard_write(ProducerPrototype* state, const char* text) {
    return perform(state, [&](auto&) {
        if (!text) throw std::runtime_error("Clipboard text is required");
        juce::SystemClipboard::copyTextToClipboard(juce::String::fromUTF8(text));
    });
}

bool prototype_quantize_sequence_notes(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                       uint8_t snap, uint64_t* indices, size_t count) {
    return perform(state, [&](auto& app) {
        auto& doc = document(app);
        const auto selected = noteSelection(doc, track, channel, indices, count);
        if (selected.notes.size() != count) throw std::runtime_error("Duplicate selected note");
        const auto pulse = sequencePulse(snap);
        const auto interval = sequenceInterval(snap);
        const auto meter = dm::trackMeter(doc.segment(), track);
        std::vector<dm::NoteChange> changes;
        changes.reserve(count);
        for (const auto& ref : doc.segment().notes) {
            if (ref.track != track || ref.note.channel != channel ||
                !std::ranges::binary_search(selected.notes, ref.index)) continue;
            auto note = ref.note;
            if (pulse) {
                const auto before = meter.boundaryAtOrBefore(note.time, *pulse);
                const auto after = meter.boundaryAtOrAfter(note.time, *pulse);
                note.time = note.time - before < after - note.time ? before : after;
            } else {
                note.time = music::snapTime(note.time, interval);
            }
            changes.push_back({ref.index, note, {}});
        }
        std::vector<std::size_t> edited;
        doc.apply("Quantize to Snap", [&](auto& root) { edited = dm::changeNotes(root, track, changes); });
        std::copy(edited.begin(), edited.end(), indices);
    });
}

bool prototype_apply_note_batch(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                const PrototypeNoteBatch* options, uint64_t* indices, size_t count) {
    return perform(state, [&](auto& app) {
        auto& doc = document(app);
        const auto& view = doc.segment();
        if (!options || options->target < 1 || options->target > 3)
            throw std::runtime_error("Choose a note target");
        const auto& form = *options;
        if (form.velocity) {
            if (form.minimum < 1 || form.maximum > 127 || form.minimum > form.maximum ||
                form.start < -1000 || form.start > 1000 || form.end < -1000 || form.end > 1000)
                throw std::runtime_error("Invalid velocity range or offset");
        } else {
            if (form.divisions < 1 || form.divisions > 24 || form.strength < 0 || form.strength > 100)
                throw std::runtime_error("Invalid beat division or quantize strength");
            if (!form.strength || (!form.starts && !form.durations)) return;
        }
        const auto parts = dm::inspectSequenceParts(doc.root(), view);
        const auto part = std::ranges::find_if(parts, [&](const auto& part) {
            return part.track == track && part.channel == channel;
        });
        if (part == parts.end()) throw std::runtime_error("Choose a Sequence Part");
        const auto selected = count ? noteSelection(doc, track, channel, indices, count).notes
                                    : std::vector<std::size_t>{};
        std::vector<const dm::NoteRef*> targets;
        for (const auto& ref : view.notes) {
            if (form.target == 3 ? (ref.note.groups & part->groups) != 0
                                 : ref.track == track && ref.note.channel == channel &&
                                       (form.target == 2 || std::ranges::binary_search(selected, ref.index)))
                targets.push_back(&ref);
        }
        if (targets.empty()) return;
        const auto [first,last] = std::ranges::minmax_element(targets, {}, [](const auto* ref) {
            return ref->note.time;
        });
        const auto begin = (*first)->note.time;
        const auto end = (*last)->note.time;
        struct Batch {
            std::vector<dm::NoteChange> changes;
            std::optional<music::MeterMap> meter;
        };
        std::map<std::size_t, Batch> batches;
        bool changed = false;
        using music::Tick;
        for (const auto* ref : targets) {
            auto& batch = batches[ref->track];
            auto note = ref->note;
            std::optional<Tick> logical;
            if (form.velocity) {
                if (form.limit) {
                    note.velocity = static_cast<uint8_t>(std::clamp<int>(note.velocity, form.minimum, form.maximum));
                } else {
                    const auto fraction = begin == end ? 0.0 : double(note.time - begin) / double(end - begin);
                    const auto delta = form.start + fraction * (form.end - form.start);
                    const auto value = form.percent ? note.velocity * (100.0 + delta) / 100.0 : note.velocity + delta;
                    note.velocity = static_cast<uint8_t>(std::clamp(std::lround(value), 1L, 127L));
                }
            } else {
                if (!batch.meter) batch.meter = dm::trackMeter(view, ref->track);
                const auto& meter = *batch.meter;
                const auto beat = meter.beatLength(note.time);
                const auto nearest = [beat, divisions = form.divisions](Tick ticks) {
                    const auto count = (2 * ticks * divisions + beat) / (2 * beat);
                    return (count * beat + divisions / 2) / divisions;
                };
                const auto move = [strength = form.strength](Tick value, Tick target) {
                    return value + (target - value) * strength / 100;
                };
                if (form.starts) {
                    const auto pulse = meter.boundaryAtOrBefore(note.time, music::Pulse::beat);
                    const auto next = move(note.time, pulse + nearest(note.time - pulse));
                    if (next >= INT32_MIN && next <= INT32_MAX) {
                        note.time = next;
                        if (form.strength == 100) logical = next;
                        else if (next != ref->note.time)
                            logical = std::clamp(ref->note.logicalTime, next - INT16_MAX, next - INT16_MIN);
                    }
                }
                if (form.durations)
                    note.duration = std::clamp<Tick>(
                        move(note.duration, std::max<Tick>(1, nearest(note.duration))), 1, INT32_MAX);
            }
            changed |= note.time != ref->note.time || note.duration != ref->note.duration ||
                note.velocity != ref->note.velocity || (logical && *logical != ref->note.logicalTime);
            batch.changes.push_back({ref->index, note, logical});
        }
        if (!changed) return;
        doc.apply(form.velocity ? "Edit Velocity" : "Quantize", [&](auto& root) {
            for (const auto& [address, batch] : batches) {
                const auto mapped = dm::changeNotes(root, address, batch.changes);
                if (address != track) continue;
                for (size_t i = 0; i < count; ++i) {
                    const auto found = std::ranges::find(batch.changes, indices[i], &dm::NoteChange::index);
                    if (found != batch.changes.end()) indices[i] = mapped[found - batch.changes.begin()];
                }
            }
        });
    });
}

bool prototype_copy_sequence_notes(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                   const uint64_t* indices, size_t count, bool cut) {
    return perform(state, [&](auto& app) {
        auto& doc = document(app);
        const auto selection = noteSelection(doc, track, channel, indices, count);
        auto copy = dm::copySequenceSelection(doc.root(), track, selection);
        if (cut) {
            doc.apply("Cut Sequence", [&](auto& root) { dm::deleteSequenceSelection(root, track, selection); });
        }
        app.sequenceClipboard = std::move(copy);
        app.triggerClipboard.reset();
        app.scriptClipboard.reset();
    });
}

bool prototype_delete_sequence_notes(ProducerPrototype* state, uint64_t track, uint32_t channel,
                                     const uint64_t* indices, size_t count) {
    return perform(state, [&](auto& app) {
        auto& doc = document(app);
        const auto selection = noteSelection(doc, track, channel, indices, count);
        doc.apply("Delete Sequence", [&](auto& root) { dm::deleteSequenceSelection(root, track, selection); });
    });
}

bool prototype_paste_sequence(ProducerPrototype* state, uint64_t track, uint32_t channel, int64_t tick, bool overwrite) {
    return perform(state, [&](auto& app) {
        if (!app.sequenceClipboard) throw std::runtime_error("The clipboard has no Sequence events");
        auto& doc = document(app);
        if (tick < 0 || tick >= doc.segment().length) throw std::runtime_error("Place the clipboard inside the Segment");
        dm::SequenceSelection pasted;
        doc.apply(overwrite ? "Overwrite Sequence" : "Insert Sequence", [&](auto& root) {
            pasted = dm::pasteSequence(root, track, *app.sequenceClipboard, tick, overwrite, channel);
        });
        app.pastedNotes = std::move(pasted.notes);
    });
}

size_t prototype_pasted_note_count(const ProducerPrototype* state) {
    return state ? state->pastedNotes.size() : 0;
}

uint64_t prototype_pasted_note(const ProducerPrototype* state, size_t offset) {
    return state && offset < state->pastedNotes.size() ? state->pastedNotes[offset] : UINT64_MAX;
}

bool prototype_undo(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        auto& doc = document(app);
        if (!app.session->undo(doc)) throw std::runtime_error("No edit to undo");
        refreshWaveAuditionVisibility(app, documentId(app, app.document), doc);
        app.name = doc.name();
    });
}

bool prototype_redo(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        auto& doc = document(app);
        if (!app.session->redo(doc)) throw std::runtime_error("No edit to redo");
        refreshWaveAuditionVisibility(app, documentId(app, app.document), doc);
        app.name = doc.name();
    });
}

bool prototype_save(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        document(app);
        storePlugins(app);
        app.session->save(app.path);
    });
}

namespace {
void playDocument(ProducerPrototype& app, const project::Document& doc,
                  std::optional<int64_t> cursor = std::nullopt,
                  std::optional<std::uint64_t> recording = std::nullopt,
                  std::optional<desktop::WavePartAudition> audition = std::nullopt) {
    if (defaultAudioPathDisabled(app)) throw std::runtime_error("Choose a Default AudioPath for Primary playback");
    if (app.plugins) {
        app.plugins->poll(projectSession(app));
        app.plugins->requireReady();
    }
    auto& audio = audioPlayer(app);
    const auto status = audio.stats();
    if (!outputReady(app, status))
        throw std::runtime_error(status.error.empty() ? "Audio output is unavailable" : status.error);
    std::erase_if(app.scriptInstances, [](const auto& instance) { return instance.slot == SIZE_MAX; });
    auto wave = prepareWaveStart(app, doc, app.waveVariation, audition);
    const auto* path = defaultAudioPath(app);
    auto prepared = desktop::prepareSegment(doc.snapshot(), catalog(*app.session), app.performance, wave.selection, path, status.sampleRate);
    audio.setMusic(std::move(prepared.playback), false);
    if (!recording && app.recordMidiInput) recording = 1;
    const bool beginning = !cursor;
    const auto& segment = doc.segment();
    if (beginning && !segment.clockLoop && segment.referenceLength.value_or(0) > 0) cursor = 0;
    if (!audio.start(cursor, recording, beginning)) throw std::runtime_error("Audio output did not start");
    app.playingAudioPath = path ? std::optional(*path) : std::nullopt;
    app.transitionAudioPaths.clear();
    app.waveStates.insert_or_assign(wave.id, std::move(wave.next));
    app.playingWaveDocument = wave.id;
    app.playingWaveSelection = std::move(wave.selection);
}
}

bool prototype_play(ProducerPrototype* state) {
    return perform(state, [](auto& app) { playDocument(app, document(app)); });
}

bool prototype_play_document(ProducerPrototype* state, uint64_t id, const int64_t* cursor) {
    return perform(state, [&](auto& app) {
        playDocument(app, *documentFor(app, id), cursor ? std::optional{*cursor} : std::nullopt);
    });
}

bool prototype_play_document_with_wave_audition(ProducerPrototype* state, uint64_t id, const int64_t* cursor,
                                                 const PrototypeWaveAudition* audition) {
    return perform(state, [&](auto& app) {
        std::optional<desktop::WavePartAudition> selection;
        if (audition) selection = desktop::WavePartAudition{
            {audition->part.track, audition->part.part}, audition->visible_variations};
        playDocument(app, *documentFor(app, id), cursor ? std::optional{*cursor} : std::nullopt,
                     std::nullopt, selection);
    });
}

bool prototype_midi_record_ready(const ProducerPrototype* state) {
    if (!state || !state->audio) return false;
    try {
        const auto midi = state->audio->midi().status();
        return midi.enabled && midi.inputConnected;
    } catch (...) { return false; }
}

namespace {
std::uint64_t recordingDrops(const engine::MidiStatus& status) {
    return status.captureDrops + status.inputDrops + status.outputDrops;
}
}

bool prototype_begin_midi_record(ProducerPrototype* state, uint64_t id, const uint64_t* preferred,
                                 int64_t cursor) {
    return perform(state, [&](auto& app) {
        if (app.midiRecording) throw std::runtime_error("MIDI recording is already in progress");
        if (!prototype_midi_record_ready(state))
            throw std::runtime_error("Enable MIDI and choose a connected MIDI input in MIDI/Performance Options.");
        const auto source = documentFor(app, id);
        const auto& tracks = source->segment().tracks;
        auto track = std::ranges::find_if(tracks, [preferred](const auto& item) {
            return item.classId == dm::sequenceTrackClass && preferred && item.index == *preferred;
        });
        if (track == tracks.end()) track = std::ranges::find(tracks, dm::sequenceTrackClass,
                                                            &dm::TrackInfo::classId);
        if (track == tracks.end()) throw std::runtime_error("Add a Sequence track before recording MIDI.");
        auto& audio = audioPlayer(app);
        auto& midi = audio.midi();
        const auto session = app.nextMidiTake++;
        auto take = ProducerPrototype::MidiRecording{
            engine::MidiTake(session), source, track->index, recordingDrops(midi.status())};
        midi.drainCapture();
        if (audio.primaryClockRunning()) midi.beginTake(session);
        else playDocument(app, *source, cursor, session);
        app.midiRecording.emplace(std::move(take));
    });
}

bool prototype_poll_midi_record(ProducerPrototype* state, uint64_t* id, bool* dropped) {
    return perform(state, [&](auto& app) {
        if (!id || !dropped) throw std::runtime_error("A MIDI take status output is required");
        *id = 0;
        *dropped = false;
        if (!app.midiRecording) return;
        auto& audio = audioPlayer(app);
        auto& midi = audio.midi();
        auto& recording = *app.midiRecording;
        try {
            for (const auto& item : midi.drainCapture()) recording.take.add(item);
            const auto status = midi.status();
            if (!status.inputConnected && status.requestedTake) audio.stop(true);
            if (status.activeTake || status.requestedTake) return;
            // The audio thread publishes its acknowledgement after queuing the Stop marker.
            for (const auto& item : midi.drainCapture()) recording.take.add(item);
            recording.take.finish(audio.position());
            recording.document->apply("Record MIDI", [&](auto& root) {
                const auto& tracks = recording.document->segment().tracks;
                auto destination = recording.track;
                if (std::ranges::none_of(tracks, [&](const auto& track) {
                    return track.index == destination && track.classId == dm::sequenceTrackClass;
                })) destination = dm::addTrack(root, dm::TrackType::sequence);
                for (const auto& pass : recording.take.passes())
                    producer::formats::appendMidiTake(root, destination, pass);
            });
            *id = documentId(app, recording.document);
            *dropped = recordingDrops(status) != recording.drops;
            app.midiRecording.reset();
        } catch (const std::exception& failure) {
            audio.stop(true);
            auto failed = std::exchange(app.midiRecording, std::nullopt);
            std::string reason = failure.what();
            try {
                failed->take.finish(audio.position());
                auto root = dm::newSegment("Recovered MIDI Take");
                int64_t end = 0;
                for (const auto& pass : failed->take.passes()) {
                    producer::formats::appendMidiTake(root, 2, pass);
                    for (const auto& event : pass) end = std::max(end, event.time);
                }
                dm::setSegmentSettings(root, {std::min<int64_t>(INT32_MAX, end + 1), 0, 0, 0, 0});
                projectSession(app).add(std::make_shared<project::Document>(std::move(root), true));
                reason += "\nThe take is available in Recovered MIDI Take.";
            } catch (const std::exception& recovery) {
                reason += "\nTake recovery failed: ";
                reason += recovery.what();
            }
            throw std::runtime_error(reason);
        }
    });
}

bool prototype_recorded_sequence(ProducerPrototype* state, uint64_t id, PrototypeNote* output,
                                 size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A Sequence event count is required");
        const auto& notes = documentFor(app, id)->segment().notes;
        *count = notes.size();
        if (!output) return;
        if (capacity < notes.size()) throw std::runtime_error("The Sequence event list changed");
        std::ranges::transform(notes, output, [](const auto& entry) {
            return PrototypeNote{entry.note.time, entry.note.duration, entry.track, entry.index,
                                 entry.note.channel, entry.note.pitch, entry.note.velocity};
        });
    });
}

bool prototype_panic(ProducerPrototype* state) {
    return perform(state, [](auto& app) { if (app.audio) app.audio->stop(true); });
}

bool prototype_audition_sequence_key(ProducerPrototype* state, uint32_t channel, uint32_t groups,
                                     uint8_t pitch, int64_t cursor) {
    return perform(state, [&](auto& app) {
        const auto& doc = document(app);
        auto& audio = audioPlayer(app);
        const auto status = audio.stats();
        if (!outputReady(app, status))
            throw std::runtime_error(status.error.empty() ? "Audio output is unavailable" : status.error);
        const auto queries = desktop::softwareDlsQueries(status.sampleRate);
        auto material = desktop::sequenceKeyAudition(doc, catalog(*app.session), channel, groups, pitch, cursor, &queries);
        material.settings.soundFont = app.performance.soundFont;
        material.settings.voiceLimit = app.performance.voiceLimit;
        audio.audition(std::move(material));
    });
}

bool prototype_stop(ProducerPrototype* state) {
    return perform(state, [](auto& app) { if (app.audio) app.audio->stop(); });
}

bool prototype_stop_transport(ProducerPrototype* state, bool stop_followers) {
    return perform(state, [&](auto& app) {
        if (!app.audio) return;
        app.audio->stop(false, stop_followers);
        if (stop_followers)
            for (std::size_t slot = 0; slot < engine::secondarySlotCapacity; ++slot)
                app.audio->stopSecondary(slot);
    });
}

bool prototype_stop_at_boundary(ProducerPrototype* state, uint8_t boundary, bool stop_followers) {
    return perform(state, [&](auto& app) {
        engine::StopMode mode;
        switch (boundary) {
            case PROTOTYPE_STOP_BEAT: mode = engine::StopMode::beat; break;
            case PROTOTYPE_STOP_MEASURE: mode = engine::StopMode::measure; break;
            case PROTOTYPE_STOP_CONFIGURED: mode = engine::StopMode::configured; break;
            default: throw std::runtime_error("Unknown stop boundary");
        }
        if (app.audio) app.audio->stopAt(mode, stop_followers);
    });
}

bool prototype_start_secondary(ProducerPrototype* state, uint64_t id, uint64_t host, size_t slot,
                               const PrototypeSecondaryOptions* options, uint64_t* token) {
    return perform(state, [&](auto& app) {
        if (!options || !token || slot >= engine::secondarySlotCapacity)
            throw std::runtime_error("Invalid Secondary slot");
        auto& audio = audioPlayer(app);
        const auto status = audio.stats();
        if (!outputReady(app, status))
            throw std::runtime_error(status.error.empty() ? "Audio output is unavailable" : status.error);
        const auto doc = documentFor(app, id);
        const auto resolution = doc->segment().resolution;
        const auto source = host && audio.primaryClockRunning() ? documentFor(app, host) : nullptr;
        const auto launch = secondaryLaunchChoice(*options, resolution, source != nullptr,
            source && !dm::markerTimes(source->segment(), dm::MarkerKind::play).empty());
        std::optional<music::Tick> start;
        if (launch.boundary == engine::LaunchBoundary::playMarker) {
            const auto& segment = doc->segment();
            const auto markers = dm::markerTimes(segment, dm::MarkerKind::enter);
            const auto authored = segment.clockLoop
                ? music::TempoMap(segment.tempos).ticks(segment.referenceStart / 10000000.0)
                : segment.playbackMusicStart();
            const auto entry = std::lower_bound(markers.begin(), markers.end(), authored);
            if (entry != markers.end()) start = *entry;
        }
        auto wave = prepareWaveStart(app, *doc, app.waveVariation);
        auto prepared = desktop::prepareSegment(doc->snapshot(), catalog(*app.session), app.performance,
            wave.selection, defaultAudioPath(app), status.sampleRate);
        const auto next = app.nextSecondaryToken++;
        audio.launchSecondary(slot, std::move(prepared.playback), start, launch.boundary, next,
            launch.alignment, options->prepare, secondaryCutOff(*options));
        app.waveStates.insert_or_assign(wave.id, std::move(wave.next));
        app.secondaryStopModes[slot] = launch.stop;
        app.secondaryStopping[slot] = false;
        *token = next;
    });
}

bool prototype_stop_secondary(ProducerPrototype* state, size_t slot, bool immediate) {
    return perform(state, [&](auto& app) {
        if (slot >= engine::secondarySlotCapacity) throw std::runtime_error("Invalid Secondary slot");
        if (!app.audio || (app.secondaryStopping[slot] && !immediate)) return;
        const auto status = app.audio->secondaryStatus(slot);
        const auto mode = status.active && !immediate ? app.secondaryStopModes[slot] : engine::StopMode::immediate;
        app.audio->stopSecondaryAt(slot, mode);
        app.secondaryStopping[slot] = true;
    });
}

bool prototype_secondary_status(ProducerPrototype* state, size_t slot, PrototypeSecondaryStatus* output) {
    return perform(state, [&](auto& app) {
        if (!output || slot >= engine::secondarySlotCapacity)
            throw std::runtime_error("Invalid Secondary status request");
        *output = {};
        if (app.audio) {
            const auto status = app.audio->secondaryStatus(slot);
            *output = {status.launch.token, status.position,
                       status.launch.phase == engine::LaunchPhase::waiting,
                       status.active || status.playing || status.countingIn, app.secondaryStopping[slot]};
        }
    });
}

bool prototype_request_transition(ProducerPrototype* state, const PrototypeTransition* request,
                                  uint64_t* token, bool* appended) {
    return perform(state, [&](auto& app) {
        if (!request || !token || !appended || !app.audio || !app.audio->primaryClockRunning())
            throw std::runtime_error("The source Segment has stopped");
        auto& audio = *app.audio;
        const auto source = documentFor(app, request->source);
        const auto target = documentFor(app, request->destination);
        const auto flags = target->segment().resolution;
        using Boundary = engine::LaunchBoundary;
        constexpr Boundary boundaries[]{Boundary::immediate, Boundary::beat, Boundary::measure,
            Boundary::end, Boundary::playMarker, Boundary::grid, Boundary::immediate, Boundary::queue};
        if (request->boundary >= std::size(boundaries)) throw std::runtime_error("Unknown Transition boundary");
        auto boundary = boundaries[request->boundary];
        std::optional<engine::LaunchAlignment> alignment;
        if (request->boundary == 6) {
            alignment = desktop::segmentLaunchAlignment(flags);
            if (!alignment) {
                boundary = desktop::segmentLaunchBoundary(flags);
                if ((flags & dm::triggerMarker) && !dm::markerTimes(source->segment(), dm::MarkerKind::play).empty())
                    boundary = Boundary::playMarker;
            }
        }
        std::optional<music::Tick> start;
        if (boundary == Boundary::playMarker) {
            if (dm::markerTimes(source->segment(), dm::MarkerKind::play).empty())
                throw std::runtime_error("The playing Segment has no Play Marker in Group 1");
            const auto& destination = target->segment();
            const auto entries = dm::markerTimes(destination, dm::MarkerKind::enter);
            const auto authored = destination.clockLoop
                ? music::TempoMap(destination.tempos).ticks(destination.referenceStart / 10000000.0)
                : destination.playbackMusicStart();
            const auto entry = std::lower_bound(entries.begin(), entries.end(), authored);
            if (entry != entries.end()) start = *entry;
        }
        using Cut = engine::LaunchInvalidation;
        const auto cut = [&] {
            switch (request->invalidation) {
                case 0: return desktop::segmentLaunchInvalidation(flags);
                case 1: return Cut::preserve;
                case 2: return Cut::cutPrimary;
                case 3: return Cut::cutAll;
                default: throw std::runtime_error("Unknown Transition invalidation");
            }
        }();
        const auto rate = audio.stats().sampleRate;
        const auto sources = catalog(*app.session);
        const auto wave = prepareWaveStart(app, *target, app.waveVariation);
        const auto* path = defaultAudioPath(app);
        auto material = desktop::prepareSegment(target->snapshot(), sources, app.performance, wave.selection, path, rate).playback;
        std::optional<engine::SegmentPlayback> bridge;
        if (request->bridge) {
            const auto bridgeDoc = documentFor(app, request->bridge);
            const auto bridgeWave = prepareWaveStart(app, *bridgeDoc, app.waveVariation);
            bridge = desktop::prepareSegment(bridgeDoc->snapshot(),
                                              sources, app.performance, bridgeWave.selection, path, rate).playback;
        }
        const auto next = app.nextTransitionToken++;
        *appended = boundary == Boundary::queue;
        if (*appended) {
            app.primaryQueue.emplace(next, audio.queuePrimary(std::move(material), next, std::move(bridge), cut));
        } else {
            audio.queueTransition(std::move(material), start, boundary, next, std::move(bridge), alignment, cut);
        }
        app.transitionAudioPaths.emplace(next, path ? std::optional(*path) : std::nullopt);
        *token = next;
    });
}

bool prototype_transition_status(ProducerPrototype* state, uint64_t token, uint8_t* phase) {
    return perform(state, [&](auto& app) {
        if (!phase || !app.audio) throw std::runtime_error("No Transition status is available");
        const auto queued = app.primaryQueue.find(token);
        const auto status = queued != app.primaryQueue.end() ? queued->second->status() : app.audio->transitionStatus();
        *phase = static_cast<uint8_t>(status.token == token ? status.phase : engine::LaunchPhase::idle);
        if (const auto path = app.transitionAudioPaths.find(token); path != app.transitionAudioPaths.end()) {
            if (status.token == token && (status.phase == engine::LaunchPhase::bridge || status.phase == engine::LaunchPhase::started))
                app.playingAudioPath = path->second;
            if (status.token != token || status.phase == engine::LaunchPhase::started || status.phase == engine::LaunchPhase::cancelled)
                app.transitionAudioPaths.erase(path);
        }
        if (queued != app.primaryQueue.end() &&
            (status.phase == engine::LaunchPhase::started || status.phase == engine::LaunchPhase::cancelled))
            app.primaryQueue.erase(queued);
    });
}

bool prototype_configure_juce_output(ProducerPrototype* state, int frames, const char* device) {
    return prototype_configure_juce_rate(state, 48000.0, frames, device);
}

bool prototype_configure_juce_rate(ProducerPrototype* state, double rate, int frames, const char* device) {
    return perform(state, [&](auto& app) {
        const auto error = audioPlayer(app).configureOutput(
            rate, frames, device ? std::optional<std::string>(device) : std::nullopt);
        if (!error.empty()) throw std::runtime_error(error);
        app.requestedJuceOutput = device ? device : "";
    });
}

bool prototype_configure_synthesizer(ProducerPrototype* state, unsigned voices, const char* soundfont) {
    return perform(state, [&](auto& app) {
        requirePluginChangesAllowed(app);
        if (voices == 0 || voices > engine::maximumSynthVoices) throw std::runtime_error("Invalid voice limit");
        auto next = soundfont ? desktop::loadSoundFont(requiredPath(soundfont)) : nullptr;
        app.performance.soundFont = std::move(next);
        app.performance.voiceLimit = voices;
    });
}

bool prototype_use_core_midi(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        if (app.audio) throw std::runtime_error("Select the MIDI backend before opening audio");
        if (!engine::MidiDevices::backendAvailable(engine::MidiBackend::coreMidi))
            throw std::runtime_error("Core MIDI is unavailable in this build");
        app.midiBackend = engine::MidiBackend::coreMidi;
    });
}

bool prototype_midi_devices(ProducerPrototype* state, bool output, const char** rows, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("A MIDI device count is required");
        auto& midi = audioPlayer(app).midi();
        if (!rows) app.midiDevices = output ? midi.outputs() : midi.inputs();
        *count = app.midiDevices.size();
        if (!rows) return;
        if (capacity < *count) throw std::runtime_error("The MIDI device list changed");
        for (const auto& item : app.midiDevices) *rows++ = item.name.c_str();
    });
}

bool prototype_configure_midi(ProducerPrototype* state, const char* input, const char* output,
                              bool echo, bool allow_missing) {
    return prototype_configure_midi_io(state, input, output, echo, false, allow_missing);
}

bool prototype_configure_midi_io(ProducerPrototype* state, const char* input, const char* output,
                                 bool echo, bool thru, bool allow_missing) {
    return perform(state, [&](auto& app) {
        auto& midi = audioPlayer(app).midi();
        std::string waitingInput, waitingOutput;
        const auto find = [&](const char* name, const std::vector<engine::MidiDevice>& devices,
                              std::string& waiting) -> std::string {
            if (!name || !*name) return {};
            const auto selected = std::ranges::find(devices, name, &engine::MidiDevice::name);
            if (selected != devices.end()) return selected->id;
            if (!allow_missing) throw std::runtime_error(std::string(name) + " is unavailable");
            waiting = name;
            return {};
        };
        const engine::MidiConfiguration next{
            .inputId = find(input, input ? midi.inputs() : std::vector<engine::MidiDevice>{}, waitingInput),
            .outputId = find(output, output ? midi.outputs() : std::vector<engine::MidiDevice>{}, waitingOutput),
            .echo = echo, .thru = thru};
        if (!midi.configure(next, allow_missing)) throw std::runtime_error(midi.status().error);
        app.waitingMidiInput = std::move(waitingInput);
        app.waitingMidiOutput = std::move(waitingOutput);
    });
}

bool prototype_midi_io_status(ProducerPrototype* state, PrototypeMidiIoStatus* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("A MIDI I/O status output is required");
        *output = {};
        if (!app.audio) return;
        const auto status = app.audio->midi().status();
        *output = {status.received, status.sent, status.ignored, status.inputDrops, status.outputDrops,
                   status.maximumOutputLateness, status.inputConnected, status.outputConnected};
    });
}

bool prototype_poll_midi_connections(ProducerPrototype* state, bool* disconnected, bool* reconnected) {
    return perform(state, [&](auto& app) {
        if (!disconnected || !reconnected) throw std::runtime_error("MIDI connection outputs are required");
        *disconnected = *reconnected = false;
        if (!app.audio) return;
        auto& midi = app.audio->midi();
        const auto previous = midi.status();
        midi.poll();
        const auto next = midi.status();
        *disconnected = previous.disconnects != next.disconnects;
        *reconnected = previous.reconnects != next.reconnects;
        const auto connect = [&](std::string& waiting, bool output) {
            if (waiting.empty()) return;
            const auto devices = output ? midi.outputs() : midi.inputs();
            const auto found = std::ranges::find(devices, waiting, &engine::MidiDevice::name);
            if (found == devices.end()) return;
            if (output ? midi.selectOutput(found->id) : midi.selectInput(found->id)) {
                waiting.clear();
                *reconnected = true;
            }
        };
        connect(app.waitingMidiInput, false);
        connect(app.waitingMidiOutput, true);
        if (*disconnected) app.audio->stop(true);
    });
}

bool prototype_synth_meter(ProducerPrototype* state, PrototypeSynthMeter* target) {
    return perform(state, [&](auto& app) {
        if (!target) throw std::runtime_error("A synth status output is required");
        *target = {};
        if (!app.audio) return;
        const auto audio = app.audio->stats();
        const auto& synth = audio.synth;
        *target = {synth.callbackPercent, synth.peakCallbackPercent, synth.peakCallbackAtSeconds, synth.peakVoicesAtSeconds,
                   audio.sampleRate > 0 ? 1000.0 * synth.outputLatencySamples / audio.sampleRate : 0,
                   synth.loadedPcmBytes, synth.voices, synth.peakVoices};
    });
}

bool prototype_reset_synth_meter(ProducerPrototype* state) {
    return perform(state, [](auto& app) { if (app.audio) app.audio->resetSynthPeaks(); });
}

bool prototype_output_meters(ProducerPrototype* state, PrototypeOutputMeter* rows, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("An output meter count is required");
        if (!rows) {
            if (!app.audio) app.channelMeters.clear();
            else {
                app.channelMeters.resize(engine::OutputStatus::capacity);
                app.channelMeters.resize(app.audio->readOutputStatus(app.channelMeters));
            }
        }
        *count = app.channelMeters.size();
        if (!rows) return;
        if (capacity < *count) throw std::runtime_error("The output meter list changed");
        for (const auto& meter : app.channelMeters) {
            *rows++ = {meter.pchannel, meter.peak, meter.muted, meter.solo, meter.blocked};
        }
    });
}

bool prototype_output_mute(ProducerPrototype* state, uint32_t channel, bool solo) {
    return perform(state, [&](auto& app) {
        if (channel >= 0xfffffffcu) throw std::runtime_error("Choose a valid PChannel");
        auto& audio = audioPlayer(app);
        if (solo) audio.toggleOutputSolo(channel);
        else audio.toggleOutputMute(channel);
    });
}

bool prototype_output_unmute_all(ProducerPrototype* state) {
    return perform(state, [](auto& app) { if (app.audio) app.audio->clearOutputStatus(); });
}

bool prototype_output_all_notes_off(ProducerPrototype* state) {
    return perform(state, [](auto& app) { if (app.audio) app.audio->stop(true, true); });
}

bool prototype_audio_status(ProducerPrototype* state, PrototypeAudioStatus* output) {
    return perform(state, [&](auto& app) {
        if (!output) throw std::runtime_error("An audio status output is required");
        *output = {};
        if (!app.audio) return;
        dispatchScripts(app);
        const auto status = app.audio->stats();
        const auto position = app.audio->transportPosition();
        const bool ready = outputReady(app, status);
        *output = {app.audio->position(), status.callbacks, status.frames, status.nonzeroFrames,
                   status.dlsFrames, status.waveFrames, status.monitorDrops,
                   status.renderDeadlineMisses, status.externalCallbackDrops, status.maximumCallbackSeconds, status.sampleRate,
                   status.lastBlockPeak, status.bufferFrames, ready, ready && app.audio->playing(),
                   position.run, position.loops, position.elapsed, position.offset,
                   position.phase == engine::TransportPhase::ended, status.secondarySampleFrames,
                   app.audio->currentTempo(), app.audio->controlSecondary(), status.waveStreamMisses};
    });
}

bool prototype_score_seconds(ProducerPrototype* state, uint64_t id, int64_t tick, double* seconds) {
    return perform(state, [&](auto& app) {
        if (!seconds) throw std::runtime_error("A score time output is required");
        const auto doc = documentFor(app, id);
        *seconds = music::TempoMap(doc->segment().tempos).seconds(tick);
    });
}

bool prototype_score_ticks(ProducerPrototype* state, uint64_t id, double seconds, int64_t* tick) {
    return perform(state, [&](auto& app) {
        if (!tick || !std::isfinite(seconds)) throw std::runtime_error("Choose a valid score time");
        const auto doc = documentFor(app, id);
        *tick = music::TempoMap(doc->segment().tempos).ticks(seconds);
    });
}

bool prototype_convert_score_clock(ProducerPrototype* state, uint64_t id, int64_t* values, size_t count, bool toTicks) {
    return perform(state, [&](auto& app) {
        if (!values && count) throw std::runtime_error("A score time buffer is required");
        const music::TempoMap tempo(documentFor(app, id)->segment().tempos);
        for (auto& value : std::span(values, count)) value = toTicks ? tempo.ticks(value / 1000.0) : tempo.sample(value, 1000.0);
    });
}

bool prototype_clock_marks(ProducerPrototype* state, uint64_t id, int64_t begin, int64_t end,
                           size_t maximum, PrototypeClockMark* output, size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!maximum || !count) throw std::runtime_error("A clock ruler mark count is required");
        const auto doc = documentFor(app, id);
        const auto& segment = doc->segment();
        const music::TempoMap tempo(segment.tempos);
        const auto first = static_cast<int64_t>(std::ceil(tempo.seconds(std::max<int64_t>(0, begin))));
        const auto last = static_cast<int64_t>(std::floor(tempo.seconds(std::min(end, segment.length))));
        *count = 0;
        if (first > last) return;
        const auto step = std::max<int64_t>(1, static_cast<int64_t>(std::ceil(double(last - first) / maximum)));
        *count = static_cast<size_t>((last - first) / step + 1);
        if (!output) return;
        if (capacity < *count) throw std::runtime_error("The clock ruler mark list changed");
        for (size_t index = 0; index < *count; ++index) {
            const auto seconds = first + static_cast<int64_t>(index) * step;
            output[index] = {tempo.ticks(static_cast<double>(seconds)), seconds};
        }
    });
}

void prototype_enable_callback_profiling(ProducerPrototype* state) {
    if (!state) return;
    state->profileCallbacks = true;
    if (state->audio) state->audio->setCallbackProfiling(true);
}

size_t prototype_callback_timing(ProducerPrototype* state, uint64_t* bucket_counts, size_t capacity) {
    if (!state || !state->audio || !bucket_counts) return 0;
    const auto counts = state->audio->callbackTiming();
    const auto count = std::min(capacity, counts.size());
    std::copy_n(counts.begin(), count, bucket_counts);
    return count;
}

bool prototype_select_midi_input(ProducerPrototype* state, const char* name) {
    return perform(state, [&](auto& app) {
        if (!name) throw std::runtime_error("A MIDI input name is required");
        auto& midi = audioPlayer(app).midi();
        const auto inputs = midi.inputs();
        const auto input = std::ranges::find(inputs, name, &engine::MidiDevice::name);
        if (input == inputs.end()) throw std::runtime_error("MIDI input is unavailable");
        if (!midi.selectInput(input->id)) throw std::runtime_error(midi.status().error);
        app.recordMidiInput = true;
    });
}

bool prototype_select_midi_output(ProducerPrototype* state, const char* name) {
    return perform(state, [&](auto& app) {
        if (!name) throw std::runtime_error("A MIDI output name is required");
        auto& midi = audioPlayer(app).midi();
        const auto outputs = midi.outputs();
        const auto output = std::ranges::find(outputs, name, &engine::MidiDevice::name);
        if (output == outputs.end()) throw std::runtime_error("MIDI output is unavailable");
        if (!midi.selectOutput(output->id)) throw std::runtime_error(midi.status().error);
    });
}

size_t prototype_drain_midi_input(ProducerPrototype* state, PrototypeMidiEvent* events, size_t capacity) {
    size_t count = 0;
    if (!events) return count;
    perform(state, [&](auto& app) {
        if (!app.audio) return;
        for (const auto& entry : app.audio->midi().drainCapture()) {
            if (entry.kind != engine::MidiCapture::Kind::message || count == capacity) continue;
            const auto& message = entry.message;
            events[count++] = {entry.time, message.channel, message.status, message.data1, message.data2};
        }
    });
    return count;
}

bool prototype_arm_midi_capture(ProducerPrototype* state, const char* path) {
    return perform(state, [&](auto& app) {
        if (!path || !*path) throw std::runtime_error("A MIDI export destination is required");
        if (app.midiCapture) throw std::runtime_error("MIDI capture is already armed");
        validateOutputPath(app, path);
        auto& audio = audioPlayer(app);
        const auto status = audio.stats();
        if (!outputReady(app, status)) throw std::runtime_error("Audio output is unavailable");
        auto capture = std::make_unique<desktop::MidiPerformanceCapture>(path, status.sampleRate, false);
        if (!audio.setMidiPerformanceCapture(capture.get(), status.sampleRate))
            throw std::runtime_error("Cannot arm MIDI capture");
        app.midiCapture = std::move(capture);
        app.midiCapturePath = path;
    });
}

bool prototype_finish_midi_capture(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        using Stage = desktop::MidiPerformanceCapture::Stage;
        if (!app.midiCapture || !app.audio) throw std::runtime_error("MIDI capture is not armed");
        app.audio->setMidiPerformanceCapture(nullptr);
        auto capture = std::move(app.midiCapture);
        capture->finish();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (capture->stage() == Stage::finishing || capture->stage() == Stage::publishing) {
            if (std::chrono::steady_clock::now() >= deadline) throw std::runtime_error("MIDI capture timed out");
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (capture->stage() != Stage::succeeded) {
            capture->rethrowFailure();
            throw std::runtime_error("MIDI capture did not publish an SMF");
        }
    });
}

namespace {
void armWaveCapture(ProducerPrototype& app, const std::filesystem::path& path,
                    std::optional<engine::FileOutputLayout> layout = {}) {
    if (app.waveCapture) throw std::runtime_error("WAV capture is already armed");
    std::vector<std::filesystem::path> destinations{path};
    if (layout) {
        if (!layout->issue.empty()) throw std::runtime_error(layout->issue);
        if (!layout->buffers) throw std::runtime_error("The AudioPath has no FileOutput effects");
        for (size_t index = 1; index < layout->buffers; ++index)
            destinations.push_back(path.parent_path() / (path.stem().string() + std::to_string(index) + path.extension().string()));
    }
    for (const auto& destination : destinations) {
        validateOutputPath(app, destination);
        if (layout && std::filesystem::exists(std::filesystem::symlink_status(destination)))
            throw std::runtime_error("FileOutput destination already exists: " + destination.filename().string());
    }
    auto& audio = audioPlayer(app);
    const auto status = audio.stats();
    if (!outputReady(app, status)) throw std::runtime_error("No active audio output for WAV capture");
    auto capture = std::make_unique<desktop::WaveCapture>(std::move(destinations), status.sampleRate,
        layout ? std::optional(layout->pathKey) : std::nullopt);
    if (!audio.setOutputCapture(capture.get(), status.sampleRate))
        throw std::runtime_error("The audio output changed before WAV capture");
    app.waveCapture = std::move(capture);
}
}

bool prototype_arm_wave_capture(ProducerPrototype* state, const char* path) {
    return perform(state, [&](auto& app) { armWaveCapture(app, requiredPath(path)); });
}

bool prototype_arm_file_output(ProducerPrototype* state, uint64_t id, const char* path) {
    return perform(state, [&](auto& app) {
        const auto destination = requiredPath(path);
        auto& audio = audioPlayer(app);
        auto layout = audio.playingFileOutput();
        if (!layout) {
            const auto doc = id ? documentFor(app, id) : nullptr;
            const auto* source = doc ? dm::enabledEmbeddedAudioPath(doc->root()) : nullptr;
            if (!source) source = defaultAudioPath(app);
            if (source) {
                std::vector<std::string> notices;
                if (const auto plan = desktop::prepareAudioPath(*source, notices)) layout = plan->fileOutput;
            }
        }
        if (!layout || !layout->configured()) throw std::runtime_error("The AudioPath has no FileOutput effects");
        armWaveCapture(app, destination, layout);
    });
}

bool prototype_finish_wave_capture(ProducerPrototype* state) {
    return perform(state, [&](auto& app) {
        using namespace std::chrono_literals;
        using Stage = desktop::WaveCapture::Stage;
        if (!app.waveCapture || !app.audio) throw std::runtime_error("WAV capture is not armed");
        app.audio->setOutputCapture(nullptr);
        auto capture = std::move(app.waveCapture);
        capture->finish();
        const auto deadline = std::chrono::steady_clock::now() + 3s;
        while (capture->stage() == Stage::finishing || capture->stage() == Stage::publishing) {
            if (std::chrono::steady_clock::now() >= deadline)
                throw std::runtime_error("Timed out while finalizing WAV capture");
            std::this_thread::sleep_for(10ms);
        }
        capture->rethrowFailure();
        if (capture->stage() != Stage::succeeded)
            throw std::runtime_error("WAV capture ended before it could be saved");
    });
}

bool prototype_end_capture(ProducerPrototype* state, bool wave, bool cancel) {
    return perform(state, [&](auto& app) {
        if (wave && app.waveCapture) {
            if (cancel) {
                if (app.waveCapture->cancel()) app.audio->setOutputCapture(nullptr);
            } else {
                app.audio->setOutputCapture(nullptr);
                app.waveCapture->finish();
            }
        } else if (!wave && app.midiCapture) {
            if (cancel) {
                if (app.midiCapture->cancel()) app.audio->setMidiPerformanceCapture(nullptr);
            } else {
                app.audio->setMidiPerformanceCapture(nullptr);
                app.midiCapture->finish();
            }
        }
    });
}

bool prototype_poll_capture(ProducerPrototype* state, bool wave, uint8_t* phase) {
    return perform(state, [&](auto& app) {
        if (!phase) throw std::runtime_error("A capture status output is required");
        *phase = PROTOTYPE_CAPTURE_IDLE;
        const auto terminal = [&](auto& capture, auto stage, auto detach) {
            using Stage = decltype(stage);
            if (stage != Stage::succeeded && stage != Stage::cancelled && stage != Stage::failed) {
                *phase = PROTOTYPE_CAPTURE_FINALIZING;
                return;
            }
            detach();
            auto completed = std::move(capture);
            if (stage == Stage::failed) {
                completed->rethrowFailure();
                throw std::runtime_error("The performance capture could not be saved");
            }
            *phase = stage == Stage::succeeded ? PROTOTYPE_CAPTURE_SAVED : PROTOTYPE_CAPTURE_CANCELLED;
        };
        if (wave && app.waveCapture) {
            const auto stage = app.waveCapture->stage();
            if (stage == desktop::WaveCapture::Stage::recording)
                *phase = PROTOTYPE_CAPTURE_RECORDING;
            else terminal(app.waveCapture, stage, [&] { app.audio->setOutputCapture(nullptr); });
        } else if (!wave && app.midiCapture) {
            using Stage = desktop::MidiPerformanceCapture::Stage;
            const auto stage = app.midiCapture->stage();
            if (stage == Stage::armed) *phase = PROTOTYPE_CAPTURE_ARMED;
            else if (stage == Stage::recording) *phase = PROTOTYPE_CAPTURE_RECORDING;
            else terminal(app.midiCapture, stage, [&] { app.audio->setMidiPerformanceCapture(nullptr); });
        }
    });
}

bool prototype_begin_audio_export(ProducerPrototype* state, uint64_t id, const char* path,
                                  int64_t begin, int64_t end, double rate) {
    return perform(state, [&](auto& app) {
        if (app.audioExport || app.pendingAudioExport) throw std::runtime_error("An audio export is in progress");
        const auto source = documentFor(app, id);
        if (begin < 0 || end <= begin || end > source->segment().length)
            throw std::runtime_error("Export range must be inside the Segment");
        if (rate != 44100 && rate != 48000 && rate != 96000)
            throw std::runtime_error("Unsupported audio export sample rate");
        const auto destination = requiredPath(path);
        validateOutputPath(app, destination);
        auto request = desktop::AudioExportRequest{
            source->snapshot(), catalog(*app.session), begin, end, rate, destination, waveForExport(app, *source)};
        if (const auto* audioPath = defaultAudioPath(app)) request.defaultAudioPath = *audioPath;
        request.soundFont = app.performance.soundFont;
        if (app.plugins) {
            app.plugins->poll(projectSession(app));
            app.exportInstruments = app.plugins->prepareOffline(rate);
        }
        app.pendingAudioExportCancelled = false;
        if (app.exportInstruments) app.pendingAudioExport = std::move(request);
        else app.audioExport = std::make_unique<desktop::AudioExportJob>(std::move(request));
        app.audioExportDestination = destination;
    });
}

bool prototype_cancel_audio_export(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        if (app.pendingAudioExport) {
            app.pendingAudioExport.reset();
            app.exportInstruments.reset();
            app.pendingAudioExportCancelled = true;
        } else if (app.audioExport) app.audioExport->cancel();
    });
}

bool prototype_poll_audio_export(ProducerPrototype* state, uint8_t* phase, double* fraction) {
    return perform(state, [&](auto& app) {
        if (!phase || !fraction) throw std::runtime_error("Audio export status outputs are required");
        *phase = 0;
        *fraction = 0;
        using Stage = desktop::AudioExportJob::Stage;
        if (std::exchange(app.pendingAudioExportCancelled, false)) {
            *phase = static_cast<uint8_t>(Stage::cancelled) + 1;
            return;
        }
        if (app.pendingAudioExport) {
            if (!PrototypePluginProject::loadFinished(*app.exportInstruments)) {
                *phase = static_cast<uint8_t>(Stage::preparing) + 1;
                return;
            }
            auto instruments = std::exchange(app.exportInstruments, {});
            auto request = std::move(*app.pendingAudioExport);
            app.pendingAudioExport.reset();
            request.instruments = PrototypePluginProject::offlineRack(*instruments);
            app.audioExport = std::make_unique<desktop::AudioExportJob>(std::move(request));
        }
        if (!app.audioExport) return;
        const auto stage = app.audioExport->stage();
        *phase = static_cast<uint8_t>(stage) + 1;
        *fraction = app.audioExport->fraction();
        if (stage == Stage::succeeded || stage == Stage::cancelled || stage == Stage::failed) {
            auto completed = std::move(app.audioExport);
            if (stage == Stage::failed) {
                completed->rethrowFailure();
                throw std::runtime_error("The audio export could not be saved");
            }
        }
    });
}

namespace {
struct ExternalOutputFormat {
    double sampleRate;
    int maximumFrames;
    const char* device;
};

PrototypeExternalOutput* createExternalOutput(ProducerPrototype* state,
                                              std::optional<ExternalOutputFormat> format) {
    std::unique_ptr<PrototypeExternalOutput> output;
    if (!perform(state, [&](auto& app) {
            if (app.externalAudio) throw std::runtime_error("Close the current external audio output first");
            if (!app.juce) app.juce.emplace();
            auto audio = std::make_shared<engine::AudioPlayer>(engine::AudioPlayer::OutputBackend::external, app.midiBackend);
            audio->setCallbackProfiling(app.profileCallbacks);
            if (format) {
                if (!format->device) throw std::runtime_error("An audio output name is required");
                if (const auto error = audio->prepareExternalOutput(format->sampleRate, format->maximumFrames, format->device);
                    !error.empty())
                    throw std::runtime_error(error);
            }
            output = std::make_unique<PrototypeExternalOutput>(PrototypeExternalOutput{audio});
            if (app.audio) app.audio->stop(true);
            app.audio = std::move(audio);
            app.externalAudio = true;
        })) {
        return nullptr;
    }
    return output.release();
}
}

PrototypeExternalOutput* prototype_open_external_output(
    ProducerPrototype* state, double sample_rate, int maximum_frames, const char* device) {
    return createExternalOutput(state, ExternalOutputFormat{sample_rate, maximum_frames, device});
}

PrototypeExternalOutput* prototype_create_external_output(ProducerPrototype* state) {
    return createExternalOutput(state, std::nullopt);
}

void prototype_suspend_external_output(PrototypeExternalOutput* output) {
    if (output) output->audio->stopExternalOutput();
}

bool prototype_prepare_external_output(ProducerPrototype* state, PrototypeExternalOutput* output,
                                       double sample_rate, int maximum_frames, const char* device) {
    return perform(state, [&](auto& app) {
        if (!device || !output || !app.externalAudio || app.audio != output->audio)
            throw std::runtime_error("An open external player and an audio output name are required");
        if (const auto failure = app.audio->prepareExternalOutput(sample_rate, maximum_frames, device); !failure.empty())
            throw std::runtime_error(failure);
    });
}

void prototype_close_external_output(ProducerPrototype* state) {
    if (state && state->externalAudio) {
        // The rack borrows the player and closes its native editors during destruction.
        state->plugins.reset();
        state->audio->stopExternalOutput();
        state->audio.reset();
        state->externalAudio = false;
    }
}

void prototype_destroy_external_output(PrototypeExternalOutput* output) {
    delete output;
}

void prototype_render_external_output(
    const PrototypeExternalOutput* output, float* left, float* right, int frames, double playback_lead_seconds) {
    prototype_render_external_output_at(output, left, right, frames, playback_lead_seconds, 0);
}

void prototype_render_external_output_at(
    const PrototypeExternalOutput* output, float* left, float* right, int frames,
    double playback_lead_seconds, double output_host_seconds) {
    if (!output) return;
    float* channels[]{left, right};
    output->audio->renderExternalOutput(channels, right ? 2 : 1, frames, playback_lead_seconds, output_host_seconds);
}

namespace {
class ProbePlayHead final : public juce::AudioPlayHead {
public:
    int64_t frame = 0;
    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo position;
        position.setIsPlaying(true);
        position.setTimeInSamples(frame);
        position.setTimeInSeconds(static_cast<double>(frame) / 48000.0);
        position.setBpm(120.0);
        position.setPpqPosition(static_cast<double>(frame) / 24000.0);
        position.setTimeSignature(TimeSignature{4, 4});
        return position;
    }
};

class PluginProbe final : private juce::Timer {
public:
    juce::AudioPluginFormatManager formats;
    std::string result;

    ~PluginProbe() override { close(); }

    void start(std::unique_ptr<juce::AudioPluginInstance> instance,
               std::optional<juce::MemoryBlock> savedState) {
        plugin = std::move(instance);
        plugin->setPlayHead(&playHead);
        plugin->setNonRealtime(true);
        plugin->setRateAndBufferSizeDetails(48000.0, 256);
        plugin->prepareToPlay(48000.0, 256);
        prepared = true;
        if (!savedState) {
            savedState.emplace();
            plugin->getStateInformation(*savedState);
        }
        stateBytes = savedState->getSize();
        plugin->setStateInformation(savedState->getData(), static_cast<int>(stateBytes));
        const int outputs = plugin->getTotalNumOutputChannels();
        if (outputs < 1) throw std::runtime_error("Plugin has no audio output");
        buffer.setSize(std::max(plugin->getTotalNumInputChannels(), outputs), 256);
        // Let sample loaders and the plug-in's host messages run between warm-up blocks.
        startTimer(4);
    }

private:
    ProbePlayHead playHead;
    std::unique_ptr<juce::AudioPluginInstance> plugin;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer midi;
    std::size_t stateBytes = 0;
    int warmBlocks = 255;
    bool prepared = false;

    void process() {
        buffer.clear();
        plugin->processBlock(buffer, midi);
        playHead.frame += buffer.getNumSamples();
        midi.clear();
    }

    void timerCallback() override {
        try {
            if (warmBlocks > 0) {
                process();
                --warmBlocks;
                return;
            }
            float peak = 0;
            const int outputs = plugin->getTotalNumOutputChannels();
            for (int block = 0; block < 250; ++block) {
                if (block == 24) midi.addEvent(juce::MidiMessage::noteOn(1, 60, juce::uint8{96}), 0);
                if (block == 132) midi.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
                process();
                for (int channel = 0; channel < outputs; ++channel)
                    peak = std::max(peak, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));
            }
            result = plugin->getName().toStdString() + ": " + std::to_string(stateBytes)
                   + " state bytes, peak " + std::to_string(peak);
        } catch (const std::exception& failure) {
            result = std::string("Plugin test failed: ") + failure.what();
        }
        close();
    }

    void close() {
        stopTimer();
        if (!plugin) return;
        if (prepared) plugin->releaseResources();
        plugin->setPlayHead(nullptr);
        plugin.reset();
    }
};
}

bool prototype_probe_plugin(ProducerPrototype* state, const char* identifier, const char* state_file) {
    return perform(state, [&](auto& app) {
        if (!identifier || !*identifier) throw std::runtime_error("A plugin identifier is required");
        if (!app.juce) app.juce.emplace();
        std::optional<juce::MemoryBlock> savedState;
        if (state_file) {
            savedState.emplace();
            if (!juce::File(state_file).loadFileAsData(*savedState))
                throw std::runtime_error("Cannot read the plugin state file");
        }
        auto probe = std::make_shared<PluginProbe>();
        juce::addHeadlessDefaultFormatsToManager(probe->formats);
        juce::OwnedArray<juce::PluginDescription> descriptions;
        for (auto* format : probe->formats.getFormats()) {
            if (format->fileMightContainThisPluginType(identifier))
                format->findAllTypesForFile(descriptions, identifier);
            if (!descriptions.isEmpty()) break;
        }
        if (descriptions.isEmpty()) throw std::runtime_error("No supported audio plugin was found");

        app.pluginProbe = probe;
        probe->formats.createPluginInstanceAsync(*descriptions.getFirst(), 48000.0, 256,
            [probe, savedState=std::move(savedState)](std::unique_ptr<juce::AudioPluginInstance> instance,
                                                      const juce::String& error) mutable {
                try {
                    if (!instance) throw std::runtime_error(error.toStdString());
                    probe->start(std::move(instance), std::move(savedState));
                } catch (const std::exception& failure) {
                    probe->result = std::string("Plugin test failed: ") + failure.what();
                }
            });
    });
}

const char* prototype_plugin_result(const ProducerPrototype* state) {
    if (!state || !state->pluginProbe || state->pluginProbe->result.empty()) return nullptr;
    return state->pluginProbe->result.c_str();
}

bool prototype_plugin_instruments(ProducerPrototype* state, bool installed, PrototypeInstrument* rows,
                                  size_t capacity, size_t* count) {
    return perform(state, [&](auto& app) {
        if (!count) throw std::runtime_error("An instrument count is required");
        auto& plugins = projectPlugins(app);
        *count = installed ? plugins.installed.size() : plugins.assignments.size();
        if (!rows) return;
        if (capacity < *count) throw std::runtime_error("The instrument list changed");
        app.pluginLabels.clear();
        app.pluginLabels.reserve(*count);
        const auto append = [&](uint32_t channel, const auto& item, bool ready, bool editor, std::string problem) {
            const auto& label = app.pluginLabels.emplace_back(std::array{
                item.name.toStdString(), item.pluginFormatName.toStdString(), std::move(problem)});
            *rows++ = {channel, ready, editor, label[0].c_str(), label[1].c_str(), label[2].c_str()};
        };
        if (installed) {
            for (const auto& item : plugins.installed) append(0, item, true, false, {});
        } else {
            for (const auto& [channel, assignment] : plugins.assignments) {
                const auto voice = plugins.voices.find(channel);
                const auto problem = plugins.failures.find(channel);
                const auto ready = voice != plugins.voices.end();
                append(channel, assignment.description, ready, ready,
                       problem == plugins.failures.end() ? std::string{} : problem->second);
            }
        }
    });
}

bool prototype_plugin_scan(ProducerPrototype* state) {
    return perform(state, [&](auto& app) {
        requirePluginChangesAllowed(app);
        projectPlugins(app).scan();
    });
}

bool prototype_plugin_assign(ProducerPrototype* state, uint32_t channel, size_t instrument) {
    return perform(state, [&](auto& app) {
        requirePluginChangesAllowed(app);
        projectPlugins(app).assign(channel, instrument);
    });
}

bool prototype_plugin_remove(ProducerPrototype* state, uint32_t channel) {
    return perform(state, [&](auto& app) {
        requirePluginChangesAllowed(app);
        projectPlugins(app).remove(projectSession(app), channel);
    });
}

bool prototype_plugin_edit(ProducerPrototype* state, uint32_t channel) {
    return prototype_plugin_edit_with_focus(state, channel, nullptr, nullptr);
}

bool prototype_plugin_edit_with_focus(ProducerPrototype* state, uint32_t channel, void (*return_focus)(void*), void* context) {
    return perform(state, [&](auto& app) { projectPlugins(app).edit(channel, return_focus, context); });
}

bool prototype_plugin_status(ProducerPrototype* state, bool* pending, const char** status) {
    return perform(state, [&](auto& app) {
        if (!pending || !status) throw std::runtime_error("Instrument status outputs are required");
        *pending = false;
        *status = nullptr;
        if (!app.plugins) return;
        app.plugins->poll(projectSession(app));
        *pending = app.plugins->pending();
        *status = app.plugins->status.c_str();
    });
}

bool prototype_plugin_use_cli_loading(ProducerPrototype* state) {
    return perform(state, [](auto& app) {
        if (app.session) throw std::runtime_error("Select CLI instrument loading before opening a Project");
        app.pluginCliLoading = true;
    });
}

bool prototype_export_wave(ProducerPrototype* state, const char* path, int64_t begin, int64_t end, double sample_rate) {
    return perform(state, [&](auto& app) {
        if (!path || !*path) throw std::runtime_error("An export destination is required");
        auto& doc = document(app);
        if (begin < 0 || end <= begin || end > doc.segment().length)
            throw std::runtime_error("Invalid export range");
        auto request = desktop::AudioExportRequest{
            doc.snapshot(), catalog(*app.session), begin, end, sample_rate, path, waveForExport(app, doc)};
        if (const auto* audioPath = defaultAudioPath(app)) request.defaultAudioPath = *audioPath;
        request.soundFont = app.performance.soundFont;
        if (app.plugins) {
            app.plugins->poll(projectSession(app));
            if (auto instruments = app.plugins->prepareOffline(sample_rate, true)) {
                request.instruments = PrototypePluginProject::offlineRack(*instruments);
            }
        }
        if (!desktop::exportAudio(request))
            throw std::runtime_error("Wave export was canceled");
    });
}
