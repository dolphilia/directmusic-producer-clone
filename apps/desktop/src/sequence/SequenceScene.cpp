#include "SequenceScene.h"

#include <algorithm>
#include <cmath>

namespace desktop::sequence {
namespace {

constexpr std::uint32_t black = 0xff000000;
constexpr std::uint32_t white = 0xffffffff;
constexpr std::uint32_t inactive = 0xffc0c0c0;
constexpr std::uint32_t active = 0xffffffc0;
constexpr float ruleWidth = 2;

void paintDisclosure(Painter& painter, Disclosure disclosure);

void paintFocusDots(Painter& painter, Rect bounds, std::uint32_t colour) {
    if (bounds.empty()) return;
    for (auto x = bounds.x; x < bounds.right(); x += 2) {
        painter.fill({x, bounds.y, 1, 1}, colour);
        painter.fill({x, bounds.bottom() - 1, 1, 1}, colour);
    }
    for (auto y = bounds.y + 2; y < bounds.bottom() - 1; y += 2) {
        painter.fill({bounds.x, y, 1, 1}, colour);
        painter.fill({bounds.right() - 1, y, 1, 1}, colour);
    }
}

void paintBeat(Painter& painter, Beat beat, float top, float bottom, float header, bool avoidHeader = true) {
    if (avoidHeader && beat.x == header && beat.measure && !beat.selected)
        return;
    const auto width = beat.measure ? ruleWidth : 1;
    const auto colour = beat.measure ? (beat.selected ? white : black)
                                     : (beat.selected ? 0xffcccc65 : 0xff343399);
    painter.fill({beat.x - std::floor(width / 2), top, width, bottom - top}, colour);
}

void paintRuler(Painter& painter, const Ruler& ruler) {
    const auto area = ruler.area;
    const auto body = ruler.music;
    const auto rowHeight = area.height / 2;
    painter.fill(area, white);
    painter.verticalGradient({area.x, area.y, body.x - area.x, area.height}, inactive, white);
    painter.verticalGradient(body, ruler.active ? active : inactive, white);
    painter.verticalGradient(ruler.selection, 0xff000034, black);
    for (const auto& mark : ruler.measures)
        paintBeat(painter, mark.beat, area.y, area.bottom(), area.x);
    if (!body.empty() && body.right() < area.right())
        painter.fill({body.right(), area.y, ruleWidth, area.height}, black);
    painter.clip({body.x, area.y, body.width, rowHeight}, [&] {
        auto labelEnd = body.x;
        for (const auto& [beat, label] : ruler.seconds) {
            paintBeat(painter, beat, area.y, area.y + (beat.measure ? 5 : 3), area.x, false);
            if (beat.x < labelEnd)
                continue;
            labelEnd = beat.x + 6 + painter.text({beat.x + 2, area.y, 80, rowHeight},
                label, Font::caption, 12, beat.selected ? white : black);
        }
    });
    if (ruler.showMeasures) {
        auto labelEnd = area.x;
        for (const auto& [beat, label] : ruler.measures) {
            if (label.empty() || beat.x < labelEnd || beat.x >= body.right())
                continue;
            labelEnd = beat.x + 6 + painter.text({beat.x + 3, area.y + rowHeight, 80, rowHeight},
                label, Font::caption, 12, beat.selected ? white : black);
        }
    }
    painter.fill({area.right() - ruleWidth, area.y, ruleWidth, area.height}, black);
    painter.fill({area.x, area.y, area.width, ruleWidth}, black);
    painter.fill({area.x, area.bottom() - 1, area.width, 1}, black);
}

void paintKeyboard(Painter& painter, const Part& part) {
    for (const auto& [band, pressed, labelHeight, label] : part.keys) {
        const auto key = band.bounds;
        painter.fill(key, pressed ? 0xff86a7da : band.sharp ? black : 0xffffffe8);
        if (!band.sharp)
            painter.fill({key.x, key.bottom() - 1, key.width, 1}, black);
        if (!label.empty())
            painter.text({key.x + 2, key.y, key.width - 2, key.height}, label, Font::pitch,
                         labelHeight, band.sharp && !pressed ? white : black);
    }
    const auto keyboard = part.keyboard;
    painter.fill({keyboard.x, keyboard.bottom() - 1, keyboard.width, 1}, black);
}

void paintScore(Painter& painter, const Score& score) {
    const auto area = score.area;
    const auto grid = score.grid;
    painter.fill(area, white);
    painter.verticalGradient({area.x, area.y, grid.x - area.x, area.height}, score.active ? active : inactive, white);
    if (score.compact)
        painter.verticalGradient({grid.x, grid.y, grid.width, grid.height - 1}, score.active ? active : inactive, white);
    else if (score.active)
        painter.verticalGradient(grid, active, white);
    for (const auto& [band, sharp] : score.pitches) {
        if (sharp)
            painter.fill(band, 0xffe6e6e6);
        const auto outside = sharp ? 0xffc9c9ce : 0xffe0e0e0;
        painter.fill({band.x, band.y, score.leadInEnd - band.x, band.height}, outside);
        painter.fill({score.extensionStart, band.y, band.right() - score.extensionStart, band.height}, outside);
        painter.fill({band.x, band.y, band.width, 1}, black);
    }
    painter.clip(grid, [&] {
        painter.verticalGradient(score.selection, 0xff080820, black);
        for (const auto x : score.snapLines)
            painter.fill({x, grid.y, 1, grid.height}, 0xffccccff);
        for (const auto& pitch : score.pitches)
            painter.fill({score.selection.x, pitch.bounds.y, score.selection.width, 1}, white);
        for (const auto beat : score.beats)
            paintBeat(painter, beat, grid.y, grid.bottom(), area.x);
    });
    if (grid.right() > area.x && grid.right() < area.right())
        painter.fill({grid.right(), area.y, ruleWidth, area.height}, black);
    for (const auto& [note, selected] : score.notes)
        painter.fill(note, selected ? 0xffff0100 : 0xff0a0aff, true);
    painter.fill({area.x, area.y, area.width, 1}, black);
    painter.fill({area.x, area.bottom() - score.bottomRule, area.width, score.bottomRule}, black);
    painter.fill({area.right() - ruleWidth, area.y, ruleWidth, area.height}, black);
}

void paintSelection(Painter& painter, Rect selection) {
    if (selection.empty())
        return;
    constexpr auto border = 0xff000080;
    painter.fill(selection, 0x303366cc, true);
    painter.fill({selection.x, selection.y, selection.width, 1}, border);
    painter.fill({selection.x, selection.bottom() - 1, selection.width, 1}, border);
    painter.fill({selection.x, selection.y, 1, selection.height}, border);
    painter.fill({selection.right() - 1, selection.y, 1, selection.height}, border);
}

constexpr float curveDashes[]{3, 2};

}

void paintControllerCurve(Painter& painter, const ControllerCurve& curve) {
    if (curve.edge.size() < 2) return;
    auto polygon = curve.edge;
    polygon.push_back({curve.edge.back().x, curve.baseline});
    polygon.push_back({curve.edge.front().x, curve.baseline});
    painter.fillPolygon(polygon, curve.preview ? (curve.colour & 0x00ffffff) | 0x2e000000 : curve.colour);
    if (curve.preview) {
        painter.stroke(curve.edge, 1.5f, curve.colour, curveDashes);
        return;
    }
    painter.stroke(curve.edge, 1, curve.colour);
    const auto& outline = curve.outlineFollowsBaseline ? polygon : curve.edge;
    const auto [left, right] = std::ranges::minmax_element(outline, {}, &Point::x);
    const auto [top, bottom] = std::ranges::minmax_element(outline, {}, &Point::y);
    const auto width = std::max(1.0f, right->x - left->x);
    const auto height = std::max(1.0f, bottom->y - top->y);
    const auto middleX = (left->x + right->x) / 2;
    const auto middleY = (top->y + bottom->y) / 2;
    const float columns[]{middleX - width / 2, middleX, middleX + width / 2};
    const float rows[]{middleY - height / 2, middleY, middleY + height / 2};
    const Point frame[]{{columns[0], rows[0]}, {columns[2], rows[0]}, {columns[2], rows[2]},
        {columns[0], rows[2]}, {columns[0], rows[0]}};
    painter.stroke(frame, 1, curve.selected ? black : 0x73000000);
    if (curve.selected)
        for (const auto y : rows)
            for (const auto x : columns)
                if (x != middleX || y != middleY) painter.fill({x - 2, y - 2, 4, 4}, black);
    painter.fill(curve.instant, curve.colour);
}

namespace {

void paintControllerLane(Painter& painter, const ControllerLane& lane) {
    const auto area = lane.area;
    const auto grid = lane.grid;
    painter.fill(area, white);
    painter.verticalGradient(grid, lane.focused ? active : inactive, white);
    if (lane.zeroLine)
        painter.fill({grid.x, *lane.zeroLine, grid.width, 1}, 0xffa0a099);
    painter.clip(grid, [&] {
        painter.verticalGradient(lane.selection, 0xff080820, black);
        for (const auto x : lane.snapLines)
            painter.fill({x, grid.y, 1, grid.height}, 0xffccccff);
        for (const auto beat : lane.beats)
            paintBeat(painter, beat, grid.y, grid.bottom(), area.x);
    });
    if (grid.right() > area.x && grid.right() < area.right())
        painter.fill({grid.right(), area.y, ruleWidth, area.height}, black);
    for (const auto& curve : lane.curves)
        paintControllerCurve(painter, curve);
    for (const auto rectangle : lane.movingCurves) {
        const Point path[]{{rectangle.x, rectangle.y}, {rectangle.right(), rectangle.y},
            {rectangle.right(), rectangle.bottom()}, {rectangle.x, rectangle.bottom()}, {rectangle.x, rectangle.y}};
        painter.stroke(path, 1.5f, black, curveDashes);
    }
    painter.fill({area.x, area.y, area.width, 1}, black);
    painter.fill({area.x, area.bottom() - lane.bottomRule, area.width, lane.bottomRule}, black);
    painter.fill({area.right() - ruleWidth, area.y, ruleWidth, area.height}, black);
}

void paintMuteBody(Painter& painter, const TimingRow& row, const MuteBody& mute) {
    const auto area = row.area;
    if (!mute.summary.empty()) {
        const Rect caption{area.x + 2, area.y, area.width - 42, 16};
        painter.text(caption, mute.summary, Font::caption, 10, black, TextAlignment::left, 0.65f);
        painter.clip(row.range, [&] {
            painter.text(caption, mute.summary, Font::caption, 10, white, TextAlignment::left, 0.65f);
        });
        return;
    }
    for (const auto y : mute.rules) {
        painter.fill({area.x, y, row.grid.right() - area.x, 1}, black);
        painter.fill({row.range.x, y, row.range.width, 1}, white);
    }
    if (!mute.issue.empty())
        painter.text({area.x + 4, area.y, area.width - 18, mute.channelHeight}, mute.issue, Font::caption, 12, 0xff800000);
    for (const auto& caption : mute.captions) {
        const auto beat = caption.beat;
        if (caption.destination) {
            painter.text(beat, std::to_string(*caption.destination), Font::caption, 9, caption.colour,
                TextAlignment::centre);
        } else {
            const auto x = beat.x + beat.width / 2;
            const auto y = beat.y + beat.height / 2;
            const Point descending[]{{x - 4, y - 4}, {x + 4, y + 4}};
            const Point ascending[]{{x - 4, y + 4}, {x + 4, y - 4}};
            painter.stroke(descending, 1.6f, caption.colour);
            painter.stroke(ascending, 1.6f, caption.colour);
        }
    }
    for (const auto bounds : mute.selected)
        painter.fill(bounds, 0xff000080);
    for (const auto box : mute.drag) {
        constexpr auto colour = 0xff254779;
        painter.fill({box.x, box.y, box.width, 1}, colour);
        painter.fill({box.x, box.bottom() - 1, box.width, 1}, colour);
        painter.fill({box.x, box.y + 1, 1, box.height - 2}, colour);
        painter.fill({box.right() - 1, box.y + 1, 1, box.height - 2}, colour);
    }
}

void paintTriggerCaption(Painter& painter, const TimingRow& row, const TriggerCaption& trigger) {
    const auto font = trigger.stacked ? Font::timingItalic : Font::timingBold;
    const auto size = trigger.stacked ? 13.0f : 12.0f;
    const auto textWidth = std::ceil(painter.textWidth(trigger.text, font, size)) + 2;
    auto box = trigger.beat;
    box.width = std::min(trigger.limit - box.x, std::max(box.width, textWidth));
    painter.clip(box, [&] {
        const auto textY = box.y - 1;
        if (trigger.invalid) {
            painter.fill(box, trigger.selected ? 0xffa9c1d9 : 0xffe2cbbb);
            painter.fill({box.x, box.y, box.width, 1}, black);
            painter.fill({box.x, box.bottom() - 1, box.width, 1}, black);
            painter.fill({box.x, box.y + 1, 1, box.height - 2}, black);
            painter.fill({box.right() - 1, box.y + 1, 1, box.height - 2}, black);
            painter.text({box.x + 2, textY, box.width - 4, 16}, trigger.text, font, size, black);
            return;
        }
        if (trigger.selected) {
            painter.verticalGradient(box, trigger.stacked ? 0xff000026 : black, black);
            for (auto x : trigger.beatEnds)
                painter.fill({x, box.bottom() - 5, 1, 5}, 0xffe0e1df);
        }
        const Rect text{box.x + 1, textY, textWidth, 16};
        painter.text(text, trigger.text, font, size, trigger.selected ? white : black);
        if (!trigger.selected && row.invertTriggerCaption)
            painter.clip(row.selectedCell, [&] { painter.text(text, trigger.text, font, size, white); });
    });
}

void paintTimingRow(Painter& painter, const TimingRow& row) {
    const auto area = row.area;
    const auto grid = row.grid;
    painter.fill(area, white);
    painter.verticalGradient({area.x, area.y, grid.x - area.x, area.height - 1}, inactive, white);
    painter.verticalGradient({grid.x, grid.y, grid.width, grid.height - 1}, row.focused ? active : inactive, white);
    painter.verticalGradient(row.range, 0xff080820, black);
    for (const auto y : row.waveLayerRules)
        painter.fill({area.x, y, grid.right() - area.x, 1}, 0xff777777);
    for (const auto beat : row.beats) paintBeat(painter, beat, grid.y, grid.bottom(), area.x, row.skipHeaderBeat);
    if (row.mute) paintMuteBody(painter, row, *row.mute);
    if (row.hatch) {
        const auto& hatch = *row.hatch;
        const auto visible = hatch.bounds.intersect(painter.dirty());
        painter.clip(visible, [&] {
            const auto start = hatch.origin + std::floor((visible.x - hatch.origin) / 6) * 6 - 24;
            const auto top = hatch.bounds.y, bottom = hatch.bounds.bottom();
            for (auto x = start; x < visible.right(); x += 6) {
                const Point ascending[]{{x, bottom}, {x + 22, top}};
                const Point descending[]{{x, top}, {x + 22, bottom}};
                painter.stroke(ascending, 1, 0x30707070);
                painter.stroke(descending, 1, 0x30707070);
            }
        });
    }
    for (const auto x : row.snapLines)
        painter.fill({x, area.y, 1, area.height - 1}, 0xffccccff);
    for (const auto& [bounds, colour] : row.markers)
        painter.fill(bounds, colour);
    painter.verticalGradient(row.selectedCell, row.selectionTop, row.selectionBottom);
    painter.clip(row.selectedCell, [&] {
        for (const auto beat : row.selectedBeats)
            paintBeat(painter, beat, row.selectedCell.y, row.selectedCell.bottom(), area.x);
        if (row.selectionOutline) {
            painter.fill({row.selectedCell.x, row.selectedCell.y, 1, row.selectedCell.height}, white);
            painter.fill({row.selectedCell.right() - 1, row.selectedCell.y, 1, row.selectedCell.height}, white);
        }
    });

    constexpr auto size = 12.0f;
    for (const auto bounds : row.selectedScriptBeats)
        painter.verticalGradient(bounds, 0xff000034, black);
    for (const auto& trigger : row.triggers)
        paintTriggerCaption(painter, row, trigger);
    for (const auto& band : row.bands) {
        const auto width = std::min(band.label.width,
            std::ceil(painter.textWidth(band.text, Font::timingBold, size)) + 1);
        const auto right = width > 0 ? std::max(band.cell.right(), band.label.x + width) : band.cell.right();
        if (band.selected) {
            painter.fill({band.cell.x, band.cell.y, right - band.cell.x, band.cell.height}, black);
        } else if (right > band.cell.right()) {
            painter.verticalGradient({band.cell.x, area.y, right - band.cell.x, area.height - 1},
                row.focused ? active : inactive, white);
        }
        painter.clip({band.label.x, band.label.y, width, band.label.height}, [&] {
            painter.text({band.label.x, band.label.y, width, band.label.height}, band.text, Font::timingBold,
                size, band.selected ? white : black);
        });
    }
    painter.clip(row.labelClip.value_or(grid), [&] {
        for (const auto& script : row.scripts) {
            const auto font = script.stacked ? Font::timingItalic : Font::timingBold;
            const auto textWidth = std::ceil(painter.textWidth(script.text, font, size)) + 4;
            const auto box = script.beat;
            const auto width = std::min({script.limit - box.x, std::max(box.width, textWidth), 180.0f});
            painter.text({box.x + 2, box.y - 1, width - 4, 16}, script.text, font, size,
                script.selected ? white : black, TextAlignment::left, script.fit ? 0.55f : 1.0f);
        }
        for (const auto& lyric : row.lyrics) {
            const auto font = lyric.stacked ? Font::timingItalic : Font::timingBold;
            const auto height = lyric.stacked ? 13.0f : size;
            const auto width = std::min(lyric.bounds.width, std::ceil(painter.textWidth(lyric.text, font, height)) + 2);
            const Rect box{lyric.bounds.x, lyric.bounds.y, width, lyric.bounds.height};
            if (lyric.selected) {
                const auto right = std::max(std::min(lyric.beatEnd, lyric.bounds.right()), box.right());
                painter.verticalGradient({box.x, box.y, right - box.x, box.height}, 0xff000035, black);
                if (lyric.beatEnd < right)
                    painter.fill({lyric.beatEnd, box.y, 1, box.height}, 0xffcccc65);
            }
            painter.clip(box, [&] {
                painter.text({box.x + 1, box.y - 1, box.width - 1, 16}, lyric.text, font,
                    height, lyric.selected ? white : black);
            });
        }
        for (const auto& clock : row.clockLabels) {
            const auto width = std::ceil(painter.textWidth(clock.text, Font::timingBold, size)) + 2;
            if (clock.right - grid.x >= width)
                painter.text({std::min(clock.column + 2, clock.right - width), area.y, width, 16},
                    clock.text, Font::timingBold, size, clock.colour);
        }
        for (const auto& label : row.labels) {
            painter.text(label.bounds, label.text, label.font, label.size, label.colour,
                TextAlignment::left, label.minimumHorizontalScale);
            if (label.rangeColour)
                painter.clip(row.range, [&] {
                    painter.text(label.bounds, label.text, label.font, label.size, *label.rangeColour,
                        TextAlignment::left, label.minimumHorizontalScale);
                });
        }
        if (row.previous && row.inherited) {
            const auto& previous = *row.previous;
            const auto labelRight = std::min(previous.bounds.right(),
                previous.bounds.x + std::ceil(painter.textWidth(previous.text, previous.font, previous.size)));
            if (labelRight > area.x) return;
            const auto& label = *row.inherited;
            auto bounds = label.bounds;
            auto advance = 0.0f;
            for (const auto& neighbour : row.labelsBesideInherited) {
                advance = std::max(advance, std::ceil(painter.textWidth(neighbour, label.font, label.size)) + 2);
            }
            bounds.x += advance;
            bounds.width -= advance;
            const auto width = std::min(bounds.width, std::ceil(painter.textWidth(label.text, label.font, label.size)) + 1);
            painter.fill({bounds.x, bounds.y + 2, width, bounds.height - 3}, 0xffdadada);
            painter.text(bounds, label.text, label.font, label.size, label.colour);
        }
    });
    if (!row.parameters.empty() || !row.parameterPreviews.empty())
        painter.clip(row.parameterClip.value_or(area), [&] {
            for (const auto& curve : row.parameters) {
                painter.fill(curve.background, curve.backgroundColour);
                if (curve.edge.empty()) continue;
                auto fill = curve.edge;
                fill.push_back({curve.edge.back().x, curve.baseline});
                fill.push_back({curve.edge.front().x, curve.baseline});
                if (curve.echoExtent) {
                    painter.stroke(curve.edge, 1, curve.lineColour);
                    painter.fillPolygon(fill, curve.lineColour);
                    const auto box = *curve.echoExtent;
                    const Point perimeter[]{{box.x, box.y}, {box.right(), box.y}, {box.right(), box.bottom()},
                        {box.x, box.bottom()}, {box.x, box.y}};
                    painter.stroke(perimeter, curve.echoSelected ? 0.75f : 1, curve.echoSelected ? black : 0xad000000);
                    for (const auto mark : curve.handles)
                        painter.fill(mark, black);
                } else {
                    painter.fillPolygon(fill, (curve.lineColour & 0x00ffffff) | 0xad000000);
                    painter.stroke(curve.edge, 1.3f, curve.lineColour);
                    for (const auto mark : curve.handles)
                        painter.fill(mark, curve.lineColour);
                }
            }
            for (const auto box : row.parameterPreviews) {
                const Point perimeter[]{{box.x, box.y}, {box.right(), box.y}, {box.right(), box.bottom()},
                    {box.x, box.bottom()}, {box.x, box.y}};
                constexpr float dashes[]{3, 2};
                painter.stroke(perimeter, 1, black, dashes);
            }
        });
    if (row.parameterDisclosure)
        paintDisclosure(painter, *row.parameterDisclosure);
    for (const auto& wave : row.waves) {
        painter.clip(wave.clip, [&] {
            painter.fill(wave.preview, 0xffb7cce3);
            painter.fill(wave.resizeHandle, wave.colour);
            paintFocusDots(painter, wave.focus, black);
            const auto& label = wave.label;
            painter.text(label.bounds, label.text, label.font, label.size, label.colour);
            if (!wave.outline.empty()) {
                const auto box = wave.outline;
                const Point outline[]{{box.x, box.y}, {box.right(), box.y}, {box.right(), box.bottom()},
                    {box.x, box.bottom()}, {box.x, box.y}};
                constexpr float dashes[]{3, 2};
                painter.stroke(outline, 1, black, dashes);
            }
            for (const auto peak : wave.peaks)
                painter.fill(peak, wave.colour, true);
        });
    }
    if (row.waveDrop) {
        const auto& drop = *row.waveDrop;
        const auto box = drop.bounds;
        constexpr auto colour = 0xff173672;
        painter.fill(box, 0x22173672);
        painter.fill({box.x, box.y, box.width, 1}, colour);
        painter.fill({box.x, box.bottom() - 1, box.width, 1}, colour);
        painter.fill({box.x, box.y, 1, box.height}, colour);
        painter.fill({box.right() - 1, box.y, 1, box.height}, colour);
        painter.fill({drop.position, box.y, 1, box.height}, colour);
    }
    if (grid.right() > area.x && grid.right() < area.right())
        painter.fill({grid.right(), area.y, ruleWidth, area.height}, black);
    painter.fill({area.x, area.y, area.width, 1}, black);
    painter.fill({area.x, area.bottom() - row.bottomRule, area.width, row.bottomRule}, black);
    painter.fill({area.right() - ruleWidth, area.y, ruleWidth, area.height}, black);
}

void paintDisclosure(Painter& painter, Disclosure disclosure) {
    const auto face = disclosure.bounds;
    const auto light = disclosure.down ? 0xff787878 : white;
    const auto dark = disclosure.down ? white : 0xff777777;
    const auto inner = disclosure.down ? 0xffe0e0e0 : 0xffb3b3b3;
    painter.fill(face, disclosure.down ? 0xffd9d9d9 : 0xffeeeeee);
    painter.fill({face.x, face.y, face.width, 1}, light);
    painter.fill({face.x, face.y, 1, face.height}, light);
    painter.fill({face.x, face.bottom() - 1, face.width, 1}, dark);
    painter.fill({face.right() - 1, face.y, 1, face.height}, dark);
    painter.fill({face.x + 1, face.bottom() - 2, face.width - 2, 1}, inner);
    painter.fill({face.right() - 2, face.y + 1, 1, face.height - 2}, inner);
    const auto offset = disclosure.down ? 1 : 0;
    if (disclosure.expanded) {
        painter.fill({face.x + std::floor(face.width / 2) - 3 + offset, face.bottom() - 6 + offset, 7, 2}, black);
    } else {
        const auto x = face.x + std::trunc((face.width - 11) / 2) + offset;
        const auto y = face.y + std::trunc((face.height - 10) / 2) + offset;
        painter.fill({x, y, 11, 2}, black);
        painter.fill({x, y + 2, 1, 8}, black);
        painter.fill({x + 10, y + 2, 1, 8}, black);
        painter.fill({x + 1, y + 9, 9, 1}, black);
    }
    if (disclosure.focused)
        paintFocusDots(painter, {face.x + 2, face.y + 2, face.width - 4, face.height - 4}, inner);
}

}

void paintScene(Painter& painter, const Scene& scene) {
    painter.clip(scene.ruler.area, [&] {
        paintRuler(painter, scene.ruler);
        painter.positionLine(scene.positionLine);
    });
    for (const auto& part : scene.parts) {
        painter.clip(part.keyboardClip, [&] { paintKeyboard(painter, part); });
        if (!part.score)
            continue;
        for (const auto region : part.score->visibleRegions) {
            painter.clip(region, [&] {
                paintScore(painter, *part.score);
                paintSelection(painter, scene.selection);
                painter.fill(scene.insertion, 0x80000000);
                painter.positionLine(scene.positionLine);
            });
        }
    }
    for (const auto& lane : scene.controllers) {
        painter.clip(lane.clip, [&] {
            paintControllerLane(painter, lane);
            paintSelection(painter, scene.selection);
            painter.positionLine(scene.positionLine);
        });
    }
    for (const auto& summary : scene.controllerSummaries) {
        painter.clip(summary.clip, [&] {
            painter.fill(summary.area, white);
            painter.verticalGradient(summary.leading, inactive, white);
            painter.verticalGradient(summary.grid, summary.focused ? active : inactive, white);
            painter.verticalGradient(summary.selection, 0xff080820, black);
            const auto end = summary.grid.right();
            if (end > summary.area.x && end < summary.area.right())
                painter.fill({end, summary.area.y, ruleWidth, summary.area.height}, black);
            painter.fill({summary.area.x, summary.area.bottom() - summary.bottomRule,
                          summary.area.width, summary.bottomRule}, black);
            painter.fill({summary.area.right() - ruleWidth, summary.area.y, ruleWidth, summary.area.height}, black);
            painter.text(summary.caption, summary.text, Font::caption, 11, black);
            paintSelection(painter, scene.selection);
            painter.positionLine(scene.positionLine);
        });
    }
    for (const auto& row : scene.timing) {
        painter.clip(row.clip, [&] {
            paintTimingRow(painter, row);
            if (!row.waveLayerRules.empty()) paintSelection(painter, scene.selection);
            painter.positionLine(scene.positionLine);
        });
    }
    for (const auto& disclosure : scene.disclosures)
        painter.clip(disclosure.clip.value_or(disclosure.bounds), [&] { paintDisclosure(painter, disclosure); });
}

static void paintVerticalGridLine(Painter& painter, Rect area, VerticalGridLine line) {
    using Kind = VerticalGridLine::Kind;
    const auto colour = line.kind == Kind::measure ? black :
        line.kind == Kind::beat ? 0xff343399 : 0xffccccff;
    painter.fill({area.x, line.y, area.width, line.kind == Kind::measure ? ruleWidth : 1}, colour);
}

static void paintOutline(Painter& painter, Rect bounds, std::uint32_t colour) {
    if (bounds.empty()) return;
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, colour);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, colour);
    painter.fill({bounds.x, bounds.y + 1, 1, bounds.height - 2}, colour);
    painter.fill({bounds.right() - 1, bounds.y + 1, 1, bounds.height - 2}, colour);
}

