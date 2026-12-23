#import <Foundation/NSObject.h>
#import <QuartzCore/CABase.h>

@class NSString;

NS_ASSUME_NONNULL_BEGIN

typedef NSString *CAValueFunctionName NS_TYPED_ENUM;

CA_EXPORT CAValueFunctionName const kCAValueFunctionTranslate;
CA_EXPORT CAValueFunctionName const kCAValueFunctionTranslateX;
CA_EXPORT CAValueFunctionName const kCAValueFunctionTranslateY;
CA_EXPORT CAValueFunctionName const kCAValueFunctionTranslateZ;
CA_EXPORT CAValueFunctionName const kCAValueFunctionScale;
CA_EXPORT CAValueFunctionName const kCAValueFunctionScaleX;
CA_EXPORT CAValueFunctionName const kCAValueFunctionScaleY;
CA_EXPORT CAValueFunctionName const kCAValueFunctionScaleZ;
CA_EXPORT CAValueFunctionName const kCAValueFunctionRotateX;
CA_EXPORT CAValueFunctionName const kCAValueFunctionRotateY;
CA_EXPORT CAValueFunctionName const kCAValueFunctionRotateZ;

@interface CAValueFunction : NSObject {
    NSString *_name;
}

+ (nullable instancetype)functionWithName:(CAValueFunctionName)name;

@property(readonly) CAValueFunctionName name;

@end

NS_ASSUME_NONNULL_END
