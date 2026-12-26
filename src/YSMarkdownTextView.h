#import "YSMarkdown.h"
#import "YSLocalization.h"

@interface YSMarkdownTextView : NSTextView <NSLayoutManagerDelegate>
@property (nonatomic, strong) NSFont *bodyFont;
@property (nonatomic, copy) void (^layoutChanged)(void);
@property (nonatomic, copy) NSIndexSet *syntax;
@property (nonatomic) NSRange editingLines;
@property (nonatomic) BOOL showingSource;
@property (nonatomic) BOOL refreshing;
@property (nonatomic) BOOL togglingTask;
- (instancetype)initWithFrame:(NSRect)frame bodyFont:(NSFont *)font;
- (BOOL)continueTask;
- (void)toggleTask:(id)sender;
- (NSRect)checkboxRectAtIndex:(NSUInteger)index;
@end

@implementation YSMarkdownTextView

- (instancetype)initWithFrame:(NSRect)frame bodyFont:(NSFont *)font {
    self = [super initWithFrame:frame];
    if (!self) return nil;
    self.richText = NO;
    self.editable = YES;
    self.selectable = YES;
    self.allowsUndo = YES;
    self.automaticQuoteSubstitutionEnabled = NO;
    self.automaticDashSubstitutionEnabled = NO;
    self.automaticTextReplacementEnabled = NO;
    self.continuousSpellCheckingEnabled = NO;
    self.grammarCheckingEnabled = NO;
    self.drawsBackground = NO;
    self.backgroundColor = NSColor.clearColor;
    self.textColor = NSColor.whiteColor;
    self.insertionPointColor = NSColor.whiteColor;
    self.textContainerInset = NSMakeSize(2, 6);
    self.verticallyResizable = YES;
    self.horizontallyResizable = NO;
    self.autoresizingMask = NSViewWidthSizable;
    self.textContainer.widthTracksTextView = YES;
    self.textContainer.containerSize = NSMakeSize(NSWidth(frame) - 4, CGFLOAT_MAX);
    self.layoutManager.delegate = self;
    self.bodyFont = font;
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(updateEditingLines:)
        name:NSTextViewDidChangeSelectionNotification object:self];
    return self;
}

- (void)viewDidMoveToWindow {
    [super viewDidMoveToWindow];
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    for (NSNotificationName name in @[NSWindowDidBecomeKeyNotification, NSWindowDidResignKeyNotification,
                                      NSTextDidEndEditingNotification]) {
        [center removeObserver:self name:name object:nil];
        if (self.window) [center addObserver:self selector:@selector(updateEditingLines:) name:name
            object:[name isEqualToString:NSTextDidEndEditingNotification] ? self : self.window];
    }
}

- (NSRange)currentEditingLines {
    if (!self.window.isKeyWindow || self.window.firstResponder != self ||
        NSMaxRange(self.selectedRange) > self.string.length) return NSMakeRange(0, 0);
    return [self.string lineRangeForRange:self.selectedRange];
}

- (void)updateEditingLines:(NSNotification *)notification {
    if (self.refreshing || self.hasMarkedText || !self.syntax.count) return;
    NSRange before = self.editingLines;
    NSRange after = [self currentEditingLines];
    if (NSEqualRanges(before, after)) return;
    self.editingLines = after;
    NSRange affected = NSIntersectionRange(NSUnionRange(before, after), NSMakeRange(0, self.string.length));
    if (![self.syntax intersectsIndexesInRange:affected]) return;
    [self.layoutManager invalidateGlyphsForCharacterRange:affected changeInLength:0 actualCharacterRange:NULL];
    self.needsDisplay = YES;
    if (self.layoutChanged) self.layoutChanged();
}

