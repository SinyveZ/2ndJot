#import <Cocoa/Cocoa.h>

// Foundation owns the Markdown grammar. Its output is a map of style runs,
// never the editable string. TextKit, the pasteboard and disk share UTF-16
// source ranges, including all punctuation, whitespace and line breaks.
static NSAttributedStringKey const YSTaskMarker = @"YSMarkdownTask";
static NSAttributedStringKey const YSCodeBlock = @"YSMarkdownCodeBlock";

static NSTextCheckingResult *YSListPrefix(NSString *source, NSRange line) {
    static NSRegularExpression *pattern;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        pattern = [NSRegularExpression regularExpressionWithPattern:
            @"([ \\t]*(?:>[ \\t]*)*)([-+*]|[0-9]{1,9}[.)])[ \\t]+(?:\\[([ xX])\\](?=[ \\t]|$))?"
            options:0 error:NULL];
    });
    return [pattern firstMatchInString:source options:NSMatchingAnchored range:line];
}

static NSFont *YSMarkdownFont(NSFont *base, NSInteger level, NSInlinePresentationIntent flags) {
    CGFloat scale = level ? 1.0 + 0.065 * (6 - MIN(6, level)) : 1;
    CGFloat size = round(base.pointSize * scale);
    BOOL bold = level || (flags & NSInlinePresentationIntentStronglyEmphasized);
    if (flags & NSInlinePresentationIntentCode)
        return [NSFont monospacedSystemFontOfSize:round(size * 0.93) weight:bold ? NSFontWeightBold : NSFontWeightRegular];
    NSFontManager *manager = NSFontManager.sharedFontManager;
    NSFont *font = level ? [manager convertFont:base toSize:size] : base;
    if (bold) {
        font = [manager convertFont:font toHaveTrait:NSBoldFontMask];
        if (!([manager traitsOfFont:font] & NSBoldFontMask))
            font = [NSFont systemFontOfSize:size weight:NSFontWeightBold];
    }
    return font;
}

// Source columns are UTF-8 byte offsets. Resolve them locally to avoid
// scanning the whole document per run and to handle CRLF and emoji together.
static NSRange YSInlineRange(NSAttributedStringMarkdownSourcePosition *position, NSString *line, NSString *content) {
    if (position.startColumn < 1 || position.endColumn < position.startColumn ||
        position.endLine != position.startLine) return NSMakeRange(NSNotFound, 0);
    NSAttributedStringMarkdownSourcePosition *local = [[NSAttributedStringMarkdownSourcePosition alloc]
        initWithStartLine:1 startColumn:position.startColumn endLine:1 endColumn:position.endColumn];
    NSRange range = [local rangeInString:line];
    if (range.location <= line.length && range.length <= line.length - range.location &&
        [[line substringWithRange:range] isEqualToString:content]) return range;
    // Foundation can report a parent list's indentation on a continuation
    // line. Recover only unambiguous, literal matches on this same line.
    NSRange match = [line rangeOfString:content options:NSLiteralSearch];
    if (match.length && NSEqualRanges(match, [line rangeOfString:content options:NSLiteralSearch | NSBackwardsSearch]))
        return match;
    return NSMakeRange(NSNotFound, 0);
}

// Conceal only confirmed pairs. Unfinished markup stays visible while typing.
static void YSInlineDelimiters(NSString *text, NSRange span, NSInlinePresentationIntent flags,
                               BOOL link, NSMutableIndexSet *syntax) {
    NSUInteger left = span.location, right = NSMaxRange(span);
    NSUInteger count = ((flags & NSInlinePresentationIntentEmphasized) ? 1 : 0)
                     + ((flags & NSInlinePresentationIntentStronglyEmphasized) ? 2 : 0)
                     + ((flags & NSInlinePresentationIntentStrikethrough) ? 2 : 0);
    BOOL code = flags & NSInlinePresentationIntentCode;
    while (left && right < text.length && (count || code)) {
        unichar c = [text characterAtIndex:left-1];
        if ((code ? c != '`' : c != '*' && c != '_' && c != '~') || c != [text characterAtIndex:right]) break;
        [syntax addIndex:--left];
        [syntax addIndex:right++];
        if (!code) count--;
    }
    if (link && left && right + 2 < text.length && [text characterAtIndex:left-1] == '[' &&
        [text characterAtIndex:right] == ']' && [text characterAtIndex:right+1] == '(') {
        NSUInteger depth = 1;
        for (NSUInteger i = right + 2; i < text.length; i++) {
            unichar c = [text characterAtIndex:i];
            if (c == '\n' || c == '\r') break;
            if (c == '\\') { i++; continue; }
            if (c == '(') depth++;
            if (c == ')' && --depth == 0) {
                [syntax addIndex:left-1];
                [syntax addIndexesInRange:NSMakeRange(right, i+1-right)];
                break;
            }
        }
    }
}

