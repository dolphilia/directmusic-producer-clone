#include "ExportRangeContent.h"

#include <utility>

namespace desktop {

ExportRangeContent::ExportRangeContent(std::string segmentLength, Finish finish)
    : content_({width(), height(), {108, 256, 95, 28}, {219, 256, 61, 28},
          title, "Render the selected timeline once as stereo 16-bit PCM. Transport speed, count-in and repeats are excluded.",
          "Choose File...", "Cancel",
          "Export Audio display unavailable", "PRODUCER_EXPORT_RANGE_SURFACE_FAILURE", title, true},
          {{{39, 119, 310, 22}, "Start (ticks)", "0"},
           {{39, 169, 310, 22}, "End (exclusive ticks)", std::move(segmentLength)},
           {{39, 219, 310, 22}, "Sample rate", TextChoiceContent::Choices{
               {{44100, "44100", 12, true}, {48000, "48000", 12, true}, {96000, "96000", 12, true}}, 48000}}},
          [finish = std::move(finish)](std::optional<TextChoiceContent::Value> value) {
              if (value)
                  finish(Range{std::get<std::string>(std::move((*value)[0])),
                      std::get<std::string>(std::move((*value)[1])), std::get<int>((*value)[2])});
              else
                  finish(std::nullopt);
          }) {}

bool ExportRangeContent::attach(void* parent) { return content_.attach(parent); }
void ExportRangeContent::detach() { content_.detach(); }
bool ExportRangeContent::snapshot(const char* path) const { return content_.snapshot(path); }

}
