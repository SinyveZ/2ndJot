// Imported inside YSAppDelegate. Only run against the disposable check vault.
static NSString *const YSCheckOriginal = @"  - [ ] 买苹果 🍏\n- [X] 取件  ";
static NSString *const YSCheckDraft = @"  - [x] 买苹果 🍏\n- [X] 取件  ";
static NSString *const YSCheckSticky = @"  - [x] 买苹果 🍏\n- [ ] 取件  ";

- (BOOL)clickTaskInView:(YSMarkdownTextView *)view atIndex:(NSUInteger)index expected:(NSString *)text {
    if (index >= view.string.length) return NO;
    NSRect box = [view checkboxRectAtIndex:index];
    if (NSIsEmptyRect(box)) return NO;
    NSPoint point = [view convertPoint:NSMakePoint(NSMidX(box), NSMidY(box)) toView:nil];
    NSEvent *event = [NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:point
        modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:view.window.windowNumber
        context:nil eventNumber:1 clickCount:1 pressure:1];
    [view mouseDown:event];
    return [view.string isEqualToString:text];
}

- (BOOL)lastMarkdownEquals:(NSString *)text {
    if (!self.lastNoteURL) return NO;
    NSString *written = [NSString stringWithContentsOfURL:self.lastNoteURL encoding:NSUTF8StringEncoding error:nil];
    return [written isEqualToString:[text stringByAppendingString:@"\n"]];
}

- (void)runMarkdownCheck {
    [self showEditor];
    YSMarkdownTextView *quick = self.textView;
    quick.string = YSCheckOriginal;
    BOOL clicked = [self clickTaskInView:quick atIndex:2 expected:YSCheckDraft];
    [quick.undoManager undo];
    BOOL undo = [quick.string isEqualToString:YSCheckOriginal];
    [quick.undoManager redo];
    BOOL redo = [quick.string isEqualToString:YSCheckDraft];
    [self saveEditorDraft];
    [self pinEditor:nil];
    YSStickyNote *note = self.stickyNotes.lastObject;
    BOOL pinned = [note.textView.string isEqualToString:YSCheckDraft] && !quick.string.length &&
        ![self loadEditorDraft].length && !quick.undoManager.canUndo && !CountMarkdownNotes();
    NSUInteger index = [note.textView.string rangeOfString:@"- [X]"].location;
    BOOL sticky = [self clickTaskInView:note.textView atIndex:index expected:YSCheckSticky];
    BOOL scheduled = self.stickySaveTimer.isValid;
    [self commitSticky:note];
    BOOL copy = [self lastMarkdownEquals:YSCheckSticky];
    printf("quickTaskClick=%d taskUndo=%d taskRedo=%d taskPin=%d stickyTaskClick=%d stickyMarkdownCopy=%d\n",
           clicked, undo, redo, pinned, sticky, copy);

    [self showEditor];
    quick.string = @"取件";
    quick.selectedRange = NSMakeRange(quick.string.length, 0);
    [quick toggleTask:nil];
    BOOL created = [quick.string isEqualToString:@"- [ ] 取件"];
    BOOL continued = [quick continueTask] && [quick.string isEqualToString:@"- [ ] 取件\n- [ ] "];
    BOOL exited = [quick continueTask] && [quick.string isEqualToString:@"- [ ] 取件\n"];
    quick.string = YSCheckOriginal;
    [self commitEditor];
    BOOL saved = [self lastMarkdownEquals:YSCheckOriginal] && !quick.string.length && CountMarkdownNotes() == 2;
    printf("taskCreated=%d taskContinued=%d taskExited=%d quickMarkdownSave=%d\n", created, continued, exited, saved);

    [self showEditor];
    quick.string = YSCheckOriginal;
    self.pendingOpenText = quick.string;
    self.pendingOpenNoteURL = [ConfiguredNotesFolder() URLByAppendingPathComponent:@"missing.md"];
    [self commitEditor];
    BOOL failed = self.panel.attachedSheet && [quick.string isEqualToString:YSCheckOriginal];
    if (self.panel.attachedSheet) [self.panel endSheet:self.panel.attachedSheet returnCode:NSAlertFirstButtonReturn];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 250 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        BOOL edited = [self clickTaskInView:quick atIndex:2 expected:YSCheckDraft];
        BOOL recovered = failed && edited && !self.pendingOpenNoteURL && CountMarkdownNotes() == 2;
        BOOL draftScheduled = self.draftSaveTimer.isValid;
        // Read disk before termination, which would otherwise save both stores itself.
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 700 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
            NSArray *notes = ReadStickyStore()[@"notes"];
            BOOL stickySaved = scheduled && notes.count == 1 && [notes.firstObject[@"text"] isEqualToString:YSCheckSticky];
            BOOL draftSaved = draftScheduled && [[self loadEditorDraft] isEqualToString:YSCheckDraft];
            printf("taskEditAfterFailure=%d taskStickyAutosave=%d taskDraftAutosave=%d\n", recovered, stickySaved, draftSaved);
            fflush(stdout);
            [NSApp terminate:nil];
        });
    });
}

