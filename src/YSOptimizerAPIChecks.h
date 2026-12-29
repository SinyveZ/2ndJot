// Session-local protocol for disposable previews. Never register it process-wide.
@interface YSOptimizerFixtureProtocol : NSURLProtocol
@end
@implementation YSOptimizerFixtureProtocol
+ (BOOL)canInitWithRequest:(NSURLRequest *)request {
    return YSIsolated() && [request.URL.scheme isEqual:@"ysoptimizer-test"];
}
+ (NSURLRequest *)canonicalRequestForRequest:(NSURLRequest *)request { return request; }
- (void)stopLoading {}
- (void)startLoading {
    NSDictionary *mock = [NSURLProtocol propertyForKey:@"YSOptimizerFixture" inRequest:self.request];
    NSInteger status = [mock[@"status"] integerValue];
    if (status < 0) {
        [self.client URLProtocol:self didFailWithError:[NSError errorWithDomain:NSURLErrorDomain code:status userInfo:nil]];
        return;
    }
    NSHTTPURLResponse *response = [[NSHTTPURLResponse alloc] initWithURL:self.request.URL statusCode:status
        HTTPVersion:@"HTTP/1.1" headerFields:@{@"Content-Type":@"application/json"}];
    [self.client URLProtocol:self didReceiveResponse:response cacheStoragePolicy:NSURLCacheStorageNotAllowed];
    [self.client URLProtocol:self didLoadData:mock[@"data"]];
    [self.client URLProtocolDidFinishLoading:self];
}
@end

static void YSOptimizerMockNext(NSInteger status, id body) {
    if (!YSIsolated()) return;
    YSOptimizerNextFixture = ^(NSMutableURLRequest *request, NSURLSessionConfiguration *config) {
        id json = body;
        if ([body isKindOfClass:NSString.class]) {
            if ([request.URL.lastPathComponent isEqual:@"responses"]) {
                json = @{@"status":@"completed", @"error":NSNull.null, @"output":@[@{@"type":@"reasoning"},
                    @{@"type":@"message", @"role":@"assistant", @"phase":@"commentary",
                      @"content":@[@{@"type":@"output_text", @"text":@"preamble"}]},
                    @{@"type":@"message", @"role":@"assistant", @"status":@"completed", @"phase":@"final_answer",
                      @"content":@[@{@"type":@"output_text", @"text":body}]}]};
            } else {
                json = @{@"choices":@[@{@"finish_reason":@"stop", @"message":@{@"role":@"assistant",
                    @"reasoning_content":@"private", @"content":body}}]};
            }
        }
        NSData *data = [NSJSONSerialization dataWithJSONObject:json options:0 error:nil];
        config.protocolClasses = @[YSOptimizerFixtureProtocol.class];
        [NSURLProtocol setProperty:@{@"status":@(status), @"data":data} forKey:@"YSOptimizerFixture" inRequest:request];
    };
}

static void YSOptimizerMockNextSuccess(NSString *text) {
    YSOptimizerMockNext(200, text);
}

