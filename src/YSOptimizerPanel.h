// Keep the spinner inside the star's existing click target so another click can cancel.
@interface YSOptimizerProgress : NSProgressIndicator
@end
@implementation YSOptimizerProgress
- (NSView *)hitTest:(NSPoint)point { return nil; }
@end

static BOOL YSOptimizerCanReplace(YSMarkdownTextView *editor, NSString *original) {
    return editor.window.isVisible && !editor.window.attachedSheet && editor.isEditable &&
        !editor.hasMarkedText && [editor.string isEqualToString:original];
}

static void YSReplacePrompt(YSMarkdownTextView *editor, NSString *result) {
    // Native text editing keeps Markdown, autosave and one-step undo in sync in both editors.
    [editor breakUndoCoalescing];
    [editor insertText:result replacementRange:NSMakeRange(0,editor.string.length)];
    [editor breakUndoCoalescing];
}

static NSString *YSOptimizerProblem(NSString *code) {
    if ([code isEqual:@"key"]) return YSL(@"无法读取密钥，请检查钥匙串授权或重新填写 API Key。");
    if ([code isEqual:@"auth"]) return YSL(@"服务商拒绝了请求，请检查 API Key 和模型权限。");
    if ([code isEqual:@"quota"]) return YSL(@"请求受限，请检查余额或稍后重试。");
    if ([code isEqual:@"config"] || [code isEqual:@"model"]) return YSL(@"请检查模型 ID、输入长度和服务商设置。");
    if ([code isEqual:@"server"]) return YSL(@"服务商暂时无法处理请求，请稍后重试。");
    if ([code isEqual:@"network"]) return YSL(@"无法连接服务商，请检查网络。");
    if ([code isEqual:@"timeout"]) return YSL(@"请求超时，原文已保留。");
    if ([code isEqual:@"incomplete"]) return YSL(@"结果不完整，原文已保留。请缩短输入或更换模型。");
    if ([code isEqual:@"refused"]) return YSL(@"模型未接受这次优化请求。");
    if ([code isEqual:@"isolated"]) return YSL(@"隔离预览不连接模型服务。");
    return YSL(@"未收到可用的提示词，原文已保留。");
}

@interface YSOptimizerPanel : NSPanel
@property (weak) YSMarkdownTextView *editor;
@property (copy) NSString *original;
@property (copy) NSString *result;
@property (strong) YSOptimizerRequest *request;
@property (strong) NSTextView *preview;
@property (strong) NSTextField *status;
@property (strong) NSSegmentedControl *versions;
@property (strong) NSProgressIndicator *progress;
@property (strong) NSButton *useButton;
@property (strong) NSButton *resultCopyButton;
@property (strong) NSButton *cancelButton;
@property (copy) NSDictionary *provider;
@property (copy) NSString *model;
@property (copy) NSString *problem;
@property (copy) BOOL (^writeClipboard)(NSString *);
@property (copy) void (^openConfiguration)(void);
@property (copy) void (^focusEditor)(YSMarkdownTextView *);
- (instancetype)initWithEditor:(YSMarkdownTextView *)editor;
- (void)start:(NSDictionary *)provider;
- (void)refreshLanguage;
@end

