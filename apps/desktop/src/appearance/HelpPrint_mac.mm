#import <AppKit/AppKit.h>

#include "HelpCatalog.h"
#include <cmath>

namespace desktop {
namespace {

void append(NSMutableAttributedString* document, const juce::String& text, CGFloat size,
            bool bold, CGFloat spacing) {
    auto* style = [[[NSMutableParagraphStyle alloc] init] autorelease];
    style.paragraphSpacing = spacing;
    auto* font = bold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size];
    auto* line = [[[NSAttributedString alloc]
        initWithString:[NSString stringWithUTF8String:(text + "\n").toRawUTF8()]
        attributes:@{NSFontAttributeName: font, NSParagraphStyleAttributeName: style}] autorelease];
    [document appendAttributedString:line];
}

}

void printHelpTopic(const HelpTopic& topic) {
    @autoreleasepool {
        auto* document = [[[NSMutableAttributedString alloc] init] autorelease];
        append(document, topic.title, 18, true, 14);
        for (const auto& block : topic.body) {
            switch (block.type) {
                case HelpBlock::Type::paragraph:
                    append(document, block.text, 11, false, 8);
                    break;
                case HelpBlock::Type::heading:
                    append(document, block.text, 13, true, 6);
                    break;
                case HelpBlock::Type::list:
                    for (const auto& item : block.rows.front())
                        append(document, juce::String::fromUTF8("•  ") + item, 11, false, 4);
                    break;
                case HelpBlock::Type::table:
                    for (std::size_t row = 0; row < block.rows.size(); ++row)
                        append(document, block.rows[row].joinIntoString("   "), 11, row == 0, 4);
                    break;
                case HelpBlock::Type::link:
                    append(document, block.text, 11, false, 3);
                    break;
            }
        }

        NSPrintInfo* info = [[[NSPrintInfo sharedPrintInfo] copy] autorelease];
        const auto width = info.paperSize.width - info.leftMargin - info.rightMargin;
        info.horizontalPagination = NSPrintingPaginationModeFit;
        info.verticalPagination = NSPrintingPaginationModeAutomatic;
        info.verticallyCentered = NO;
        auto* view = [[[NSTextView alloc] initWithFrame:NSMakeRect(0, 0, width, 0)] autorelease];
        view.verticallyResizable = YES;
        view.textContainerInset = NSZeroSize;
        view.textContainer.widthTracksTextView = YES;
        [view.textStorage setAttributedString:document];
        [view.layoutManager ensureLayoutForTextContainer:view.textContainer];
        const auto bounds = [view.layoutManager usedRectForTextContainer:view.textContainer];
        [view setFrameSize:NSMakeSize(width, std::ceil(NSMaxY(bounds)))];

        auto* operation = [NSPrintOperation printOperationWithView:view printInfo:info];
        operation.jobTitle = [NSString stringWithUTF8String:topic.title.toRawUTF8()];
        [operation runOperation];
    }
}

}
