#import <Foundation/NSObject.h>
#import <QuartzCore/CABase.h>
#import <QuartzCore/CAMediaTiming.h>
#import <QuartzCore/CAAction.h>

@class NSString, CAMediaTimingFunction;
@protocol CAAnimationDelegate;

NS_ASSUME_NONNULL_BEGIN

@interface CAAnimation : NSObject <NSCopying, CAMediaTiming, CAAction> {
    id _delegate;
    BOOL _removedOnCompletion;
    CAMediaTimingFunction *_timingFunction;
    BOOL _autoreverses;
    CFTimeInterval _beginTime;
    CFTimeInterval _duration;
    NSString *_fillMode;
    float _repeatCount;
    CFTimeInterval _repeatDuration;
    float _speed;
    CFTimeInterval _timeOffset;
}

+ (instancetype)animation;

// the value a setting has before it is set, nil for none
+ (nullable id)defaultValueForKey:(NSString *)key;

// the animation keeps its delegate
@property(nullable, strong) id <CAAnimationDelegate> delegate;
@property(getter=isRemovedOnCompletion) BOOL removedOnCompletion;
@property(nullable, strong) CAMediaTimingFunction *timingFunction;

@end

@protocol CAAnimationDelegate <NSObject>
@optional
- (void)animationDidStart:(CAAnimation *)anim;
- (void)animationDidStop:(CAAnimation *)anim finished:(BOOL)flag;
@end

NS_ASSUME_NONNULL_END

// the animations made directly from CAAnimation; CAPropertyAnimation brings in its own
#import <QuartzCore/CAPropertyAnimation.h>
#import <QuartzCore/CATransition.h>
#import <QuartzCore/CAAnimationGroup.h>
