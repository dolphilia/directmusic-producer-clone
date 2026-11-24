#include "HelpWindow.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace desktop {
namespace {
enum Page { home,segment,container,toolGraph,script,messageWindow,fileOutput,pageCount };
struct Topic {
    const char* title;
    const char* text;
    std::initializer_list<Page> links;
};
constexpr std::array<Topic,pageCount> topics{{
    {"DirectMusic Producer",
        "Create and audition music with Segments, instruments and reusable musical material. "
        "A Project keeps the documents and references used by an arrangement.\n\n"
        "Open a topic below or expand the book in Contents. Use Index to find a topic by name or Search to look through the instructions.",
        {segment,container,toolGraph,script,messageWindow,fileOutput}},
    {"Segment",
        "Create a Segment with File > New Files. Set the length and select the tracks you want to add. "
        "Double-click a Segment in the Project Tree to open its Timeline. Expand the Sequence Part to edit notes and controller events.\n\n"
        "Use Transport Controls to select the Primary Segment. Play From Start starts at the beginning. "
        "Play uses the current editing position when stopped. Use Properties to set the start, loop and boundary. "
        "Save the Project before reopening it for another audition.",
        {container,script,fileOutput}},
    {"Container",
        "Expand the Container in the Project Tree to see Embed Runtime and Reference Runtime. "
        "Use Add/Remove Files to assign Project documents. A design-time link can be embedded or referenced when you save a runtime copy.\n\n"
        "Open Script Content under a Script to edit the identifiers used by its routines. "
        "Select a row and use Locate in Tree to find the referenced document. For a missing reference, restore the target and refresh the Script.",
        {segment,script}},
    {"ToolGraph",
        "Open a ToolGraph from the Project Tree or from its Segment or AudioPath. "
        "Select a PChannel Group on the left. Insert a supported tool from the Tool Palette and use the cells in the middle to assign it to the group.\n\n"
        "Drag a tool column to change the order. Use the tool's Properties to edit its parameters. "
        "Audition different PChannels to compare the result. Saved data for unsupported tools remains available in the graph.",
        {segment,fileOutput}},
    {"Script Designer",
        "Open a Script from the Project Tree. Edit Source and use Refresh to update Routines and resolve current references. "
        "Call a routine by double-clicking its name or by using Call Routine(s). With the list focused, Ctrl+R calls the selection in list order.\n\n"
        "Click a Value cell or press Ctrl+E in Variables to edit a value. Reinitialize clears the current variables. "
        "The next routine call initializes them from Source. Use Script Content for Segment aliases. "
        "Script Track can call a routine at a position in a Segment.",
        {container,messageWindow,segment}},
    {"Message Window",
        "Choose Add-Ins > Message Window to read Trace and error messages. The window collects results from Script Designer and Script Track. "
        "Track messages include the event position. For an error with a line number, use it to find the statement in Source.\n\n"
        "Edit Source or restore a missing reference, then use Refresh and call the routine again. "
        "Clear removes the displayed messages. Closing the window keeps the messages for the current Project.",
        {script,container}},
    {"AudioPath FileOutput",
        "Open an AudioPath and add FileOutput to the Effects List of each buffer to be recorded. "
        "Place it after the effects whose output should be captured. Assign the AudioPath to the Segment you want to audition.\n\n"
        "Show View > Wave/MIDI Export Toolbar and choose a WAV name. In the start button's menu, select AudioPath FileOutput. "
        "Start capture, play the Segment and stop WAV capture to write the files. Multiple buffers use the chosen name and numbered copies. "
        "Use Mix Output to record the combined performance.",
        {segment,toolGraph,script}},
}};

class ContentsItem final : public juce::TreeViewItem {
public:
    ContentsItem(Page page,std::function<void(Page)> open) : page_(page),open_(std::move(open)) {}
    bool mightContainSubItems() override {return getNumSubItems()>0;}
    juce::String getUniqueName() const override {return topics[page_].title;}
    juce::String getAccessibilityName() override {return topics[page_].title;}
    void itemSelectionChanged(bool selected) override {if(selected)open_(page_);}
    void paintItem(juce::Graphics& g,int width,int height) override {
        g.setColour(isSelected()?juce::Colours::white:juce::Colours::black);
        g.setFont(juce::FontOptions(13));
        g.drawText(topics[page_].title,4,0,width-6,height,juce::Justification::centredLeft);
    }
private:
    Page page_;
    std::function<void(Page)> open_;
};

class TopicList final : public juce::Component,private juce::ListBoxModel {
public:
    TopicList(bool searchable,std::function<void(Page)> open)
        :open_(std::move(open)),searchable_(searchable) {
        addAndMakeVisible(list_);
        list_.setTitle(searchable?"Search results":"Help index");
        list_.setRowHeight(23);
        if(searchable_){
            addAndMakeVisible(search_);
            addChildComponent(noResults_);
            search_.setTitle("Search help");
            search_.setTextToShowWhenEmpty("Search help",juce::Colours::grey);
            search_.onTextChange=[this]{updateList();};
            search_.onReturnKey=[this]{if(list_.getSelectedRow()>=0)activate(list_.getSelectedRow());};
        }
        updateList();
    }
    ~TopicList() override {list_.setModel(nullptr);}
    void resized() override {
        auto area=getLocalBounds().reduced(4);
        if(searchable_)search_.setBounds(area.removeFromTop(28).withTrimmedBottom(4));
        list_.setBounds(area);
        noResults_.setBounds(area.removeFromTop(25).reduced(3,0));
    }
private:
    std::function<void(Page)> open_;
    bool searchable_;
    std::vector<Page> pages_;
    juce::TextEditor search_;
    juce::ListBox list_{{},this};
    juce::Label noResults_{"Search feedback","No matching topics."};

