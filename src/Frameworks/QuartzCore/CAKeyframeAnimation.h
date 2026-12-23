// SPDX-License-Identifier: MIT
// CAKeyframeAnimation, a property animation through a list of values
#import <QuartzCore/CABasicAnimation.h>
#import <CoreGraphics/CoreGraphics.h>

@class NSArray<ObjectType>, NSNumber, CAMediaTimingFunction;

NS_ASSUME_NONNULL_BEGIN

// how the animation moves from one value to the next
typedef NSString *CAAnimationCalculationMode NS_TYPED_ENUM;

CA_EXPORT CAAnimationCalculationMode const kCAAnimationLinear;
CA_EXPORT CAAnimationCalculationMode const kCAAnimationDiscrete;
CA_EXPORT CAAnimationCalculationMode const kCAAnimationPaced;
CA_EXPORT CAAnimationCalculationMode const kCAAnimationCubic;
CA_EXPORT CAAnimationCalculationMode const kCAAnimationCubicPaced;

@interface CAKeyframeAnimation : CAPropertyAnimation {
    NSArray *_values;
    CGPathRef _path;
    NSArray *_keyTimes;
    NSArray *_timingFunctions;
    NSString *_calculationMode;
}

@property(nullable, copy) NSArray *values;
@property(nullable) CGPathRef path;
// ascending fractions of the duration, one for each value
@property(nullable, copy) NSArray<NSNumber *> *keyTimes;
@property(nullable, copy) NSArray<CAMediaTimingFunction *> *timingFunctions;
@property(copy) CAAnimationCalculationMode calculationMode;

@end

NS_ASSUME_NONNULL_END
