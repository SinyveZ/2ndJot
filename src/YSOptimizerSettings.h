// API keys stay in Keychain. The preview preference applies to both editors and all providers.
static NSString *const YSOptimizerPreviewKey = @"optimizerPreviewBeforeReplacing";

static BOOL YSOptimizerUsesPreview(void) {
    return [YSPreferences() boolForKey:YSOptimizerPreviewKey];
}

static NSDictionary<NSString *, NSString *> *YSProviderForID(NSString *identifier) {
    for (NSDictionary *provider in YSOptimizerProviders())
        if ([provider[@"id"] isEqual:identifier]) return provider;
    return nil;
}

static NSString *YSProviderName(NSDictionary *provider) {
    NSString *identifier = provider[@"id"];
    if ([identifier isEqual:@"qwen"]) return YSL(@"通义千问（百炼北京）");
    if ([identifier isEqual:@"glm"]) return YSL(@"智谱 GLM");
    if ([identifier isEqual:@"doubao"]) return YSL(@"豆包（火山方舟）");
    if ([identifier isEqual:@"kimi"]) return YSL(@"Kimi（中国内地）");
    return provider[@"name"];
}

static NSString *YSConfiguredModel(NSString *identifier) {
    return [YSPreferences() stringForKey:[@"optimizerModel." stringByAppendingString:identifier]];
}

static NSDictionary *YSActiveProvider(void) {
    NSDictionary *provider = YSProviderForID([YSPreferences() stringForKey:@"optimizerProvider"]);
    return provider && YSConfiguredModel(provider[@"id"]).length ? provider : nil;
}

