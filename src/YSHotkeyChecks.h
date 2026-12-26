// Imported inside YSAppDelegate. Feed the app's Carbon handler without
// registering system-wide shortcuts or posting keys to other applications.
- (void)sendTestHotkey:(UInt32)identifier pressed:(BOOL)pressed {
    EventHotKeyID key = {YSHotKeySignature, identifier};
    EventRef event = NULL;
    OSStatus status = CreateEvent(NULL, kEventClassKeyboard, pressed ? kEventHotKeyPressed : kEventHotKeyReleased,
                                  0, kEventAttributeNone, &event);
    if (status == noErr) status = SetEventParameter(event, kEventParamDirectObject, typeEventHotKeyID, sizeof(key), &key);
    if (status == noErr) status = YSHotKeyHandler(NULL, event, (__bridge void *)self);
    if (event) ReleaseEvent(event);
    if (status != noErr) {
        fprintf(stderr, "Shortcut %u test event failed (%d)\n", (unsigned)identifier, (int)status);
        exit(EXIT_FAILURE);
    }
}

- (void)runShortcutsCheck {
    if (!YSIsolated()) exit(EXIT_FAILURE);
    [self buildSettingsWindow];
    [self refreshSettingsUI];
    YSHotkey *quick = self.quickHotkey, *sticky = self.stickyHotkey;
    NSUserDefaults *prefs = YSPreferences();
    NSEventModifierFlags original = NSEventModifierFlagControl | NSEventModifierFlagShift;
    BOOL (^defaultsMatch)(void) = ^BOOL{
        return quick.keyCode == kVK_Space && sticky.keyCode == kVK_ANSI_K &&
            quick.modifiers == original && sticky.modifiers == original &&
            [quick.button.title isEqualToString:@"⌃⇧Space"] && [sticky.button.title isEqualToString:@"⌃⇧K"];
    };
    BOOL initial = defaultsMatch() && quick.button.tag == 1 && sticky.button.tag == 2;
    void (^capture)(CGKeyCode, NSEventModifierFlags, NSString *) = ^(CGKeyCode code, NSEventModifierFlags flags, NSString *chars) {
        [self captureHotkeyEvent:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags
            timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:self.settingsWindow.windowNumber context:nil
            characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code]];
    };
    [self recordHotkey:sticky.button];
    capture(kVK_Space, original, @" ");
    BOOL conflict = self.recordingHotkey == sticky && sticky.keyCode == kVK_ANSI_K && quick.keyCode == kVK_Space;
    [self handleHotkey:quick pressed:YES];
    [self handleHotkey:quick pressed:NO];
    capture(kVK_ANSI_L, NSEventModifierFlagCommand, @"l");
    capture(kVK_Return, NSEventModifierFlagCommand, @"\r");
    conflict = conflict && self.recordingHotkey == sticky && !self.panel.isVisible && !self.stickyNotes.count;
    capture(kVK_Escape, 0, @"\x1b");
    BOOL cancelled = !self.recordingHotkey && defaultsMatch();
    NSEventModifierFlags custom = NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagShift;
    [self recordHotkey:quick.button];
    capture(kVK_ANSI_J, custom, @"j");
    BOOL recorded = !self.recordingHotkey && quick.keyCode == kVK_ANSI_J && sticky.keyCode == kVK_ANSI_K;
    [self recordHotkey:sticky.button];
    capture(kVK_ANSI_U, custom, @"u");
    YSHotkey *restoredQuick = [[YSHotkey alloc] initWithAction:YSQuickCapture];
    YSHotkey *restoredSticky = [[YSHotkey alloc] initWithAction:YSNewSticky];
    recorded = recorded && !self.recordingHotkey && !quick.registration && !sticky.registration &&
        [quick.button.title isEqualToString:@"⌃⌥⇧J"] && [sticky.button.title isEqualToString:@"⌃⌥⇧U"] &&
        [restoredQuick matchesCode:kVK_ANSI_J modifiers:custom] && [restoredSticky matchesCode:kVK_ANSI_U modifiers:custom] &&
        [restoredQuick.displayString isEqualToString:quick.button.title] && [restoredSticky.displayString isEqualToString:sticky.button.title];
    [self resetHotkey:quick.button];
    BOOL reset = quick.keyCode == kVK_Space && sticky.keyCode == kVK_ANSI_U && sticky.modifiers == custom;
    [self recordHotkey:sticky.button];
    capture(kVK_Delete, 0, @"\x7f");
    BOOL disabled = !self.recordingHotkey && !sticky.modifiers &&
        ![[YSHotkey alloc] initWithAction:YSNewSticky].modifiers &&
        ![self.stickyMenuItem.title containsString:@"⌃"] && quick.modifiers;
    [self resetHotkey:sticky.button];
    reset = reset && defaultsMatch() && [prefs integerForKey:@"hotkeyKeyCode"] == kVK_Space &&
        [prefs integerForKey:@"stickyHotkeyKeyCode"] == kVK_ANSI_K;
    printf("shortcutDefaults=%d shortcutConflict=%d shortcutCancel=%d shortcutRecord=%d shortcutReset=%d\n",
           initial, conflict, cancelled, recorded, reset);

    printf("shortcutDisable=%d shortcutMenu=%d\n", disabled, [self.stickyMenuItem.title containsString:sticky.displayString]);
    // The recording session can be cancelled before the handler drains.
    [self recordHotkey:quick.button];
    [self sendTestHotkey:2 pressed:YES];
    [self sendTestHotkey:2 pressed:NO];
    [self cancelHotkeyCapture];
    [self sendTestHotkey:1 pressed:YES];
    [self sendTestHotkey:1 pressed:NO];
    [self whenEditorIsKey:self.textView attempts:50 perform:^{
        BOOL opened = self.panel.isVisible && !quick.down && !self.stickyNotes.count;
        NSString *draft = @"- [ ] 未提交的速记";
        self.textView.string = draft;
        [self saveEditorDraft];
        self.stickyDefaultLevel = 1;
        [self sendTestHotkey:2 pressed:YES];
        [self sendTestHotkey:2 pressed:YES];
        dispatch_async(dispatch_get_main_queue(), ^{
            YSStickyNote *first = self.stickyNotes.lastObject;
            BOOL held = sticky.down && self.stickyNotes.count == 1 && !first.textView.string.length;
            BOOL raised = !first.floating && first.panel.level >= self.panel.level;
            self.stickyDefaultLevel = 0;
            first.textView.string = @"- [x] 已取件";
            [self sendTestHotkey:2 pressed:NO];
            [self sendTestHotkey:2 pressed:YES];
            [self sendTestHotkey:2 pressed:NO];
            dispatch_async(dispatch_get_main_queue(), ^{
                YSStickyNote *second = self.stickyNotes.lastObject;
                [self whenEditorIsKey:second.textView attempts:50 perform:^{
                    BOOL again = !sticky.down && self.stickyNotes.count == 2 && first != second && !second.textView.string.length;
                    BOOL focus = second.panel.isVisible && second.panel.isKeyWindow && second.panel.firstResponder == second.textView;
                    BOOL kept = self.panel.isVisible && !self.panel.attachedSheet && [self.textView.string isEqualToString:draft] &&
                        [[self loadEditorDraft] isEqualToString:draft];
                    NSArray *notes = ReadStickyStore()[@"notes"];
                    BOOL existing = self.stickyNotes.firstObject == first && [first.textView.string isEqualToString:@"- [x] 已取件"] &&
                        notes.count == 2 && [notes.firstObject[@"text"] isEqualToString:first.textView.string] &&
                        [notes.lastObject[@"text"] isEqualToString:@""];
                    printf("shortcutQuick=%d shortcutHeld=%d shortcutAgain=%d shortcutFocus=%d\n", opened, held, again, focus);
                    printf("shortcutRaised=%d shortcutLowered=%d\n", raised, !first.floating && first.panel.level < NSNormalWindowLevel);
                    printf("shortcutDraft=%d shortcutExisting=%d shortcutNoSave=%d\n", kept, existing, !CountMarkdownNotes());
                    fflush(stdout);
                    [NSApp terminate:nil];
                }];
            });
        });
    }];
}
