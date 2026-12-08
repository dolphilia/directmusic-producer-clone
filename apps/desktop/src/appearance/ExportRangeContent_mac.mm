#include "ExportRangeContent.h"

#include <utility>

namespace desktop {
namespace {
std::vector<TextChoiceContent::Field> exportFields(std::string segmentLength,bool halionOutputs){
    std::vector<TextChoiceContent::Field> fields{
        {{39, 119, 310, 22}, "Start (ticks)", "0"},
        {{39, 169, 310, 22}, "End (exclusive ticks)", std::move(segmentLength)},
        {{39, 219, 310, 22}, "Sample rate", TextChoiceContent::Choices{
            {{44100, "44100", 12, true}, {48000, "48000", 12, true}, {96000, "96000", 12, true}},48000}}
    };
    if(halionOutputs)fields.push_back({{39,269,310,22},"Outputs",TextChoiceContent::Choices{
        {{1,"Mix",12,true},{2,"Mix and HALion buses",12,true}},1}});
    return fields;
}
}
ExportRangeContent::ExportRangeContent(std::string segmentLength, bool halionOutputs, Finish finish)
    : content_({width(), halionOutputs?349:299, {108, halionOutputs?306.f:256.f, 95, 28}, {219, halionOutputs?306.f:256.f, 61, 28},
          title, "Render the selected timeline once as stereo 16-bit PCM. Transport speed, count-in and repeats are excluded.",
          "Choose File...", "Cancel",
          "Export Audio display unavailable", "PRODUCER_EXPORT_RANGE_SURFACE_FAILURE", title, true},
          exportFields(std::move(segmentLength),halionOutputs),
          [finish = std::move(finish),halionOutputs](std::optional<TextChoiceContent::Value> value) {
              if (value)
                  finish(Range{std::get<std::string>(std::move((*value)[0])),
                      std::get<std::string>(std::move((*value)[1])), std::get<int>((*value)[2]),
                      halionOutputs&&std::get<int>((*value)[3])==2});
              else
                  finish(std::nullopt);
          }) {}

bool ExportRangeContent::attach(void* parent) { return content_.attach(parent); }
void ExportRangeContent::detach() { content_.detach(); }
bool ExportRangeContent::snapshot(const char* path) const { return content_.snapshot(path); }

}
