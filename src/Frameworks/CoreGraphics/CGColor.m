/* Copyright (c) 2007 Christopher J. W. Lloyd

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE. */

#import <CoreGraphics/CGColor.h>
#import <Onyx2D/O2Color.h>
#import <Onyx2D/O2ColorSpace.h>
#import <CoreFoundation/CFRuntime.h>
#include <dispatch/dispatch.h>
#include <math.h>

CGColorRef CGColorRetain(CGColorRef self) {
   return O2ColorRetain(self);
}

void CGColorRelease(CGColorRef self) {
   O2ColorRelease(self);
}

CGColorRef CGColorCreate(CGColorSpaceRef colorSpace,const CGFloat *components) {
   return O2ColorCreate(colorSpace,components);
}

CGColorRef CGColorCreateGenericGray(CGFloat gray,CGFloat a) {
   return O2ColorCreateGenericGray(gray,a);
}

CGColorRef CGColorCreateGenericRGB(CGFloat r,CGFloat g,CGFloat b,CGFloat a) {
    return O2ColorCreateGenericRGB(r,g,b,a);
}

CGColorRef CGColorCreateGenericCMYK(CGFloat c,CGFloat m,CGFloat y,CGFloat k,CGFloat a) {
   return O2ColorCreateGenericCMYK(c,m,y,k,a);
}

CGColorRef CGColorCreateWithPattern(CGColorSpaceRef colorSpace,CGPatternRef pattern,const CGFloat *components) {
   return O2ColorCreateWithPattern(colorSpace,pattern,components);
}

CGColorRef CGColorCreateCopy(CGColorRef self) {
   return O2ColorCreateCopy(self);
}

CGColorRef CGColorCreateCopyWithAlpha(CGColorRef self,CGFloat a) {
   return O2ColorCreateCopyWithAlpha(self,a);
}

bool CGColorEqualToColor(CGColorRef self,CGColorRef other) {
   return O2ColorEqualToColor(self,other);
}

CGColorSpaceRef CGColorGetColorSpace(CGColorRef self) {
   return O2ColorGetColorSpace(self);
}

size_t CGColorGetNumberOfComponents(CGColorRef self) {
   return O2ColorGetNumberOfComponents(self);
}

const CGFloat *CGColorGetComponents(CGColorRef self) {
   return O2ColorGetComponents(self);
}

CGFloat CGColorGetAlpha(CGColorRef self) {
   return O2ColorGetAlpha(self);
}

CGPatternRef CGColorGetPattern(CGColorRef self) {
   return O2ColorGetPattern(self);
}

const CFStringRef kCGColorWhite=(CFStringRef)@"kCGColorWhite";
const CFStringRef kCGColorBlack=(CFStringRef)@"kCGColorBlack";
const CFStringRef kCGColorClear=(CFStringRef)@"kCGColorClear";

// O2Color is an ObjC class, so CFGetTypeID asks it through -_cfTypeID
static CFTypeID colorTypeID=_kCFRuntimeNotATypeID;

static const CFRuntimeClass colorClass={ 0, "CGColor", NULL, NULL, NULL, NULL, NULL, NULL, NULL };

CFTypeID CGColorGetTypeID(void) {
   static dispatch_once_t once;

   dispatch_once(&once,^{
    colorTypeID=_CFRuntimeRegisterClass(&colorClass);
   });
   return colorTypeID;
}

@implementation O2Color (CGColorTypeID)

-(CFTypeID)_cfTypeID {
   return CGColorGetTypeID();
}

@end

CGColorRef CGColorCreateSRGB(CGFloat r,CGFloat g,CGFloat b,CGFloat a) {
   CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
   CGFloat components[4]={ r, g, b, a };
   CGColorRef result=CGColorCreate(space,components);

   CGColorSpaceRelease(space);
   return result;
}

// the constant colors live for the life of the process, as Apple's do
CGColorRef CGColorGetConstantColor(CFStringRef name) {
   static CGColorRef white,black,clear;
   static dispatch_once_t once;

   dispatch_once(&once,^{
    CGColorSpaceRef gray=CGColorSpaceCreateWithName(kCGColorSpaceGenericGray);
    CGFloat w[2]={ 1, 1 },b[2]={ 0, 1 },c[2]={ 0, 0 };

    white=CGColorCreate(gray,w);
    black=CGColorCreate(gray,b);
    clear=CGColorCreate(gray,c);
    CGColorSpaceRelease(gray);
   });

   if(name==NULL)
    return NULL;
   if(CFEqual(name,kCGColorWhite))
    return white;
   if(CFEqual(name,kCGColorBlack))
    return black;
   if(CFEqual(name,kCGColorClear))
    return clear;
   return NULL;
}

