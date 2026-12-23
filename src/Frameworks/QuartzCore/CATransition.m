#import <QuartzCore/CATransition.h>
#import <Foundation/NSString.h>
#import <Foundation/NSValue.h>

NSString *const kCATransitionFade=@"fade";
NSString *const kCATransitionMoveIn=@"moveIn";
NSString *const kCATransitionPush=@"push";
NSString *const kCATransitionReveal=@"reveal";

NSString *const kCATransitionFromRight=@"fromRight";
NSString *const kCATransitionFromLeft=@"fromLeft";
NSString *const kCATransitionFromTop=@"fromTop";
NSString *const kCATransitionFromBottom=@"fromBottom";

@implementation CATransition

+(id)defaultValueForKey:(NSString *)key {
   if([key isEqualToString:@"type"])
    return kCATransitionFade;
   if([key isEqualToString:@"endProgress"])
    return [NSNumber numberWithFloat:1];
   return [super defaultValueForKey:key];
}

// a fade over the whole of its time
-init {
   if((self=[super init])==nil)
    return nil;
   _type=[kCATransitionFade copy];
   _endProgress=1;
   return self;
}

-(void)dealloc {
   [_type release];
   [_subtype release];
   [super dealloc];
}

-copyWithZone:(NSZone *)zone {
   CATransition *copy=[super copyWithZone:zone];

   [copy setType:_type];
   [copy setSubtype:_subtype];
   [copy setStartProgress:_startProgress];
   [copy setEndProgress:_endProgress];
   return copy;
}

-(CATransitionType)type {
   return _type;
}

// nil is the default, a fade
-(void)setType:(CATransitionType)value {
   value=[(value!=nil ? value : kCATransitionFade) copy];
   [_type release];
   _type=value;
}

-(CATransitionSubtype)subtype {
   return _subtype;
}

-(void)setSubtype:(CATransitionSubtype)value {
   value=[value copy];
   [_subtype release];
   _subtype=value;
}

-(float)startProgress {
  return _startProgress;
}

-(void)setStartProgress:(float)value {
   _startProgress=value;
}

-(float)endProgress {
   return _endProgress;
}

-(void)setEndProgress:(float)value {
   _endProgress=value;
}

@end