// Null glyphs collapse only punctuation outside the active line. The actual
// characters, caret offsets, copy/paste and native undo history stay intact.
- (NSUInteger)layoutManager:(NSLayoutManager *)manager shouldGenerateGlyphs:(const CGGlyph *)glyphs
    properties:(const NSGlyphProperty *)properties characterIndexes:(const NSUInteger *)indexes
    font:(NSFont *)font forGlyphRange:(NSRange)range {
    if (self.showingSource || !range.length) return 0;
    NSTextStorage *storage = manager.textStorage;
    NSRange run = NSMakeRange(0, 0);
    BOOL task = NO;
    CGGlyph *substituted = NULL;
    CGGlyph space = 0;
    NSGlyphProperty *modified = NULL;
    for (NSUInteger i = 0; i < range.length; ++i) {
        if (!NSLocationInRange(indexes[i], run)) {
            task = [storage attribute:YSTaskMarker atIndex:indexes[i] effectiveRange:&run] != nil;
        }
        // AppKit can override a transparent foreground during selection.
        // Spaces in the fixed-width marker font retain the checkbox slot,
        // unlike null glyphs, and have no ink for the selection to reveal.
        if (task) {
            if (!substituted) {
                const UniChar character = ' ';
                if (!CTFontGetGlyphsForCharacters((__bridge CTFontRef)font, &character, &space, 1)) continue;
                substituted = malloc(sizeof(*substituted) * range.length);
                if (!substituted) break;
                memcpy(substituted, glyphs, sizeof(*substituted) * range.length);
            }
            substituted[i] = space;
            continue;
        }
        if (NSLocationInRange(indexes[i], _editingLines) || ![_syntax containsIndex:indexes[i]]) continue;
        if (!modified) {
            modified = malloc(sizeof(*modified) * range.length);
            if (!modified) break;
            memcpy(modified, properties, sizeof(*modified) * range.length);
        }
        modified[i] = NSGlyphPropertyNull;
    }
    if (!modified && !substituted) return 0;
    [manager setGlyphs:substituted ?: glyphs properties:modified ?: properties
        characterIndexes:indexes font:font forGlyphRange:range];
    free(substituted);
    free(modified);
    return range.length;
}

- (void)setBodyFont:(NSFont *)font {
    _bodyFont = font;
    if (!self.string.length) self.font = font;
    [self refreshMarkdown];
}

- (void)setString:(NSString *)string {
    [super setString:string];
    [self refreshMarkdown];
}

- (void)didChangeText {
    [self refreshMarkdown];
    [super didChangeText];
}

- (void)unmarkText {
    [super unmarkText];
    [self refreshMarkdown];
    if (self.layoutChanged) self.layoutChanged();
}

- (void)refreshMarkdown {
    if (!self.bodyFont || self.refreshing || self.hasMarkedText) return;
    self.refreshing = YES;
    NSDictionary *base = @{NSFontAttributeName:self.bodyFont, NSForegroundColorAttributeName:NSColor.whiteColor};
    NSTextStorage *storage = self.textStorage;
    NSString *source = [storage.string copy];
    NSMutableAttributedString *display = [[NSMutableAttributedString alloc] initWithString:source attributes:base];
    self.syntax = self.showingSource || !source.length ? nil : YSRenderMarkdown(source, self.bodyFont, display);
    self.editingLines = [self currentEditingLines];
    // Attribute-only edits are separate from the text input transaction.
    // Never replace the storage string (which would reset marked text/undo).
    [storage beginEditing];
    [display enumerateAttributesInRange:NSMakeRange(0, display.length) options:0
        usingBlock:^(NSDictionary *attrs, NSRange range, BOOL *stop) {
            // AppKit can substitute a different font per script. Compare the
            // requested style, not these system fixups, and leave unchanged
            // paragraphs laid out even when adjacent text has shifted.
            [storage enumerateAttribute:@"YSRenderedStyle" inRange:range options:0
                usingBlock:^(NSDictionary *previous, NSRange part, BOOL *innerStop) {
                    if ([previous isEqualToDictionary:attrs]) return;
                    [storage setAttributes:attrs range:part];
                    [storage addAttribute:@"YSRenderedStyle" value:attrs range:part];
                }];
        }];
    [storage endEditing];
    self.typingAttributes = base;
    self.needsDisplay = YES;
    [self.window invalidateCursorRectsForView:self];
    self.refreshing = NO;
}

