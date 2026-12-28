// The selected provider fixes the destination. A model name is only JSON data.
static NSArray<NSDictionary<NSString *, NSString *> *> *YSOptimizerProviders(void) {
    return @[
        @{@"id":@"openai", @"name":@"OpenAI", @"model":@"gpt-6-luna",
          @"url":@"https://api.openai.com/v1/responses"},
        @{@"id":@"deepseek", @"name":@"DeepSeek", @"model":@"deepseek-flash",
          @"url":@"https://api.deepseek.com/chat/completions"},
        @{@"id":@"kimi", @"name":@"Kimi", @"model":@"kimi-k3.1-pro",
          @"url":@"https://api.moonshot.cn/v1/chat/completions"},
        @{@"id":@"qwen", @"name":@"Qwen", @"model":@"qwen-plus",
          @"url":@"https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions"},
        @{@"id":@"glm", @"name":@"GLM", @"model":@"glm-5.3-flash",
          @"url":@"https://open.bigmodel.cn/api/paas/v4/chat/completions"},
        @{@"id":@"doubao", @"name":@"Doubao", @"model":@"doubao-seed-2-2-turbo-261215",
          @"url":@"https://ark.cn-beijing.volces.com/api/v3/chat/completions"},
    ];
}

static NSString *YSOptimizerInstructions(void) {
    NSURL *url = [NSBundle.mainBundle URLForResource:@"PromptOptimizer" withExtension:@"md"];
    return url ? [NSString stringWithContentsOfURL:url encoding:NSUTF8StringEncoding error:nil] : nil;
}

static BOOL YSOptimizerHasText(id value) {
    return [value isKindOfClass:NSString.class] &&
        [value rangeOfCharacterFromSet:NSCharacterSet.whitespaceAndNewlineCharacterSet.invertedSet].location != NSNotFound;
}

static BOOL YSValidAPIKey(NSString *key) {
    if (!key.length) return NO;
    for (NSUInteger i = 0; i < key.length; i++) {
        unichar c = [key characterAtIndex:i];
        if (c < 33 || c > 126) return NO;
    }
    return YES;
}

static NSMutableURLRequest *YSOptimizerBuildRequest(NSString *providerID, NSString *model, NSString *key, NSString *original) {
    NSDictionary *profile = nil;
    for (NSDictionary *item in YSOptimizerProviders()) {
        if ([item[@"id"] isEqual:providerID]) { profile = item; break; }
    }
    NSString *rules = YSOptimizerInstructions();
    if (!profile || !YSOptimizerHasText(rules) || !YSOptimizerHasText(model) ||
        !YSOptimizerHasText(original) || !YSValidAPIKey(key)) return nil;
    NSMutableDictionary *body = [@{@"model":model, @"stream":@NO} mutableCopy];
    if ([providerID isEqual:@"openai"]) {
        body[@"instructions"] = rules;
        body[@"input"] = original;
        body[@"store"] = @NO;
    } else {
        body[@"messages"] = @[@{@"role":@"system", @"content":rules}, @{@"role":@"user", @"content":original}];
    }
    // Vendors differ even on the shape of the thinking switch. Leave custom models at their defaults.
    if ([model isEqual:profile[@"model"]]) {
        if ([providerID isEqual:@"openai"]) body[@"reasoning"] = @{@"effort":@"low"};
        if ([providerID isEqual:@"kimi"] || [providerID isEqual:@"glm"]) body[@"reasoning_effort"] = @"low";
        if ([providerID isEqual:@"deepseek"] || [providerID isEqual:@"doubao"]) body[@"thinking"] = @{@"type":@"disabled"};
    }
    NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:[NSURL URLWithString:profile[@"url"]]];
    request.HTTPMethod = @"POST";
    request.HTTPShouldHandleCookies = NO;
    request.HTTPBody = [NSJSONSerialization dataWithJSONObject:body options:0 error:nil];
    [request setValue:@"application/json" forHTTPHeaderField:@"Content-Type"];
    [request setValue:@"no-store" forHTTPHeaderField:@"Cache-Control"];
    [request setValue:[@"Bearer " stringByAppendingString:key] forHTTPHeaderField:@"Authorization"];
    return request.HTTPBody ? request : nil;
}