// how a space's components relate to light: in proportion, through the sRGB curve, or through a 2.2 power
typedef enum { PDTransferLinear, PDTransferSRGB, PDTransferGamma22 } PDTransfer;

static BOOL pdNameHas(CFStringRef name,CFStringRef part) {
   return name!=NULL && CFStringFind(name,part,0).location!=kCFNotFound;
}

static PDTransfer pdTransferOf(CGColorSpaceRef space) {
   CFStringRef name=CGColorSpaceGetName(space);

   if(pdNameHas(name,CFSTR("Linear")))
      return PDTransferLinear;
   if(name!=NULL && (CFEqual(name,kCGColorSpaceGenericGray) || CFEqual(name,kCGColorSpaceGenericGrayGamma2_2) || CFEqual(name,kCGColorSpaceAdobeRGB1998)))
      return PDTransferGamma22;
   // the device spaces and the other named ones draw as sRGB here
   return PDTransferSRGB;
}

// extended spaces keep values outside 0 to 1, mirroring the curve for negative ones
static double pdDecode(PDTransfer transfer,double v) {
   double a=fabs(v),result;

   switch(transfer){
      case PDTransferLinear: return v;
      case PDTransferGamma22: result=pow(a,2.2); break;
      default: result=(a<=0.04045) ? a/12.92 : pow((a+0.055)/1.055,2.4); break;
   }
   return copysign(result,v);
}

static double pdEncode(PDTransfer transfer,double v) {
   double a=fabs(v),result;

   switch(transfer){
      case PDTransferLinear: return v;
      case PDTransferGamma22: result=pow(a,1/2.2); break;
      default: result=(a<=0.0031308) ? a*12.92 : 1.055*pow(a,1/2.4)-0.055; break;
   }
   return copysign(result,v);
}

CGColorRef CGColorCreateCopyByMatchingToColorSpace(CGColorSpaceRef space,CGColorRenderingIntent intent,CGColorRef color,CFDictionaryRef options) {
   if(space==NULL || color==NULL)
      return NULL;

   CGColorSpaceRef from=CGColorGetColorSpace(color);
   if(from==space)
      return CGColorCreateCopy(color);

   CGColorSpaceModel fromModel=CGColorSpaceGetModel(from),toModel=CGColorSpaceGetModel(space);
   const CGFloat *in=CGColorGetComponents(color);
   if(in==NULL)
      return NULL;

   // the color as light in red, green and blue, from the components as the source space encodes them
   PDTransfer fromTransfer=pdTransferOf(from),toTransfer=pdTransferOf(space);
   double rgb[3],alpha;
   switch(fromModel){
      case kCGColorSpaceModelMonochrome:
         rgb[0]=rgb[1]=rgb[2]=pdDecode(fromTransfer,in[0]);
         alpha=in[1];
         break;
      case kCGColorSpaceModelRGB:
         for(int i=0;i<3;i++)
            rgb[i]=pdDecode(fromTransfer,in[i]);
         alpha=in[3];
         break;
      case kCGColorSpaceModelCMYK:
         for(int i=0;i<3;i++)
            rgb[i]=pdDecode(fromTransfer,(1-in[i])*(1-in[3]));
         alpha=in[4];
         break;
      default:
         return NULL;
   }

   BOOL extended=pdNameHas(CGColorSpaceGetName(space),CFSTR("Extended"));
   CGFloat out[5];
   size_t count;
   switch(toModel){
      case kCGColorSpaceModelMonochrome:
         // luminance with sRGB's primaries
         out[0]=pdEncode(toTransfer,0.2126*rgb[0]+0.7152*rgb[1]+0.0722*rgb[2]);
         count=1;
         break;
      case kCGColorSpaceModelRGB:
         for(int i=0;i<3;i++)
            out[i]=pdEncode(toTransfer,rgb[i]);
         count=3;
         break;
      case kCGColorSpaceModelCMYK: {
         double r=pdEncode(toTransfer,rgb[0]),g=pdEncode(toTransfer,rgb[1]),b=pdEncode(toTransfer,rgb[2]);
         r=fmin(fmax(r,0),1); g=fmin(fmax(g,0),1); b=fmin(fmax(b,0),1);
         double k=1-fmax(r,fmax(g,b));
         out[0]=(k<1) ? (1-r-k)/(1-k) : 0;
         out[1]=(k<1) ? (1-g-k)/(1-k) : 0;
         out[2]=(k<1) ? (1-b-k)/(1-k) : 0;
         out[3]=k;
         count=4;
         break;
      }
      default:
         return NULL;
   }
   if(!extended)
      for(size_t i=0;i<count;i++)
         out[i]=fmin(fmax(out[i],0),1);
   out[count]=alpha;
   return CGColorCreate(space,out);
}
