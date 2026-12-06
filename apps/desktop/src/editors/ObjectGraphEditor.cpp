#include "ObjectGraphEditor.h"
#include "FilePropertyValues.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/NativeAppKitWindow.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ProducerText.h"
#include "../appearance/PropertyFrame.h"
#include "ContainerFilesWindow.h"
#include "NativeFileProperties.h"
#include "../appearance/TextEntryContent.h"

#include <producer/formats/container.h>
#include <producer/project/container_resolver.h>
#include <producer/project/references.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <stdexcept>
#include <tuple>

namespace dm=producer::formats::directmusic;
namespace project=producer::project;
namespace {
constexpr int containerRowHeight = 24;

std::vector<project::DocumentSnapshot> snapshots(const ObjectGraphEditor::Documents& documents) {
    std::vector<project::DocumentSnapshot> result;
    for(const auto& document:documents)result.push_back(document->snapshot());
    return result;
}

juce::String containedName(const dm::ContainedObject& item) {
    if(item.payload)return dm::documentName(*item.payload);
    if(item.reference){
        if(!item.reference->name.empty())return item.reference->name;
        if(!item.reference->filename.empty())return item.reference->filename;
    }
    return item.alias.empty()?juce::String("(unnamed)"):juce::String(item.alias);
}


class ContainerFilesDraft final {
public:
    struct Row {
        std::size_t index, size;
        juce::String name, type, label;
    };
    using Selection = std::array<std::vector<std::size_t>, 3>;
    using Chunk = producer::formats::Chunk;

    ContainerFilesDraft(const Chunk& content, std::shared_ptr<project::Document> owner, ObjectGraphEditor::Documents choices)
        : original_(content), draft_(content), owner_(std::move(owner)) {
        for (auto& doc : choices) {
            if (doc == owner_ || doc->kind() == dm::Kind::project || doc->kind() == dm::Kind::unknown) continue;
            const auto size = doc->bytes().size();
            choices_.push_back({std::move(doc), size});
        }
    }

    const Chunk& result() const { return draft_; }
    std::optional<std::size_t> lastAdded() const { return lastAdded_; }
    bool allowsReferences() const { return owner_->kind() != dm::Kind::segment; }

    void reset() {
        draft_ = original_;
        lastAdded_.reset();
    }

    std::optional<Selection> add(bool reference, const Selection& selected) {
        if (reference && !allowsReferences()) return std::nullopt;
        auto next = draft_;
        std::vector<std::size_t> added;
        for (const auto index : selected[0]) {
            if (!project::containsContainerDocument(next, *choices_[index].doc, reference, owner_->kind() == dm::Kind::script))
                added.push_back(project::addContainerDesignLink(next, *owner_, *choices_[index].doc, reference));
        }
        if (added.empty()) return std::nullopt;
        draft_ = std::move(next);
        lastAdded_ = added.back();
        if (owner_->kind() != dm::Kind::container) return Selection{};
        return reference ? Selection{{{}, selected[1], std::move(added)}} : Selection{{{}, std::move(added), selected[2]}};
    }

    void remove(std::vector<std::size_t> selected) {
        std::sort(selected.rbegin(), selected.rend());
        for (const auto index : selected) {
            dm::removeContainedObject(draft_, index);
            if (lastAdded_ == index) lastAdded_.reset();
            else if (lastAdded_ && index < *lastAdded_) --*lastAdded_;
        }
    }

    std::array<bool, 4> availableActions(const Selection& selected) const {
        const auto canAdd = [&](bool reference) {
            return std::ranges::any_of(selected[0], [&](auto index) {
                return !project::containsContainerDocument(draft_, *choices_[index].doc, reference, owner_->kind() == dm::Kind::script);
            });
        };
        return {canAdd(false), !selected[1].empty(), allowsReferences() && canAdd(true),
            allowsReferences() && !selected[2].empty()};
    }

