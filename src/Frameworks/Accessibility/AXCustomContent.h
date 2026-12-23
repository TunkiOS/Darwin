// AXCustomContent.h - extra labelled content an accessibility client can read for an element
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

// whether a client reads the content when it reaches the element or only when the user asks for it
typedef NS_ENUM(NSUInteger, AXCustomContentImportance) {
    AXCustomContentImportanceDefault,
    AXCustomContentImportanceHigh,
} NS_SWIFT_NAME(AXCustomContent.Importance);

@interface AXCustomContent : NSObject <NSCopying, NSSecureCoding> {
    NSAttributedString *_label;
    NSAttributedString *_value;
    AXCustomContentImportance _importance;
}

+ (instancetype)customContentWithLabel:(NSString *)label value:(NSString *)value;
+ (instancetype)customContentWithAttributedLabel:(NSAttributedString *)label attributedValue:(NSAttributedString *)value;

@property (nonatomic, copy, readonly) NSString *label;
@property (nonatomic, copy, readonly) NSAttributedString *attributedLabel;
@property (nonatomic, copy, readonly) NSString *value;
@property (nonatomic, copy, readonly) NSAttributedString *attributedValue;
@property (nonatomic, assign) AXCustomContentImportance importance;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

typedef NSArray<AXCustomContent *> *_Nullable (^AXCustomContentReturnBlock)(void);

// an element that has custom content for accessibility clients
@protocol AXCustomContentProvider <NSObject>
@property (nonatomic, copy, null_resettable) NSArray<AXCustomContent *> *accessibilityCustomContent;
@optional
@property (nonatomic, copy, nullable) AXCustomContentReturnBlock accessibilityCustomContentBlock;
@end

NS_ASSUME_NONNULL_END
