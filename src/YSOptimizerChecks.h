// Called only in a disposable app. Wait for Keychain and URLSession callbacks without blocking AppKit.
- (void)waitForOptimizer:(BOOL (^)(void))ready tries:(NSInteger)tries then:(dispatch_block_t)next {
    if (ready()) { next(); return; }
    if (!tries) { fprintf(stderr,"Timed out waiting for optimizer fixture.\n"); exit(EXIT_FAILURE); }
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 25 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        [self waitForOptimizer:ready tries:tries-1 then:next];
    });
}

- (void)runOptimizerCheck {
    if (!YSIsolated()) exit(EXIT_FAILURE);
    YSRunOptimizerAPIChecks(^(BOOL passed) {
        printf("optimizerAPIs=%d\n",passed);
        [self showEditor];
        [self.panel.starButton performClick:nil];
        YSOptimizerSettings *form = self.optimizerSettings;
        BOOL setup = self.settingsWindow.isVisible && self.settingsPageControl.selectedSegment == 2 &&
            form.providers.numberOfItems == 6 && !YSActiveProvider() && !self.panel.optimizer &&
            !YSOptimizerUsesPreview() && form.previewBeforeReplacing.state == NSControlStateValueOff;
        [form.providers selectItemAtIndex:1];
        [form providerChanged:nil];
        NSString *sentinel = NSUUID.UUID.UUIDString;
        form.secret.stringValue = sentinel;
        [form.providers selectItemAtIndex:0];
        [form providerChanged:nil];
        setup = setup && !form.secret.stringValue.length && [form.secret isKindOfClass:NSSecureTextField.class];
        NSString *knownModel = form.model.stringValue;
        form.secret.stringValue = @"bad\u200bkey";
        [form saveProvider:nil];
        setup = setup && form.save.enabled && !YSActiveProvider();
        form.model.stringValue = sentinel;
        form.secret.stringValue = sentinel;
        [form saveProvider:nil];
        setup = setup && form.save.enabled && !YSActiveProvider();
        form.model.stringValue = knownModel;
        [form.save performClick:nil];
        [self waitForOptimizer:^BOOL{ return form.save.enabled; } tries:100 then:^{
            BOOL saved = setup && [YSActiveProvider()[@"id"] isEqual:@"openai"] && !form.secret.stringValue.length &&
                ![[YSPreferences() persistentDomainForName:YSPreferencesDomain].description containsString:sentinel];
            [form.providers selectItemAtIndex:2];
            [form providerChanged:nil];
            BOOL scoped = !form.secret.stringValue.length && !form.remove.enabled && !YSConfiguredModel(@"kimi");
            [form.providers selectItemAtIndex:0];
            [form providerChanged:nil];
            printf("optimizerSetup=%d optimizerScopedKey=%d\n", saved,scoped);
            [self checkOptimizerEffort];
        }];
    });
}

