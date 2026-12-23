#import <QuartzCore/CAValueFunction.h>
#import <Foundation/NSString.h>

NSString * const kCAValueFunctionTranslate=@"translate";
NSString * const kCAValueFunctionTranslateX=@"translateX";
NSString * const kCAValueFunctionTranslateY=@"translateY";
NSString * const kCAValueFunctionTranslateZ=@"translateZ";

NSString * const kCAValueFunctionScale=@"scale";
NSString * const kCAValueFunctionScaleX=@"scaleX";
NSString * const kCAValueFunctionScaleY=@"scaleY";
NSString * const kCAValueFunctionScaleZ=@"scaleZ";
 
NSString * const kCAValueFunctionRotateX=@"rotateX";
NSString * const kCAValueFunctionRotateY=@"rotateY";
NSString * const kCAValueFunctionRotateZ=@"rotateZ";

@implementation CAValueFunction

-initWithName:(NSString *)name {
   if((self=[super init])==nil)
    return nil;
   _name=[name copy];
   return self;
}

-(void)dealloc {
   [_name release];
   [super dealloc];
}

// nil for a name that is none of the functions
+(instancetype)functionWithName:(NSString *)name {
   NSString *const names[]={
    kCAValueFunctionTranslate, kCAValueFunctionTranslateX, kCAValueFunctionTranslateY, kCAValueFunctionTranslateZ,
    kCAValueFunctionScale, kCAValueFunctionScaleX, kCAValueFunctionScaleY, kCAValueFunctionScaleZ,
    kCAValueFunctionRotateX, kCAValueFunctionRotateY, kCAValueFunctionRotateZ
   };

   for(int i=0;i<sizeof(names)/sizeof(names[0]);i++)
    if([name isEqualToString:names[i]])
     return [[[self alloc] initWithName:names[i]] autorelease];
   return nil;
}

-(NSString *)name {
   return _name;
}

@end
