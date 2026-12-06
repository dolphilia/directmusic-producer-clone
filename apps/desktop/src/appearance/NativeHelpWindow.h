#pragma once

#include "NativeHelpArticle.h"
#include "NativeHelpContents.h"
#include "NativeHelpTopicList.h"

#include <optional>

namespace desktop {

class NativeHelpWindow final {
public:
    struct Actions {
        std::function<void(const std::string&)> open;
        std::function<NativeHelpTopicList::Matches(const std::string&, bool searchBody)> match;
        std::function<void(int delta)> navigate;
        std::function<void()> print, closed;
    };

    NativeHelpWindow(void* owner, sequence::Rect placement, bool japanese, std::vector<NativeHelpContents::Topic>, Actions);
    ~NativeHelpWindow();
    bool isVisible() const;
    bool isActive() const;
    void show();
    void close();
    bool snapshot(const char* path) const;
    double scrollOffset() const;
    void setTopic(const std::string& id, std::string title, std::vector<NativeHelpArticle::Row>,
                  const std::string& anchor, std::optional<double> scroll, bool canGoBack, bool canGoForward);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
