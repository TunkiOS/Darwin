#import <QuartzCore/CAAnimationGroup.h>
#import <Foundation/NSArray.h>

@implementation CAAnimationGroup

-(void)dealloc {
   [_animations release];
   [super dealloc];
}

-copyWithZone:(NSZone *)zone {
   CAAnimationGroup *copy=[super copyWithZone:zone];

   [copy setAnimations:_animations];
   return copy;
}

-(NSArray *)animations {
   return _animations;
}

-(void)setAnimations:(NSArray *)value {
   value=[value copy];
   [_animations release];
   _animations=value;
}

@end