// Never surface arbitrary HTTP error bodies: they may contain the prompt or key.
static NSString *YSOptimizerHTTPError(NSInteger status) {
    switch (status) {
        case 401: case 403: return @"auth";
        case 402: case 429: return @"quota";
        case 404: return @"model";
        case 408: case 504: return @"timeout";
        case 400: case 413: case 422: return @"config";
        default: return @"server";
    }
}

static NSString *YSOptimizerParse(NSData *data, BOOL responsesAPI, NSString **error) {
    *error = @"format";
    NSDictionary *json = [NSJSONSerialization JSONObjectWithData:data options:0 error:nil];
    if (![json isKindOfClass:NSDictionary.class]) return nil;
    if (json[@"error"] && json[@"error"] != NSNull.null) { *error = @"server"; return nil; }
    NSString *text = nil;
    if (responsesAPI) {
        if ([json[@"status"] isEqual:@"incomplete"]) { *error = @"incomplete"; return nil; }
        if (![json[@"status"] isEqual:@"completed"] || ![json[@"output"] isKindOfClass:NSArray.class]) return nil;
        NSMutableString *result = [NSMutableString new];
        for (NSDictionary *item in json[@"output"]) {
            if (![item isKindOfClass:NSDictionary.class]) return nil;
            if ([item[@"type"] isEqual:@"reasoning"]) continue;
            if (![item[@"type"] isEqual:@"message"] || ![item[@"role"] isEqual:@"assistant"] ||
                ![item[@"content"] isKindOfClass:NSArray.class]) return nil;
            if ([item[@"phase"] isEqual:@"commentary"]) continue;
            if (item[@"status"] && ![item[@"status"] isEqual:@"completed"]) { *error = @"incomplete"; return nil; }
            for (NSDictionary *part in item[@"content"]) {
                if (![part isKindOfClass:NSDictionary.class]) return nil;
                if ([part[@"type"] isEqual:@"refusal"]) { *error = @"refused"; return nil; }
                if (![part[@"type"] isEqual:@"output_text"] || ![part[@"text"] isKindOfClass:NSString.class]) return nil;
                [result appendString:part[@"text"]];
            }
        }
        text = [result copy];
    } else {
        NSArray *choices = json[@"choices"];
        if (![choices isKindOfClass:NSArray.class] || choices.count != 1 ||
            ![choices.firstObject isKindOfClass:NSDictionary.class]) return nil;
        NSDictionary *choice = choices.firstObject, *message = choice[@"message"];
        if ([choice[@"finish_reason"] isEqual:@"content_filter"]) { *error = @"refused"; return nil; }
        if (![choice[@"finish_reason"] isEqual:@"stop"]) { *error = @"incomplete"; return nil; }
        if (![message isKindOfClass:NSDictionary.class] || ![message[@"role"] isEqual:@"assistant"]) return nil;
        if (YSOptimizerHasText(message[@"refusal"])) { *error = @"refused"; return nil; }
        text = message[@"content"];
    }
    if (!YSOptimizerHasText(text)) return nil;
    *error = nil;
    return text;
}

typedef void (^YSOptimizerCompletion)(NSString *result, NSString *errorMessage);
static void (^YSOptimizerNextFixture)(NSMutableURLRequest *, NSURLSessionConfiguration *);

@interface YSOptimizerRequest : NSObject <NSURLSessionDataDelegate>
- (void)startAccount:(NSString *)account model:(NSString *)model text:(NSString *)original
              canSend:(BOOL (^)(void))canSend completion:(YSOptimizerCompletion)completion;
- (void)startProvider:(NSString *)providerID model:(NSString *)model key:(NSString *)key
                 text:(NSString *)original completion:(YSOptimizerCompletion)completion;
- (void)cancel;
@end

@implementation YSOptimizerRequest {
    NSURLSession *_session;
    NSMutableData *_data;
    NSUInteger _generation;
    BOOL _responsesAPI;
    YSOptimizerCompletion _completion;
}

- (void)cancel {
    if (!NSThread.isMainThread) { dispatch_async(dispatch_get_main_queue(), ^{ [self cancel]; }); return; }
    _generation++;
    [_session invalidateAndCancel];
    _session = nil;
    _completion = nil;
    _data = nil;
}