void paintVerticalHeader(Painter& painter, const VerticalHeader& header) {
    const auto area = header.area;
    const auto selector = header.selector;
    painter.clip(header.clip, [&] {
        if (header.ruler) {
            painter.fill(area,inactive);
        } else {
            painter.horizontalGradient(area,header.active ? active : inactive,white);
            painter.fill({area.x,area.y,area.width,std::min(16.0f,area.height)},0xffe1e1ff);
        }
        painter.fill(selector,0xfff3f3f3);
        painter.fill({selector.x + 1,selector.y + 1,selector.width - 2,selector.height - 2},
            header.selected ? 0xffe72c36 : 0xffb8b8b8);
        const auto& label = header.label;
        painter.text(label.bounds,label.text,label.font,label.size,label.colour);
        for (const auto& button : header.buttons) {
            painter.fill(button.bounds,0xfff5f5f5);
            paintOutline(painter,button.bounds,0xff858585);
            if (!button.svg.empty()) painter.svg(button.icon,button.svg);
            if (button.label) {
                const auto& text = *button.label;
                painter.text(text.bounds,text.text,text.font,text.size,text.colour,button.alignment);
            }
        }
        if (!header.ruler)
            painter.fill({area.right() - 1,selector.y,1,area.bottom() - selector.y},black);
        painter.fill({area.x,area.bottom()-1,area.width,1},black);
    });
}