- (NSRect)checkboxRectAtIndex:(NSUInteger)index {
    if (index >= self.string.length) return NSZeroRect;
    NSRange marker;
    if (![self.textStorage attribute:YSTaskMarker atIndex:index longestEffectiveRange:&marker
                            inRange:NSMakeRange(0, self.string.length)]) return NSZeroRect;
    NSLayoutManager *layout = self.layoutManager;
    NSRange glyphs = [layout glyphRangeForCharacterRange:marker actualCharacterRange:NULL];
    if (!glyphs.length) return NSZeroRect;
    NSRect slot = [layout boundingRectForGlyphRange:glyphs inTextContainer:self.textContainer];
    NSRect line = [layout lineFragmentUsedRectForGlyphAtIndex:glyphs.location effectiveRange:NULL];
    CGFloat size = round(self.bodyFont.pointSize * 0.86);
    NSPoint origin = self.textContainerOrigin;
    return NSMakeRect(round(origin.x + NSMidX(slot) - size/2), round(origin.y + NSMidY(line) - size/2), size, size);
}

- (void)enumerateTasksInRect:(NSRect)rect usingBlock:(void (^)(NSRange, NSRect, BOOL))block {
    if (self.showingSource || !self.string.length) return;
    NSRect bounds = NSOffsetRect(rect, -self.textContainerOrigin.x, -self.textContainerOrigin.y);
    NSRange glyphs = [self.layoutManager glyphRangeForBoundingRect:bounds inTextContainer:self.textContainer];
    NSRange visible = [self.layoutManager characterRangeForGlyphRange:glyphs actualGlyphRange:NULL];
    if (!visible.length) return;
    NSRange lines = [self.string lineRangeForRange:visible];
    [self.textStorage enumerateAttribute:YSTaskMarker inRange:lines options:0
        usingBlock:^(NSNumber *checked, NSRange marker, BOOL *stop) {
        if (!checked) return;
        NSRect box = [self checkboxRectAtIndex:marker.location];
        if (NSIntersectsRect(rect, NSInsetRect(box, -3, -3))) block(marker, box, checked.boolValue);
    }];
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];
    [self enumerateTasksInRect:dirtyRect usingBlock:^(NSRange marker, NSRect box, BOOL checked) {
        CGFloat side = NSWidth(box), radius = side * 0.25;
        CGFloat width = MAX(1.3, side * 0.088);
        NSBezierPath *square = [NSBezierPath bezierPathWithRoundedRect:NSInsetRect(box, width/2, width/2)
                                                              xRadius:radius yRadius:radius];
        if (!checked) {
            [[NSColor colorWithWhite:1 alpha:0.86] setStroke];
            square.lineWidth = width;
            [square stroke];
            return;
        }
        [[NSColor colorWithRed:0.52 green:0.92 blue:0.81 alpha:1] setFill];
        [square fill];
        [[NSColor colorWithRed:0.06 green:0.23 blue:0.21 alpha:1] setStroke];
        NSBezierPath *tick = [NSBezierPath bezierPath];
        tick.lineWidth = side * 0.115;
        tick.lineJoinStyle = NSLineJoinStyleRound;
        tick.lineCapStyle = NSLineCapStyleRound;
        [tick moveToPoint:NSMakePoint(box.origin.x+side*0.25, box.origin.y+side*0.51)];
        [tick lineToPoint:NSMakePoint(box.origin.x+side*0.43, box.origin.y+side*0.69)];
        [tick lineToPoint:NSMakePoint(box.origin.x+side*0.76, box.origin.y+side*0.31)];
        [tick stroke];
    }];
}

- (NSRange)taskAtEvent:(NSEvent *)event {
    if (self.hasMarkedText || !self.isEditable) return NSMakeRange(NSNotFound, 0);
    NSPoint point = [self convertPoint:event.locationInWindow fromView:nil];
    NSRect hit = NSMakeRect(point.x-0.5, point.y-0.5, 1, 1);
    __block NSRange result = NSMakeRange(NSNotFound, 0);
    [self enumerateTasksInRect:hit usingBlock:^(NSRange marker, NSRect box, BOOL checked) {
        if (NSPointInRect(point, NSInsetRect(box, -3, -3))) result = marker;
    }];
    return result;
}

- (void)resetCursorRects {
    [super resetCursorRects];
    [self enumerateTasksInRect:self.visibleRect usingBlock:^(NSRange marker, NSRect box, BOOL checked) {
        [self addCursorRect:NSInsetRect(box, -3, -3) cursor:NSCursor.pointingHandCursor];
    }];
}

- (BOOL)acceptsFirstMouse:(NSEvent *)event {
    return [self taskAtEvent:event].length || [super acceptsFirstMouse:event];
}

