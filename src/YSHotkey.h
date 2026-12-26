// One independently held key per action. The original quick capture keys are
// kept verbatim so an upgrade never replaces the user's shortcut.
typedef NS_ENUM(UInt32, YSHotkeyAction) {
    YSQuickCapture = 1,
    YSNewSticky = 2,
};

static BOOL YSIsolated(void) {
    return [NSProcessInfo.processInfo.environment[@"YIN_SU_ISOLATED"] boolValue];
}

@interface YSHotkey : NSObject
@property (nonatomic, readonly) YSHotkeyAction action;
@property (nonatomic) CGKeyCode keyCode;
@property (nonatomic) NSEventModifierFlags modifiers;
@property (nonatomic, copy) NSString *keyLabel;
@property (nonatomic) EventHotKeyRef registration;
@property (nonatomic) BOOL down;
@property (nonatomic, strong) NSButton *button;
@property (nonatomic, readonly) NSString *displayString;
@end

@implementation YSHotkey
- (instancetype)initWithAction:(YSHotkeyAction)action {
    if ((self = [super init])) {
        _action = action;
        NSUserDefaults *defaults = YSPreferences();
        BOOL sticky = action == YSNewSticky;
        _keyCode = (CGKeyCode)[defaults integerForKey:sticky ? @"stickyHotkeyKeyCode" : @"hotkeyKeyCode"];
        _modifiers = [defaults integerForKey:sticky ? @"stickyHotkeyModifiers" : @"hotkeyModifiers"] & SupportedHotkeyModifiers();
        _keyLabel = [defaults stringForKey:sticky ? @"stickyHotkeyKeyLabel" : @"hotkeyKeyLabel"];
        if (!sticky && !_modifiers) _modifiers = DefaultHotkeyModifiers;
    }
    return self;
}

- (void)savePreferences {
    NSUserDefaults *defaults = YSPreferences();
    BOOL sticky = self.action == YSNewSticky;
    [defaults setInteger:self.keyCode forKey:sticky ? @"stickyHotkeyKeyCode" : @"hotkeyKeyCode"];
    [defaults setInteger:self.modifiers forKey:sticky ? @"stickyHotkeyModifiers" : @"hotkeyModifiers"];
    [defaults setObject:self.keyLabel ?: @"" forKey:sticky ? @"stickyHotkeyKeyLabel" : @"hotkeyKeyLabel"];
}

- (NSString *)displayString {
    return self.modifiers ? HotkeyDisplayString(self.keyCode, self.modifiers, self.keyLabel) : YSL(@"未设置");
}

- (BOOL)matchesCode:(CGKeyCode)code modifiers:(NSEventModifierFlags)modifiers {
    return self.keyCode == code && self.modifiers == modifiers;
}

- (void)unregister {
    if (self.registration) UnregisterEventHotKey(self.registration);
    self.registration = NULL;
    self.down = NO;
}

- (BOOL)registerCode:(CGKeyCode)code modifiers:(NSEventModifierFlags)modifiers {
    if (YSIsolated() || (self.registration && [self matchesCode:code modifiers:modifiers])) return YES;
    if (!(modifiers & (NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand))) return NO;
    EventHotKeyRef candidate = NULL;
    EventHotKeyID identifier = { YSHotKeySignature, self.action };
    OSStatus status = RegisterEventHotKey(code, CarbonModifiersForFlags(modifiers), identifier,
                                         GetApplicationEventTarget(), kEventHotKeyNoOptions, &candidate);
    if (status != noErr || !candidate) return NO;
    // Keep the old registration live until the new one succeeds.
    [self unregister];
    self.registration = candidate;
    return YES;
}

- (void)dealloc {
    if (_registration) UnregisterEventHotKey(_registration);
}
@end