void paintVerticalRuler(Painter& painter, const VerticalRuler& ruler, Rect position, bool playing) {
    const auto area = ruler.area;
    painter.clip(area, [&] {
        painter.horizontalGradient(area, ruler.active ? active : inactive, white);
        painter.fill(ruler.selection, black);
        for (const auto& mark : ruler.marks) {
            paintVerticalGridLine(painter, area, mark.line);
            if (mark.label) {
                const auto& label = *mark.label;
                painter.text(label.bounds, label.text, label.font, label.size, label.colour, TextAlignment::right);
            }
        }
        for (const auto& label : ruler.seconds)
            painter.text(label.bounds, label.text, label.font, label.size, label.colour);
        painter.fill(ruler.loop, 0xff263f86);
        for (const auto& flag : ruler.boundaries) {
            const auto [x, y] = flag.base;
            const Point triangle[]{{x,y}, {x + 6,y}, {x + 3,flag.tip}};
            painter.fillPolygon(triangle, flag.colour);
            painter.fill({x,y,7,1}, flag.colour);
        }
        painter.fill({area.right() - ruleWidth, area.y, ruleWidth, area.height}, black);
        painter.fill(position, playing ? 0xffff0000 : 0xff1818c0);
    });
}

void paintVerticalScore(Painter& painter, const VerticalScore& score, Rect position, bool playing) {
    constexpr auto pitchRule = 0xff887f6d;
    const auto roll = score.roll;
    const auto keyboard = score.keyboard;
    painter.clip(score.clip, [&] {
        painter.fill(roll, white);
        if (score.active)
            painter.horizontalGradient(roll, active, white);
        for (const auto& [band, sharp] : score.pitches) {
            if (sharp) painter.fill(band, 0xffe6e6e6);
            painter.fill({band.x, band.y, 1, band.height}, pitchRule);
        }
        painter.clip(roll, [&] {
            for (const auto& line : score.lines)
                paintVerticalGridLine(painter, roll, line);
            for (const auto& [note, selected] : score.notes)
                painter.fill(note, selected ? 0xffff0100 : 0xff0a0aff);
            paintOutline(painter, score.lasso, 0xff000080);
            painter.fill(score.range, 0x44232c57);
        });
        painter.clip(keyboard, [&] {
            painter.fill(keyboard, 0xffffffe8);
            for (const auto& key : score.keys) {
                const auto bounds = key.band.bounds;
                if (key.band.sharp) {
                    painter.fill(bounds, black);
                } else {
                    painter.fill({bounds.x, bounds.y, 1, bounds.height}, pitchRule);
                    if (!key.label.empty())
                        painter.text({bounds.x + 1, bounds.bottom() - key.labelHeight,
                            bounds.width - 1, key.labelHeight}, key.label, Font::caption, 10, black);
                }
            }
        });
        painter.fill({roll.right() - 1, roll.y, 1, roll.height + keyboard.height}, black);
        painter.fill({keyboard.x, keyboard.y, keyboard.width, 1}, black);
        painter.fill(position, playing ? 0xffff0000 : 0xff1818c0);
    });
}