    std::array<std::vector<Row>, 3> rows(int sort) const {
        std::array<std::vector<Row>, 3> result;
        const auto view = dm::inspectContainer(draft_);
        const bool standalone = owner_->kind() == dm::Kind::container;
        for (std::size_t i = 0; i < choices_.size(); ++i) {
            const auto& source = *choices_[i].doc;
            if (standalone && std::ranges::any_of(view.objects, [&](const auto& item) {
                return project::containerObjectMatchesDocument(item, source);
            })) continue;
            const auto filename = documentDesignFileName(source);
            const juce::String extension = juce::String(std::filesystem::path(filename).extension().string()).toLowerCase();
            result[0].push_back({i, choices_[i].size, filename, extension, filename});
        }
        for (std::size_t i = 0; i < view.objects.size(); ++i) {
            const auto& item = view.objects[i];
            const auto name = containedName(item);
            const juce::String type = dm::kindName(item.type);
            const auto id = item.reference ? item.reference->identity : dm::objectIdentity(*item.payload);
            const auto source = std::ranges::find_if(choices_, [&](const auto& choice) {
                return id ? dm::objectIdentity(choice.doc->root()) == id
                          : standalone && project::containerObjectMatchesDocument(item, *choice.doc);
            });
            const auto size = item.payload ? item.payload->encode().size() : source != choices_.end() ? source->size : 0;
            auto display = name;
            if (standalone && item.reference) {
                if (!item.reference->filename.empty())
                    display = juce::String(item.reference->filename).replaceCharacter('\\', '/').fromLastOccurrenceOf("/", false, false);
                else if (source != choices_.end()) display = documentDesignFileName(*source->doc);
            }
            const auto label = item.alias.empty() || juce::String(item.alias) == name ? display : juce::String(item.alias) + " — " + display;
            result[item.referenceAtRuntime ? 2 : 1].push_back({i, size, name, type, label});
        }
        for (auto& list : result) {
            std::stable_sort(list.begin(), list.end(), [sort](const auto& a, const auto& b) {
                if (sort == 3 && a.size != b.size) return a.size < b.size;
                if (sort == 2 && a.type != b.type) return a.type < b.type;
                return a.name.compareNatural(b.name) < 0;
            });
        }
        return result;
    }

private:
    struct Choice { std::shared_ptr<project::Document> doc; std::size_t size; };
    const Chunk original_;
    Chunk draft_;
    std::shared_ptr<project::Document> owner_;
    std::optional<std::size_t> lastAdded_;
    std::vector<Choice> choices_;
};

}

namespace desktop {
class ContainerFilesSession final {
public:
    using Window = desktop::ContainerFilesWindow;

    ContainerFilesSession(std::shared_ptr<ContainerFilesDraft> draft, std::string title)
        : draft_(std::move(draft)),
          window_(std::move(title), draft_->allowsReferences(), [this] { sync(); },
              [this](auto action) { apply(action); }, [this](int sort) { sort_ = sort + 1; refresh(); }) {
        refresh();
    }

    bool show(void* anchor, std::function<void(bool)> complete) {
        if (NativeAppKitWindow::viewBlockedByModal(anchor)) return false;
        const auto area = desktop::NativeAppKitWindow::centredContentBounds(anchor, {Window::width, Window::height});
        return window_.show(anchor, area, std::move(complete));
    }

private:
    void sync() { window_.setAvailableActions(draft_->availableActions(window_.selection())); }

    void refresh(const ContainerFilesDraft::Selection& selected = {}) {
        Window::Rows rows;
        auto contents = draft_->rows(sort_);
        for (std::size_t i = 0; i < rows.size(); ++i) {
            rows[i].reserve(contents[i].size());
            for (const auto& row : contents[i]) rows[i].push_back({row.index, row.label.toStdString()});
        }
        window_.setRows(std::move(rows), selected);
        window_.setNotice({});
        sync();
    }

    void apply(Window::Action action) {
        try {
            const auto selected = window_.selection();
            if (action == Window::addEmbed || action == Window::addReference) {
                if (const auto next = draft_->add(action == Window::addReference, selected)) refresh(*next);
            } else {
                if (action == Window::reset) draft_->reset();
                else draft_->remove(selected[action == Window::removeEmbed ? Window::embedded : Window::referenced]);
                refresh();
            }
        } catch (const std::exception& error) {
            window_.setNotice(error.what());
        }
    }