- (void)runMarkdownRestoreCheck {
    YSMarkdownTextView *sticky = self.stickyNotes.firstObject.textView;
    BOOL noteOK = self.stickyNotes.count == 1 && [sticky.string isEqualToString:YSCheckSticky] &&
        !NSIsEmptyRect([sticky checkboxRectAtIndex:2]);
    BOOL draftOK = [self.textView.string isEqualToString:YSCheckDraft] &&
        !NSIsEmptyRect([self.textView checkboxRectAtIndex:2]);
    printf("taskStickyRestored=%d taskDraftRestored=%d\n", noteOK, draftOK);
    fflush(stdout);
    [NSApp terminate:nil];
}

- (void)whenEditorIsKey:(NSTextView *)view attempts:(NSInteger)attempts perform:(dispatch_block_t)block {
    if (view.window.isKeyWindow && view.window.firstResponder == view && NSApp.isActive) {
        block();
    } else if (attempts > 0) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 50 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
            [self whenEditorIsKey:view attempts:attempts-1 perform:block];
        });
    } else {
        fprintf(stderr, "Markdown check could not acquire keyboard focus.\n");
        [NSApp terminate:nil];
    }
}

// Exercise actual selected glyphs, not just the foreground attribute that
// AppKit overrides. Both fixtures contain two tasks and no inline markup.
- (BOOL)checkSelectedTasks:(YSMarkdownTextView *)view {
    NSString *original = [view.string copy];
    NSRect box = [view checkboxRectAtIndex:0];
    [view selectAll:nil];
    NSPasteboard *board = [NSPasteboard pasteboardWithUniqueName];
    BOOL copied = [view writeSelectionToPasteboard:board types:view.writablePasteboardTypes] &&
        [[board stringForType:NSPasteboardTypeString] isEqualToString:original];
    [board releaseGlobally];
    __block NSUInteger count = 0;
    [view.textStorage enumerateAttribute:YSTaskMarker inRange:view.selectedRange options:0
        usingBlock:^(NSNumber *checked, NSRange marker, BOOL *stop) {
            if (!checked) return;
            NSFont *font = [view.textStorage attribute:NSFontAttributeName atIndex:marker.location effectiveRange:NULL];
            UniChar character = ' ';
            CGGlyph space;
            if (!CTFontGetGlyphsForCharacters((__bridge CTFontRef)font, &character, &space, 1)) return;
            NSRange glyphs = [view.layoutManager glyphRangeForCharacterRange:marker actualCharacterRange:NULL];
            if (glyphs.length != marker.length) return;
            for (NSUInteger i = glyphs.location; i < NSMaxRange(glyphs); ++i)
                if ([view.layoutManager CGGlyphAtIndex:i] != space) return;
            count++;
        }];
    return copied && count == 2 && !NSIsEmptyRect(box) && NSEqualRects(box, [view checkboxRectAtIndex:0]);
}

