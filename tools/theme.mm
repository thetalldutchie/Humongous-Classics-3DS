// GPL-3.0-or-later. All public title cards and HOME sprites are vector
// primitives and live type. This build never reads a commercial disc or cover.
#include "shapes.inc"
struct Series {const char *name,*hero;};
struct GameInfo {const char *id;int group;const char *title,*blurb;};
struct Edition {const char *id,*language,*title,*blurb;};
#include "../native/catalogue.inc"
static constexpr unsigned ivory=0xfff9df,blue=0x251d50,gold=0xffd953;
static constexpr unsigned pal[][2]={
 {0x331462,0xab59d6},{0x053359,0x1ba6a2},{0x133899,0x04bdda},{0x0c5d43,0x7dc53b},
 {0x912940,0xff963b},{0x006277,0x2ccc94},{0x9b270b,0xf67c2e},{0x0052a1,0x5586ef},
 {0x883050,0xff7c52},{0x181139,0x5c53bd},{0x5a1676,0xe95284}};
void dot(Surface&s,double x,double y,double rad,unsigned color,float a=1){
    s.fill(color,a);CGContextFillEllipseInRect(s.ctx,CGRectMake(x-rad,s.h-y-rad,2*rad,2*rad));
}
void line(Surface&s,double x,double y,double x2,double y2,float w,unsigned c,float a=1){
    CGContextSetRGBStrokeColor(s.ctx,(c>>16)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,a);
    CGContextSetLineWidth(s.ctx,w);CGContextSetLineCap(s.ctx,kCGLineCapRound);
    CGContextMoveToPoint(s.ctx,x,s.h-y);CGContextAddLineToPoint(s.ctx,x2,s.h-y2);CGContextStrokePath(s.ctx);
}
void star(Surface&s,float x,float y,float r,unsigned c,int n=5,float a=1){
    s.fill(c,a);
    for(int k=0;k<2*n;k++){
        float f=k*M_PI/n,rr=k%2?r*.46:r;
        if(!k)CGContextMoveToPoint(s.ctx,x,s.h-y+rr);
        else CGContextAddLineToPoint(s.ctx,x+sin(f)*rr,s.h-y+cos(f)*rr);
    }
    CGContextClosePath(s.ctx);CGContextFillPath(s.ctx);
}
void txt(Surface&s,string str,float x,float y,float size,float maxWidth,unsigned c,bool bold=true){
    if(str.empty())return;
    CTFontRef font=CTFontCreateWithName(bold?CFSTR("AvenirNext-Heavy"):CFSTR("AvenirNext-DemiBold"),size,0);
    NSDictionary *attrs=@{(__bridge id)kCTFontAttributeName:(__bridge id)font,
          (__bridge id)kCTForegroundColorFromContextAttributeName:@YES};
    NSString *ns=[NSString stringWithUTF8String:str.c_str()];
    auto a=[[NSAttributedString alloc]initWithString:ns attributes:attrs];
    auto ct=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);
    CGFloat advance=CTLineGetTypographicBounds(ct,nullptr,nullptr,nullptr);
    auto bounds=CTLineGetBoundsWithOptions(ct,kCTLineBoundsUseGlyphPathBounds);
    CGFloat k=min(1.,maxWidth/max(1.,advance));
    s.fill(c);CGContextSaveGState(s.ctx);
    CGContextTranslateCTM(s.ctx,x,s.h-y);CGContextScaleCTM(s.ctx,k,k);
    CGContextSetTextMatrix(s.ctx,CGAffineTransformIdentity);
    CGContextSetTextPosition(s.ctx,-CGRectGetMidX(bounds),-CGRectGetMidY(bounds));
    CTLineDraw(ct,s.ctx);CGContextRestoreGState(s.ctx);CFRelease(ct);CFRelease(font);
}
void seal(Surface&s,int g,float x,float y,float k){
    auto d=[&](float a,float b,float r,unsigned c){dot(s,x+a*k,y+b*k,r*k,c);};
    auto l=[&](float a,float b,float e,float f,float w,unsigned c){line(s,x+a*k,y+b*k,x+e*k,y+f*k,w*k,c);};
    auto st=[&](float a,float b,float r,unsigned c){star(s,x+a*k,y+b*k,r*k,c);};
    unsigned tint=pal[g][0];
    d(0,2,34,blue);d(0,0,34,ivory);d(0,0,30,tint);
    switch(g){
    case 0:
        d(-2,1,21,gold);d(8,-6,19,tint);st(11,-5,9,ivory);st(6,7,3,ivory);break;
    case 1:
        l(5,5,16,16,8,gold);d(-5,-6,17,ivory);d(-5,-6,13,0x47cbd0);
        l(-12,-7,-7,-13,4,ivory);break;
    case 2:
        for(auto v: vector<vector<float>>{{-7,6,14},{9,-11,9},{12,10,5}}){
          d(v[0],v[1],v[2],ivory);d(v[0],v[1],v[2]-2,0x1fbdda);d(v[0]-v[2]*.34f,v[1]-v[2]*.35f,v[2]*.22f,ivory);
        }break;
    case 3:
        d(0,0,23,ivory);d(0,0,18,blue);
        for(int i=0;i<5;i++){float a=i*2*M_PI/5;l(0,0,16*sin(a),-16*cos(a),5,ivory);}
        d(0,0,7,gold);break;
    case 4:
        l(-16,1,16,1,11,ivory);l(-14,12,14,12,10,gold);l(0,-7,0,-13,5,ivory);d(0,-19,4,gold);break;
    case 5:
        d(0,0,23,ivory);d(0,0,20,0x149aab);l(0,-19,0,19,2,ivory);l(-19,0,19,0,2,ivory);
        l(-10,12,10,-12,7,gold);d(0,0,3,blue);break;
    case 6:
        d(0,0,22,ivory);st(0,0,12,0xfa9234);d(0,0,5,tint);break;
    case 7:
        d(-1,9,12,gold);for(int i=0;i<4;i++){float xx=(i-1.5)*11;d(xx,-13+abs(xx)*.52,5,ivory);}break;
    case 8:
        d(0,-6,16,gold);l(-6,11,6,11,6,ivory);l(-4,18,4,18,4,ivory);st(0,-7,9,ivory);break;
    case 9:
        d(0,0,17,0xab9afc);l(-21,9,21,-9,5,gold);st(15,13,5,ivory);st(-15,-15,4,ivory);break;
    default:
        for(int j:{-1,1})for(int i:{-1,1})d(j*10,i*10,8,i==j?gold:ivory);
    }
}
const char* shortNames[]={
"Darkness","Weather","Food","Lost & Found","Sock Works","Games to Play","Fun Shop",
"Dry Cereal","Assembly","Operation Ozone","Cheese Chase","Mustard",
"Kelp Seeds","Schoolhouse","Conch Shell","Hogfish","Coral Cove","Maze Madness","Water Worries","Fun Shop",
"Parade","Moon","Zoo","Time","Circus","Race","Dog on a Stick","Balloon-O-Rama","Fun Pack","Fun Shop","Activity Pack",
"Birthday","Fun Pack","Bear Stormin’","Airport","Farm","Jungle",
"Baseball","Baseball 2001","Baseball 2003","Basketball","Football","Football 2002","Soccer","Soccer MLS","Soccer 2004",
"ABC Time","123 Time","Birthday","Treasure Hunt","Art Time","Reading Time","Kindergarten","First Grade","Commander","Catalog"};
static_assert(size(shortNames)==size(catalogue));
void card(Surface&s,int g,int id,bool group){
    s.clip(CGRectMake(0,0,s.w,s.h),14);
    s.gradient(pal[g][0],pal[g][1]);
    for(int j=0;j<20;j++){
        double t=j*M_PI/10.0+id*.076;
        line(s,58,77,58+138*cos(t),77+138*sin(t),6,ivory,.062);
    }
    for(int i=0;i<14;i++){
        float x=8+(13*i+id*3)%100,y=39+(17*i+id*7)%86;
        star(s,x,y,2+(i%3),ivory,4,.78);
    }
    string label=series[g].name;
    if(g==9)label="Moonbase";
    if(g==10)label="Humongous";
    txt(s,label,58,21,17,104,blue);txt(s,label,58,19.5,17,104,ivory);
    seal(s,g,58,78,group?1.19f:1.04f);
    if(group) {
        s.box(12,134,92,32,14,blue,.8);
        txt(s,g==10?"CATALOG":g==9?"COMMANDER":"SERIES",58,150,13,81,gold);
    }else{
        s.box(5,128,106,47,10,blue,.9);
        txt(s,shortNames[id],58,151,15,99,ivory);
        int n=1;for(int j=0;j<id;j++)n+=catalogue[j].group==g;
        int max=0;for(auto &game:catalogue)max+=game.group==g;
        for(int k=0;k<max;k++)dot(s,58+(k-(max-1)*.5)*7,166,k+1==n?2.45:1.35,k+1==n?gold:ivory);
    }
}
void title(Surface&s,int cx,int cy,int w){
    int h=w*.36;
    s.box(cx-w/2,cy-h/2+3,w,h,17,blue);
    s.box(cx-w/2,cy-h/2,w,h,17,ivory);
    s.box(cx-w/2+3,cy-h/2+3,w-6,h-6,14,0x49266f);
    txt(s,"HUMONGOUS",cx,cy-h*.18,w*.154,w*.91,gold);
    txt(s,"C L A S S I C S",cx,cy+h*.21,w*.095,w*.77,ivory);
}
void icon(Surface&s){
    int n=s.h;s.gradient(0xffe270,0xffa634);dot(s,n/2.,n/2.,n*.375,ivory);dot(s,n/2.,n/2.,n*.33,blue);
    txt(s,"HC",n*.5,n*.5,n*.31,n*.5,gold);
}
int main(){@autoreleasepool{
    glyphs();
    for(int n:{48,24}){Surface s(n,n);icon(s);s.png(n==48?"art/icon.png":"art/icon-small.png");}
    Surface top(416,240);top.gradient(0xffeb72,0xffad27);
    for(int y=0;y<240;y+=34)for(int x=0;x<416;x+=34)star(top,x+((y/34)%2?25:8),y+9,5,0xf79d2a,4,.52);
    top.save("art/data/top.rgba");
    Surface badge(37,37);dot(badge,18,18,15,ivory);dot(badge,18,18,13,blue);txt(badge,"HC",18,18,12,20,gold);badge.save("art/data/he.rgba");
    Surface splash(256,144);title(splash,128,55,245);
    for(int i=0;i<4;i++)seal(splash,i,53+50*i,118,.57);
    splash.save("art/data/splash.rgba");
    Surface frame(126,196);frame.box(2,5,122,191,16,0x793506,.59);frame.box(0,0,126,192,17,0xffffff);frame.save("art/data/frame.rgba");
    Surface shadow(122,190);shadow.box(1,3,120,187,14,0x8e4308,.5f);shadow.save("art/data/shadow.rgba");
    char name[64];
    for(int i=0;i<67;i++){
        Surface c(116,182);card(c,i<56?catalogue[i].group:i-56,i,i>=56);
        snprintf(name,sizeof name,"art/data/%02d.rgba",i);c.save(name);
        snprintf(name,sizeof name,"art/thumbs/%02d.png",i);c.png(name);
    }
    ofstream layout("art/banner/layout.txt");
    int i=0;for(auto n:{"Sam","Freddi","Fox","Putt","Logo"}){
        int w=i==4?256:128,h=128;
        Surface s(w,h);
        if(i==4)title(s,128,64,248);else seal(s,i==1?2:i==2?1:i,64,62,1.71);
        s.png(("art/banner/"+string(n)+".png").c_str());gpuTexture(s,n);
        if(i==4)layout<<n<<" 248 96 256 128 4 16 248 96\n";
        else layout<<n<<" 122 122 128 128 3 3 122 122\n";
        i++;
    }
    return 0;
}}
