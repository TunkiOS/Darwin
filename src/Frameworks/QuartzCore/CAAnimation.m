#import <QuartzCore/CAAnimation.h>
#import <Foundation/NSString.h>
#import <Foundation/NSValue.h>

@implementation CAAnimation

+(instancetype)animation {
   return [[[self alloc] init] autorelease];
}

+(id)defaultValueForKey:(NSString *)key {
   if([key isEqualToString:@"speed"])
    return [NSNumber numberWithFloat:1];
   if([key isEqualToString:@"removedOnCompletion"])
    return [NSNumber numberWithBool:YES];
   if([key isEqualToString:@"fillMode"])
    return kCAFillModeRemoved;
   return nil;
}

// no duration, which a layer reads as its transaction's, played once at normal speed, then removed
-init {
   if((self=[super init])==nil)
    return nil;
   _removedOnCompletion=YES;
   _fillMode=[kCAFillModeRemoved copy];
   _speed=1;
   return self;
}

-(void)dealloc {
   [_delegate release];
   [_timingFunction release];
   [_fillMode release];
   [super dealloc];
}

// a new animation of the same class with the same settings; subclasses copy theirs over it
-copyWithZone:(NSZone *)zone {
   CAAnimation *copy=[[[self class] allocWithZone:zone] init];

   [copy setDelegate:_delegate];
   [copy setRemovedOnCompletion:_removedOnCompletion];
   [copy setTimingFunction:_timingFunction];
   [copy setAutoreverses:_autoreverses];
   [copy setBeginTime:_beginTime];
   [copy setDuration:_duration];
   [copy setFillMode:_fillMode];
   [copy setRepeatCount:_repeatCount];
   [copy setRepeatDuration:_repeatDuration];
   [copy setSpeed:_speed];
   [copy setTimeOffset:_timeOffset];
   return copy;
}

-(id<CAAnimationDelegate>)delegate {
   return _delegate;
}

-(void)setDelegate:(id<CAAnimationDelegate>)object {
   object=[object retain];
   [_delegate release];
   _delegate=object;
}

-(BOOL)isRemovedOnCompletion {
   return _removedOnCompletion;
}

-(void)setRemovedOnCompletion:(BOOL)value {
   _removedOnCompletion=value;
}

-(CAMediaTimingFunction *)timingFunction {
   return _timingFunction;
}

-(void)setTimingFunction:(CAMediaTimingFunction *)value {
   value=[value retain];
   [_timingFunction release];
   _timingFunction=value;
}

-(BOOL)autoreverses {
   return _autoreverses;
}

-(void)setAutoreverses:(BOOL)value {
   _autoreverses=value;
}

-(CFTimeInterval)beginTime {
   return _beginTime;
}

-(void)setBeginTime:(CFTimeInterval)value {
   _beginTime=value;
}

-(CFTimeInterval)duration {
   return _duration;
}

-(void)setDuration:(CFTimeInterval)value {
   _duration=value;
}

-(CAMediaTimingFillMode)fillMode {
   return _fillMode;
}

// nil is the default, removed
-(void)setFillMode:(CAMediaTimingFillMode)value {
   value=[(value!=nil ? value : kCAFillModeRemoved) copy];
   [_fillMode release];
   _fillMode=value;
}

-(float)repeatCount {
   return _repeatCount;
}

-(void)setRepeatCount:(float)value {
   _repeatCount=value;
}

-(CFTimeInterval)repeatDuration {
   return _repeatDuration;
}

-(void)setRepeatDuration:(CFTimeInterval)value {
   _repeatDuration=value;
}

-(float)speed {
   return _speed;
}

-(void)setSpeed:(float)value {
   _speed=value;
}

-(CFTimeInterval)timeOffset {
   return _timeOffset;
}

-(void)setTimeOffset:(CFTimeInterval)value {
   _timeOffset=value;
}

@end