- (void)runMarkdownEditingCheck {
    YSMarkdownTextView *view = self.textView;
    NSString *source = @"# 今天 🌊\r\n**粗体** *italic* ~~old~~ `code` [link](https://example.com)\r\n"
                        "> Quote\r\n- [ ] 买茶\r\n  + [X] 嵌套\r\n```md\r\n- [ ] 示例\r\n```\r\n"
                        "`- [ ] inline`\r\n\\- [x] escaped\r\n- [ ](url)\r\nend";
    view.string = source;
    view.selectedRange = NSMakeRange(source.length, 0);
    id (^attr)(NSAttributedStringKey, NSString *) = ^id(NSAttributedStringKey key, NSString *word) {
        return [view.textStorage attribute:key atIndex:[view.string rangeOfString:word].location effectiveRange:NULL];
    };
    NSFont *title = attr(NSFontAttributeName, @"今天");
    BOOL styles = [view.string isEqualToString:source] && title.pointSize > view.bodyFont.pointSize &&
        ([NSFontManager.sharedFontManager traitsOfFont:attr(NSFontAttributeName, @"粗体")] & NSBoldFontMask) &&
        attr(NSObliquenessAttributeName, @"italic") && attr(NSStrikethroughStyleAttributeName, @"old") &&
        attr(NSBackgroundColorAttributeName, @"code") && attr(NSUnderlineStyleAttributeName, @"link");
    BOOL tasks = attr(YSTaskMarker, @"- [ ] 买茶") && [attr(YSTaskMarker, @"+ [X]") boolValue] &&
        attr(NSStrikethroughStyleAttributeName, @"嵌套") && !attr(YSTaskMarker, @"- [ ] 示例") &&
        !attr(YSTaskMarker, @"- [ ] inline") && !attr(YSTaskMarker, @"- [x] escaped") && !attr(YSTaskMarker, @"- [ ](url)");
    BOOL hidden = [view.layoutManager propertyForGlyphAtIndex:0] & NSGlyphPropertyNull;
    view.selectedRange = NSMakeRange(2, 0);
    BOOL revealed = !([view.layoutManager propertyForGlyphAtIndex:0] & NSGlyphPropertyNull);
    [view toggleSource:nil];
    BOOL raw = !attr(YSTaskMarker, @"- [ ] 买茶") && [source isEqualToString:view.string];
    [view toggleSource:nil];
    NSFont *old = view.bodyFont;
    view.bodyFont = [NSFont systemFontOfSize:32];
    BOOL resized = [attr(NSFontAttributeName, @"今天") pointSize] > 32 && [source isEqualToString:view.string] &&
        NSWidth([view checkboxRectAtIndex:[source rangeOfString:@"- [ ] 买茶"].location]) > 24;
    view.bodyFont = old;
    view.string = @"[x]: https://example.com\n\n# 记录\u2028- [ ] 带票\u2029- [x] test\n**Title**";
    tasks = tasks && attr(YSTaskMarker, @"- [ ] 带票") && attr(YSTaskMarker, @"- [x] test") &&
        !attr(NSUnderlineStyleAttributeName, @"x] test") && [view.syntax containsIndex:[view.string rangeOfString:@"**Title"].location];
    printf("markdownStyles=%d taskBoundaries=%d inlineReveal=%d sourceAndFont=%d\n",
           styles, tasks, hidden && revealed, raw && resized);

    view.string = @"";
    NSEvent *key = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:NSEventModifierFlagCommand
        timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:view.window.windowNumber context:nil
        characters:@"l" charactersIgnoringModifiers:@"l" isARepeat:NO keyCode:kVK_ANSI_L];
    BOOL shortcut = [NSApp.mainMenu performKeyEquivalent:key] && [view.string isEqualToString:@"- [ ] "];
    [view setMarkedText:@"zhong" selectedRange:NSMakeRange(5, 0) replacementRange:NSMakeRange(NSNotFound, 0)];
    BOOL composing = view.hasMarkedText && ![self textView:view doCommandBySelector:@selector(insertNewline:)];
    [view insertText:@"中文" replacementRange:view.markedRange];
    BOOL committed = !view.hasMarkedText && [view.string isEqualToString:@"- [ ] 中文"] &&
        NSEqualRanges(view.selectedRange, NSMakeRange(view.string.length, 0));
    BOOL next = [self textView:view doCommandBySelector:@selector(insertLineBreak:)] &&
        [view.string hasSuffix:@"中文\n- [ ] "] && !CountMarkdownNotes();
    printf("taskShortcut=%d markedText=%d quickTaskBreak=%d\n", shortcut, composing && committed, next);
    [view deleteBackward:nil];
    BOOL removed = [view.string isEqualToString:@"- [ ] 中文\n"];
    view.string = @"取件\r\n- 买牛奶\r\n\r\n- [x] 已完成\r\n已有安排";
    [view selectAll:nil];
    [view toggleTask:nil];
    BOOL batch = [view.string isEqualToString:@"- [ ] 取件\r\n- [ ] 买牛奶\r\n\r\n- [x] 已完成\r\n- [ ] 已有安排"];
    printf("taskBackspace=%d taskBatch=%d\n", removed, batch);

    NSMutableString *list = [NSMutableString string];
    for (NSInteger i = 0; i < 60; i++) [list appendFormat:@"- [ ] 行 %ld 🛶\n", (long)i];
    view.string = list;
    view.selectedRange = NSMakeRange(0, 0);
    [self updatePanelSizeForContent];
    NSRange last = [list rangeOfString:@"- [ ] 行 58"];
    [view scrollRangeToVisible:last];
    CGFloat top = NSMinY(view.visibleRect);
    [list replaceCharactersInRange:NSMakeRange(last.location+3, 1) withString:@"x"];
    BOOL stayed = top > 0 && [self clickTaskInView:view atIndex:last.location expected:list] &&
        fabs(top-NSMinY(view.visibleRect)) <= 1 && view.selectedRange.location == 0;
    printf("scrolledTask=%d\n", stayed);
    view.string = @"- [ ] 买橘子\n- [ ] 买香蕉";
    printf("selectedQuickTasks=%d\n", [self checkSelectedTasks:view]);
    view.string = @"- [x] task";
    view.selectedRange = NSMakeRange(view.string.length, 0);
    NSEvent *shift = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:NSEventModifierFlagShift
        timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:view.window.windowNumber context:nil
        characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:kVK_Return];
    [NSApp postEvent:shift atStart:NO];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 250 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        BOOL shiftOK = [view.string isEqualToString:@"- [x] task\n- [ ] "] && !CountMarkdownNotes();
        printf("quickShiftReturn=%d\n", shiftOK);
        [self pinEditor:nil];
        YSMarkdownTextView *sticky = self.stickyNotes.lastObject.textView;
        [self whenEditorIsKey:sticky attempts:50 perform:^{
            printf("selectedStickyTasks=%d\n", [self checkSelectedTasks:sticky]);
            sticky.selectedRange = NSMakeRange(sticky.string.length, 0);
            [sticky insertText:@"早餐" replacementRange:sticky.selectedRange];
            for (NSNumber *flag in @[@0, @(NSEventModifierFlagCommand)]) {
                NSEvent *event = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flag.unsignedIntegerValue
                    timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:sticky.window.windowNumber context:nil
                    characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:kVK_Return];
                [NSApp postEvent:event atStart:NO];
            }
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 250 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
                NSString *expected = @"- [x] task\n- [ ] 早餐\n- [ ] ";
                printf("stickyTaskReturn=%d stickyTaskCommandReturn=%d\n", [sticky.string isEqualToString:expected],
                       CountMarkdownNotes() == 1 && [self lastMarkdownEquals:expected]);
                fflush(stdout);
                [NSApp terminate:nil];
            });
        }];
    });
}
