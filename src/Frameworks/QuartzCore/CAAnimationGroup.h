#import <QuartzCore/CAAnimation.h>

@class NSArray<ObjectType>;

NS_ASSUME_NONNULL_BEGIN

@interface CAAnimationGroup : CAAnimation {
    NSArray *_animations;
}

@property(nullable, copy) NSArray<CAAnimation *> *animations;

@end

NS_ASSUME_NONNULL_END
