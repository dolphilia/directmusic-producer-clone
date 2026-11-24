#pragma once

#include "DocumentEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/formats/tool_graph.h>

class PChannelListDialog;

class ToolGraphEditor final : public juce::Component, public juce::DragAndDropContainer, public DocumentEditor {
public:
    enum class Location { standalone, segment, audioPath, segmentAudioPath };
    struct PaneWidths { int groups, palette; };

    ToolGraphEditor(std::shared_ptr<producer::project::Document>,Location);
    ~ToolGraphEditor() override;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override {return location==Location::standalone;}
    void resized() override;
    void setPaneWidths(PaneWidths);
    std::optional<PaneWidths> paneWidths() const { return paneWidths_; }
    void promptInitialGroup(std::function<void()> finished = {});
    bool hasPChannelGroupFocus() const;
    const Location location;
    std::function<void()> assignToPrimary,assignToAudioPath;
    std::function<juce::String(std::uint32_t)> pchannelName;

private:
    class Groups;
    class Matrix;
    class Palette;
    enum class Assignment { off, partial, on };
    using Chunk=producer::formats::Chunk;
    using Mutation=std::function<void(Chunk&)>;
    using OrderEdit=std::function<void(std::vector<std::size_t>&)>;

    std::vector<producer::formats::directmusic::ToolInstance> tools_;
    producer::formats::directmusic::ToolPChannelGroups groups_;
    juce::StringArray names_;
    std::optional<std::size_t> tool_;
    int group_=0;
    bool valid_=false,syncingScroll_=false;
    std::optional<PaneWidths> paneWidths_;
    std::string graphName_;
    std::unique_ptr<Groups> groupList_;
    std::unique_ptr<Matrix> matrix_;
    std::unique_ptr<Palette> palette_;
    std::unique_ptr<PChannelListDialog> groupDialog_;
    std::unique_ptr<juce::AlertWindow> toolDialog_;
    juce::StretchableLayoutManager split_;
    juce::StretchableLayoutResizerBar leftDivider_{&split_,1,true},rightDivider_{&split_,3,true};
    juce::Label groupHeading_,paletteHeading_,notice_;
    juce::TextEditor name_;
    juce::TextButton assign_{"Assign to Primary"},assignPath_{"Assign to AudioPath"};
    juce::TextButton addGroup_{"Insert PChannel Group..."},editGroup_{"Add/Remove PChannels..."};
    juce::TextButton addTool_{"Insert Tool"},properties_{"Tool Properties..."},removeTool_{"Remove Tool"};
    juce::TextButton earlier_{"<"},later_{">"};

    const Chunk* graph(const Chunk&) const;
    void mouseUp(const juce::MouseEvent&) override;
    void commit(const std::string&,const Mutation&,const OrderEdit& = {});
    void syncControls();
    void selectTool(std::optional<std::size_t>);
    void syncScroll(juce::ListBox&);
    int firstGroupRow() const noexcept;
    int groupRowCount() const noexcept;
    juce::String groupName(int row) const;
    Assignment assignment(int row,std::size_t tool) const;
    void toggleAssignment(int row,std::size_t tool);
    void groupMenu(int row,juce::Point<int> position);
    void removeGroups(const std::vector<std::size_t>&);
    void editGroup(std::optional<std::size_t>,std::function<void()> finished = {});
    void replaceGroup(std::size_t,const std::vector<std::uint32_t>&);
    void toolMenu(std::optional<std::size_t>);
    void saveDefaultToolNames(Chunk&) const;
    void insertTool(std::size_t position,int row);
    void moveTool(std::size_t from,std::size_t to);
    void removeTool();
    void showToolProperties();
};