    void updateList() {
        pages_.clear();
        const auto query=search_.getText().trim();
        for(int i=1;i<pageCount;++i)if(!searchable_||(!query.isEmpty()&&
            (juce::String(topics[i].title).containsIgnoreCase(query)||juce::String(topics[i].text).containsIgnoreCase(query))))
            pages_.push_back(static_cast<Page>(i));
        std::sort(pages_.begin(),pages_.end(),[](auto a,auto b){
            return juce::String(topics[a].title).compareIgnoreCase(topics[b].title)<0;
        });
        list_.deselectAllRows();
        list_.updateContent();
        if(searchable_&&!pages_.empty())list_.selectRow(0);
        noResults_.setVisible(searchable_&&query.isNotEmpty()&&pages_.empty());
        list_.repaint();
    }
    int getNumRows() override {return static_cast<int>(pages_.size());}
    juce::String getNameForRow(int row) override {
        return juce::isPositiveAndBelow(row,getNumRows())?topics[pages_[row]].title:"";
    }
    void paintListBoxItem(int row,juce::Graphics& g,int width,int height,bool selected) override {
        if(selected)g.fillAll(juce::Colour(0xff000080));
        g.setColour(selected?juce::Colours::white:juce::Colours::black);
        g.setFont(juce::FontOptions(13));
        g.drawText(getNameForRow(row),6,0,width-10,height,juce::Justification::centredLeft);
    }
    void activate(int row) {
        if(juce::isPositiveAndBelow(row,getNumRows()))open_(pages_[row]);
    }
    void listBoxItemClicked(int row,const juce::MouseEvent& event) override {
        if(!event.mods.isPopupMenu())activate(row);
    }
    void returnKeyPressed(int row) override {activate(row);}
};

class TopicLink final : public juce::HyperlinkButton {
public:
    TopicLink(Page page,std::function<void(Page)> open)
        :HyperlinkButton(topics[page].title,{}),page_(page),open_(std::move(open)) {
        setFont(juce::FontOptions(15,juce::Font::underlined),false,juce::Justification::centredLeft);
        setColour(juce::HyperlinkButton::textColourId,juce::Colour(0xff0000a4));
    }
    void clicked() override {open_(page_);}
private:
    Page page_;
    std::function<void(Page)> open_;
};

class Article final : public juce::Component {
public:
    explicit Article(const std::function<void(Page)>& open) {
        for(auto* label:{&banner_,&heading_,&body_}){
            addAndMakeVisible(*label);
            label->setBorderSize({});
            label->setJustificationType(juce::Justification::topLeft);
            label->setColour(juce::Label::textColourId,juce::Colours::black);
        }
        banner_.setFont(juce::FontOptions(23,juce::Font::bold));
        heading_.setFont(juce::FontOptions(21,juce::Font::bold));
        body_.setFont(juce::FontOptions(15));
        for(int i=1;i<pageCount;++i){
            links_[i]=std::make_unique<TopicLink>(static_cast<Page>(i),open);
            addChildComponent(*links_[i]);
        }
    }
    void showTopic(Page page) {
        page_=page;
        const auto& topic=topics[page];
        heading_.setText(topic.title,juce::dontSendNotification);
        body_.setText(topic.text,juce::dontSendNotification);
        for(int i=1;i<pageCount;++i)
            links_[i]->setVisible(std::find(topic.links.begin(),topic.links.end(),i)!=topic.links.end());
    }
    void reflow(int width,int minHeight) {
        constexpr int margin=18;
        const int textWidth=std::max(30,width-margin*2);
        banner_.setBounds(margin,17,textWidth,36);
        heading_.setBounds(margin,76,textWidth,30);
        juce::AttributedString paragraphs(body_.getText());
        paragraphs.setFont(body_.getFont());
        juce::TextLayout layout;
        layout.createLayout(paragraphs,static_cast<float>(textWidth));
        const auto bodyHeight=static_cast<int>(std::ceil(layout.getHeight()))+8;
        body_.setBounds(margin,114,textWidth,bodyHeight);
        int y=body_.getBottom()+11;
        for(auto link:topics[page_].links){
            links_[link]->setBounds(margin,y,textWidth,25);
            y+=27;
        }
        setSize(width,std::max(minHeight,y+16));
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colours::white);
        g.setColour(juce::Colour(0xffe8eef7));
        g.fillRect(0,0,getWidth(),62);
        g.setColour(juce::Colour(0xff6582ac));
        g.fillRect(0,60,getWidth(),2);
    }
private:
    juce::Label banner_{"Help book","DirectMusic Producer"};
    juce::Label heading_,body_;
    std::array<std::unique_ptr<TopicLink>,pageCount> links_;
    Page page_=home;
};
}