static BOOL YSCheckEffortEncoding(void) {
    NSArray *cases = @[
        @[@"openai", @"gpt-6.3-astra", @"low medium high xhigh max", @"reasoning"],
        @[@"openai", @"gpt-6.2-sol", @"low medium high xhigh max", @"reasoning"],
        @[@"openai", @"gpt-6-luna", @"none low medium high xhigh max", @"reasoning"],
        @[@"openai", @"gpt-5.4-pro", @"medium high xhigh", @"reasoning"],
        @[@"deepseek", @"deepseek-flash", @"none low high max", @"reasoning_effort"],
        @[@"kimi", @"kimi-k3.1-pro", @"low high max", @"reasoning_effort"],
        @[@"kimi", @"kimi-k2.6", @"none on", @"thinking"],
        @[@"qwen", @"qwen-plus", @"none on", @"enable_thinking"],
        @[@"qwen", @"qwen4-max", @"none low high xhigh", @"reasoning_effort"],
        @[@"glm", @"glm-5.3-flash", @"low high max", @"reasoning_effort"],
        @[@"doubao", @"doubao-seed-2-2-turbo-261215", @"none low high max", @"reasoning_effort"],
    ];
    for (NSArray *sample in cases) {
        NSString *provider = sample[0], *model = sample[1], *field = sample[3];
        NSArray *levels = [sample[2] componentsSeparatedByString:@" "];
        if (![YSEffortLevels(provider, model) isEqual:levels]) return NO;
        for (NSString *level in [levels arrayByAddingObjectsFromArray:@[@"default", @"invalid"]]) {
            NSMutableDictionary *body = [@{@"model":model} mutableCopy];
            YSApplyEffort(body, provider, level);
            if (![levels containsObject:level]) {
                if (body.count != 1) return NO;
                continue;
            }
            id expected = level;
            if ([field isEqual:@"reasoning"]) expected = @{@"effort":level};
            if ([field isEqual:@"enable_thinking"]) expected = @([level isEqual:@"on"]);
            if ([field isEqual:@"thinking"]) expected = @{@"type":[level isEqual:@"on"] ? @"enabled" : @"disabled"};
            if (body.count != 2 || ![body[field] isEqual:expected]) return NO;
        }
    }
    NSString *key = YSEffortKey(@"openai", @"gpt-6.3-astra");
    [YSPreferences() setObject:@"none" forKey:key];
    BOOL valid = [YSConfiguredEffort(@"openai", @"gpt-6.3-astra") isEqual:@"low"] &&
        [YSConfiguredEffort(@"openai", @"gpt-5.4-pro") isEqual:@"medium"] &&
        [YSConfiguredEffort(@"openai", @"gpt-6.3-astra-custom") isEqual:@"default"] &&
        [YSConfiguredEffort(@"kimi", @"gpt-6.3-astra") isEqual:@"default"];
    [YSPreferences() removeObjectForKey:key];
    return valid;
}

