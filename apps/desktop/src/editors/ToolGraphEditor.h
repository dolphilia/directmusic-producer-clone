#pragma once

#include "DocumentEditor.h"
#include <producer/formats/tool_graph.h>
#include "../appearance/AppKitProjectTreeDockControl.h"
#include "../appearance/DesignerControls.h"
#include "../appearance/DirectEditorPresentation.h"
#include "../appearance/TextChoiceContent.h"
#include <juce_events/juce_events.h>
#include <array>
namespace desktop { class ClassicContextMenu; class PChannelListWindow; }

class ToolGraphEditor final : public DocumentEditor, public desktop::DirectEditorPresentation
{
public:
    enum class Location { standalone, segment, audioPath, segmentAudioPath };
    struct PaneWidths { int groups, palette; };

    ToolGraphEditor(std::shared_ptr<producer::project::Document>,Location);
    ~ToolGraphEditor() override;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override {return location==Location::standalone;}
    void setPaneWidths(PaneWidths);
    std::optional<PaneWidths> paneWidths() const { return paneWidths_; }
    void promptInitialGroup(std::function<void()> finished = {});
    bool hasPChannelGroupFocus() const;
    desktop::sequence::Point preferredEditorSize() const override { return {770, 380}; }
    void resizeEditor(int width, int height) override;
    std::string editorWindowTitle() const override { return title(); }
    void* directEditorView() const override { return directView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    void setDocumentActive(bool);
    bool hasNativeDesigner() const;
    bool snapshotContextMenu(const juce::File&) const;
    bool snapshotPChannelChoices(const juce::File&) const;
    bool hasNativeColumnHeader() const;
    bool snapshotPaletteDrag(const juce::File&) const;
    bool snapshotToolProperties(const juce::File&) const;
    const Location location;
    std::function<void()> assignToPrimary,assignToAudioPath;
    std::function<juce::String(std::uint32_t)> pchannelName;

private:
    class Groups;
    class Matrix;
    class Palette;
    class ListHeading;
    enum class Assignment { off, partial, on };
    using Chunk=producer::formats::Chunk;
    using Mutation=std::function<void(Chunk&)>;
    using OrderEdit=std::function<void(std::vector<std::size_t>&)>;
    using DesignerButton = desktop::DesignerControls::Button;
    using MenuPoint = desktop::sequence::Point;
    using Reference = juce::WeakReference<ToolGraphEditor>;
    JUCE_DECLARE_WEAK_REFERENCEABLE(ToolGraphEditor)

    std::vector<producer::formats::directmusic::ToolInstance> tools_;
    producer::formats::directmusic::ToolPChannelGroups groups_;
    juce::StringArray names_;
    std::optional<std::size_t> tool_;
    int group_=0;
    bool valid_=false;
    std::optional<PaneWidths> paneWidths_;
    std::string graphName_;
    std::unique_ptr<Groups> groupList_;
    std::unique_ptr<Matrix> matrix_;
    std::unique_ptr<Palette> palette_;
    std::unique_ptr<desktop::PChannelListWindow> groupDialog_;
    std::string notice_;
    desktop::AppKitTextChoiceSheet toolPropertiesSheet_;
    DesignerButton assign_{"Assign to Primary"}, assignPath_{"Assign to AudioPath"};
    DesignerButton addGroup_{"Insert PChannel Group..."}, editGroup_{"Add/Remove PChannels..."};
    DesignerButton addTool_{"Insert Tool"}, properties_{"Tool Properties..."}, removeTool_{"Remove Tool"};
    DesignerButton earlier_{"<"}, later_{">"};
    std::unique_ptr<desktop::DesignerControls> chrome_;
    std::unique_ptr<desktop::ClassicContextMenu> contextMenu_;
    void* directView_ = nullptr;
    bool documentActive_ = false;
    desktop::sequence::Rect bounds_, groupsFrame_, matrixFrame_, paletteFrame_;
    std::array<desktop::sequence::Rect, 2> dividerFrames_{};
    std::array<bool, 2> dividerHighlights_{};
    PaneWidths currentPaneWidths_{142,144};
    struct DividerDrag { float start; PaneWidths widths; std::optional<PaneWidths> previous; };
    std::optional<DividerDrag> dividerDrag_;
    std::array<std::unique_ptr<desktop::AppKitPaneControl>, 2> dividerInputs_;
    void* nativePresentationAnchor() const;
    void placeNativeControls();
    void syncDirectKeyViews();
    void resizePane(std::size_t index, int width);
    void scrollAssignmentsTo(int offset);
    void syncGroupScroll(int offset);

    const Chunk* graph(const Chunk&) const;
    void setNotice(std::string);
    void rename(const juce::String&);
    void commit(const std::string&,const Mutation&,const OrderEdit& = {});
    void syncControls();
    void selectTool(std::optional<std::size_t>);
    int firstGroupRow() const noexcept;
    int groupRowCount() const noexcept;
    juce::String groupName(int row) const;
    Assignment assignment(int row,std::size_t tool) const;
    void toggleAssignment(int row,std::size_t tool);
    void groupMenu(int row,MenuPoint position);
    void removeGroups(const std::vector<std::size_t>&);
    void editGroup(std::optional<std::size_t>,std::function<void()> finished = {});
    void replaceGroup(std::size_t,const std::vector<std::uint32_t>&);
    void toolMenu(std::optional<std::size_t>, std::optional<MenuPoint> anchor = {});
    void saveDefaultToolNames(Chunk&) const;
    void insertTool(std::size_t position,int row);
    void moveTool(std::size_t from,std::size_t to);
    void removeTool();
    void showToolProperties();
};