class HelpWindow::Viewer final : public juce::Component {
public:
    Viewer()
        :index_(false,[this](Page page){open(page);}),search_(true,[this](Page page){open(page);}),
        article_([this](Page page){open(page);}) {
        for(auto* child:std::initializer_list<juce::Component*>{&toggle_,&back_,&forward_,&tabs_,&viewport_})
            addAndMakeVisible(*child);
        contents_.setTitle("Help contents");
        root_=std::make_unique<ContentsItem>(home,[this](Page page){open(page);});
        for(int i=1;i<pageCount;++i){
            auto* item=new ContentsItem(static_cast<Page>(i),[this](Page page){open(page);});
            root_->addSubItem(item);
        }
        contents_.setRootItem(root_.get());
        root_->setOpen(false);
        tabs_.addTab("Contents",juce::Colour(0xffd4d0c8),&contents_,false);
        tabs_.addTab("Index",juce::Colour(0xffd4d0c8),&index_,false);
        tabs_.addTab("Search",juce::Colour(0xffd4d0c8),&search_,false);
        viewport_.setViewedComponent(&article_,false);
        viewport_.setScrollBarsShown(true,false);
        viewport_.setTitle("Help article");
        toggle_.onClick=[this]{
            tabs_.setVisible(!tabs_.isVisible());
            toggle_.setButtonText(tabs_.isVisible()?"Hide":"Show");
            toggle_.setTitle(tabs_.isVisible()?"Hide help navigation":"Show help navigation");
            resized();
        };
        toggle_.setTitle("Hide help navigation");
        back_.onClick=[this]{navigate(-1);};
        forward_.onClick=[this]{navigate(1);};
        display();
    }
    ~Viewer() override {
        viewport_.setViewedComponent(nullptr,false);
        tabs_.clearTabs();
        contents_.setRootItem(nullptr);
    }
    void resized() override {
        auto area=getLocalBounds();
        auto bar=area.removeFromTop(40).reduced(5,6);
        for(auto* button:{&toggle_,&back_,&forward_})
            button->setBounds(bar.removeFromLeft(77).reduced(2,0));
        if(tabs_.isVisible())tabs_.setBounds(area.removeFromLeft(std::clamp(area.getWidth()/3,198,295)).reduced(2));
        viewport_.setBounds(area.reduced(2));
        article_.reflow(std::max(1,viewport_.getWidth()-viewport_.getScrollBarThickness()),viewport_.getHeight());
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xffd4d0c8));
        g.setColour(juce::Colour(0xff999999));
        g.drawHorizontalLine(39,0,static_cast<float>(getWidth()));
    }