static NSString *YSTrimmedInput(NSString *text) {
    return [text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
}

static NSString *YSEffortTitle(NSString *level) {
    if ([level isEqual:@"none"]) return YSL(@"关闭思考");
    if ([level isEqual:@"on"]) return YSL(@"开启思考");
    if ([level isEqual:@"low"]) return YSL(@"低");
    if ([level isEqual:@"medium"]) return YSL(@"中");
    if ([level isEqual:@"high"]) return YSL(@"高");
    if ([level isEqual:@"xhigh"]) return YSL(@"超高");
    if ([level isEqual:@"max"]) return YSL(@"最高");
    return YSL(@"模型默认");
}

@interface YSOptimizerSettings : NSObject <NSTextFieldDelegate>
@property (strong) NSPopUpButton *providers;
@property (strong) NSTextField *model;
@property (strong) NSPopUpButton *effort;
@property (strong) NSTextField *effortHint;
@property (copy) NSString *effortModel;
@property (strong) NSSecureTextField *secret;
@property (strong) NSTextField *endpoint;
@property (strong) NSTextField *status;
@property (strong) NSButton *save;
@property (strong) NSButton *remove;
@property (strong) NSButton *previewBeforeReplacing;
@property (copy) void (^configurationChanged)(void);
@property (copy) void (^busyChanged)(BOOL);
- (NSArray<NSView *> *)sections;
- (void)loadSelection;
@end

@implementation YSOptimizerSettings
- (NSArray<NSView *> *)sections {
    self.providers = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    for (NSDictionary *p in YSOptimizerProviders()) {
        [self.providers addItemWithTitle:YSProviderName(p)];
        self.providers.lastItem.representedObject = p[@"id"];
        if ([p[@"id"] isEqual:YSActiveProvider()[@"id"]]) [self.providers selectItem:self.providers.lastItem];
    }
    self.providers.target = self;
    self.providers.action = @selector(providerChanged:);
    [self.providers setAccessibilityLabel:YSL(@"服务商")];
    self.model = [NSTextField textFieldWithString:@""];
    self.model.delegate = self;
    self.effort = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    [self.effort setAccessibilityLabel:YSL(@"思考等级")];
    self.effortHint = YSHelp(@"");
    NSView *effortRow = YSStack(@[self.effort,self.effortHint], NSUserInterfaceLayoutOrientationHorizontal, 10);
    self.secret = [[NSSecureTextField alloc] initWithFrame:NSZeroRect];
    for (NSTextField *field in @[self.model,self.secret]) {
        field.cell.usesSingleLineMode = YES;
        field.lineBreakMode = NSLineBreakByClipping;
        [field setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
        [field setAccessibilityLabel:field == self.model ? YSL(@"模型 ID") : @"API Key"];
    }
    self.endpoint = YSHelp(@"");
    self.status = YSHelp(@"");
    self.save = [NSButton buttonWithTitle:YSL(@"保存并使用") target:self action:@selector(saveProvider:)];
    self.remove = [NSButton buttonWithTitle:YSL(@"删除密钥…") target:self action:@selector(confirmRemoval:)];
    self.save.bezelStyle = self.remove.bezelStyle = NSBezelStyleRounded;
    NSView *actions = YSStack(@[self.save, self.remove], NSUserInterfaceLayoutOrientationHorizontal, 10);
    self.previewBeforeReplacing = [NSButton checkboxWithTitle:YSL(@"替换前在新窗口预览")
        target:self action:@selector(previewChanged:)];
    self.previewBeforeReplacing.state = YSOptimizerUsesPreview() ? NSControlStateValueOn : NSControlStateValueOff;
    [self loadSelection];
    NSView *configuration = YSSection(YSL(@"提示词优化"), @[
        YSHelp(YSL(@"点输入框或便签上的星星，会将当前窗口的全文和优化规则发给所选服务商。模型只改写提示词。")),
        YSRow(YSL(@"服务商"),self.providers), YSRow(YSL(@"模型 ID"),self.model),
        YSRow(YSL(@"思考等级"),effortRow),
        YSRow(@"API Key",self.secret), self.endpoint, actions, self.status]);
    [self.effort.widthAnchor constraintEqualToAnchor:self.providers.widthAnchor].active = YES;
    return @[configuration,
        YSSection(YSL(@"优化结果"), @[self.previewBeforeReplacing,
        YSHelp(YSL(@"默认直接在原窗口替换全文，按 ⌘Z 可撤销。开启预览后，可以对照原文，再决定复制优化稿或替换原文。"))]),
        YSSection(YSL(@"隐私与费用"), @[
        YSHelp(YSL(@"密钥按服务商保存在这台 Mac 的钥匙串中。保存配置不会发送请求。")),
        YSHelp(YSL(@"API 由服务商按你的账户计费，数据保留规则以服务商为准。发送前请移除敏感信息。"))])];
}

- (void)previewChanged:(NSButton *)sender {
    [YSPreferences() setBool:sender.state == NSControlStateValueOn forKey:YSOptimizerPreviewKey];
    if (self.configurationChanged) self.configurationChanged();
}

- (void)reloadEffort {
    NSString *provider = self.providers.selectedItem.representedObject;
    self.effortModel = YSTrimmedInput(self.model.stringValue);
    NSArray *levels = YSEffortLevels(provider, self.effortModel);
    NSString *selected = YSConfiguredEffort(provider, self.effortModel);
    [self.effort removeAllItems];
    for (NSString *level in [levels arrayByAddingObject:@"default"]) {
        [self.effort addItemWithTitle:YSEffortTitle(level)];
        self.effort.lastItem.representedObject = level;
        if ([level isEqual:selected]) [self.effort selectItem:self.effort.lastItem];
    }
    self.effort.enabled = self.save.enabled && levels.count > 0;
    self.effortHint.stringValue = levels.count ? YSL(@"按模型分别保存") : YSL(@"未识别此模型的可选等级");
}

- (void)controlTextDidChange:(NSNotification *)notification {
    if (notification.object == self.model && ![self.effortModel isEqual:YSTrimmedInput(self.model.stringValue)])
        [self reloadEffort];
}

- (void)loadSelection {
    NSString *identifier = self.providers.selectedItem.representedObject;
    NSDictionary *provider = YSProviderForID(identifier);
    NSString *model = YSConfiguredModel(identifier);
    self.model.stringValue = model ?: provider[@"model"];
    self.model.placeholderString = provider[@"model"];
    [self reloadEffort];
    self.model.toolTip = [identifier isEqual:@"doubao"] ? YSL(@"可填模型 ID 或已开通的接入点 ID") : nil;
    self.secret.stringValue = @"";
    self.secret.placeholderString = model.length ? YSL(@"留空沿用已保存的密钥") : YSL(@"输入此服务商的 API Key");
    self.endpoint.stringValue = [NSString stringWithFormat:YSL(@"发送至 %@"), [NSURL URLWithString:provider[@"url"]].host];
    self.remove.enabled = model.length > 0;
    self.status.textColor = NSColor.secondaryLabelColor;
    NSDictionary *active = YSActiveProvider();
    if (active) {
        NSString *activeModel = YSConfiguredModel(active[@"id"]);
        NSString *level = YSConfiguredEffort(active[@"id"], activeModel);
        self.status.stringValue = [NSString stringWithFormat:YSL(@"当前使用 %@ · %@ · %@"),
            YSProviderName(active), activeModel, YSEffortTitle(level)];
    } else self.status.stringValue = YSL(@"尚未启用。填写密钥后点“保存并使用”。");
}

- (void)providerChanged:(id)sender {
    [self.secret.window makeFirstResponder:nil];
    [self loadSelection];
}

- (void)setBusy:(BOOL)busy {
    if (self.busyChanged) self.busyChanged(busy);
    self.providers.enabled = self.model.enabled = self.secret.enabled = self.save.enabled = !busy;
    self.effort.enabled = !busy && self.effort.numberOfItems > 1;
    self.remove.enabled = !busy && YSConfiguredModel(self.providers.selectedItem.representedObject).length > 0;
}

- (void)showProblem:(NSString *)message {
    self.status.textColor = NSColor.systemRedColor;
    self.status.stringValue = message;
}

- (void)saveProvider:(id)sender {
    if (!self.save.enabled) return;
    [self.secret.window makeFirstResponder:nil];
    NSString *identifier = self.providers.selectedItem.representedObject;
    NSString *model = YSTrimmedInput(self.model.stringValue);
    NSString *key = YSTrimmedInput(self.secret.stringValue);
    // Reject common credentials pasted into the non-secret field before writing preferences.
    if (!model.length || [model isEqual:key] || [model.lowercaseString hasPrefix:@"sk-"] ||
        [[NSUUID alloc] initWithUUIDString:model] ||
        [model rangeOfString:@"^[a-fA-F0-9]{24,}([.].+)?$" options:NSRegularExpressionSearch].location != NSNotFound ||
        [model rangeOfCharacterFromSet:NSCharacterSet.whitespaceAndNewlineCharacterSet].location != NSNotFound) {
        [self showProblem:YSL(@"请填写有效的模型 ID，密钥填在 API Key 一栏。")];
        return;
    }
    if ((!key.length && !YSConfiguredModel(identifier).length) ||
        (key.length && !YSValidAPIKey(key))) {
        [self showProblem:YSL(@"请检查 API Key，密钥中不能有空格或换行。")];
        return;
    }
    // Programmatic changes need not send a field editor notification.
    if (![model isEqual:self.effortModel]) [self reloadEffort];
    NSString *level = self.effort.selectedItem.representedObject;
    [self setBusy:YES];
    void (^saved)(OSStatus) = ^(OSStatus status) {
        [self setBusy:NO];
        if (status != errSecSuccess) {
            [self showProblem:key.length ? YSL(@"无法写入钥匙串，请检查授权后重试。")
                                       : YSL(@"无法读取密钥，请检查钥匙串授权或重新填写 API Key。")];
            return;
        }
        [YSPreferences() setObject:model forKey:[@"optimizerModel." stringByAppendingString:identifier]];
        if (YSEffortLevels(identifier, model).count)
            [YSPreferences() setObject:level forKey:YSEffortKey(identifier, model)];
        [YSPreferences() setObject:identifier forKey:@"optimizerProvider"];
        [self loadSelection];
        self.status.textColor = NSColor.systemGreenColor;
        if (self.configurationChanged) self.configurationChanged();
    };
    if (key.length) [YSOptimizerKeys saveKey:key account:identifier completion:saved];
    else [YSOptimizerKeys readAccount:identifier completion:^(NSString *stored, OSStatus status) {
        saved(status == errSecSuccess && !YSValidAPIKey(stored) ? errSecDecode : status);
    }];
}

- (void)confirmRemoval:(id)sender {
    NSString *identifier = self.providers.selectedItem.representedObject;
    NSAlert *alert = [NSAlert new];
    alert.messageText = [NSString stringWithFormat:YSL(@"删除 %@ 的 API Key？"), YSProviderName(YSProviderForID(identifier))];
    [alert addButtonWithTitle:YSL(@"取消")];
    [alert addButtonWithTitle:YSL(@"删除")];
    [alert beginSheetModalForWindow:self.secret.window completionHandler:^(NSModalResponse response) {
        if (response == NSAlertSecondButtonReturn) [self removeKey:identifier];
    }];
}

- (void)removeKey:(NSString *)identifier {
    [self setBusy:YES];
    [YSOptimizerKeys deleteAccount:identifier completion:^(OSStatus status) {
        [self setBusy:NO];
        if (status != errSecSuccess) {
            [self showProblem:YSL(@"无法删除密钥，请检查钥匙串授权。")];
            return;
        }
        if ([[YSPreferences() stringForKey:@"optimizerProvider"] isEqual:identifier])
            [YSPreferences() removeObjectForKey:@"optimizerProvider"];
        [YSPreferences() removeObjectForKey:[@"optimizerModel." stringByAppendingString:identifier]];
        [self loadSelection];
        if (self.configurationChanged) self.configurationChanged();
    }];
}
@end