    std::shared_ptr<ContainerFilesDraft> draft_;
    int sort_ = 1;
    Window window_;
};
}

class ObjectGraphEditor::Controls final {
    using Rect = desktop::sequence::Rect;
    using Window = desktop::NativeAppKitWindow;
    enum Button : std::size_t { add, properties, remove, embed, resolve, play, assign, locate, exportFile, noLoads, buttonCount };

public:
    explicit Controls(ObjectGraphEditor& owner) : owner_(owner) {}

    void setActive(bool active) {
        if (active_ == active) return;
        active_ = active;
        present();
    }

    bool attached() const { return surface_.attached(); }
    bool focusName() { return owner_.valid_ && name_.attached() && name_.focus(); }

    void updateName() {
        if (!owner_.valid_ || !name_.focused()) name_.setText(owner_.nameText_);
        name_.setEnabled(owner_.valid_);
    }

    void updateActions(bool row, bool link, bool segment) {
        enabled_ = {owner_.valid_, row, row, link, row, segment && owner_.alias_.isNotEmpty() && bool(owner_.playAlias),
            owner_.valid_ && bool(owner_.assignToPrimary), row && bool(owner_.locateObject),
            owner_.valid_ && bool(owner_.exportContainer), owner_.valid_};
    }

    Rect layout(int width, int height) {
        bounds_ = {0, 0, static_cast<float>(width), static_cast<float>(height)};
        frames_ = {};
        auto body = bounds_.reduced(8);
        auto top = body.removeFromTop(28);
        if (owner_.isRootEditor()) frames_[assign] = top.removeFromRight(132).reduced(2);
        frames_[noLoads] = top.removeFromRight(86).reduced(2);
        if (owner_.exportContainer) frames_[exportFile] = top.removeFromRight(128).reduced(2);
        nameFrame_ = top.reduced(2);
        noticeFrame_ = body.removeFromBottom(23);
        auto buttonRow = body.removeFromBottom(29);
        for (const auto& [button, extent] : bottomButtons)
            frames_[button] = buttonRow.removeFromLeft(extent).reduced(2);
        return body.reduced(2);
    }

    void present() {
        auto* host = owner_.directEditorView_;
        if (!Window::viewIsShowing(host) || bounds_.empty()) {
            buttons_.detach();
            name_.detach(false);
            surface_.detach();
            return;
        }
        surface_.attach(host, bounds_);
        if (active_ && !nameFrame_.empty())
            name_.attach(host, nameFrame_, nameFrame_.intersect(bounds_), desktop::ClassicTextInput::Host::peer);
        else
            name_.detach(false);

        std::array<desktop::AppKitControlButtons::Placement, buttonCount> placements{};
        std::vector<std::pair<Rect, void*>> keys;
        for (std::size_t index = 0; index < frames_.size(); ++index) {
            const auto clip = frames_[index].intersect(bounds_);
            placements[index] = {frames_[index], clip, enabled_[index]};
            if (!clip.empty()) keys.emplace_back(frames_[index], buttons_.nativeButton(index));
        }
        if (name_.attached()) keys.emplace_back(nameFrame_, name_.accessibilityHandle());
        if (owner_.nativeObjectsHost_)
            keys.emplace_back(owner_.objectListBounds_, owner_.nativeObjects_->nativeView());
        buttons_.setChecked(noLoads, owner_.noLoads_);
        buttons_.attachInView(host, placements);
        buttons_.setStatusText(host, noticeFrame_, owner_.notice_);
        std::ranges::sort(keys, {}, [](const auto& item) { return std::tuple{item.first.y, item.first.x}; });
        std::vector<void*> keyOrder;
        keyOrder.reserve(keys.size());
        for (const auto& [frame, view] : keys) keyOrder.push_back(view);
        Window::connectKeyViews(keyOrder);
        surface_.invalidate(bounds_);
    }

private:
    static constexpr std::pair<Button, float> bottomButtons[]{
        {add, 132}, {properties, 90}, {remove, 72}, {embed, 94}, {resolve, 64}, {play, 76}, {locate, 106}};
    const std::array<std::string, buttonCount> labels_{"Add/Remove Files...", "Properties...", "Remove",
        "Embed Copy", "Resolve", "Play Alias", "Assign to Primary", "Locate in Tree", "Export Runtime...", "No Loads"};

