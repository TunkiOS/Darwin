// SPDX-License-Identifier: MIT
// CAKeyframeAnimation, a property animation through a list of values
#import <QuartzCore/CAKeyframeAnimation.h>
#import <Foundation/NSArray.h>
#import <Foundation/NSString.h>

NSString *const kCAAnimationLinear = @"linear";
NSString *const kCAAnimationDiscrete = @"discrete";
NSString *const kCAAnimationPaced = @"paced";
NSString *const kCAAnimationCubic = @"cubic";
NSString *const kCAAnimationCubicPaced = @"cubicPaced";

@implementation CAKeyframeAnimation

+(id)defaultValueForKey:(NSString *)key {
   if([key isEqualToString:@"calculationMode"])
    return kCAAnimationLinear;
   return [super defaultValueForKey:key];
}

-init {
   if((self=[super init])==nil)
    return nil;
   _calculationMode=[kCAAnimationLinear copy];
   return self;
}

-(void)dealloc {
   [_values release];
   CGPathRelease(_path);
   [_keyTimes release];
   [_timingFunctions release];
   [_calculationMode release];
   [super dealloc];
}

-copyWithZone:(NSZone *)zone {
   CAKeyframeAnimation *copy=[super copyWithZone:zone];

   [copy setValues:_values];
   [copy setPath:_path];
   [copy setKeyTimes:_keyTimes];
   [copy setTimingFunctions:_timingFunctions];
   [copy setCalculationMode:_calculationMode];
   return copy;
}

-(NSArray *)values { return _values; }
-(void)setValues:(NSArray *)value { value=[value copy]; [_values release]; _values=value; }

-(CGPathRef)path { return _path; }
-(void)setPath:(CGPathRef)value { CGPathRetain(value); CGPathRelease(_path); _path=value; }

-(NSArray *)keyTimes { return _keyTimes; }
-(void)setKeyTimes:(NSArray *)value { value=[value copy]; [_keyTimes release]; _keyTimes=value; }

-(NSArray *)timingFunctions { return _timingFunctions; }
-(void)setTimingFunctions:(NSArray *)value { value=[value copy]; [_timingFunctions release]; _timingFunctions=value; }

-(CAAnimationCalculationMode)calculationMode { return _calculationMode; }
// nil is the default, linear
-(void)setCalculationMode:(CAAnimationCalculationMode)value {
   value=[(value!=nil ? value : kCAAnimationLinear) copy];
   [_calculationMode release];
   _calculationMode=value;
}

@end