void paintVerticalColumn(Painter& painter, const VerticalColumn& column, Rect position, bool playing) {
    const auto area = column.area;
    painter.clip(column.clip, [&] {
        painter.horizontalGradient(area, column.active ? active : inactive, white);
        for (const auto line : column.lines) paintVerticalGridLine(painter, area, line);
        for (const auto& item : column.events) {
            painter.fill(item.background, item.colour);
            const auto& label = item.label;
            painter.text(label.bounds, label.text, label.font, label.size, label.colour, item.alignment);
        }
        for (const auto& curve : column.curves) {
            painter.fill(curve.background, curve.backgroundColour);
            painter.stroke(curve.points, 1.4f, curve.colour);
            for (const auto handle : curve.handles) painter.fill(handle, curve.colour);
        }
        for (const auto& wave : column.waves) {
            const auto ink = wave.selected ? 0xff25205c : 0xff485c74;
            painter.fill(wave.bounds, wave.selected ? 0xffffffb8 : 0xffd8e4ef);
            paintOutline(painter, wave.bounds, ink);
            for (const auto peak : wave.peaks) painter.fill(peak, ink);
            painter.fill(wave.caption, wave.selected ? 0xffffffb8 : 0xffeef4ff);
            const auto& label = wave.label;
            painter.text(label.bounds, label.text, label.font, label.size, label.colour);
        }
        if (column.waveDrop) {
            painter.fill(area, 0x22173672);
            paintOutline(painter, area, 0xff173672);
            painter.fill({area.x,*column.waveDrop,area.width,1}, 0xff173672);
        }
        for (const auto preview : column.previews) paintOutline(painter, preview, 0xff172c68);
        painter.fill(column.range, 0x44232c57);
        painter.fill({area.right() - 1, area.y, 1, area.height}, black);
        painter.fill(position, playing ? 0xffff0000 : 0xff1818c0);
    });
}

}