- (void)checkOptimizerEffort {
    YSOptimizerSettings *form = self.optimizerSettings;
    void (^typeModel)(NSString *) = ^(NSString *model) {
        [self.settingsWindow makeFirstResponder:form.model];
        NSTextView *editor = (NSTextView *)form.model.currentEditor;
        [editor insertText:model replacementRange:NSMakeRange(0, editor.string.length)];
    };
    BOOL initial = [form.effort.selectedItem.representedObject isEqual:@"low"] &&
        [form.effort indexOfItemWithRepresentedObject:@"none"] >= 0;
    typeModel(@"unknown-deployment");
    BOOL unknown = !form.effort.enabled && form.effort.numberOfItems == 1 &&
        [form.effort.selectedItem.representedObject isEqual:@"default"];
    typeModel(@"gpt-6.3-astra");
    BOOL astra = form.effort.enabled && [form.effort.selectedItem.representedObject isEqual:@"low"] &&
        [[form.effort.itemArray valueForKey:@"representedObject"]
            isEqual:@[@"low", @"medium", @"high", @"xhigh", @"max", @"default"]];
    [form.effort selectItemAtIndex:[form.effort indexOfItemWithRepresentedObject:@"xhigh"]];
    form.secret.stringValue = @"invalid key";
    [form.save performClick:nil];
    BOOL guarded = form.save.enabled && [YSConfiguredEffort(@"openai", @"gpt-6.3-astra") isEqual:@"low"];
    form.secret.stringValue = @"";
    [form.save performClick:nil];
    BOOL busy = !form.save.enabled && !form.effort.enabled;
    [self waitForOptimizer:^BOOL{ return form.save.enabled; } tries:100 then:^{
        BOOL saved = [YSConfiguredModel(@"openai") isEqual:@"gpt-6.3-astra"] &&
            [YSConfiguredEffort(@"openai", @"gpt-6.3-astra") isEqual:@"xhigh"] &&
            [form.status.stringValue containsString:YSEffortTitle(@"xhigh")];
        typeModel(@"gpt-6.2-sol");
        BOOL separate = [form.effort.selectedItem.representedObject isEqual:@"low"];
        [form.effort selectItemAtIndex:[form.effort indexOfItemWithRepresentedObject:@"default"]];
        [form.save performClick:nil];
        [self waitForOptimizer:^BOOL{ return form.save.enabled; } tries:100 then:^{
            BOOL modelDefault = [YSConfiguredModel(@"openai") isEqual:@"gpt-6.2-sol"] &&
                [YSConfiguredEffort(@"openai", @"gpt-6.2-sol") isEqual:@"default"];
            typeModel(@" gpt-6.3-astra ");
            BOOL remembered = [form.effort.selectedItem.representedObject isEqual:@"xhigh"];
            [form.save performClick:nil];
            [self waitForOptimizer:^BOOL{ return form.save.enabled; } tries:100 then:^{
                YSOptimizerSettings *reloaded = [YSOptimizerSettings new];
                [reloaded sections];
                BOOL restored = [reloaded.model.stringValue isEqual:@"gpt-6.3-astra"] &&
                    [reloaded.effort.selectedItem.representedObject isEqual:@"xhigh"] &&
                    [YSConfiguredEffort(@"openai", @"gpt-6.2-sol") isEqual:@"default"];
                printf("optimizerEffortMenu=%d optimizerEffortSaved=%d optimizerEffortRestored=%d\n",
                    initial && unknown && astra, guarded && busy && saved, separate && modelDefault && remembered && restored);
                [self checkMissingOptimizerKey];
            }];
        }];
    }];
}

- (void)checkMissingOptimizerKey {
    // Simulate a previously configured account whose Keychain entry is gone.
    YSOptimizerSettings *form = self.optimizerSettings;
    [YSPreferences() setObject:@"kimi-k3" forKey:@"optimizerModel.kimi"];
    [form.providers selectItemAtIndex:[form.providers indexOfItemWithRepresentedObject:@"kimi"]];
    [form providerChanged:nil];
    BOOL menu = [[form.effort.itemArray valueForKey:@"representedObject"]
        isEqual:@[@"low", @"high", @"max", @"default"]];
    [form.effort selectItemAtIndex:[form.effort indexOfItemWithRepresentedObject:@"max"]];
    [form.save performClick:nil];
    BOOL pending = !form.save.enabled;
    [self waitForOptimizer:^BOOL{ return form.save.enabled; } tries:100 then:^{
        BOOL intact = [YSActiveProvider()[@"id"] isEqual:@"openai"] &&
            [YSConfiguredEffort(@"kimi", @"kimi-k3") isEqual:@"low"] &&
            [YSConfiguredEffort(@"openai", @"gpt-6.3-astra") isEqual:@"xhigh"] &&
            form.effort.enabled && [form.status.textColor isEqual:NSColor.systemRedColor];
        printf("optimizerEffortFailedSave=%d\n",menu && pending && intact);
        [YSPreferences() removeObjectForKey:@"optimizerModel.kimi"];
        [form.providers selectItemAtIndex:0];
        [form providerChanged:nil];
        [self.settingsWindow close];
        [self checkInlineQuick];
    }];
}

- (void)mockAstraResult:(NSString *)result {
    YSOptimizerMockNextSuccess(result);
    void (^fixture)(NSMutableURLRequest *, NSURLSessionConfiguration *) = YSOptimizerNextFixture;
    YSOptimizerNextFixture = ^(NSMutableURLRequest *request, NSURLSessionConfiguration *config) {
        NSDictionary *body = [NSJSONSerialization JSONObjectWithData:request.HTTPBody options:0 error:nil];
        if (![body[@"model"] isEqual:@"gpt-6.3-astra"] || ![body[@"reasoning"][@"effort"] isEqual:@"xhigh"]) {
            fprintf(stderr, "The editor did not use the saved model and reasoning level.\n");
            exit(EXIT_FAILURE);
        }
        fixture(request, config);
    };
}