static void YSRunOptimizerAPIChecks(void (^finish)(BOOL passed)) {
    if (!YSIsolated()) { dispatch_async(dispatch_get_main_queue(), ^{ finish(NO); }); return; }
    printf("optimizerEffortEncoding=%d\n", YSCheckEffortEncoding());
    NSString *input = @"  - [x] 改写 **标题** 🍵\n", *output = @"## 目标\n\n改写标题  ";
    NSString *rules = YSOptimizerInstructions();
    NSArray *providers = YSOptimizerProviders();
    __block BOOL passed = providers.count == 6 && YSOptimizerHasText(rules);
    dispatch_group_t group = dispatch_group_create();
    void (^run)(NSDictionary *, NSString *) = ^(NSDictionary *provider, NSString *expectedError) {
        dispatch_group_enter(group);
        YSOptimizerRequest *api = [YSOptimizerRequest new];
        [api startProvider:provider[@"id"] model:provider[@"model"] effort:YSConfiguredEffort(provider[@"id"],provider[@"model"])
            key:@"test-key" text:input
            completion:^(NSString *result, NSString *failure) {
                BOOL valid = expectedError ? (!result && [failure isEqual:expectedError]) : (!failure && [result isEqual:output]);
                if (!valid || !NSThread.isMainThread) passed = NO;
                dispatch_group_leave(group);
            }];
    };
    for (NSDictionary *profile in providers) {
        NSString *provider = profile[@"id"];
        NSURLRequest *request = YSOptimizerBuildRequest(provider, profile[@"model"],
            YSConfiguredEffort(provider,profile[@"model"]), @"test-key", input);
        NSDictionary *json = request.HTTPBody ? [NSJSONSerialization JSONObjectWithData:request.HTTPBody options:0 error:nil] : nil;
        passed = passed && [request.HTTPMethod isEqual:@"POST"] && [request.URL.scheme isEqual:@"https"] &&
            [request.URL.absoluteString isEqual:profile[@"url"]] && [json[@"model"] isEqual:profile[@"model"]] &&
            [[request valueForHTTPHeaderField:@"Authorization"] isEqual:@"Bearer test-key"] &&
            [json[@"stream"] isEqual:@NO] && !json[@"tools"];
        if ([provider isEqual:@"openai"]) {
            passed = passed && [json[@"instructions"] isEqual:rules] && [json[@"input"] isEqual:input] &&
                [json[@"store"] isEqual:@NO] && [json[@"reasoning"][@"effort"] isEqual:@"low"] && !json[@"messages"];
        } else {
            NSArray *messages = @[@{@"role":@"system", @"content":rules ?: @""}, @{@"role":@"user", @"content":input}];
            passed = passed && [json[@"messages"] isEqual:messages] && !json[@"input"];
            passed = passed && !json[@"thinking"] && !json[@"reasoning"];
            if ([provider isEqual:@"qwen"])
                passed = passed && [json[@"enable_thinking"] isEqual:@NO] && !json[@"reasoning_effort"];
            else passed = passed && [json[@"reasoning_effort"] isEqual:@"low"] && !json[@"enable_thinking"];
        }
        NSURLRequest *custom = YSOptimizerBuildRequest(provider, @"custom", @"high", @"test-key", input);
        NSDictionary *body = custom.HTTPBody ? [NSJSONSerialization JSONObjectWithData:custom.HTTPBody options:0 error:nil] : nil;
        passed = passed && [body[@"model"] isEqual:@"custom"] && [custom.URL isEqual:request.URL] &&
            !body[@"reasoning_effort"] && !body[@"thinking"] && !body[@"reasoning"] && !body[@"enable_thinking"];
        YSOptimizerMockNextSuccess(output);
        run(profile, nil);
    }
    NSDictionary *openAI = providers.firstObject, *chat = providers.lastObject;
    run(openAI, @"isolated");
    YSOptimizerMockNext(200, @{@"status":@"incomplete", @"output":@[]});
    run(openAI, @"incomplete");
    YSOptimizerMockNext(200, @{@"status":@"completed", @"output":@[@{@"type":@"message", @"role":@"assistant",
        @"content":@[@{@"type":@"refusal"}]}]});
    run(openAI, @"refused");
    YSOptimizerMockNext(200, @{@"choices":@[@{@"finish_reason":@"length", @"message":@{@"content":@"partial"}}]});
    run(chat, @"incomplete");
    YSOptimizerMockNext(200, @{@"choices":@[NSNull.null]});
    run(chat, @"format");
    YSOptimizerMockNextSuccess(@"  \n");
    run(chat, @"format");
    NSDictionary *errors = @{@401:@"auth", @402:@"quota", @404:@"model", @429:@"quota", @503:@"server",
        @307:@"server", @(NSURLErrorTimedOut):@"timeout", @(NSURLErrorNotConnectedToInternet):@"network"};
    for (NSNumber *code in errors) {
        YSOptimizerMockNext(code.integerValue, @{@"error":@"untrusted"});
        run(chat, errors[code]);
    }
    passed = passed && !YSOptimizerBuildRequest(@"unknown", @"model", @"default", @"key", input) &&
        !YSOptimizerBuildRequest(@"openai", @"model", @"default", @"bad\nkey", input);
    YSOptimizerRequest *cancelled = [YSOptimizerRequest new];
    YSOptimizerMockNextSuccess(output);
    [cancelled startProvider:@"openai" model:@"test" effort:@"default" key:@"test-key" text:input
        completion:^(NSString *result, NSString *failure) { passed = NO; }];
    [cancelled cancel];
    dispatch_group_notify(group, dispatch_get_main_queue(), ^{ finish(passed); });
}