@implementation YSOptimizerPanel
- (instancetype)initWithEditor:(YSMarkdownTextView *)editor {
    self = [super initWithContentRect:NSMakeRect(0,0,600,430)
        styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable
        backing:NSBackingStoreBuffered defer:NO];
    if (!self) return nil;
    self.editor = editor;
    self.original = [editor.string copy];
    self.releasedWhenClosed = NO;
    self.hidesOnDeactivate = NO;
    self.level = NSFloatingWindowLevel;
    self.collectionBehavior = editor.window.collectionBehavior;
    self.contentMinSize = NSMakeSize(480,320);
    self.tabbingMode = NSWindowTabbingModeDisallowed;
    self.versions = YSSegmentedControl(@[@"", @""],NSZeroRect,self,@selector(showVersion:));
    self.versions.selectedSegment = 0;
    self.versions.enabled = NO;
    self.progress = [NSProgressIndicator new];
    self.progress.style = NSProgressIndicatorStyleSpinning;
    self.progress.controlSize = NSControlSizeSmall;
    self.progress.displayedWhenStopped = NO;
    self.status = YSHelp(@"");
    NSStackView *header = YSStack(@[self.versions,self.progress,self.status],NSUserInterfaceLayoutOrientationHorizontal,10);
    NSScrollView *scroll = [NSScrollView new];
    scroll.hasVerticalScroller = YES;
    scroll.autohidesScrollers = YES;
    scroll.borderType = NSBezelBorder;
    self.preview = [[NSTextView alloc] initWithFrame:NSMakeRect(0,0,550,240)];
    self.preview.richText = NO;
    self.preview.editable = NO;
    self.preview.selectable = YES;
    self.preview.verticallyResizable = YES;
    self.preview.horizontallyResizable = NO;
    self.preview.autoresizingMask = NSViewWidthSizable;
    self.preview.textContainer.widthTracksTextView = YES;
    self.preview.textContainer.containerSize = NSMakeSize(550, CGFLOAT_MAX);
    self.preview.textContainerInset = NSMakeSize(12,12);
    self.preview.font = [NSFont systemFontOfSize:15];
    [self showVersion:nil];
    scroll.documentView = self.preview;
    self.cancelButton = [NSButton buttonWithTitle:@"" target:self action:@selector(dismiss:)];
    self.cancelButton.keyEquivalent = @"\e";
    self.resultCopyButton = [NSButton buttonWithTitle:@"" target:self action:@selector(copyResult:)];
    self.useButton = [NSButton buttonWithTitle:@"" target:self action:@selector(useResult:)];
    self.resultCopyButton.enabled = self.useButton.enabled = NO;
    NSStackView *buttons = YSStack(@[self.cancelButton,[NSView new],self.resultCopyButton,self.useButton],
                                  NSUserInterfaceLayoutOrientationHorizontal,10);
    for (NSView *view in @[header,scroll,buttons]) {
        view.translatesAutoresizingMaskIntoConstraints = NO;
        [self.contentView addSubview:view];
        [view.leadingAnchor constraintEqualToAnchor:self.contentView.leadingAnchor constant:18].active = YES;
        [view.trailingAnchor constraintEqualToAnchor:self.contentView.trailingAnchor constant:-18].active = YES;
    }
    [NSLayoutConstraint activateConstraints:@[
        [self.versions.widthAnchor constraintEqualToConstant:166],
        [header.topAnchor constraintEqualToAnchor:self.contentView.topAnchor constant:16],
        [scroll.topAnchor constraintEqualToAnchor:header.bottomAnchor constant:12],
        [scroll.bottomAnchor constraintEqualToAnchor:buttons.topAnchor constant:-14],
        [buttons.bottomAnchor constraintEqualToAnchor:self.contentView.bottomAnchor constant:-16],
    ]];
    NSRect screen = (editor.window.screen ?: NSScreen.mainScreen).visibleFrame;
    [self setFrameOrigin:NSMakePoint(round(NSMidX(screen) - NSWidth(self.frame)/2), round(NSMidY(screen) - NSHeight(self.frame)/2))];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(sourceChanged:) name:NSTextDidChangeNotification object:editor];
    return self;
}

- (void)showVersion:(id)sender {
    // Keep every Markdown delimiter visible for review, using the same type scale as the editors.
    NSString *text = self.versions.selectedSegment == 1 ? self.result : self.original;
    NSFont *font = [NSFont systemFontOfSize:15];
    NSMutableAttributedString *styled = [[NSMutableAttributedString alloc] initWithString:text
        attributes:@{NSFontAttributeName:font, NSForegroundColorAttributeName:NSColor.textColor}];
    NSIndexSet *syntax = YSRenderMarkdown(text, font, styled);
    [styled addAttribute:NSForegroundColorAttributeName value:NSColor.textColor range:NSMakeRange(0,text.length)];
    [syntax enumerateRangesUsingBlock:^(NSRange range, BOOL *stop) {
        [styled addAttribute:NSForegroundColorAttributeName value:NSColor.secondaryLabelColor range:range];
    }];
    [self.preview.textStorage setAttributedString:styled];
    [self.preview scrollRangeToVisible:NSMakeRange(0,0)];
}