- (BOOL)performOptimizerUndo:(YSMarkdownTextView *)editor redo:(BOOL)redo {
    // Route the synthetic shortcut to the tested window if focus moved during autosave.
    if (!editor.window.isKeyWindow) [editor.window makeKeyAndOrderFront:nil];
    NSEventModifierFlags flags = NSEventModifierFlagCommand | (redo ? NSEventModifierFlagShift : 0);
    NSEvent *key = [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags
        timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:editor.window.windowNumber context:nil
        characters:redo ? @"Z" : @"z" charactersIgnoringModifiers:redo ? @"Z" : @"z" isARepeat:NO keyCode:kVK_ANSI_Z];
    return editor.window.firstResponder == editor && [NSApp.mainMenu performKeyEquivalent:key];
}

- (void)checkInlineQuick {
    [self showEditor];
    YSMarkdownTextView *view = self.textView;
    NSString *source = @"  帮我整理两件事 🍵\n- [x] 买茶\n- [ ] 买杯子\n";
    NSString *result = @"## 采购清单\n\n- [x] 买茶\n- [ ] 买杯子";
    [view insertText:source replacementRange:NSMakeRange(0,view.string.length)];
    view.selectedRange = NSMakeRange(2,3);
    [self mockAstraResult:result];
    NSButton *star = self.panel.starButton;
    [star performClick:nil];
    [self.panel.contentView layoutSubtreeIfNeeded];
    NSRect spinner = self.panel.optimizerProgress.frame;
    BOOL busy = self.panel.inlineRequest && self.panel.optimizerProgress.superview == star && !self.panel.optimizer &&
        NSWidth(spinner) > 0 && NSHeight(spinner) > 0 && fabs(NSMidX(spinner)-NSMidX(star.bounds)) <= 1 &&
        fabs(NSMidY(spinner)-NSMidY(star.bounds)) <= 1 &&
        [self.panelContentView hitTest:NSMakePoint(NSMidX(star.frame),NSMidY(star.frame))] == star;
    [self waitForOptimizer:^BOOL{ return !self.panel.inlineRequest && !self.draftSaveTimer.isValid; } tries:120 then:^{
        BOOL quick = busy && !self.panel.optimizer && !self.panel.optimizerProgress && [view.string isEqual:result] &&
            [view.syntax containsIndex:0] && [[self loadEditorDraft] isEqual:result] && !CountMarkdownNotes();
        BOOL undo = [self performOptimizerUndo:view redo:NO] && [view.string isEqual:source];
        BOOL redo = [self performOptimizerUndo:view redo:YES] && [view.string isEqual:result];
        printf("inlineQuick=%d inlineUndo=%d inlineRedo=%d\n",quick,undo,redo);
        [self checkInlineConflicts];
    }];
}

- (void)checkInlineConflicts {
    YSMarkdownTextView *view = self.textView;
    NSButton *star = self.panel.starButton;
    NSString *source = [view.string copy];
    [view.undoManager removeAllActions];
    YSOptimizerMockNextSuccess(@"Old result");
    [star performClick:nil];
    [star performClick:nil];
    BOOL cancelled = !self.panel.inlineRequest && [star.toolTip isEqual:YSL(@"已取消优化")];
    [star performClick:nil];
    [view insertText:@"!" replacementRange:NSMakeRange(source.length,0)];
    BOOL edited = !self.panel.inlineRequest && [view.string isEqual:[source stringByAppendingString:@"!"]];
    [view.undoManager undo];
    // A new draft may even have identical text. No earlier key lookup can consume its response.
    [star performClick:nil];
    [self discardEditor];
    [self showEditor];
    view.string = source;
    BOOL cleared = !self.panel.inlineRequest && !view.undoManager.canUndo;
    YSOptimizerMockNextSuccess(source);
    [star performClick:nil];
    [self waitForOptimizer:^BOOL{ return !self.panel.inlineRequest; } tries:120 then:^{
        BOOL same = [view.string isEqual:source] && !view.undoManager.canUndo && [star.toolTip isEqual:YSL(@"模型保留了原文。")];
        YSOptimizerMockNext(401,@{@"error":@"private-response"});
        [star performClick:nil];
        [self waitForOptimizer:^BOOL{ return !self.panel.inlineRequest; } tries:120 then:^{
            BOOL failure = !self.panel.optimizer && [view.string isEqual:source] && !view.undoManager.canUndo &&
                [star.toolTip isEqual:YSOptimizerProblem(@"auth")];
            printf("inlineCancel=%d inlineEdit=%d inlineClear=%d inlineSame=%d inlineFailure=%d\n",
                cancelled,edited,cleared,same,failure);
            [self checkInlineWhileSending];
        }];
    }];
}

