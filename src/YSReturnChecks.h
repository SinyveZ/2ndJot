// Imported inside YSAppDelegate after YSMarkdownChecks.h.
- (void)runReturnModeCheck {
    YSMarkdownTextView *quick = self.textView;
    [self buildSettingsWindow];
    [self refreshSettingsUI];
    NSSegmentedControl *mode = self.settingsReturnControl;
    BOOL initial = !self.shiftReturnSaves && mode.segmentCount == 2 && mode.selectedSegment == 0 &&
        [self.statusLabel.stringValue isEqualToString:DefaultHintText] &&
        [self.saveButton.toolTip isEqualToString:YSL(@"存盘：保存为 Markdown（回车）")];
    void (^choose)(NSInteger) = ^(NSInteger index) {
        mode.selectedSegment = index;
        [mode sendAction:mode.action to:mode.target];
    };
    choose(1);
    BOOL setting = self.shiftReturnSaves && [YSPreferences() boolForKey:@"shiftReturnSaves"];
    NSString *hint = YSL(@"Shift+回车或软盘存盘 · 图钉变便签");
    BOOL hints = [self.statusLabel.stringValue isEqualToString:hint] &&
        [self.settingsHintField.stringValue isEqualToString:hint] &&
        [self.saveButton.toolTip isEqualToString:YSL(@"存盘：保存为 Markdown（Shift+回车）")];
    self.pendingOpenNoteURL = [ConfiguredNotesFolder() URLByAppendingPathComponent:@"missing.md"];
    [self restoreHintText];
    hints = hints && [self.statusLabel.stringValue isEqualToString:YSL(@"文件已保存，但未能打开。Shift+回车重试，原文仍在。")];
    self.pendingOpenNoteURL = nil;
    [self restoreHintText];
    self.shiftReturnSaves = NO;
    mode.selectedSegment = 0;
    [self loadPreferences];
    [self refreshSettingsUI];
    BOOL reloaded = self.shiftReturnSaves && mode.selectedSegment == 1 && [[self effectiveHintText] isEqualToString:hint];
    NSString *custom = @"今天想记住什么？";
    self.settingsHintField.stringValue = custom;
    [self controlTextDidChange:[NSNotification notificationWithName:NSControlTextDidChangeNotification object:self.settingsHintField]];
    choose(0);
    BOOL kept = !self.shiftReturnSaves && ![YSPreferences() boolForKey:@"shiftReturnSaves"] &&
        [self.statusLabel.stringValue isEqualToString:custom];
    choose(1);
    kept = kept && self.shiftReturnSaves && [self.statusLabel.stringValue isEqualToString:custom] &&
        [self.settingsHintField.stringValue isEqualToString:custom] && [[YSPreferences() stringForKey:@"hintText"] isEqualToString:custom];
    printf("returnDefault=%d returnSetting=%d returnReload=%d returnHints=%d returnCustomHint=%d\n",
           initial, setting, reloaded, hints, kept);

    // Post to the app queue so the responder sees the real currentEvent modifiers.
    void (^postReturn)(NSTextView *, NSEventModifierFlags, BOOL) = ^(NSTextView *view, NSEventModifierFlags flags, BOOL repeat) {
        NSEvent *event = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags
            timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:view.window.windowNumber context:nil
            characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:repeat keyCode:kVK_Return];
        [NSApp postEvent:event atStart:NO];
    };
    [quick setMarkedText:@"cha" selectedRange:NSMakeRange(3, 0) replacementRange:NSMakeRange(NSNotFound, 0)];
    BOOL marked = quick.hasMarkedText && ![self textView:quick doCommandBySelector:@selector(insertNewline:)] &&
        ![self textView:quick doCommandBySelector:@selector(insertLineBreak:)];
    [quick insertText:@"茶" replacementRange:quick.markedRange];
    marked = marked && !quick.hasMarkedText && [quick.string isEqualToString:@"茶"];
    postReturn(quick, 0, NO);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 150 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        BOOL plain = [quick.string isEqualToString:@"茶\n"] && !CountMarkdownNotes();
        [quick insertText:@"- [x] 取件" replacementRange:quick.selectedRange];
        postReturn(quick, 0, NO);
        postReturn(quick, NSEventModifierFlagShift, NO);
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 150 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
            BOOL task = [self lastMarkdownEquals:@"茶\n- [x] 取件\n- [ ] "];
            BOOL saved = !quick.string.length && CountMarkdownNotes() == 1;
            printf("returnMarked=%d returnPlainBreak=%d returnTaskBreak=%d shiftReturnSaved=%d\n",
                   marked, plain, task, saved);
            [self showStickyFromMenu:nil];
            YSMarkdownTextView *sticky = self.stickyNotes.lastObject.textView;
            [self whenEditorIsKey:sticky attempts:50 perform:^{
                [sticky insertText:@"- [ ] 早餐" replacementRange:sticky.selectedRange];
                postReturn(sticky, 0, NO);
                postReturn(sticky, NSEventModifierFlagCommand, NO);
                postReturn(sticky, NSEventModifierFlagCommand, YES);
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 150 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
                    NSString *text = @"- [ ] 早餐\n- [ ] ";
                    printf("returnStickyBreak=%d returnStickyCopy=%d\n", [sticky.string isEqualToString:text],
                           CountMarkdownNotes() == 2 && [self lastMarkdownEquals:text]);
                    fflush(stdout);
                    [NSApp terminate:nil];
                });
            }];
        });
    });
}