static void YSStyleTask(NSMutableAttributedString *styled, NSRange line, NSTextCheckingResult *item, NSFont *base) {
    // Reserve a constant-width slot for the checkbox, so toggling x/space
    // never moves the body or changes a line break.
    NSUInteger start = [item rangeAtIndex:2].location;
    NSRange marker = NSMakeRange(start, NSMaxRange(item.range) - start);
    BOOL checked = [styled.string characterAtIndex:NSMaxRange(marker)-2] != ' ';
    CGFloat size = base.pointSize;
    NSFont *slot = [NSFont monospacedSystemFontOfSize:size * 1.95 / marker.length weight:NSFontWeightRegular];
    [styled addAttributes:@{YSTaskMarker:@(checked), NSFontAttributeName:slot,
        NSForegroundColorAttributeName:NSColor.clearColor} range:marker];

    NSMutableParagraphStyle *paragraph = [NSMutableParagraphStyle new];
    paragraph.minimumLineHeight = ceil(size * 1.2);
    paragraph.paragraphSpacing = round(size * 0.18);
    NSUInteger body = NSMaxRange(marker);
    while (body < NSMaxRange(line) && [NSCharacterSet.whitespaceCharacterSet characterIsMember:[styled.string characterAtIndex:body]]) body++;
    paragraph.headIndent = [[styled attributedSubstringFromRange:NSMakeRange(line.location, body-line.location)] size].width;
    [styled addAttribute:NSParagraphStyleAttributeName value:paragraph range:line];
    if (checked && body < NSMaxRange(line)) {
        [styled addAttributes:@{NSStrikethroughStyleAttributeName:@(NSUnderlineStyleSingle),
            NSForegroundColorAttributeName:[NSColor colorWithWhite:1 alpha:0.69]}
            range:NSMakeRange(body, NSMaxRange(line)-body)];
    }
}