- (void)checkInlineWhileSending {
    // Queue the edit after the key lookup and before the mock response can reach the main queue.
    YSMarkdownTextView *view = self.textView;
    NSString *original = [view.string copy];
    YSOptimizerMockNextSuccess(@"Stale revision");
    void (^fixture)(NSMutableURLRequest *, NSURLSessionConfiguration *) = YSOptimizerNextFixture;
    YSOptimizerNextFixture = ^(NSMutableURLRequest *request, NSURLSessionConfiguration *config) {
        fixture(request, config);
        dispatch_async(dispatch_get_main_queue(), ^{
            BOOL sent = self.panel.inlineRequest != nil;
            [view insertText:@"!" replacementRange:NSMakeRange(original.length,0)];
            [self waitForOptimizer:^BOOL{ return !self.draftSaveTimer.isValid; } tries:120 then:^{
                NSString *typed = [original stringByAppendingString:@"!"];
                BOOL preserved = sent && !self.panel.inlineRequest && [view.string isEqual:typed] &&
                    [[self loadEditorDraft] isEqual:typed] && !self.panel.optimizer;
                printf("inlineInFlight=%d\n",preserved);
                [self checkInlineSticky];
            }];
        });
    };
    [self.panel.starButton performClick:nil];
}

- (void)checkInlineSticky {
    [self showStickyFromMenu:nil];
    YSStickyNote *note = self.stickyNotes.lastObject;
    NSString *source = @"请整理这张便签", *result = @"## 待整理的事项\n\n- [ ] 喝茶";
    note.textView.string = source;
    NSString *other = [self.textView.string copy];
    [self mockAstraResult:result];
    [note.panel.starButton performClick:nil];
    [self.panel makeKeyAndOrderFront:nil];
    [self waitForOptimizer:^BOOL{ return !note.panel.inlineRequest && !self.stickySaveTimer.isValid; } tries:120 then:^{
        NSDictionary *store = [NSDictionary dictionaryWithContentsOfURL:StickyStoreURL()];
        BOOL applied = !note.panel.optimizer && [note.textView.string isEqual:result] &&
            [[store[@"notes"] lastObject][@"text"] isEqual:result];
        BOOL focus = self.panel.isKeyWindow && [self.textView.string isEqual:other];
        [note.panel makeKeyAndOrderFront:nil];
        BOOL undo = [self performOptimizerUndo:note.textView redo:NO] && [note.textView.string isEqual:source];
        [self waitForOptimizer:^BOOL{ return !self.stickySaveTimer.isValid; } tries:120 then:^{
            NSDictionary *saved = [NSDictionary dictionaryWithContentsOfURL:StickyStoreURL()];
            BOOL restored = undo && [[saved[@"notes"] lastObject][@"text"] isEqual:source];
            [note.panel.starButton performClick:nil];
            [self removeSticky:note saveCopy:NO];
            [self.optimizerSettings.previewBeforeReplacing performClick:nil];
            YSOptimizerSettings *reloaded = [YSOptimizerSettings new];
            [reloaded sections];
            BOOL mode = YSOptimizerUsesPreview() && reloaded.previewBeforeReplacing.state == NSControlStateValueOn &&
                [YSActiveProvider()[@"id"] isEqual:@"openai"];
            printf("inlineSticky=%d inlineFocus=%d inlineRestore=%d inlineClose=%d previewPreference=%d\n",
                applied,focus,restored,!note.panel.inlineRequest,mode);
            [self checkQuickOptimization];
        }];
    }];
}

