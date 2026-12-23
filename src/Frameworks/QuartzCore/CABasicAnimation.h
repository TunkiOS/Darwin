#import <QuartzCore/CAPropertyAnimation.h>

NS_ASSUME_NONNULL_BEGIN

@interface CABasicAnimation : CAPropertyAnimation {
    id _fromValue;
    id _toValue;
    id _byValue;
}

@property(nullable, strong) id fromValue;
@property(nullable, strong) id toValue;
@property(nullable, strong) id byValue;

@end

NS_ASSUME_NONNULL_END