- (void)sourceChanged:(NSNotification *)notification {
    if (!self.result) return;
    BOOL current = [self.editor.string isEqualToString:self.original] && !self.editor.hasMarkedText;
    self.useButton.enabled = current && ![self.original isEqualToString:self.result];
    self.status.stringValue = !current ? YSL(@"原文已变动。仍可复制优化稿。") :
        self.useButton.enabled ? YSL(@"请核对原意。替换后可按 ⌘Z 撤销。") : YSL(@"模型保留了原文。");
}

- (void)refreshLanguage {
    self.title = [NSString stringWithFormat:@"%@ · %@ · %@", YSL(@"优化提示词"), YSProviderName(self.provider), self.model];
    [self.versions setLabel:YSL(@"原文") forSegment:0];
    [self.versions setLabel:YSL(@"优化稿") forSegment:1];
    [self.preview setAccessibilityLabel:YSL(@"提示词预览")];
    self.cancelButton.title = YSL(@"取消");
    self.resultCopyButton.title = YSL(@"复制优化稿");
    self.useButton.title = self.problem ? YSL(@"设置…") : YSL(@"替换原文");
    if (self.result) [self sourceChanged:nil];
    else self.status.stringValue = self.problem ? YSOptimizerProblem(self.problem) : YSL(@"正在优化，原文保持不变…");
}

- (void)showProblem:(NSString *)code {
    [self.progress stopAnimation:nil];
    self.problem = code ?: @"format";
    [self refreshLanguage];
    self.status.textColor = NSColor.systemRedColor;
    self.useButton.action = @selector(configure:);
    self.useButton.enabled = YES;
}

- (void)start:(NSDictionary *)provider {
    NSString *identifier = provider[@"id"];
    NSString *model = YSConfiguredModel(identifier);
    self.provider = provider;
    self.model = model;
    [self refreshLanguage];
    [self.progress startAnimation:nil];
    [self makeKeyAndOrderFront:nil];
    __weak typeof(self) weakSelf = self;
    self.request = [YSOptimizerRequest new];
    [self.request startAccount:identifier model:model text:self.original canSend:nil completion:^(NSString *result, NSString *code) {
        YSOptimizerPanel *panel = weakSelf;
        if (!panel || !panel.editor) return;
        [panel.progress stopAnimation:nil];
        if (!result.length || code) { [panel showProblem:code]; return; }
        panel.result = result;
        panel.versions.enabled = YES;
        panel.versions.selectedSegment = 1;
        [panel showVersion:nil];
        panel.resultCopyButton.enabled = YES;
        [panel sourceChanged:nil];
    }];
}

- (void)copyResult:(id)sender {
    if (!self.result.length || !self.writeClipboard(self.result)) { NSBeep(); return; }
    self.resultCopyButton.title = YSL(@"已复制");
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(restoreCopyTitle) object:nil];
    [self performSelector:@selector(restoreCopyTitle) withObject:nil afterDelay:1.2];
}

- (void)restoreCopyTitle { self.resultCopyButton.title = YSL(@"复制优化稿"); }

- (void)useResult:(id)sender {
    YSMarkdownTextView *view = self.editor;
    if (view.window.attachedSheet) {
        [view.window.attachedSheet makeKeyAndOrderFront:nil];
        return;
    }
    if (!self.result.length || !YSOptimizerCanReplace(view, self.original) || [self.result isEqual:self.original]) {
        [self sourceChanged:nil];
        return;
    }
    self.focusEditor(view);
    YSReplacePrompt(view, self.result);
    [self close];
}

- (void)configure:(id)sender {
    dispatch_block_t open = self.openConfiguration;
    [self close];
    open();
}

- (void)dismiss:(id)sender { [self close]; }
- (void)close {
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(restoreCopyTitle) object:nil];
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [self.request cancel];
    YSEditorPanel *owner = (YSEditorPanel *)self.editor.window;
    self.editor = nil;
    [super close];
    if (owner.optimizer == self) owner.optimizer = nil;
}
@end