static NSMutableIndexSet *YSRenderMarkdown(NSString *source, NSFont *base, NSMutableAttributedString *styled) {
    NSMutableIndexSet *syntax = [NSMutableIndexSet indexSet];
    NSAttributedStringMarkdownParsingOptions *options = [NSAttributedStringMarkdownParsingOptions new];
    options.appliesSourcePositionAttributes = YES;
    // Match NSStringEnumerationByLines even for pasted Unicode separators.
    // Only the parser gets this normalized copy, with identical UTF-16 offsets.
    NSString *input = source;
    for (NSString *separator in @[@"\u2028", @"\u2029", @"\xc2\x85"]) {
        if ([input containsString:separator]) input = [input stringByReplacingOccurrencesOfString:separator withString:@"\n"];
    }
    NSAttributedString *parsed = [[NSAttributedString alloc] initWithMarkdownString:input options:options baseURL:nil error:NULL];
    if (!parsed.length) return syntax;
    NSMutableArray<NSValue *> *lines = [NSMutableArray array];
    [source enumerateSubstringsInRange:NSMakeRange(0, source.length)
        options:NSStringEnumerationByLines | NSStringEnumerationSubstringNotRequired
        usingBlock:^(NSString *unused, NSRange line, NSRange enclosing, BOOL *stop) {
            [lines addObject:[NSValue valueWithRange:line]];
        }];
    NSColor *muted = [NSColor colorWithWhite:1 alpha:0.54];
    NSColor *tint = [NSColor colorWithRed:0.65 green:0.92 blue:1 alpha:1];
    NSDictionary *code = @{NSFontAttributeName:YSMarkdownFont(base, 0, NSInlinePresentationIntentCode),
        NSBackgroundColorAttributeName:[NSColor colorWithWhite:0 alpha:0.20]};
    __block NSInteger lastLine = 0;
    [parsed enumerateAttributesInRange:NSMakeRange(0, parsed.length) options:NSAttributedStringEnumerationLongestEffectiveRangeNotRequired
        usingBlock:^(NSDictionary *attributes, NSRange run, BOOL *stop) {
        NSAttributedStringMarkdownSourcePosition *p = attributes[NSMarkdownSourcePositionAttributeName];
        if (p.startLine < 1 || p.startLine > (NSInteger)lines.count) return;
        NSRange line = lines[p.startLine-1].rangeValue;
        NSPresentationIntent *block = attributes[NSPresentationIntentAttributeName];
        if (block.intentKind == NSPresentationIntentKindCodeBlock) {
            NSInteger end = MAX(p.startLine, MIN(p.endLine, (NSInteger)lines.count));
            NSRange range = NSUnionRange(line, lines[end-1].rangeValue);
            [styled addAttributes:code range:range];
            [styled addAttribute:YSCodeBlock value:@YES range:range];
            return;
        }
        NSInteger level = block.intentKind == NSPresentationIntentKindHeader ? block.headerLevel : 0;
        if (lastLine != p.startLine) {
            lastLine = p.startLine;
            if (level) {
                [styled addAttribute:NSFontAttributeName value:YSMarkdownFont(base, level, 0) range:line];
                NSMutableParagraphStyle *heading = [NSMutableParagraphStyle new];
                heading.paragraphSpacing = round(base.pointSize * 0.32);
                [styled addAttribute:NSParagraphStyleAttributeName value:heading range:line];
                NSUInteger i = line.location;
                while (i < NSMaxRange(line) && [source characterAtIndex:i] == ' ') i++;
                NSUInteger start = i;
                while (i < NSMaxRange(line) && [source characterAtIndex:i] == '#') i++;
                if (i-start == (NSUInteger)level && i < NSMaxRange(line) && [NSCharacterSet.whitespaceCharacterSet characterIsMember:[source characterAtIndex:i]])
                    [syntax addIndexesInRange:NSMakeRange(start, level+1)];
            }
            for (NSPresentationIntent *parent = block.parentIntent; parent; parent = parent.parentIntent) {
                if (parent.intentKind == NSPresentationIntentKindBlockQuote) {
                    [styled addAttribute:NSForegroundColorAttributeName value:tint range:line];
                    break;
                }
            }
            if (block.parentIntent.intentKind == NSPresentationIntentKindListItem) {
                NSTextCheckingResult *item = YSListPrefix(source, line);
                if (item && [item rangeAtIndex:3].location != NSNotFound) {
                    YSStyleTask(styled, line, item, base);
                } else if (item) {
                    [styled addAttribute:NSForegroundColorAttributeName value:tint range:[item rangeAtIndex:2]];
                }
            }
        }
        NSInlinePresentationIntent flags = [attributes[NSInlinePresentationIntentAttributeName] unsignedIntegerValue];
        BOOL link = attributes[NSLinkAttributeName] != nil;
        if (!link && !(flags & (NSInlinePresentationIntentCode | NSInlinePresentationIntentEmphasized |
                NSInlinePresentationIntentStronglyEmphasized | NSInlinePresentationIntentStrikethrough))) return;
        NSString *lineText = [source substringWithRange:line];
        NSRange span = YSInlineRange(p, lineText, [parsed.string substringWithRange:run]);
        if (!span.length) return;
        span.location += line.location;
        // A reference named "x" can otherwise style the inside of [x].
        if ([styled attribute:YSTaskMarker atIndex:span.location effectiveRange:NULL]) return;
        if (flags & NSInlinePresentationIntentCode) [styled addAttributes:code range:span];
        else if (flags & NSInlinePresentationIntentStronglyEmphasized)
            [styled addAttribute:NSFontAttributeName value:YSMarkdownFont(base, level, flags) range:span];
        if (flags & NSInlinePresentationIntentEmphasized)
            [styled addAttribute:NSObliquenessAttributeName value:@0.18 range:span];
        if (flags & NSInlinePresentationIntentStrikethrough)
            [styled addAttribute:NSStrikethroughStyleAttributeName value:@(NSUnderlineStyleSingle) range:span];
        if (link) [styled addAttributes:@{NSUnderlineStyleAttributeName:@(NSUnderlineStyleSingle),
            NSForegroundColorAttributeName:tint} range:span];
        YSInlineDelimiters(source, span, flags, link, syntax);
    }];
    [syntax enumerateRangesUsingBlock:^(NSRange r, BOOL *stop) {
        [styled addAttribute:NSForegroundColorAttributeName value:muted range:r];
    }];
    return syntax;
}
