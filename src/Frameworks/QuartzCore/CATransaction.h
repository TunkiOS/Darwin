#import <Foundation/NSObject.h>
#import <QuartzCore/CABase.h>

@class NSString, CAMediaTimingFunction;

NS_ASSUME_NONNULL_BEGIN

CA_EXPORT NSString *const kCATransactionAnimationDuration;
CA_EXPORT NSString *const kCATransactionDisableActions;
CA_EXPORT NSString *const kCATransactionAnimationTimingFunction;
CA_EXPORT NSString *const kCATransactionCompletionBlock;

@interface CATransaction : NSObject

+ (void)begin;
+ (void)commit;
+ (void)flush;
+ (void)lock;
+ (void)unlock;

+ (CFTimeInterval)animationDuration;
+ (void)setAnimationDuration:(CFTimeInterval)dur;

+ (nullable CAMediaTimingFunction *)animationTimingFunction;
+ (void)setAnimationTimingFunction:(nullable CAMediaTimingFunction *)function;

+ (BOOL)disableActions;
+ (void)setDisableActions:(BOOL)flag;

+ (nullable void (^)(void))completionBlock;
+ (void)setCompletionBlock:(nullable void (^)(void))block;

+ (nullable id)valueForKey:(NSString *)key;
+ (void)setValue:(nullable id)anObject forKey:(NSString *)key;

// phase 0 is before layout, 1 before the commit, 2 after it
+ (BOOL)addCommitHandler:(void (^)(void))block forPhase:(int)phase;

@end

NS_ASSUME_NONNULL_END