- (void)checkQuickOptimization {
    BOOL english = [YSCurrentLanguage() isEqual:@"en"];
    NSString *source = english ? @"See why the CSV contains every row when I only selected two. Don't change the code. Give me steps to reproduce it, then possible causes."
        : @"帮我看看，我只选了两行，导出的 CSV 里却有全部记录。先别动代码啊。先说怎么复现，再说可能是哪里的问题。";
    NSString *result = english ? @"Investigate the CSV export without changing the code.\n\n## Observed behavior\n\nSelecting two rows still exports every row.\n\n## Report in this order\n\n1. Steps to reproduce the issue.\n2. Possible causes."
        : @"请排查 CSV 导出范围异常，先不要改代码。\n\n## 现象\n\n只选中了两行，导出的 CSV 却包含全部记录。\n\n## 请按顺序说明\n\n1. 如何复现这个现象。\n2. 问题可能出在哪里。";
    self.isolatedPasteboard = [NSPasteboard pasteboardWithUniqueName];
    self.textView.string = source;
    self.textView.selectedRange = NSMakeRange(1,2);
    [self updatePanelSizeForContent];
    [self mockAstraResult:result];
    [self.panel.starButton performClick:nil];
    YSOptimizerPanel *preview = self.panel.optimizer;
    [self waitForOptimizer:^BOOL{ return preview.resultCopyButton.enabled; } tries:120 then:^{
        [preview.contentView layoutSubtreeIfNeeded];
        BOOL reviewed = [preview.original isEqual:source] && [preview.preview.string isEqual:result] &&
            preview.useButton.enabled && [self.textView.string isEqual:source] &&
            [preview.preview isEditable] == NO && YSLocalizedSettingsFit(preview.contentView);
        dispatch_block_t examine = ^{
            [self.panel.starButton performClick:nil];
            BOOL reused = self.panel.optimizer == preview;
            YSSetLanguagePreference(english ? @"zh-Hans" : @"en");
            [self refreshInterfaceLanguage];
            BOOL translated = [preview.useButton.title isEqual:YSL(@"替换原文")] &&
                [preview.preview.string isEqual:result] && [preview.original isEqual:source];
            YSSetLanguagePreference(english ? @"en" : @"zh-Hans");
            [self refreshInterfaceLanguage];
            preview.result = [result stringByPaddingToLength:12000 withString:@"\n\n## Long prompt\n\n- 保留这一条约束。"
                startingAtIndex:0];
            [preview showVersion:nil];
            [preview.preview.layoutManager ensureLayoutForTextContainer:preview.preview.textContainer];
            [preview.preview scrollRangeToVisible:NSMakeRange(preview.result.length,0)];
            BOOL scrolled = NSMinY(preview.preview.visibleRect) > 0 && [preview.preview.string isEqual:preview.result];
            printf("optimizerReuse=%d optimizerLanguage=%d optimizerScroll=%d\n", reused,translated,scrolled);
            preview.result = result;
            preview.versions.selectedSegment = 0;
            [preview showVersion:nil];
            BOOL toggle = [preview.preview.string isEqual:source];
            preview.versions.selectedSegment = 1;
            [preview showVersion:nil];
            [preview.resultCopyButton performClick:nil];
            BOOL copied = [[self.isolatedPasteboard stringForType:NSPasteboardTypeString] isEqual:result] &&
                [self.textView.string isEqual:source] && !CountMarkdownNotes();
            [preview.useButton performClick:nil];
            BOOL applied = [self.textView.string isEqual:result] && !self.panel.optimizer && self.draftSaveTimer.isValid;
            [self.textView.undoManager undo];
            BOOL undo = [self.textView.string isEqual:source];
            printf("optimizerPreview=%d optimizerCopy=%d optimizerApply=%d optimizerUndo=%d\n",
                reviewed && toggle,copied,applied,undo);
            [self checkStickyOptimization];
        };
        if (getenv("YIN_SU_CAPTURE_OPTIMIZER")) {
            printf("optimizerWindow=%ld\n",(long)preview.windowNumber); fflush(stdout);
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2*NSEC_PER_SEC),dispatch_get_main_queue(),examine);
        } else examine();
    }];
}

