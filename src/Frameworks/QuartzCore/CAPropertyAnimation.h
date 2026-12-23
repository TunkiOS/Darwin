#import <QuartzCore/CAAnimation.h>

NS_ASSUME_NONNULL_BEGIN

@interface CAPropertyAnimation : CAAnimation {
    NSString *_keyPath;
    BOOL _additive;
    BOOL _cumulative;
}

+ (instancetype)animationWithKeyPath:(nullable NSString *)path;

@property(nullable, copy) NSString *keyPath;
@property(getter=isAdditive) BOOL additive;
@property(getter=isCumulative) BOOL cumulative;

@end

NS_ASSUME_NONNULL_END

// after CAPropertyAnimation, which CABasicAnimation is made from
#import <QuartzCore/CABasicAnimation.h>