- (void)flipMarker:(NSRange)marker {
    if (marker.length < 5 || NSMaxRange(marker) > self.string.length) return;
    NSUInteger index = NSMaxRange(marker) - 2;
    NSString *replacement = [self.string characterAtIndex:index] == ' ' ? @"x" : @" ";
    NSRange change = NSMakeRange(index, 1);
    NSArray *selection = self.selectedRanges;
    NSPoint scroll = self.visibleRect.origin;
    [self breakUndoCoalescing];
    if (![self shouldChangeTextInRange:change replacementString:replacement]) return;
    self.togglingTask = YES;
    [self.textStorage replaceCharactersInRange:change withString:replacement];
    self.selectedRanges = selection;
    [self didChangeText];
    [self breakUndoCoalescing];
    [self scrollPoint:scroll];
    self.togglingTask = NO;
}

- (void)mouseDown:(NSEvent *)event {
    NSRange marker = [self taskAtEvent:event];
    if (!marker.length || (event.modifierFlags & NSEventModifierFlagControl)) {
        [super mouseDown:event];
        return;
    }
    [self.window makeFirstResponder:self];
    [self flipMarker:marker];
}

- (BOOL)performKeyEquivalent:(NSEvent *)event {
    // Command-Return may be consumed by key-equivalent routing before
    // interpretKeyEvents: can deliver insertNewline: to the delegate.
    if (self.window.firstResponder == self && !self.hasMarkedText &&
        (event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagShift |
            NSEventModifierFlagOption | NSEventModifierFlagControl)) == NSEventModifierFlagCommand &&
        ([event.charactersIgnoringModifiers isEqualToString:@"\r"] || [event.charactersIgnoringModifiers isEqualToString:@"\x03"])) {
        // A sticky remains editable after saving. Holding the key must not
        // write another Markdown file for every auto-repeat.
        if (!event.isARepeat) [self doCommandBySelector:@selector(insertNewline:)];
        return YES;
    }
    return [super performKeyEquivalent:event];
}

- (NSRange)currentLine {
    NSUInteger start, end;
    [self.string getLineStart:&start end:NULL contentsEnd:&end forRange:NSMakeRange(self.selectedRange.location, 0)];
    return NSMakeRange(start, end - start);
}

- (NSRange)taskOnLine:(NSRange)line {
    NSTextCheckingResult *item = YSListPrefix(self.string, line);
    if (!item || [item rangeAtIndex:3].location == NSNotFound) return NSMakeRange(NSNotFound, 0);
    NSUInteger start = [item rangeAtIndex:2].location;
    if (![self.textStorage attribute:YSTaskMarker atIndex:start effectiveRange:NULL]) return NSMakeRange(NSNotFound, 0);
    return NSMakeRange(start, NSMaxRange(item.range)-start);
}

- (void)deleteBackward:(id)sender {
    if (!self.hasMarkedText && !self.selectedRange.length && !self.showingSource) {
        NSRange marker = [self taskOnLine:[self currentLine]];
        NSUInteger caret = self.selectedRange.location;
        // Backspacing at the start of the label removes the whole checkbox.
        if (marker.length && (caret == NSMaxRange(marker) ||
            (caret == NSMaxRange(marker)+1 && [self.string characterAtIndex:caret-1] == ' '))) {
            [self insertText:@"" replacementRange:NSMakeRange(marker.location, caret-marker.location)];
            return;
        }
    }
    [super deleteBackward:sender];
}

- (NSUInteger)taskInsertionPoint:(NSRange)line prefix:(NSString **)prefix {
    if (line.length && [self.textStorage attribute:YSCodeBlock atIndex:line.location effectiveRange:NULL]) return NSNotFound;
    NSTextCheckingResult *item = YSListPrefix(self.string, line);
    if (item && [item rangeAtIndex:3].location != NSNotFound) return NSNotFound;
    *prefix = item ? @"[ ] " : @"- [ ] ";
    if (item) return NSMaxRange(item.range);
    NSUInteger insert = line.location;
    while (insert < NSMaxRange(line) && [NSCharacterSet.whitespaceCharacterSet characterIsMember:[self.string characterAtIndex:insert]]) insert++;
    return insert;
}

