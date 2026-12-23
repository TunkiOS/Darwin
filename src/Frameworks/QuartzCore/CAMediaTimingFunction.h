#import <Foundation/NSObject.h>
#import <QuartzCore/CABase.h>

@class NSString;

NS_ASSUME_NONNULL_BEGIN

typedef NSString *CAMediaTimingFunctionName NS_TYPED_ENUM NS_SWIFT_NAME(CAMediaTimingFunction.Name);

CA_EXPORT CAMediaTimingFunctionName const kCAMediaTimingFunctionLinear;
CA_EXPORT CAMediaTimingFunctionName const kCAMediaTimingFunctionEaseIn;
CA_EXPORT CAMediaTimingFunctionName const kCAMediaTimingFunctionEaseOut;
CA_EXPORT CAMediaTimingFunctionName const kCAMediaTimingFunctionEaseInEaseOut;
CA_EXPORT CAMediaTimingFunctionName const kCAMediaTimingFunctionDefault;

// a cubic Bézier curve from (0, 0) to (1, 1) through two control points
@interface CAMediaTimingFunction : NSObject {
    float _c1x;
    float _c1y;
    float _c2x;
    float _c2y;
}

+ (instancetype)functionWithName:(CAMediaTimingFunctionName)name NS_SWIFT_NAME(init(name:));
+ (instancetype)functionWithControlPoints:(float)c1x :(float)c1y :(float)c2x :(float)c2y;
- (instancetype)initWithControlPoints:(float)c1x :(float)c1y :(float)c2x :(float)c2y;

// index 0 is (0, 0), 1 and 2 the control points, 3 is (1, 1)
- (void)getControlPointAtIndex:(size_t)idx values:(float[_Nonnull 2])ptr;

@end

NS_ASSUME_NONNULL_END
