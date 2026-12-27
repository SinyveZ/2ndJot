#import <Security/Security.h>

@interface YSOptimizerKeys : NSObject
+ (void)readAccount:(NSString *)account completion:(void (^)(NSString *key, OSStatus status))completion;
+ (void)saveKey:(NSString *)key account:(NSString *)account completion:(void (^)(OSStatus status))completion;
+ (void)deleteAccount:(NSString *)account completion:(void (^)(OSStatus status))completion;
@end

// Keychain access may prompt. Serialize requests off the UI thread, including
// reads queued immediately after a save. Only this queue touches the test store.
static NSMutableDictionary<NSString *, NSString *> *YSOptimizerTestKeys;
static dispatch_queue_t YSOptimizerKeyQueue(void) {
    static dispatch_queue_t queue;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        queue = dispatch_queue_create("com.sinyve.YinSu.optimizer.keys", DISPATCH_QUEUE_SERIAL);
        YSOptimizerTestKeys = [NSMutableDictionary new];
    });
    return queue;
}

// The ad-hoc build uses the default macOS file-based keychain and its default ACL.
static NSMutableDictionary *YSOptimizerKeyQuery(NSString *account) {
    return [@{(__bridge id)kSecClass: (__bridge id)kSecClassGenericPassword,
              (__bridge id)kSecAttrService: @"com.sinyve.YinSu.optimizer",
              (__bridge id)kSecAttrAccount: account} mutableCopy];
}

@implementation YSOptimizerKeys
+ (void)readAccount:(NSString *)account completion:(void (^)(NSString *, OSStatus))completion {
    account = [account copy];
    dispatch_async(YSOptimizerKeyQueue(), ^{
        NSString *key = nil;
        OSStatus status = errSecParam;
        if (account.length && YSIsolated()) {
            key = YSOptimizerTestKeys[account];
            status = key ? errSecSuccess : errSecItemNotFound;
        } else if (account.length) {
            NSMutableDictionary *query = YSOptimizerKeyQuery(account);
            query[(__bridge id)kSecReturnData] = @YES;
            query[(__bridge id)kSecMatchLimit] = (__bridge id)kSecMatchLimitOne;
            CFTypeRef result = NULL;
            status = SecItemCopyMatching((__bridge CFDictionaryRef)query, &result);
            NSData *data = CFBridgingRelease(result);
            if (status == errSecSuccess) {
                key = [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding];
                if (!key.length) { key = nil; status = errSecDecode; }
            }
        }
        dispatch_async(dispatch_get_main_queue(), ^{ completion(key, status); });
    });
}

+ (void)saveKey:(NSString *)key account:(NSString *)account completion:(void (^)(OSStatus))completion {
    key = [key copy];
    account = [account copy];
    dispatch_async(YSOptimizerKeyQueue(), ^{
        OSStatus status = errSecParam;
        if (account.length && key.length && YSIsolated()) {
            YSOptimizerTestKeys[account] = key;
            status = errSecSuccess;
        } else if (account.length && key.length) {
            NSData *data = [key dataUsingEncoding:NSUTF8StringEncoding];
            if (data) {
                NSDictionary *query = YSOptimizerKeyQuery(account);
                NSDictionary *value = @{(__bridge id)kSecValueData: data};
                NSMutableDictionary *item = [query mutableCopy];
                [item addEntriesFromDictionary:value];
                status = SecItemAdd((__bridge CFDictionaryRef)item, NULL);
                if (status == errSecDuplicateItem)
                    status = SecItemUpdate((__bridge CFDictionaryRef)query, (__bridge CFDictionaryRef)value);
            }
        }
        dispatch_async(dispatch_get_main_queue(), ^{ completion(status); });
    });
}

+ (void)deleteAccount:(NSString *)account completion:(void (^)(OSStatus))completion {
    account = [account copy];
    dispatch_async(YSOptimizerKeyQueue(), ^{
        OSStatus status = errSecParam;
        if (account.length && YSIsolated()) {
            [YSOptimizerTestKeys removeObjectForKey:account];
            status = errSecSuccess;
        } else if (account.length) {
            status = SecItemDelete((__bridge CFDictionaryRef)YSOptimizerKeyQuery(account));
            if (status == errSecItemNotFound) status = errSecSuccess;
        }
        dispatch_async(dispatch_get_main_queue(), ^{ completion(status); });
    });
}
@end