    ObjectGraphEditor& owner_;
    Rect bounds_{}, nameFrame_{}, noticeFrame_{};
    std::array<Rect, buttonCount> frames_{};
    std::array<bool, buttonCount> enabled_{};
    bool active_ = false;

    desktop::sequence::View surface_{[this](auto& painter) { paint(painter); },
        {"Container Designer controls unavailable", {}, false,
            "PRODUCER_CONTAINER_DESIGNER_SURFACE_FAILURE", "Container Designer controls"}};
    desktop::ClassicTextInput name_{"Container Name", {}, {
        .submit = [this](std::string name) { owner_.rename(juce::String(name)); },
        .cancel = [this](bool restore) { if (restore) name_.setText(owner_.nameText_); },
        .tab = [this](bool backwards) { Window::focusSiblingView(name_.accessibilityHandle(), backwards); }},
        {.textInset = {4, 0}, .editingInset = {3, 2}, .focusedOutlineColour = 0xffbbbbff,
         .border = desktop::ClassicTextInput::Border::simpleInset, .centreUnfocusedText = true}};
    desktop::AppKitControlButtons buttons_{labels_, [this](std::size_t index) { activate(static_cast<Button>(index)); },
        [this](std::size_t index) { if (surface_.attached()) surface_.invalidate(frames_[index]); }, true, noLoads, true};

    void activate(Button button) {
        if (!enabled_[button]) return;
        switch (button) {
            case add: owner_.addObject(); break;
            case properties: owner_.properties(); break;
            case remove: owner_.removeSelectedObject(); break;
            case embed: owner_.resolve(true); break;
            case resolve: owner_.resolve(false); break;
            case play: owner_.playAlias(owner_.alias_.toStdString()); break;
            case assign: owner_.assignToPrimary(); break;
            case locate: if (owner_.selected_) owner_.locateObject(*owner_.selected_); break;
            case exportFile: owner_.exportContainer(); break;
            case noLoads:
                owner_.commit("Container No Loads", [&](auto& root) { dm::setContainerNoLoads(root, !owner_.noLoads_); });
                break;
            case buttonCount: break;
        }
    }

    void paint(desktop::sequence::Painter& painter) const {
        using desktop::sequence::Font;
        using desktop::sequence::TextAlignment;
        desktop::paintPropertyNumberBevel(painter, nameFrame_, owner_.valid_, 0xffffffff);
        painter.text({nameFrame_.x + 4, nameFrame_.y, std::max(0.0f, nameFrame_.width - 8), nameFrame_.height},
            owner_.nameText_, Font::caption, 12, owner_.valid_ ? 0xff000000 : 0xff777777, TextAlignment::left, 1, true);
        for (std::size_t index = 0; index < noLoads; ++index) {
            if (frames_[index].empty()) continue;
            desktop::paintClassicButton(painter, frames_[index], {labels_[index], 12, enabled_[index],
                buttons_.hovered(index), buttons_.pressed(index), false, buttons_.focused(index), 4, 0.7f});
        }
        desktop::paintPropertyCheck(painter, frames_[noLoads], labels_[noLoads], 12, enabled_[noLoads], owner_.noLoads_,
            buttons_.pressed(noLoads), buttons_.focused(noLoads));
        if (!owner_.notice_.empty()) {
            const Rect notice{noticeFrame_.x + 5, noticeFrame_.y + 1, noticeFrame_.width - 10, noticeFrame_.height - 2};
            painter.text(notice, owner_.notice_, Font::caption, 15, 0xff000000, TextAlignment::left, 0.7f, true);
        }
    }
};

ObjectGraphEditor::ObjectGraphEditor(std::shared_ptr<project::Document> source,Location place)
    :DocumentEditor(std::move(source)),location(place) {
    chrome_ = std::make_unique<Controls>(*this);
    refreshDocument();
}
ObjectGraphEditor::~ObjectGraphEditor(){
}
void ObjectGraphEditor::setDirectEditorView(void* view) {
    directEditorView_ = view;
    updateNativeObjectList();
    chrome_->present();
}

