// Match documented IDs on the selected endpoint. A deployment name or a future
// model with the same prefix need not support any of its predecessor's options.
// The menu and the request builder share this list of distinct, effective levels.
static NSArray<NSString *> *YSEffortLevels(NSString *provider, NSString *model) {
    NSArray *five = @[@"low", @"medium", @"high", @"xhigh", @"max"];
    NSArray *three = @[@"low", @"high", @"max"];
    NSArray *toggle = @[@"none", @"on"];
    if ([provider isEqual:@"openai"]) {
        if ([@[@"gpt-6.3-astra", @"gpt-6.2-astra", @"gpt-6.2-sol", @"gpt-6.1-sol", @"gpt-6-astra"]
            containsObject:model]) return five;
        if ([@[@"gpt-6.1-terra", @"gpt-6-sol", @"gpt-6-luna", @"gpt-5.6", @"gpt-5.6-sol",
            @"gpt-5.6-luna", @"gpt-5.6-terra"] containsObject:model])
            return @[@"none", @"low", @"medium", @"high", @"xhigh", @"max"];
        if ([@[@"gpt-5.5", @"gpt-5.4", @"gpt-5.4-mini", @"gpt-5.4-nano", @"gpt-5.2"]
            containsObject:model]) return @[@"none", @"low", @"medium", @"high", @"xhigh"];
        if ([model isEqual:@"gpt-5.1"]) return @[@"none", @"low", @"medium", @"high"];
        if ([@[@"gpt-5.5-pro", @"gpt-5.4-pro", @"gpt-5.2-pro"] containsObject:model])
            return @[@"medium", @"high", @"xhigh"];
    } else if ([provider isEqual:@"deepseek"]) {
        if ([@[@"deepseek-flash", @"deepseek-v4-pro", @"deepseek-v4-flash"] containsObject:model])
            return @[@"none", @"low", @"high", @"max"];
    } else if ([provider isEqual:@"kimi"]) {
        if ([model isEqual:@"kimi-k3.2-flash"]) return five;
        if ([@[@"kimi-k3", @"kimi-k3.1-pro", @"kimi-k3.1-pro-highspeed"] containsObject:model]) return three;
        if ([model isEqual:@"kimi-k2.6"]) return toggle;
    } else if ([provider isEqual:@"glm"]) {
        if ([@[@"glm-5.4", @"glm-5.3", @"glm-5.3-flash", @"glm-5.3-flashx", @"glm-5.3-flashx-legal"]
            containsObject:model]) return three;
        if ([model isEqual:@"glm-5.2"]) return @[@"none", @"high", @"max"];
        if ([@[@"glm-5.1", @"glm-5", @"glm-5-turbo", @"glm-5v-turbo", @"glm-4.7", @"glm-4.6"]
            containsObject:model]) return toggle;
    } else if ([provider isEqual:@"qwen"]) {
        if ([@[@"qwen4-max", @"qwen4-35b-a3b"] containsObject:model])
            return @[@"none", @"low", @"high", @"xhigh"];
        if ([@[@"qwen3.8-max", @"qwen3.8-max-0902", @"qwen3.8-flash", @"qwen3.8-27b", @"qwen3.6-flash"]
            containsObject:model]) return @[@"none", @"low", @"medium", @"xhigh"];
        if ([@[@"qwen-plus", @"qwen-plus-latest", @"qwen-flash", @"qwen3.7-max", @"qwen3.7-plus",
            @"qwen3.7-flash", @"qwen3.6-plus", @"qwen3.5-plus", @"qwen3.5-flash"] containsObject:model]) return toggle;
    } else if ([provider isEqual:@"doubao"]) {
        if ([@[@"doubao-seed-2-2-turbo-261215", @"coze-2-2-turbo-261215", @"doubao-seed-evolving"]
            containsObject:model]) return @[@"none", @"low", @"high", @"max"];
        if ([@[@"doubao-seed-2-1-pro-260915", @"doubao-seed-2-1-lite-260915", @"doubao-seed-2-1-pro-260628",
            @"doubao-seed-2-1-turbo-260628", @"doubao-seed-2-0-lite-260428", @"doubao-seed-2-0-mini-260428",
            @"doubao-seed-2-0-pro-260215", @"doubao-seed-character-260628"] containsObject:model])
            return @[@"none", @"low", @"medium", @"high"];
    }
    return @[];
}

static NSString *YSEffortKey(NSString *provider, NSString *model) {
    return [NSString stringWithFormat:@"optimizerEffort.%@.%@", provider, model];
}

static NSString *YSConfiguredEffort(NSString *provider, NSString *model) {
    NSArray *levels = YSEffortLevels(provider, model);
    if (!levels.count) return @"default";
    NSString *saved = [YSPreferences() stringForKey:YSEffortKey(provider, model)];
    if ([saved isEqual:@"default"] || [levels containsObject:saved]) return saved;
    return [levels containsObject:@"low"] ? @"low" : levels.firstObject;
}

static void YSApplyEffort(NSMutableDictionary *body, NSString *provider, NSString *effort) {
    NSArray *levels = YSEffortLevels(provider, body[@"model"]);
    if (![levels containsObject:effort]) return; // Includes “Model default” and unrecognized IDs.
    if ([provider isEqual:@"openai"]) {
        body[@"reasoning"] = @{@"effort":effort};
    } else if ([levels containsObject:@"on"]) {
        BOOL enabled = [effort isEqual:@"on"];
        if ([provider isEqual:@"qwen"]) body[@"enable_thinking"] = @(enabled);
        else body[@"thinking"] = @{@"type":enabled ? @"enabled" : @"disabled"};
    } else {
        body[@"reasoning_effort"] = effort;
    }
}
