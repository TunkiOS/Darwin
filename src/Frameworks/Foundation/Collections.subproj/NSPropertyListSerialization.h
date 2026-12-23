/*
 * Copyright (c) 2026 The PureDarwin Project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef NSPropertyListSerialization_h
#define NSPropertyListSerialization_h

#import <Foundation/NSObject.h>
#import <Foundation/NSObjCRuntime.h>

@class NSData, NSString, NSError;

NS_ASSUME_NONNULL_BEGIN


// the Swift names are those of macOS: PropertyListSerialization.MutabilityOptions, .PropertyListFormat, .ReadOptions
// and .WriteOptions, the formats .openStep, .xml and .binary
typedef NS_OPTIONS(NSUInteger, NSPropertyListMutabilityOptions) {
    NSPropertyListImmutable = 0,
    NSPropertyListMutableContainers = 1,
    NSPropertyListMutableContainersAndLeaves = 2,
} NS_SWIFT_NAME(PropertyListSerialization.MutabilityOptions);

typedef NS_ENUM(NSUInteger, NSPropertyListFormat) {
    NSPropertyListOpenStepFormat NS_SWIFT_NAME(openStep) = 1,
    NSPropertyListXMLFormat_v1_0 NS_SWIFT_NAME(xml) = 100,
    NSPropertyListBinaryFormat_v1_0 NS_SWIFT_NAME(binary) = 200,
} NS_SWIFT_NAME(PropertyListSerialization.PropertyListFormat);

typedef NSPropertyListMutabilityOptions NSPropertyListReadOptions NS_SWIFT_NAME(PropertyListSerialization.ReadOptions);
typedef NSUInteger NSPropertyListWriteOptions NS_SWIFT_NAME(PropertyListSerialization.WriteOptions);

@interface NSPropertyListSerialization : NSObject
+ (BOOL)propertyList:(id)plist isValidForFormat:(NSPropertyListFormat)format;

+ (id)propertyListFromData:(NSData *)data
          mutabilityOption:(NSPropertyListMutabilityOptions)option
                    format:(NSPropertyListFormat *)format
          errorDescription:(NSString **)errorString;

+ (NSData *)dataFromPropertyList:(id)plist
                          format:(NSPropertyListFormat)format
                errorDescription:(NSString **)errorString;

+ (nullable id)propertyListWithData:(NSData *)data
                   options:(NSPropertyListReadOptions)options
                    format:(nullable NSPropertyListFormat *)format
                     error:(NSError * _Nullable * _Nullable)error
    NS_SWIFT_NAME(propertyList(from:options:format:));

+ (nullable NSData *)dataWithPropertyList:(id)plist
                          format:(NSPropertyListFormat)format
                         options:(NSPropertyListWriteOptions)options
                           error:(NSError * _Nullable * _Nullable)error
    NS_SWIFT_NAME(data(fromPropertyList:format:options:));

@end


NS_ASSUME_NONNULL_END

#endif /* NSPropertyListSerialization_h */