- (void)toggleTask:(id)sender {
    if (self.hasMarkedText || self.showingSource || !self.isEditable) return;
    if ([sender isKindOfClass:NSMenuItem.class] && [sender representedObject]) {
        NSUInteger location = [[sender representedObject] unsignedIntegerValue];
        if (location > self.string.length) return;
        self.selectedRange = NSMakeRange(location, 0);
    }
    NSRange selection = self.selectedRange;
    NSRange line = [self currentLine];
    if (NSMaxRange(selection) > NSMaxRange([self.string lineRangeForRange:NSMakeRange(selection.location, 0)])) {
        // Convert a pasted list in one undoable edit. Leave completed tasks,
        // blank lines, code blocks and original line endings alone.
        NSRange lines = [self.string lineRangeForRange:selection];
        NSMutableString *replacement = [[self.string substringWithRange:lines] mutableCopy];
        [self.string enumerateSubstringsInRange:lines options:NSStringEnumerationByLines | NSStringEnumerationReverse
            usingBlock:^(NSString *text, NSRange row, NSRange enclosing, BOOL *stop) {
                NSString *prefix;
                NSUInteger insert = [self taskInsertionPoint:row prefix:&prefix];
                if (insert < NSMaxRange(row)) [replacement insertString:prefix atIndex:insert-lines.location];
            }];
        if (replacement.length != lines.length) {
            [self insertText:replacement replacementRange:lines];
            self.selectedRange = NSMakeRange(lines.location, replacement.length);
        }
        return;
    }
    NSRange marker = [self taskOnLine:line];
    if (marker.length) { [self flipMarker:marker]; return; }
    NSString *prefix;
    NSUInteger insert = [self taskInsertionPoint:line prefix:&prefix];
    if (insert == NSNotFound) return;
    [self insertText:prefix replacementRange:NSMakeRange(insert, 0)];
    self.selectedRange = NSMakeRange(MAX(insert, selection.location) + prefix.length, 0);
}

- (BOOL)continueTask {
    if (self.hasMarkedText || self.selectedRange.length || self.showingSource) return NO;
    NSRange line = [self currentLine];
    if (NSMaxRange(line) != self.selectedRange.location) return NO;
    NSRange marker = [self taskOnLine:line];
    if (!marker.length) return NO;
    NSString *body = [self.string substringWithRange:NSMakeRange(NSMaxRange(marker), NSMaxRange(line)-NSMaxRange(marker))];
    if (![body stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet].length) {
        [self insertText:@"" replacementRange:line];
        return YES;
    }
    NSTextCheckingResult *item = YSListPrefix(self.string, line);
    NSString *indent = [self.string substringWithRange:[item rangeAtIndex:1]];
    NSString *bullet = [self.string substringWithRange:[item rangeAtIndex:2]];
    if (bullet.length > 1)
        bullet = [NSString stringWithFormat:@"%ld%@", (long)bullet.integerValue+1, [bullet substringFromIndex:bullet.length-1]];
    [self insertText:[NSString stringWithFormat:@"\n%@%@ [ ] ", indent, bullet] replacementRange:self.selectedRange];
    return YES;
}

- (void)toggleSource:(id)sender {
    if (self.hasMarkedText) return;
    self.showingSource = !self.showingSource;
    [self refreshMarkdown];
    if (self.layoutChanged) self.layoutChanged();
}

- (NSMenu *)menuForEvent:(NSEvent *)event {
    NSMenu *menu = [[super menuForEvent:event] copy] ?: [NSMenu new];
    [menu insertItem:NSMenuItem.separatorItem atIndex:0];
    NSMenuItem *source = [menu insertItemWithTitle:YSL(@"显示 Markdown 原文") action:@selector(toggleSource:) keyEquivalent:@"" atIndex:0];
    source.target = self;
    source.state = self.showingSource ? NSControlStateValueOn : NSControlStateValueOff;
    if (!self.showingSource) {
        NSMenuItem *task = [menu insertItemWithTitle:YSL(@"创建或勾选待办") action:@selector(toggleTask:) keyEquivalent:@"l" atIndex:0];
        task.target = self;
        NSUInteger index = [self characterIndexForInsertionAtPoint:[self convertPoint:event.locationInWindow fromView:nil]];
        if (!NSLocationInRange(index, self.selectedRange)) task.representedObject = @(index);
    }
    return menu;
}

@end