bool ObjectGraphEditor::focusDirectEditor() {
    if (chrome_->focusName()) return true;
    if (nativeObjectsHost_) {
        nativeObjects_->focus();
        return true;
    }
    return false;
}

void ObjectGraphEditor::setDocumentActive(bool active) {
    chrome_->setActive(active);
}

bool ObjectGraphEditor::hasNativeDesigner() const {
    return chrome_->attached();
}
std::string ObjectGraphEditor::title() const {
    if(isRootEditor())return DocumentEditor::title();
    return (TRANS("Container")+": "+document->name()).toStdString();
}
const ObjectGraphEditor::Chunk* ObjectGraphEditor::content(const Chunk& root) const {
    return isRootEditor()?&root:dm::embeddedContainer(root);
}
void ObjectGraphEditor::refreshDocument() {
    rows_.clear();
    valid_=false;
    notice_.clear();
    try {
        const auto* root=content(document->root());
        if(!root)throw std::runtime_error("The embedded document has been removed.");
        nameText_=dm::documentName(*root);
        const auto data=dm::inspectContainer(*root);
        noLoads_ = (data.flags & dm::containerNoLoads) != 0;
        for(const auto& object:data.objects){
            auto line=juce::String(object.alias.empty()?"(no alias)":object.alias);
            line+="    "+juce::String(dm::kindName(object.type));
            line+=object.referenceAtRuntime?"    Reference Runtime   ":"    Embed Runtime   ";
            line+=containedName(object);
            rows_.add(line);
        }
        valid_=true;
    }catch(const std::exception& e){
        notice_ = e.what();
    }
    chrome_->updateName();
    if (selected_ && *selected_ >= static_cast<std::size_t>(rows_.size())) selected_.reset();
    sync();
    syncNativeObjectRows();
}
void ObjectGraphEditor::sync() {
    const auto row=valid_&&selected_.has_value();
    const auto* root=valid_?content(document->root()):nullptr;
    alias_.clear();
    bool link=false,segment=false;
    if(row){
        const auto item=dm::inspectContainer(*root).objects.at(*selected_);
        alias_=item.alias;
        link=item.reference.has_value();
        segment=item.type==dm::Kind::segment;
    }
    chrome_->updateActions(row, link, segment);
    resizeEditor(width_, height_);
}
void ObjectGraphEditor::resizeEditor(int width, int height) {
    width_ = width;
    height_ = height;
    objectListBounds_ = chrome_->layout(width, height);
    updateNativeObjectList();
    chrome_->present();
}
void ObjectGraphEditor::selectObjectRow(int row) {
    selected_=juce::isPositiveAndBelow(row,rows_.size())?std::optional(static_cast<std::size_t>(row)):std::nullopt;
    if (nativeObjectsHost_ && nativeObjects_->selectedRow() != row) nativeObjects_->setSelectedRow(row);
    sync();
}
void ObjectGraphEditor::updateNativeObjectList() {
    auto* host = directEditorView_;
    if (!desktop::NativeAppKitWindow::viewIsShowing(host)
        || objectListBounds_.width <= 0 || objectListBounds_.height < containerRowHeight) {
        if (nativeObjectsHost_) {
            nativeObjects_->detach();
            nativeObjectsHost_ = nullptr;
        }
        return;
    }

    if (!nativeObjects_) {
        const juce::WeakReference<ObjectGraphEditor> safe(this);
        nativeObjects_ = std::make_unique<desktop::ClassicChoiceList>(
            desktop::ClassicChoiceList::Style{
                .label = "Container objects", .rowHeight = containerRowHeight,
                .row = {.selection = 0xff000080, .inset = 5, .highlightDisabled = true,
                        .selectedDisabledText = 0xff808080, .background = 0xfff4f4f4},
                .failureVariable = "PRODUCER_CONTAINER_OBJECTS_SURFACE_FAILURE",
                .surfaceName = "Container object list", .unavailableStatus = "Container objects unavailable",
                .viewportColour = 0xfff4f4f4, .scrollbarLabel = "Container objects vertical scroll",
                .onDoubleClick = [safe](int) { if (safe) safe->properties(); },
                .singleSelectionKeyboard = true, .classicScrollbar = true, .documentKeyLoop = true
            }, [safe](int row) { if (safe) safe->selectObjectRow(row); });
        syncNativeObjectRows();
    }
    if (host == nativeObjectsHost_) {
        nativeObjects_->setFrame(objectListBounds_);
    } else {
        nativeObjects_->detach();
        nativeObjectsHost_ = nativeObjects_->attach(host, objectListBounds_) ? host : nullptr;
    }
}