- (void)checkStickyOptimization {
    self.stickyDefaultLevel = 1;
    [self showStickyFromMenu:nil];
    YSStickyNote *note = self.stickyNotes.lastObject;
    [note.panel setContentSize:note.panel.minSize];
    note.textView.string = @"整理我今天记的内容";
    NSString *body = [note.textView.string copy], *result = @"请整理今天的笔记。";
    [note.panel.contentView layoutSubtreeIfNeeded];
    NSRect star = note.panel.starButton.frame;
    BOOL layout = NSMinX(star) > NSMaxX(note.dragHandle.frame) && NSMaxX(star) < NSMinX(note.fullTextCopyButton.frame) &&
        [note.contentView hitTest:NSMakePoint(NSMidX(star),NSMidY(star))] == note.panel.starButton;
    YSOptimizerMockNextSuccess(result);
    [note.panel.starButton performClick:nil];
    YSOptimizerPanel *preview = note.panel.optimizer;
    [note.textView insertText:@"，保留日期。" replacementRange:NSMakeRange(body.length,0)];
    NSString *updated = [note.textView.string copy];
    [self waitForOptimizer:^BOOL{ return preview.resultCopyButton.enabled; } tries:120 then:^{
        BOOL stale = [preview.original isEqual:body] && !preview.useButton.enabled;
        [preview useResult:nil];
        stale = stale && [note.textView.string isEqual:updated];
        [preview close];
        YSOptimizerMockNextSuccess(result);
        [note.panel.starButton performClick:nil];
        [self waitForOptimizer:^BOOL{ return note.panel.optimizer.useButton.enabled; } tries:120 then:^{
            NSAlert *sheet = [NSAlert new];
            [sheet beginSheetModalForWindow:note.panel completionHandler:nil];
            [note.panel.optimizer useResult:nil];
            BOOL guarded = [note.textView.string isEqual:updated];
            [note.panel endSheet:sheet.window];
            [note.panel.optimizer.useButton performClick:nil];
            BOOL applied = guarded && [note.textView.string isEqual:result] && self.stickySaveTimer.isValid &&
                !note.floating && note.raisedForEntry && note.panel.level == NSFloatingWindowLevel;
            [note.textView.undoManager undo];
            printf("optimizerSticky=%d optimizerStale=%d optimizerLayout=%d\n",
                applied && [note.textView.string isEqual:updated],stale,layout);
            [self checkOptimizerFailure:note];
        }];
    }];
}

- (void)checkOptimizerFailure:(YSStickyNote *)note {
    NSString *source = [note.textView.string copy];
    YSOptimizerMockNext(401,@{@"error":@"private-response"});
    [note.panel.starButton performClick:nil];
    [self waitForOptimizer:^BOOL{ return note.panel.optimizer.useButton.enabled; } tries:120 then:^{
        YSOptimizerPanel *preview = note.panel.optimizer;
        BOOL safe = !preview.result && [preview.status.stringValue isEqual:YSOptimizerProblem(@"auth")] &&
            !preview.resultCopyButton.enabled && [source isEqual:note.textView.string];
        [self.optimizerSettings.providers selectItemAtIndex:2];
        [self.optimizerSettings providerChanged:nil];
        [preview.useButton performClick:nil];
        safe = safe && self.settingsWindow.isVisible &&
            [self.optimizerSettings.providers.selectedItem.representedObject isEqual:@"openai"];
        [self.settingsWindow close];
        [note.panel.starButton performClick:nil];
        [note.panel.optimizer close];
        [self.optimizerSettings removeKey:@"openai"];
        [self waitForOptimizer:^BOOL{ return self.optimizerSettings.save.enabled; } tries:120 then:^{
            [YSOptimizerKeys readAccount:@"openai" completion:^(NSString *value, OSStatus status) {
                BOOL removed = !value && status == errSecItemNotFound && !YSActiveProvider();
                printf("optimizerFailure=%d optimizerCancel=%d optimizerKeyRemoved=%d\n", safe,
                    !note.panel.optimizer && [source isEqual:note.textView.string] && !CountMarkdownNotes(),removed);
                [self.isolatedPasteboard releaseGlobally];
                self.isolatedPasteboard = nil;
                fflush(stdout);
                [NSApp terminate:nil];
            }];
        }];
    }];
}
