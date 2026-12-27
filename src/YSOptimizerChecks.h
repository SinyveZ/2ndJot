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
            form.providers.numberOfItems == 6 && !YSActiveProvider() && !self.panel.optimizer;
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
            [self.settingsWindow close];
            [self checkQuickOptimization];
        }];
    });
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
    YSOptimizerMockNextSuccess(result);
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
