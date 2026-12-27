// Imported inside YSAppDelegate. Exercise the controls without using the system clipboard.
- (BOOL)checkHeaderButtons:(NSView *)content identifiers:(NSArray<NSString *> *)identifiers {
    [content layoutSubtreeIfNeeded];
    CGFloat top = content.isFlipped ? 26 : NSHeight(content.bounds) - 26;
    for (NSUInteger i = 0; i < identifiers.count; i++) {
        NSPoint center = NSMakePoint(NSWidth(content.bounds) - 27 - (identifiers.count - 1 - i) * 36, top);
        NSButton *button = (NSButton *)[content hitTest:center];
        // AppKit can extend the button frame beyond its 30-point Auto Layout alignment rect.
        if (![button isKindOfClass:NSButton.class] || ![button.accessibilityIdentifier isEqual:identifiers[i]] ||
            !button.image || !button.enabled || NSWidth(button.frame) < 30 || NSHeight(button.frame) < 30 ||
            fabs(center.x - NSMidX(button.frame)) > 1 || fabs(center.y - NSMidY(button.frame)) > 1) return NO;
    }
    return YES;
}

- (void)runCopyButtonCheck {
    NSPasteboard *board = [NSPasteboard pasteboardWithUniqueName];
    self.isolatedPasteboard = board;
    self.autoCopy = NO;
    NSString *source = @"  - [x] 买**苹果** 🍏  \r\n\t第二行\n";
    self.textView.string = source;
    [self.panel makeFirstResponder:self.textView];
    NSRange selection = [source rangeOfString:@"苹果"];
    self.textView.selectedRange = selection;
    self.hintText = [@"Long hint " stringByPaddingToLength:120 withString:@"自定义提示 " startingAtIndex:0];
    [self updateHintLayout];
    [self.panel.contentView layoutSubtreeIfNeeded];
    NSButton *quick = self.fullTextCopyButton;
    NSRect star = self.panel.starButton.frame;
    BOOL layout = NSMaxX(self.statusLabel.frame) < NSMinX(star) && NSMaxX(star) < NSMinX(quick.frame) && NSMaxX(self.pinButton.frame) <= PanelWidth &&
        NSMaxX(quick.frame) < NSMinX(self.saveButton.frame) && fabs(NSMidY(quick.frame) - NSMidY(self.saveButton.frame)) <= 1 &&
        [self.panelContentView hitTest:NSMakePoint(NSMidX(quick.frame), NSMidY(quick.frame))] == quick;
    self.pendingOpenNoteURL = [ConfiguredNotesFolder() URLByAppendingPathComponent:@"pending.md"];
    self.pendingOpenText = source;
    [self restoreHintText];
    NSString *hint = self.statusLabel.stringValue;
    [self.panel.contentView layoutSubtreeIfNeeded];
    layout = layout && self.statusLabel.intrinsicContentSize.width <= NSWidth(self.statusLabel.frame);
    [quick performClick:nil];
    BOOL copied = [[board stringForType:NSPasteboardTypeString] isEqualToString:source] &&
        [self.textView.string isEqualToString:source] && NSEqualRanges(self.textView.selectedRange, selection) &&
        self.panel.firstResponder == self.textView && self.pendingOpenNoteURL && [self.statusLabel.stringValue isEqualToString:hint];
    BOOL feedback = [quick.image.accessibilityDescription isEqualToString:YSL(@"已复制全文")];

    YSStickyNote *first = [self createStickyWithText:@"- [ ] 第一张  " frame:NSMakeRect(100,100,420,310) floating:NO];
    YSStickyNote *second = [self createStickyWithText:@"" frame:NSMakeRect(120,120,350,240) floating:YES];
    [first.panel setContentSize:first.panel.minSize];
    [first.panel.contentView layoutSubtreeIfNeeded];
    NSArray *stickyIDs = @[@"sticky-optimize", @"sticky-copy", @"sticky-level", @"sticky-close"];
    BOOL headers = [self checkHeaderButtons:self.panelContentView
        identifiers:@[@"optimize-editor", @"copy-editor", @"save-editor", @"pin-editor"]] &&
        [self checkHeaderButtons:first.contentView identifiers:stickyIDs] &&
        [self checkHeaderButtons:second.contentView identifiers:stickyIDs];
    printf("headerButtons=%d\n", headers);
    NSRect button = first.fullTextCopyButton.frame;
    layout = layout && NSMinX(button) > NSMaxX(first.dragHandle.frame) && NSMaxX(button) < NSMinX(first.levelButton.frame) &&
        fabs(NSMidY(button) - NSMidY(first.levelButton.frame)) <= 1 &&
        [first.contentView hitTest:NSMakePoint(NSMidX(button), NSMidY(button))] == first.fullTextCopyButton;
    NSInteger before = board.changeCount;
    [second.fullTextCopyButton performClick:nil];
    BOOL empty = board.changeCount == before && [[board stringForType:NSPasteboardTypeString] isEqualToString:source];
    first.textView.selectedRange = NSMakeRange(2, 3);
    [first.fullTextCopyButton performClick:nil];
    BOOL sticky = [[board stringForType:NSPasteboardTypeString] isEqualToString:@"- [ ] 第一张  "] &&
        NSEqualRanges(first.textView.selectedRange, NSMakeRange(2, 3));
    second.textView.string = @"# Second\n";
    [second.fullTextCopyButton performClick:nil];
    sticky = sticky && [[board stringForType:NSPasteboardTypeString] isEqualToString:@"# Second\n"] &&
        [first.textView.string isEqualToString:@"- [ ] 第一张  "] && self.stickyNotes.count == 2 && !CountMarkdownNotes();
    [first.fullTextCopyButton performClick:nil];
    sticky = sticky && [[board stringForType:NSPasteboardTypeString] isEqualToString:first.textView.string];
    [board releaseGlobally];
    self.isolatedPasteboard = nil;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 1200 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        BOOL reset = feedback && [quick.image.accessibilityDescription isEqualToString:YSL(@"复制全文")] &&
            [first.fullTextCopyButton.image.accessibilityDescription isEqualToString:YSL(@"复制全文")];
        printf("quickCopyAll=%d stickyCopyAll=%d copyEmptySafe=%d copyLayout=%d copyFeedback=%d\n",
            copied, sticky, empty, layout, reset);
        fflush(stdout);
        [NSApp terminate:nil];
    });
}
