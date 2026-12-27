// Rasterize launcher typography and original geometry at native size.
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#import <CoreText/CoreText.h>
#include <vector>
#include <string>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cstdio>
using namespace std;
struct Surface {
    int w,h;
    vector<unsigned char> data;
    CGContextRef ctx;
    Surface(int x,int y):w(x),h(y),data(x*y*4,0) {
        auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        ctx=CGBitmapContextCreate(data.data(),w,h,8,w*4,cs,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(cs);
        CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    }
    ~Surface(){CGContextRelease(ctx);}
    void path(CGRect rect,float rad) {
        CGPathRef p=CGPathCreateWithRoundedRect(rect,rad,rad,nullptr);
        CGContextAddPath(ctx,p);CGPathRelease(p);
    }
    void clip(CGRect r,float rad){path(r,rad);CGContextClip(ctx);}
    void fill(unsigned color,float a=1) {CGContextSetRGBFillColor(ctx,(color>>16)/255.f,((color>>8)&255)/255.f,(color&255)/255.f,a);}
    void box(int x,int y,int width,int height,int r,unsigned color,float a=1.f) {
        fill(color,a);
        path(CGRectMake(x,h-y-height,width,height),r);
        CGContextFillPath(ctx);
    }
    void draw(CGImageRef i,int x,int y,int width,int height) {
        CGContextDrawImage(ctx,CGRectMake(x,h-y-height,width,height),i);
    }
    void scale(CGImageRef img,float x,float y,float width,float height,bool cover) {
        float iw=CGImageGetWidth(img),ih=CGImageGetHeight(img);
        float s=cover?max(width/iw,height/ih):min(width/iw,height/ih);
        draw(img,round(x+(width-iw*s)/2),round(y+(height-ih*s)/2),round(iw*s),round(ih*s));
    }
    void gradient(unsigned c1, unsigned c2) {
        CGFloat rgb[8]={(c1>>16)/255.,((c1>>8)&255)/255.,(c1&255)/255.,1.,(c2>>16)/255.,((c2>>8)&255)/255.,(c2&255)/255.,1.};
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto g=CGGradientCreateWithColorComponents(space,rgb,nullptr,2);
        CGContextDrawLinearGradient(ctx,g,CGPointMake(0,h),CGPointMake(w/3,0),3);
        CGGradientRelease(g);CGColorSpaceRelease(space);
    }
    void save(const char* dest) {
        CGContextFlush(ctx);
        auto bytes=data;
        for(int p=0;p<bytes.size();p+=4){
            int a=data[p+3];
            for(int j=0;j<3;j++)bytes[p+3-j]=a?min(255,255*data[p+j]/a):0;
            bytes[p]=a;
        }
        FILE* file=fopen(dest,"wb"); assert(file);fwrite(bytes.data(),1,bytes.size(),file);fclose(file);
    }
    void png(const char* dest){
        auto url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:dest]];
        CGImageDestinationRef out=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,0);
        auto im=CGBitmapContextCreateImage(ctx);CGImageDestinationAddImage(out,im,0);
        CGImageDestinationFinalize(out);CGImageRelease(im);CFRelease(out);
    }
};
#include <fstream>
void glyphs(){
    NSError *err=nil;
    NSString *chars=[NSString stringWithContentsOfFile:@"art/glyphs.txt" encoding:NSUTF8StringEncoding error:&err];
    assert(chars && chars.length);
    FILE *f=fopen("art/data/type.dat","wb");
    auto font=CTFontCreateWithName(CFSTR("AvenirNext-Bold"),20,0);
    uint32_t count=(uint32_t)chars.length;fwrite(&count,4,1,f);
    for(int j=0;j<count;j++){
        UniChar c=[chars characterAtIndex:j];CGGlyph glyph=0;
        CTFontRef current=CTFontCreateForString(font,(__bridge CFStringRef)chars,CFRangeMake(j,1));
        if(!CTFontGetGlyphsForCharacters(current,&c,&glyph,1) || !glyph){fprintf(stderr,"Missing U+%04x\n",c);}
        CGSize advance;
        CTFontGetAdvancesForGlyphs(current,kCTFontOrientationHorizontal,&glyph,&advance,1);
        Surface s(28,32);
        s.fill(0xffffff);CGContextSetShouldSmoothFonts(s.ctx,false);
        CGPoint origin=CGPointMake(3,8);
        CTFontDrawGlyphs(current,&glyph,&origin,1,s.ctx);
        uint16_t rec[2]={c,(uint16_t)lround(advance.width*64)};
        fwrite(rec,2,2,f);
        for(int p=3;p<s.data.size();p+=4) fputc(s.data[p],f);
        CFRelease(current);
    }
    CFRelease(font);fclose(f);
}
// Convert the native straight-alpha colours to PICA's tiled RGBA4. Preserve
// neighbouring RGB under clear texels to avoid a dark rim under bilinear filtering.
static void gpuTexture(const Surface &s,const string &name){
    vector<uint16_t> bytes(s.w*s.h);
    auto quant=[](float v){return clamp(int(round(v/17)),0,15);};
    for(int y=0;y<s.h;y++)for(int x=0;x<s.w;x++){
        auto source=[&](int a,int b){return &s.data[4*(b*s.w+a)];};
        auto p=source(x,y);int alpha=quant(p[3]);
        if(p[3]<12){
            int best=0;
            for(int j=max(y-1,0);j<=min(y+1,s.h-1);j++)for(int i=max(x-1,0);i<=min(x+1,s.w-1);i++){
                auto q=source(i,j);if(q[3]>best){best=q[3];p=q;}
            }
        }
        auto c=[&](int i){return p[3]?quant(255.f*p[i]/p[3]):0;};
        int v=s.h-1-y;
        int tile=((v>>3)*(s.w>>3)+(x>>3))*64;
        for(int i=0;i<3;i++)tile|=((x>>i)&1)<<(2*i)|((v>>i)&1)<<(2*i+1);
        bytes[tile]=c(0)<<12|c(1)<<8|c(2)<<4|alpha;
    }
    ofstream bin("art/banner/"+name+".rgba4",ios::binary);
    bin.write(reinterpret_cast<const char*>(bytes.data()),bytes.size()*2);assert(bin);
}
