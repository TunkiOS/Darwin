#import <QuartzCore/CAAnimation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NSString *CATransitionType NS_TYPED_ENUM;

CA_EXPORT CATransitionType const kCATransitionFade;
CA_EXPORT CATransitionType const kCATransitionMoveIn;
CA_EXPORT CATransitionType const kCATransitionPush;
CA_EXPORT CATransitionType const kCATransitionReveal;

// the edge a transition moves from
typedef NSString *CATransitionSubtype NS_TYPED_ENUM;

CA_EXPORT CATransitionSubtype const kCATransitionFromRight;
CA_EXPORT CATransitionSubtype const kCATransitionFromLeft;
CA_EXPORT CATransitionSubtype const kCATransitionFromTop;
CA_EXPORT CATransitionSubtype const kCATransitionFromBottom;

@interface CATransition : CAAnimation {
    NSString *_type;
    NSString *_subtype;
    float _startProgress;
    float _endProgress;
}

@property(copy) CATransitionType type;
@property(nullable, copy) CATransitionSubtype subtype;
@property float startProgress;
@property float endProgress;

@end

NS_ASSUME_NONNULL_END