private:
    struct Visit {Page page;int scroll=0;};
    std::vector<Visit> history_{{home}};
    std::size_t current_=0;
    juce::TextButton toggle_{"Hide"},back_{"Back"},forward_{"Forward"};
    juce::TabbedComponent tabs_{juce::TabbedButtonBar::TabsAtTop};
    juce::TreeView contents_;
    std::unique_ptr<ContentsItem> root_;
    TopicList index_,search_;
    Article article_;
    juce::Viewport viewport_;

    void open(Page page) {
        if(page==history_[current_].page)return;
        history_[current_].scroll=viewport_.getViewPositionY();
        history_.resize(current_+1);
        history_.push_back({page});
        ++current_;
        display();
    }
    void navigate(int delta) {
        const auto next=static_cast<int>(current_)+delta;
        if(!juce::isPositiveAndBelow(next,static_cast<int>(history_.size())))return;
        history_[current_].scroll=viewport_.getViewPositionY();
        current_=static_cast<std::size_t>(next);
        display();
    }
    void display() {
        const auto visit=history_[current_];
        juce::TreeViewItem* item=root_.get();
        if(visit.page!=home){
            root_->setOpen(true);
            item=root_->getSubItem(visit.page-1);
        }
        item->setSelected(true,true,juce::dontSendNotification);
        article_.showTopic(visit.page);
        resized();
        viewport_.setViewPosition(0,visit.scroll);
        back_.setEnabled(current_>0);
        forward_.setEnabled(current_+1<history_.size());
    }
};

HelpWindow::HelpWindow(juce::Component& owner)
    :DocumentWindow("DirectMusic Producer Help",juce::Colour(0xffd4d0c8),closeButton,false),
     viewer_(std::make_unique<Viewer>()) {
    setAssociatedComponent(&owner);
    setLookAndFeel(&owner.getLookAndFeel());
    setUsingNativeTitleBar(true);
    setResizable(true,false);
    setResizeLimits(550,300,1200,900);
    setContentNonOwned(viewer_.get(),false);
    centreAroundComponent(&owner,700,420);
}
HelpWindow::~HelpWindow() {
    clearContentComponent();
    setLookAndFeel(nullptr);
}
void HelpWindow::show() {
    if(!isOnDesktop())addToDesktop();
    setVisible(true);
    toFront(true);
}
void HelpWindow::closeButtonPressed() {
    setVisible(false);
    if(closed)closed();
}
bool HelpWindow::keyPressed(const juce::KeyPress& key) {
    if(key!=juce::KeyPress('w',juce::ModifierKeys::commandModifier,0))
        return DocumentWindow::keyPressed(key);
    closeButtonPressed();
    return true;
}
}