void ObjectGraphEditor::syncNativeObjectRows() {
    if (!nativeObjects_) return;
    std::vector<desktop::ClassicPopupItem> items;
    items.reserve(static_cast<std::size_t>(rows_.size()));
    for (int row = 0; row < rows_.size(); ++row)
        items.push_back({row, rows_[row].toStdString(), 12, valid_});
    nativeObjects_->setItems(std::move(items), selected_ ? static_cast<int>(*selected_) : -1);
}
void ObjectGraphEditor::rename(const juce::String& input) {
    const auto name = input.trim().toStdString();
    if (!name.empty())
        commit("Rename", [&](auto& root) { dm::setDocumentName(root, name); });
}

void ObjectGraphEditor::removeSelectedObject() {
    if (!selected_) return;
    const auto index = *selected_;
    const juce::WeakReference<ObjectGraphEditor> safe(this);
    if (commit("Remove Object", [&](auto& root) { dm::removeContainedObject(root, index); })
        && safe && safe->nativeObjectsHost_) safe->nativeObjects_->focus();
}

bool ObjectGraphEditor::commit(const std::string& label,const Mutation& mutation) {
    const auto previous=selected_;
    try {
        const bool applied=document->apply(label,[&](auto& root){
            auto* target=const_cast<Chunk*>(content(root));
            if(!target)throw std::runtime_error("The embedded document has been removed.");
            mutation(*target);
            (void)dm::inspectContainer(*target);
        });
        if(applied&&changed)changed();
        else refreshDocument();
        return applied;
    }catch(const std::exception& e){selected_=previous;refreshDocument();if(failure)failure(e.what());return false;}
}
void ObjectGraphEditor::addObject(void* ownerView) {
    if(!valid_||!projectDocuments)return;
    if (!ownerView) ownerView = directEditorView_;
    try{
        const auto* root=content(document->root());
        if(!root)return;
        auto dialog = openFilesDialog(
            ownerView,
            document,*root,projectDocuments(),
            [safe=juce::WeakReference<ObjectGraphEditor>(this)](const auto& draft,auto lastAdded){
                if(!safe||!safe->commit("Add/Remove Container Files",[&](auto& root){root=draft;}))return;
                if(safe&&lastAdded&&safe->containerFilesApplied){
                    safe->selectContainerObject(*lastAdded);
                    safe->containerFilesApplied(*lastAdded);
                }
            },failure);
        if (dialog) dialog_ = std::move(dialog);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
std::shared_ptr<desktop::ContainerFilesSession> ObjectGraphEditor::openFilesDialog(void* ownerView,
    std::shared_ptr<project::Document> owner,const Chunk& root,Documents choices,
    std::function<void(const Chunk&,std::optional<std::size_t>)> commit,std::function<void(const std::string&)> failure) {
    const auto named=owner->kind()==dm::Kind::segment||owner->kind()==dm::Kind::container;
    const auto title=named?
        "Add/Remove "+juce::String(owner->name())+" Container Files":juce::String("Add/Remove Container Files");
    auto draft = std::make_shared<ContainerFilesDraft>(root, owner, std::move(choices));
    const auto revision = owner->revision();
    const auto complete = [owner = std::move(owner), draft, revision, commit = std::move(commit),
                           failure = std::move(failure)](bool accepted) {
        if (!accepted) return;
        try {
            if (owner->revision() != revision)
                throw std::runtime_error("The Container changed. Reopen Add/Remove Files.");
            commit(draft->result(), draft->lastAdded());
        } catch (const std::exception& error) {
            if (failure) failure(error.what());
        }
    };
    auto window = std::make_shared<desktop::ContainerFilesSession>(draft, title.toStdString());
    if (!window->show(ownerView, complete)) return {};
    return window;
}
bool ObjectGraphEditor::snapshotContainerFiles(const juce::File& file) {
    return file.getParentDirectory().createDirectory()
        && desktop::ContainerFilesWindow::snapshotActive(file.getFullPathName().toRawUTF8());
}
bool ObjectGraphEditor::snapshotContainerFileChoices(const juce::File& file) {
    return file.getParentDirectory().createDirectory()
        && desktop::ContainerFilesWindow::snapshotActive(file.getFullPathName().toRawUTF8(), true);
}
std::unique_ptr<::desktop::NativeFileProperties> ObjectGraphEditor::modelessReferenceProperties(
    const project::Document& owner,const dm::ContainedObject& item,const juce::File& designFile,
    int tab,std::function<void(bool)> update) {
    const auto caption=TRANS("Container")+": "+juce::String(owner.name())+" - '"+containedName(item)+"' "+
        TRANS(juce::String(dm::kindName(item.type)));
    desktop::NativeFileProperties::State state{
        .title=TRANS("%s Properties").replaceFirstOccurrenceOf("%s",caption).toStdString(),
        .tabs={TRANS("Design").toStdString(),TRANS("Runtime").toStdString(),TRANS("Cache").toStdString()},
        .name=(containedName(item)+" ("+juce::String(dm::kindName(item.type))+")").toStdString(),
        .source=TRANS("Stored in this document").toStdString(),.aliasLabel=TRANS("Alias").toStdString(),.alias=item.alias,
        .membership=TRANS(item.referenceAtRuntime?"Reference Runtime":"Embed Runtime").toStdString(),
        .keepLabel=TRANS("Keep cached after release of container").toStdString(),
        .cacheNote=TRANS("Saved in the runtime file. Mac resolves objects when needed.").toStdString(),
        .files={},.keep=bool(item.flags&dm::containedKeep)};
    if(item.reference){
        const auto path=designFile==juce::File{}?juce::String(item.reference->filename):designFile.getFullPathName();
        state.files[0]=producer::desktop::nativeFilePropertyDetails(path,designFile);
    }
    return std::make_unique<desktop::NativeFileProperties>(std::move(state),tab,std::move(update));
}
void ObjectGraphEditor::selectContainerObject(std::size_t index,bool showProperties){
    if(index>=static_cast<std::size_t>(rows_.size()))return;
    selectObjectRow(static_cast<int>(index));
    if(showProperties)properties();
}
bool ObjectGraphEditor::canEditSelectedObject() const {
    return selected_ && !desktop::NativeAppKitWindow::viewBlockedByModal(directEditorView_);
}

void ObjectGraphEditor::changeContentIdentifier(){
    if(location!=Location::scriptContainer||!canEditSelectedObject())return;
    const auto index=*selected_;
    const auto revision=document->revision();
    const auto item=dm::inspectContainer(*content(document->root())).objects.at(index);
    const auto apply=[index,revision,keep=bool(item.flags&dm::containedKeep),runtime=item.referenceAtRuntime]
        (ObjectGraphEditor& editor,const juce::String& name){
        if(editor.document->revision()!=revision)throw std::runtime_error("The Script Content changed");
        editor.commit("Change Content Identifier",[&](auto& root){
            dm::setContainedProperties(root,index,name.trim().toStdString(),keep,runtime);
        });
    };
    desktop::TextEntryContent::Layout layout{"Change Content Identifier", {}, "Content Identifier", "OK", 43,
        "Content Identifier display unavailable", "PRODUCER_CONTENT_IDENTIFIER_SURFACE_FAILURE", false, "Content Identifier"};
    if (!identifierSheet_) identifierSheet_ = std::make_unique<desktop::AppKitTextEntrySheet>();
    identifierSheet_->show(directEditorView_,std::move(layout),item.alias,
        [safe=juce::WeakReference<ObjectGraphEditor>(this),apply](std::optional<std::string> entered){
            if(!safe)return;
            if(safe->nativeObjectsHost_)safe->nativeObjects_->focus();
            if(!entered)return;
            try{apply(*safe,juce::String::fromUTF8(entered->c_str()));}
            catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        });
}
bool ObjectGraphEditor::snapshotReferenceForm(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && referenceSheet_.snapshot(file.getFullPathName().toRawUTF8());
}
bool ObjectGraphEditor::snapshotContentIdentifier(const juce::File& file) const {
    return identifierSheet_ && file.getParentDirectory().createDirectory() &&
        identifierSheet_->snapshot("Change Content Identifier", file.getFullPathName().toRawUTF8());
}
void ObjectGraphEditor::properties() {
    if(!canEditSelectedObject())return;
    const auto index=*selected_;
    const auto* root=content(document->root());
    const auto item=dm::inspectContainer(*root).objects.at(index);
    const bool script=location==Location::scriptContainer;
    const auto title=TRANS("Container Reference Properties");
    const auto apply=[index,revision=document->revision(),runtime=item.referenceAtRuntime,script,oldAlias=item.alias]
        (ObjectGraphEditor& editor,std::string alias,bool keep) {
        if(editor.document->revision()!=revision)throw std::runtime_error("The Container changed");
        editor.commit("Container Reference Properties",[&](auto& data){
            dm::setContainedProperties(data,index,script?oldAlias:alias,keep,runtime);
        });
    };
    const std::array tabs{TRANS("Design"),TRANS("Runtime"),TRANS("Cache")};
    desktop::ContainerReferenceContent::Labels labels{
        title.toStdString(), {tabs[0].toStdString(),tabs[1].toStdString(),tabs[2].toStdString()},
        {producerJapaneseTextHeight(tabs[0],12,11),producerJapaneseTextHeight(tabs[1],12,11),
         producerJapaneseTextHeight(tabs[2],12,11)},
        (containedName(item)+" ("+juce::String(dm::kindName(item.type))+")").toStdString(),
        item.payload?TRANS("Stored in this document").toStdString():item.reference->filename,
        TRANS(script?"Content Identifier":"Alias").toStdString(),
        TRANS(item.referenceAtRuntime?"Reference Runtime":"Embed Runtime").toStdString(),
        TRANS("Keep cached after release of container").toStdString(),
        TRANS("Saved in the runtime file. Mac resolves objects when needed.").toStdString()};
    const auto restoreNativeList=nativeObjectsHost_ && nativeObjects_->hasKeyboardFocus();
    referenceSheet_.show(directEditorView_,title.toRawUTF8(),true,
        [safe=juce::WeakReference<ObjectGraphEditor>(this),restoreNativeList,apply](std::optional<desktop::ContainerReferenceContent::Value> value){
            if(!safe)return;
            if (restoreNativeList && safe->nativeObjectsHost_) safe->nativeObjects_->focus();
            if(!value)return;
            try{
                apply(*safe,juce::String(value->alias).trim().toStdString(),value->keep);
            }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
        },std::move(labels),desktop::ContainerReferenceContent::Value{item.alias,bool(item.flags&dm::containedKeep)},script);
}
void ObjectGraphEditor::resolve(bool embed) {
    if(!selected_||!projectDocuments)return;
    try {
        const auto catalog=snapshots(projectDocuments());
        project::ContainerResolver resolver(catalog);
        const auto& source=resolver.entry(document->snapshot(),*selected_);
        if(embed){
            auto copy=source.root();
            if(!source.path().empty())project::Document::rewriteReferenceFiles(copy,[&](const auto&,const auto& stored){
                const auto from=source.path().parent_path();
                if(!document->path().empty())return project::rebaseRelativeReference(from,document->path().parent_path(),stored);
                const auto resolved=project::resolveReference(source.path(),stored);
                return resolved.path?resolved.path->generic_string():stored;
            });
            commit("Embed Container Copy",[&](auto& root){
                const auto index=*selected_;
                const auto item=dm::inspectContainer(root).objects.at(index);
                dm::embedContainedCopy(root,index,copy);
                dm::setContainedProperties(root,index,item.alias,item.flags&dm::containedKeep,false);
            });
        }
        else {
            notice_ = "Resolved " + dm::documentName(source.root());
            chrome_->present();
        }
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