- (void)finishWithResult:(NSString *)result errorCode:(NSString *)error {
    YSOptimizerCompletion completion = _completion;
    [self cancel];
    if (completion) completion(result, error);
}

- (void)startAccount:(NSString *)account model:(NSString *)model text:(NSString *)original
              canSend:(BOOL (^)(void))canSend completion:(YSOptimizerCompletion)completion {
    // Cancelling while a Keychain authorization prompt is open must also prevent the HTTP request.
    [self cancel];
    NSUInteger pending = _generation;
    [YSOptimizerKeys readAccount:account completion:^(NSString *key, OSStatus status) {
        if (pending != self->_generation) return;
        if (canSend && !canSend()) { completion(nil, @"changed"); return; }
        if (status != errSecSuccess || !key.length) { completion(nil, @"key"); return; }
        [self startProvider:account model:model key:key text:original completion:completion];
    }];
}

- (void)startProvider:(NSString *)providerID model:(NSString *)model key:(NSString *)key
                 text:(NSString *)original completion:(YSOptimizerCompletion)completion {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self startProvider:providerID model:model key:key text:original completion:completion];
        });
        return;
    }
    [self cancel];
    _completion = [completion copy];
    NSMutableURLRequest *request = YSOptimizerBuildRequest(providerID, model, key, original);
    BOOL isolated = YSIsolated();
    if (!request || (isolated && !YSOptimizerNextFixture)) {
        if (isolated) YSOptimizerNextFixture = nil;
        NSUInteger pending = _generation;
        NSString *code = request ? @"isolated" : @"config";
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self->_generation == pending) [self finishWithResult:nil errorCode:code];
        });
        return;
    }
    NSURLSessionConfiguration *config = NSURLSessionConfiguration.ephemeralSessionConfiguration;
    config.HTTPShouldSetCookies = NO;
    config.HTTPCookieStorage = nil;
    config.URLCredentialStorage = nil;
    config.URLCache = nil;
    config.requestCachePolicy = NSURLRequestReloadIgnoringLocalCacheData;
    config.timeoutIntervalForRequest = 60;
    config.timeoutIntervalForResource = 120;
    if (isolated) {
        // A test protocol must never fall through to the built-in HTTPS loader.
        YSOptimizerNextFixture(request, config);
        YSOptimizerNextFixture = nil;
        request.URL = [NSURL URLWithString:@"ysoptimizer-test://fixture/result"];
    }
    _responsesAPI = [providerID isEqual:@"openai"];
    _data = [NSMutableData data];
    _session = [NSURLSession sessionWithConfiguration:config delegate:self delegateQueue:NSOperationQueue.mainQueue];
    [[_session dataTaskWithRequest:request] resume];
}

- (void)URLSession:(NSURLSession *)session task:(NSURLSessionTask *)task
        willPerformHTTPRedirection:(NSHTTPURLResponse *)response newRequest:(NSURLRequest *)request
        completionHandler:(void (^)(NSURLRequest *))completionHandler {
    completionHandler(nil);
}

- (void)URLSession:(NSURLSession *)session dataTask:(NSURLSessionDataTask *)task didReceiveData:(NSData *)data {
    if (session != _session) return;
    if (_data.length + data.length > 4 * 1024 * 1024) {
        [self finishWithResult:nil errorCode:@"incomplete"];
        return;
    }
    [_data appendData:data];
}

- (void)URLSession:(NSURLSession *)session task:(NSURLSessionTask *)task didCompleteWithError:(NSError *)error {
    if (session != _session) return;
    NSHTTPURLResponse *response = (NSHTTPURLResponse *)task.response;
    NSString *failure = nil, *result = nil;
    if (error) failure = error.code == NSURLErrorTimedOut ? @"timeout" : @"network";
    else if (![response isKindOfClass:NSHTTPURLResponse.class]) failure = @"format";
    else if (response.statusCode != 200) failure = YSOptimizerHTTPError(response.statusCode);
    else result = YSOptimizerParse(_data, _responsesAPI, &failure);
    [self finishWithResult:result errorCode:failure];
}
@end
