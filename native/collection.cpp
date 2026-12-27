/*
 * HE Collection for the Nintendo 3DS
 * Native launcher, settings and in-game menu. GPL-3.0-or-later.
 * Uses ScummVM's regular detectors and save paths. No game files in RomFS.
 */
#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include <3ds.h>
#include <citro3d.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <string>
#include <vector>
#include <cstring>
#include <utility>
#include "backends/platform/3ds/osystem.h"
#include "backends/platform/3ds/collection.h"
#include "carousel.h"
#include "common/config-manager.h"
#include "gui/gui-manager.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/language.h"
#include "common/path.h"
#include "engines/engine.h"
#include "engines/game.h"
#include "engines/metaengine.h"
#include "base/plugins.h"
#include "common/textconsole.h"
namespace N3DS {
namespace {
using std::string;
using std::vector;
struct Series {const char *name, *hero;};
struct GameInfo {const char *id; int group; const char *title, *blurb;};
struct Edition {const char *id, *language, *title, *blurb;};
#include "catalogue.inc"
constexpr int titles=sizeof(catalogue)/sizeof(catalogue[0]);
constexpr int groups=sizeof(series)/sizeof(series[0]);
constexpr int cards=titles+groups;
constexpr int cacheSize=8;
static const char *const uiName[]={"日本語","English","Français","Deutsch","Italiano","Español","简体中文","한국어","Nederlands","Português","Русский","繁體中文"};
enum Label { CODE,PLAY,CHOOSE,BACK,PICK,EMPTY,SEARCHING,SCAN,PAUSED,RESUME,SAVE,LOAD,SETTINGS,COLLECTION,SCREEN,TOP,BOTTOM,BOTH,DEPTH,VOLUME,CURSOR,STRETCH,FILTER,ON,OFF,GAMES,CLOSE,LEAVE,YES,NO,STARTING,CONTROLS,SNAP,MUSIC,SPEECH,EFFECTS,SUBTITLES,LANGUAGE,AUTO,KEYBOARD,MORE,EXIT_ASK,GAME_OPTIONS,DRAG,TYPE_SPEED,DEFAULTS,RESET,SPACE,DONE,SOUND,RESTORE,MISSING,MISSING_HELP,SINGULAR };
int language=1,systemLanguage=1;
int lastGroup=0, lastGame[groups]={};
const char *const app=Common::ConfigManager::kApplicationDomain;
const char *tr(int i){return words[language][i];}
int wrap(int n,int length){return length>0 ? (n%length+length)%length : 0;}
string num(int n){char b[20];snprintf(b,sizeof(b),"%d",n);return b;}
float limit(float n){return n<0?0:n>1?1:n;}
float ease(float x){x=limit(x);return x*x*(3-2*x);}
void setLang(int v){language=v>=0 && v<12 ? v:systemLanguage;}
const char* languageName(const string &code){
    if(code=="us" || code=="gb")return "English";
    for(int i=0;i<12;i++)if(code==words[i][0])return uiName[i];
    if(code=="nb")return "Norsk";
    if(code=="sv")return "Svenska";
    if(code=="he")return "עברית";
    if(code=="cn")return uiName[6];
    if(code=="be")return "Nederlands";
    return code.empty() ? tr(AUTO) : code.c_str();
}
struct Item {
    int index;
    Common::String domain;
    string code, title, blurb;
    int group()const{return catalogue[index].group;}
};
vector<Item> library;
vector<int> activeGroups;
int findGame(const Common::String &id){
    for(int i=0;i<titles;i++)if(id.equalsIgnoreCase(catalogue[i].id))return i;
    return -1;
}
Common::String targetFor(const DetectedGame &g){
    // The SCUMM engine writes its HE subversion (e.g. "HE 98.5") to "extra"
    // at first launch. That detail must not generate a new save namespace.
    Common::String best;
    const char *platform=Common::getPlatformCode(g.platform);
    for(const auto &pair: ConfMan.getGameDomains()){
        const Common::String &key=pair._key;
        if(!ConfMan.get("gameid",key).equalsIgnoreCase(g.gameId) || ConfMan.getPath("path",key)!=g.path)continue;
        if(Common::parseLanguage(ConfMan.get("language",key))!=g.language)continue;
        if(platform && *platform && !ConfMan.get("platform",key).equalsIgnoreCase(platform))continue;
        Common::String e=ConfMan.get("extra",key);
        if(e!=g.extra && !(g.extra.empty() && e.hasPrefix("HE ")))continue;
        if(key.equalsIgnoreCase(g.preferredTarget))return key;
        if(best.empty() || key<best)best=key;
    }
    return best.empty()?EngineMan.createTargetForGame(g):best;
}
int incomplete=0;
template <typename Show>
bool scan(Show show){
    uint32_t previous=g_system->getMillis();
    incomplete=0;
    library.clear(); activeGroups.clear();
    // Breadth first, no recursion on the small 3DS stack. Never scan Nintendo 3DS or the full card.
    Common::Array<Common::Path> pending;
    const char* const roots[]={"sdmc:/ScummGames","sdmc:/3ds/hecollection/games","sdmc:/Humongous/Games"};
    for(auto root:roots)if(Common::FSNode(root).isDirectory())pending.push_back(Common::Path(root));
    for(uint i=0;i<pending.size();i++){
        if(!aptMainLoop())return false;
        uint32_t now=g_system->getMillis();
        if(now-previous>=170){
            show(i,(int)pending.size());previous=now;
        }
        Common::FSNode dir(pending[i]);Common::FSList all,files;
        if(!dir.getChildren(all,Common::FSNode::kListAll,false))continue;
        for(auto &child:all){
            if(child.getName().hasPrefix(".") || child.getName()=="__MACOSX")continue;
            if(child.isDirectory())pending.push_back(child.getPath());
            else files.push_back(child);
        }
        if(files.empty())continue;
        // An isolated HE0 index can be recognised by the engine even if
        // all of its actual room/audio data was left behind.
        bool indexOnly=false,mainData=false;
        for(auto &file:files){
            Common::String name=file.getName();
            name.toLowercase();
            if(name.hasSuffix(".he0"))indexOnly=true;
            if(name.hasSuffix(".he1") || name.hasSuffix(".(a)") || name.hasSuffix(".hea")
               || name.hasSuffix(".000") || name.hasSuffix(".exe") || name.hasSuffix(".la1"))mainData=true;
        }
        auto found=EngineMan.detectGames(files,0,true).listRecognizedGames();
        for(auto &game:found){
            if(game.engineId!="scumm" || game.isAddOn || game.preferredTarget.empty())continue;
            int idx=findGame(game.gameId);if(idx<0)continue;
            if(indexOnly && !mainData && game.platform==Common::kPlatformWindows
               && game.gameId!="catalog" && !game.extra.contains("Demo")){
                ++incomplete;
                continue;
            }
            Common::String target=targetFor(game);
            bool already=false;
            for(const auto &x:library)if(x.domain==target){already=true;break;}
            if(already)continue;
            const char *lang=Common::getLanguageCode(game.language);
            Item item{idx,target,lang?lang:"",catalogue[idx].title,catalogue[idx].blurb};
            for(auto &entry:editions)if(item.code==entry.language && game.gameId.equalsIgnoreCase(entry.id)){
                item.title=entry.title;item.blurb=entry.blurb;break;
            }
            if(game.extra.contains("Demo") || game.extra.contains("demo"))item.title+=" (Demo)";
            library.push_back(item);
        }
    }
    std::sort(library.begin(),library.end(),[](const Item &a,const Item &b){
        if(a.index!=b.index)return a.index<b.index;
        if(a.code!=b.code)return a.code<b.code;
        return a.domain<b.domain;
    });
    for(const auto &item:library)if(activeGroups.empty() || item.group()!=activeGroups.back())activeGroups.push_back(item.group());
    ConfMan.flushToDisk();
    return true;
}
static const unsigned purple=0x451b68,ink=0x462251, plum=0x643a72,honey=0x853413,cream=0xfff9df,white=0xffffff;
uint32 color(unsigned rgb){return (rgb<<8)|255;}
unsigned mix(unsigned a,unsigned b,int t){
    unsigned rb=((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)&0xff00ff00;
    unsigned g=((a&0xff00)*(256-t)+(b&0xff00)*t)&0xff0000;
    return (rb|g)>>8;
}
struct Letter{uint16_t ch,advance;byte pixels[32*28];};
vector<Letter> alphabet;
void initType(){
    if(!alphabet.empty())return;
    FILE *f=fopen("romfs:/he/type.dat","rb");
    if(!f)return;
    uint32_t n=0;
    if(fread(&n,4,1,f)==1 && n>0 && n<8192){
        alphabet.resize(n);
        if(fread(alphabet.data(),sizeof(Letter),n,f)!=n)alphabet.clear();
    }
    fclose(f);
}
const Letter* letter(uint32_t c){
    auto x=std::lower_bound(alphabet.begin(),alphabet.end(),c,[](const Letter &a,uint32_t b){return a.ch<b;});
    if(x!=alphabet.end() && x->ch==c)return &*x;
    return c=='?'?nullptr:letter('?');
}
using Text=std::basic_string<char16_t>;
Text decode(const string &s){
    Text output;
    for(size_t i=0;i<s.size();){
        uint32_t c=(unsigned char)s[i++];
        if(c>=128){
            int n=(c<224)?1:c<240?2:3;
            c &= n==1?31:n==2?15:7;
            for(int j=0;j<n && i<s.size();j++) c=(c<<6)|(s[i++]&63);
        }
        output+=(c<=0xffff?(char16_t)c:u'?');
    }
    return output;
}
float width(const Text &t,float size){
    int result=0;
    for(auto c:t){auto g=letter(c);if(g)result+=g->advance;}
    return result*size/1280.f;
}
struct Canvas{
    Sprite &s;
    explicit Canvas(Sprite &surf):s(surf){s.markDirty();}
    void pixel(int x,int y,unsigned col,int a=255){
        if(x<0 || x>=s.actualWidth || y<0 || y>=s.actualHeight || a<=0)return;
        uint32 &d=*((uint32*)s.getBasePtr(x,y));
        if(a>=255)d=color(col);
        else if(!(d&255))d=(col<<8)|a;
        else d=color(mix(d>>8,col,a));
    }
    void round(int x,int y,int w,int h,int radius,unsigned c,unsigned bottom=0){
        if(!bottom)bottom=c;
        radius=std::min(radius,std::min(w/2,h/2));
        for(int i=0;i<h;i++){
            int dy=std::max(0,radius-1-std::min(i,h-i-1));
            int margin=radius-(int)sqrtf((float)(radius*radius-dy*dy));
            unsigned line=mix(c,bottom,i*256/h);
            for(int j=margin;j<w-margin;j++)pixel(x+j,y+i,line);
        }
    }
    void label(const Text &text,float cx,int y,float size,int maxWidth,unsigned col,int align=0){
        Text visual;
        for(auto ch:text)if(ch>=0x590 && ch<0x600){
            visual=text;
            std::reverse(visual.begin(),visual.end());
            break;
        }
        float w=width(text,size);
        if(w>maxWidth){size*=maxWidth/w;w=maxWidth;}
        float x=cx-(align<0?0:align>0?w:w*.5f);
        float k=size/20.f;
        for(char16_t ch:visual.empty()?text:visual){
            auto g=letter(ch); if(!g)continue;
            if(ch!=32){
                float xx=x-3*k,yy=y-4*k;
                int right=ceilf(xx+27*k),end=ceilf(yy+31*k);
                for(int r=floorf(yy);r<=end;r++){
                    float gy=(r+.5f-yy)/k-.5f;
                    if(gy<0 || gy>=31)continue;
                    int iy=(int)gy;
                    int fy=(gy-iy)*256;
                    for(int q=floorf(xx);q<=right;q++){
                        float gx=(q+.5f-xx)/k-.5f;
                        if(gx<0 || gx>=27)continue;
                        int ix=(int)gx,fx=(gx-ix)*256;
                        const byte *p=&g->pixels[iy*28+ix];
                        int a=(p[0]*(256-fx)+p[1]*fx)*(256-fy)+(p[28]*(256-fx)+p[29]*fx)*fy;
                        pixel(q,r,col,a>>16);
                    }
                }
            }
            x+=g->advance*size/1280.f;
        }
    }
    void print(const string &txt,int cx,int y,float size,int maxWidth,unsigned col,int align=0){
        label(decode(txt),cx,y,size,maxWidth,col,align);
    }
    static size_t firstLine(const Text &t,int size,int maxWidth) {
        size_t n=t.size();
        if(width(t,size)>maxWidth){
            while(n>1 && width(t.substr(0,n),size)>maxWidth)n--;
            auto breaking=t.rfind(u' ',n);
            if(breaking!=Text::npos && breaking>0)n=breaking;
        }
        return n;
    }
    void titleText(const string &title){
        const Text full=decode(title);
        if(width(full,20)<=270){label(full,160,56,20,270,purple);return;}
        int size=17;
        while(size>12){
            size_t start=firstLine(full,size,270);
            while(start<full.size() && full[start]==u' ')++start;
            if(width(full.substr(start),size)<=270)break;
            --size;
        }
        wrapText(title,160,44+(17-size),size,270,purple,2);
    }
    int wrapText(const string &txt,int cx,int y,int size,int maxWidth,unsigned col,int lines){
        Text t=decode(txt);
        for(int l=0;l<lines && !t.empty();l++){
            size_t n=firstLine(t,size,maxWidth);
            Text row=t.substr(0,n);
            if(l==lines-1 && t.size()>n)row+=u"…";
            label(row,cx,y,size,maxWidth,col);y+=size+2;
            t.erase(0,n);
            while(!t.empty() && t[0]==u' ')t.erase(0,1);
        }
        return y;
    }
    void panel(){
        round(0,0,320,240,0,0xffdb44,0xffaa18);
        for(int y=3;y<240;y+=16)for(int x=5+y%32;x<320;x+=17)round(x,y,3,3,1,0xf6a027);
        round(9,11,302,220,17,0xc97919);
        round(9,7,302,220,17,white,0xffe6a3);
        round(12,10,296,214,15,cream,0xfff2ca);
    }
    void button(int x,int y,int w,int h,const string &txt,bool active=true,float size=15){
        int r=h/2;
        round(x,y+3,w,h,r,active?0x9a4f09:0xb98d78);
        round(x,y,w,h,r,active?0xffba23:0xecd4b0);
        round(x+2,y+2,w-4,h-4,r-2,active?0xfffb92:0xffffff,active?0xffcd1e:0xffebc8);
        round(x+7,y+3,w-14,2,1,active?0xfffcd3:0xffffff);
        print(txt,x+w/2,y+(h-(int)size)/2-2,size,w-12,active?honey:purple);
    }
    void arrow(int x,int y,int dir){
        round(x,y,41,34,16,0x4c2777,0x702e92);
        for(int i=0;i<9;i++)for(int j=0;j<=2*i;j++)pixel(x+20+dir*(5-i),y+17+j-i,0xffee8e);
    }
};
void readArt(Sprite &s,const char *name) {
    char path[96];snprintf(path,sizeof(path),"romfs:/he/%s.rgba",name);
    FILE* f=fopen(path,"rb");if(!f)return;
    size_t row=s.actualWidth*4;
    vector<byte> data(row*s.actualHeight);
    if(fread(data.data(),row,s.actualHeight,f)==s.actualHeight){
        for(int i=0;i<s.actualHeight;i++)memcpy(s.getBasePtr(0,i),&data[i*row],row);
        s.markDirty();
    }
    fclose(f);
}
struct Page {
    int group=-1; // -1 = shelf of series
    int selected=0;
    vector<int> art, entries;
    int count()const{return art.size();}
    void open(int g){
        group=g;art.clear();entries.clear();
        if(g<0){
            for(auto i:activeGroups){art.push_back(titles+i);entries.push_back(i);}
        }else for(size_t i=0;i<library.size();i++)if(library[i].group()==g){
            art.push_back(library[i].index);entries.push_back(i);
        }
        selected=wrap(g<0?lastGroup:lastGame[g],count());
    }
    void step(int d){
        selected=wrap(selected+d,count());
        if(group<0)lastGroup=selected;
        else lastGame[group]=selected;
    }
    const Item &item()const{return library[entries[selected]];}
    void panel(Canvas &b){
        b.panel();
        if(count()==0){
            b.print(tr(incomplete?MISSING:EMPTY),160,42,19,278,purple);
            b.print("SD:/ScummGames/",160,88,18,270,honey);
            b.wrapText(incomplete?tr(MISSING_HELP):"SD:/ScummGames/Pajama Sam/PAJAMA.HE0",160,115,12,270,plum,3);
            b.print(string("B  ")+tr(CLOSE),27,205,11,100,plum,-1);
            b.print(string("Y  ")+tr(SETTINGS),293,205,11,100,plum,1);
            b.button(91,161,138,33,string("X   ")+tr(SCAN));
            return;
        }
        string title,desc,sub;
        if(group<0){
            int serie=entries[selected];
            title=series[serie].name;
            int n=0;string names;
            for(const auto &it:library)if(it.group()==serie){
                string part=it.title;
                if(part.find(": ")!=string::npos)part=part.substr(part.find(": ")+2);
                if(n<3){if(n)names+="   ·   ";names+=part;}
                n++;
            }
            if(n>3)names+="    +"+num(n-3);
            desc=names;
            sub=string(tr(n==1?SINGULAR:GAMES))+"   "+num(n);
            if(incomplete)sub+="    ·    "+num(incomplete)+" !";
        }else{
            title=item().title;desc=item().blurb;
            sub=languageName(item().code);
        }
        b.round(21,19,278,23,11,0x542275,0x753a91);
        b.print(group<0?tr(PICK):series[group].name,33,22,13,214,white,-1);
        b.print(num(selected+1)+" / "+num(count()),286,22,13,53,0xffed81,1);
        b.titleText(title);
        b.print(sub,160,86,13,210,honey);
        b.round(29,107,262,1,0,0xf0cd8b);
        b.wrapText(desc,160,113,13,260,ink,3);
        if(count()>1){b.arrow(25,168,-1);b.arrow(254,168,1);}
        b.button(76,166,168,35,string("A   ")+tr(group<0?CHOOSE:PLAY),true,16);
        b.print(string("B  ")+tr(group<0?CLOSE:BACK),27,206,11,87,plum,-1);
        b.print(string("X  ")+tr(SCAN),160,206,11,76,plum);
        b.print(string("Y  ")+tr(SETTINGS),293,206,11,90,plum,1);
    }
};
struct Input {
    u32 pressed=0,held=0;
    touchPosition t={0,0};
    bool tap(int x,int y,int w,int h)const{return (pressed&KEY_TOUCH) && t.px>=x && t.px<x+w && t.py>=y && t.py<y+h;}
    bool key(u32 mask)const{return (pressed&mask)!=0;}
};
struct View{
    OSystem_3DS &os;
    Sprite background,badge,frame,shadow,action,board,splash;
    Sprite cache[cacheSize];
    int loaded[cacheSize],age[cacheSize]={},tick=0;
    int buttonCode=-1,buttonLang=-1;
    bool dirty=true,ready=false,playing=false,closing=false;
    u32 repeat=0;
    int startTouchX=-1,startTouchY=-1;
    explicit View(bool inGame):os(*dynamic_cast<OSystem_3DS*>(g_system)),playing(inGame){
        os.heCapture(true);
        initType();
        std::fill(loaded,loaded+cacheSize,-1);
        os.heCreate(board,320,240);
        board.setFilteringMode(false);
        if(!playing){
            os.heCreate(background,416,240);readArt(background,"top");
            os.heCreate(badge,37,37);readArt(badge,"he");
            os.heCreate(frame,126,196);readArt(frame,"frame");
            os.heCreate(shadow,122,190);readArt(shadow,"shadow");
            os.heCreate(action,128,40);
        }
    }
    ~View(){
        // Never free a texture while it is still referenced by an outstanding GPU queue.
        if(!os.sleeping){C3D_FrameBegin(0);C3D_FrameEnd(0);}
        os.heCapture(false);
    }
    void mark(){dirty=true;board.markDirty();}
    bool input(Input &i,bool repeatKeys=false){
        if(!aptMainLoop() || os.exiting){closing=true;return false;}
        if(os.sleeping){os.delayMillis(25);return true;}
        i.pressed=os.heInput(i.held,i.t);
        u32 clock=os.getMillis();
        u32 direction=i.held&(KEY_LEFT|KEY_RIGHT|KEY_UP|KEY_DOWN);
        if(repeatKeys && direction){
            if(i.pressed & direction)repeat=clock+390;
            else if(int32_t(clock-repeat)>=0){i.pressed|=direction;repeat=clock+118;}
        }else repeat=clock+350;
        if(i.pressed&KEY_TOUCH){startTouchX=i.t.px;startTouchY=i.t.py;}
        if(!(i.held&KEY_TOUCH) && startTouchX>=0){
            if(abs((int)i.t.px-startTouchX)>48 && abs((int)i.t.py-startTouchY)<50 && startTouchY<161)
                i.pressed |= i.t.px<startTouchX ? KEY_DRIGHT:KEY_DLEFT;
            startTouchX=-1;
        }
        return true;
    }
    void setAction(int word){
        if(buttonCode==word && buttonLang==language)return;
        buttonCode=word;buttonLang=language;action.clear();
        Canvas drawer(action);drawer.button(5,2,118,30,word<0?"…":tr(word),true,16);
        dirty=true;
    }
    int fetch(int id){
        for(int i=0;i<cacheSize;i++)if(loaded[i]==id){age[i]=++tick;return i;}
        int c=std::min_element(age,age+cacheSize)-age;
        if(!cache[c].getPixels())os.heCreate(cache[c],116,182);
        char name[16];snprintf(name,sizeof(name),"%02d",id);readArt(cache[c],name);
        loaded[c]=id;age[c]=++tick;dirty=true;
        return c;
    }
    struct Tile {int texture;float rx,ry,scale,focus,dist;};
    void draw(Page *page=nullptr,float progress=0.f,int actionText=-2){
        if(os.sleeping||os.exiting)return;
        Tile tiles[7];int n=0;
        if(page && page->count()>0){
            for(int j=-3;j<=3;j++){
                if(page->count()==1 && j!=0)continue;
                float relative=j-progress;
                if(fabsf(relative)>2.38f)continue;
                int index=wrap(page->selected+j,page->count());
                float focus=1.f-ease(fabsf(relative));
                float scale=.8f+.2f*focus;
                tiles[n++]={fetch(page->art[index]),200.f+relative*115.f,111.f-3.f*focus,scale,focus,fabsf(relative)};
            }
            // Farthest first. A stable five-tile sort never changes which card is
            // drawn on top while the carousel is between two positions.
            for(int j=1;j<n;j++)
                for(int k=j;k>0 && tiles[k].dist>tiles[k-1].dist;--k)
                    std::swap(tiles[k],tiles[k-1]);
            setAction(actionText!=-2?actionText:page->group<0?CHOOSE:PLAY);
        }
        if(dirty){
            C3D_FrameBegin(0);
            board.transfer();
            if(!playing){
                background.transfer();badge.transfer();frame.transfer();shadow.transfer();action.transfer();splash.transfer();
                for(int i=0;i<cacheSize;i++)if(loaded[i]>=0)cache[i].transfer();
            }
            C3D_FrameEnd(0);dirty=false;
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        // A paused game and the keyboard use the same single-pass view
        // as gameplay. Only the collection can produce a stereo pair.
        const bool pair=!playing && os._renderTargetRight && gfxIs3D();
        const float depth=pair && os.heDepth?limit(osGet3DSliderState()):0.f;
        if(playing){
            os.heDrawGame();
        }else for(int eye=0;eye<(pair?2:1);eye++){
            os.heBegin(true,eye!=0);
            float shift=(eye?1.f:-1.f)*depth;
            os.heDraw(background,-8+shift*5.5f,0);
            for(int j=0;j<n;j++){
                Tile &t=tiles[j];float x=t.rx+shift*(3.25f-2.7f*t.focus);
                float y=t.ry,k=t.scale;
                os.heDraw(shadow,x-61*k,y-93*k,k);
                if(t.focus>.01f){
                    float border=k*(.90f+.10f*t.focus);
                    os.heDraw(frame,x-63*border,y-96*border,border);
                }
                os.heDraw(cache[t.texture],x-58*k,y-91*k,k);
            }
            os.heDraw(badge,356,6);
            if(n)os.heDraw(action,136,198);
            else if(buttonCode!=-1){
                if(splash.getPixels())os.heDraw(splash,72+shift,26);
                os.heDraw(action,136,180);
            }
        }
        os.heBegin(false);
        os.heDraw(board,0,0);
        C3D_FrameEnd(0);ready=true;
    }
    void waitRelease(){
        for(int i=0;i<35 && !closing;i++){
            os.delayMillis(10);Input inputState;
            if(!input(inputState) || !(inputState.held&(KEY_A|KEY_B|KEY_TOUCH|KEY_START|KEY_Y|KEY_X)))break;
        }
    }
    bool discover(){
        if(!splash.getPixels()){
            os.heCreate(splash,256,144);readArt(splash,"splash");
        }
        setAction(SEARCHING);
        auto redraw=[this](int visited,int total){
            Canvas b(board);b.panel();
            b.print(tr(SEARCHING),160,52,19,267,purple);
            b.round(36,102,248,14,7,0xf0cd88);
            if(total>0 && visited)b.round(36,102,std::max(14,248*visited/total),14,7,0x8647b1,purple);
            b.print(string(tr(GAMES))+"   "+num((int)library.size()),160,130,16,268,honey);
            b.print("SD:/ScummGames/",160,179,12,277,plum);
            mark();draw();
        };
        redraw(0,0);
        bool success=scan(redraw);
        // Ignore button presses made while searching, so a held A cannot launch a game.
        waitRelease();return success;
    }
    void feedback(const string &message,Page *page=nullptr){
        Canvas b(board);b.panel();b.print("HUMONGOUS",160,58,18,267,purple);
        b.print("CLASSIC COLLECTION",160,79,12,263,honey);
        b.wrapText(message,160,121,16,268,ink,3);mark();
        if(!playing)setAction(page?STARTING:SEARCHING);
        draw(page,0,page?STARTING:SEARCHING);
    }
    bool confirm(int label, Page *page=nullptr){
        bool yes=false;
        for(;;){
            Canvas b(board);b.panel();b.wrapText(tr(label),160,63,18,267,purple,2);
            b.button(32,128,119,37,tr(NO),!yes);b.button(169,128,119,37,tr(YES),yes);mark();draw(page);
            for(;;){
                Input i;if(!input(i))return false;
                if(i.key(KEY_B|KEY_START)||i.tap(32,128,119,40))return false;
                if(i.key(KEY_A))return yes;
                if(i.tap(169,128,119,40))return true;
                if(i.key(KEY_LEFT|KEY_RIGHT)){yes=!yes;break;}
                os.delayMillis(12);
            }
        }
    }
};
void readPreferences(OSystem_3DS &os){
    u8 lang=1;
    if(R_FAILED(CFGU_GetSystemLanguage(&lang))||lang>=12)lang=1;
    systemLanguage=lang;
    ConfMan.registerDefault("he_drag",true);
    ConfMan.registerDefault("he_language",-1);
    ConfMan.registerDefault("he_stereo",true);
    setLang(ConfMan.getInt("he_language"));
    os.heDepth=ConfMan.getBool("he_stereo");
}
enum Setting {DISPLAY,MENU3D,SHOW,MAGNIFY,SCALEUP,BILINEAR,MUSVOL,SPKVOL,SFXVOL,SUBS,MENULANG,DRAGMODE,TSPEED,SOUNDSTATE,RESTOREALL,ALLSETTINGS};
const int labels[]={SCREEN,DEPTH,CURSOR,SNAP,STRETCH,FILTER,MUSIC,SPEECH,EFFECTS,SUBTITLES,LANGUAGE,DRAG,TYPE_SPEED,SOUND,RESET};
const char *const keys[]={"3ds_screen","he_stereo","3ds_showcursor","3ds_snaptoborder","3ds_stretchtofit","filtering","music_volume","speech_volume","sfx_volume","subtitles","he_language","he_drag","talkspeed",nullptr,nullptr};
string valueFor(int n){
    if(n==SOUNDSTATE)return dynamic_cast<OSystem_3DS*>(g_system)->heHasAudio ? "DSP  OK" : "DSP  –";
    if(n==RESTOREALL)return tr(DEFAULTS);
    if(n==TSPEED)return num((ConfMan.getInt(keys[n])*9+127)/255)+" / 9";
    if(n==DISPLAY)return tr(TOP+wrap(ConfMan.getInt(keys[n])-kScreenTop,3));
    if(n>=MUSVOL && n<=SFXVOL)return num((ConfMan.getInt(keys[n])*100+128)/256)+"%";
    if(n==MENULANG){int v=ConfMan.getInt(keys[n]);return v<0||v>=12?tr(AUTO):uiName[v];}
    return tr(ConfMan.getBool(keys[n])?ON:OFF);
}
void change(View &v,int n,int d,Page *page){
    if(n==SOUNDSTATE)return;
    if(n==RESTOREALL){
        if(!v.confirm(RESTORE,page))return;
        for(int i=0;i<SOUNDSTATE;i++)if(ConfMan.hasKey(keys[i],app))ConfMan.removeKey(keys[i],app);
        setLang(-1);v.os.heDepth=true;
        v.os.setFeatureState(OSystem::kFeatureFilteringMode,true);
        if(ConfMan.getActiveDomain()){
            auto active=ConfMan.getActiveDomainName();
            for(auto k:{"talkspeed","subtitles"})if(ConfMan.hasKey(k,active))ConfMan.removeKey(k,active);
        }
        return;
    }
    const char *key=keys[n];
    if(n==TSPEED) {
        int step=(ConfMan.getInt(key)*9+127)/255;
        ConfMan.setInt(key,std::max(0,std::min(9,step+d))*255/9,app);
    }else if(n==DISPLAY)ConfMan.setInt(key,kScreenTop+wrap(ConfMan.getInt(key)-kScreenTop+d,3),app);
    else if(n>=MUSVOL && n<=SFXVOL){
        int a=ConfMan.getInt(key);
        ConfMan.setInt(key,std::max(0,std::min(256,a+d*16)),app);
    }else if(n==MENULANG){
        int l=wrap(ConfMan.getInt(key)+1+d,13)-1;ConfMan.setInt(key,l,app);setLang(l);
    }else ConfMan.setBool(key,!ConfMan.getBool(key),app);
    if(n==SUBS || n==TSPEED){
        // SCUMM may have stored a separate value in a target on exit.
        if(ConfMan.getActiveDomain())ConfMan.set(key,ConfMan.get(key,app),ConfMan.getActiveDomainName());
    }
    v.os.heDepth=ConfMan.getBool("he_stereo");
    if(n==BILINEAR)v.os.setFeatureState(OSystem::kFeatureFilteringMode,ConfMan.getBool(key));
}
void settings(View &v,Page *page=nullptr){
    int selected=0;
    bool done=false;
    while(!done){
        int begin=selected/5*5;
        int end=std::min(begin+5,(int)ALLSETTINGS);
        Canvas b(v.board);b.panel();
        if(selected==SOUNDSTATE && !v.os.heHasAudio)b.print("SD:/3ds/dspfirm.cdc",30,18,15,212,purple,-1);
        else b.print(tr(SETTINGS),30,16,18,196,purple,-1);
        b.print(num(1+begin/5)+" / 3",289,19,13,58,honey,1);
        for(int j=begin;j<end;j++){
            int y=43+29*(j-begin);
            bool active=j==selected;
            b.round(22,y,276,26,10,active?0x60308c:0xffe6a3);
            b.print(tr(labels[j]),31,y+4,13,139,active?white:ink,-1);
            if(j<SOUNDSTATE)b.print("<",176,y+4,13,14,active?0xffef76:plum);
            b.print(valueFor(j),231,y+4,13,91,active?0xffef76:honey);
            if(j<SOUNDSTATE)b.print(">",286,y+4,13,14,active?0xffef76:plum);
        }
        b.button(24,190,103,25,string("B  ")+tr(BACK),true,12);
        b.button(151,190,145,25,"L    /    R",false,12);
        v.mark();v.draw(page);
        for(;;){
            Input i;if(!v.input(i,true)){done=true;break;}
            if(i.key(KEY_B|KEY_START|KEY_Y)||i.tap(19,186,115,35)){done=true;break;}
            if(i.key(KEY_UP|KEY_DOWN)){selected=wrap(selected+(i.key(KEY_UP)?-1:1),ALLSETTINGS);break;}
            if(i.key(KEY_R|KEY_L)||i.tap(150,185,146,37)){selected=wrap(begin/5+(i.key(KEY_L)||i.tap(150,185,73,37)?-1:1),3)*5;break;}
            if(i.tap(20,43,280,(end-begin)*29)){selected=begin+(i.t.py-43)/29;change(v,selected,i.t.px<206?-1:1,page);break;}
            if(i.key(KEY_LEFT|KEY_RIGHT|KEY_A)){change(v,selected,i.key(KEY_LEFT)?-1:1,page);break;}
            v.os.delayMillis(12);
        }
    }
    ConfMan.flushToDisk();
    v.waitRelease();
}
void keypress(Common::KeyCode code,uint16_t ascii){
    Common::Event e;e.type=Common::EVENT_KEYDOWN;e.kbd=Common::KeyState(code,ascii);
    g_system->getEventManager()->pushEvent(e);
    e.type=Common::EVENT_KEYUP;g_system->getEventManager()->pushEvent(e);
}
} // anonymous namespace
#include "keyboard.inc"
bool heLaunch(){
    clearTyping();
    GUI::GuiManager::instance()._launched=true;
    auto &os=*dynamic_cast<OSystem_3DS*>(g_system);
    readPreferences(os);
    // A previous game may have left a transfer queued. Wait before
    // changing how the LCD presents the next collection frame.
    if(os._renderTargetRight && !gfxIs3D()){
        C3D_FrameBegin(0);C3D_FrameEnd(0);
        gfxSet3D(true);
    }
    Page page;
    bool started=false;
    {
        View view(false);
        if(library.empty()){
            if(!view.discover())return false;
        }
        page.open(-1);
        HECarousel motion;
        uint32_t lastPaint=0;float last3D=-1;
        bool refresh=true,again=true,accept=false;
        while(again && !view.closing){
            Input i;if(!view.input(i))break;
            if(os.sleeping)continue;
            uint32_t now=os.getMillis();
            int held=(i.held&(KEY_RIGHT|KEY_R))?1:(i.held&(KEY_LEFT|KEY_L))?-1:0;
            if(i.key(KEY_B) || i.tap(10,205,94,32)){
                motion.reset();accept=false;
                if(page.group>=0)page.open(-1);
                else if(view.confirm(EXIT_ASK,&page))break;
                refresh=true;
            }else if(i.key(KEY_Y|KEY_START) || i.tap(214,205,103,34)){
                motion.reset();accept=false;settings(view,&page);refresh=true;
            }else if(i.key(KEY_X) || i.tap(110,205,100,34) || (!page.count() && (i.key(KEY_A)||i.tap(88,158,145,44)))){
                if(!view.discover())break;
                page.open(-1);motion.reset();accept=false;refresh=true;
            }else if(page.count()){
                int arrow=i.key(KEY_RIGHT|KEY_R)?1:i.key(KEY_LEFT|KEY_L)?-1:0;
                // The touchscreen arrows and D-pad always advance toward the indicated tile.
                if(i.tap(15,159,57,46))arrow=-1;
                if(i.tap(248,159,61,46))arrow=1;
                if(i.key(KEY_A)||i.tap(72,159,176,46))accept=true;
                if(page.count()>1)motion.press(arrow,held,now,accept);
                if(accept && !motion.direction){
                    accept=false;
                    if(page.group<0){
                        page.open(page.entries[page.selected]);
                        refresh=true;
                    }else{
                        view.feedback(page.item().title,&page);
                        ConfMan.setBool("gui_return_to_launcher_at_exit",true,app);
                        ConfMan.setBool("confirm_exit",false,app);
                        ConfMan.setActiveDomain(page.item().domain);
                        for(auto k:{"subtitles","talkspeed"})if(ConfMan.hasKey(k,app))
                            ConfMan.set(k,ConfMan.get(k,app),page.item().domain);
                        ConfMan.flushToDisk();
                        started=true;break;
                    }
                }
            }
            int step;
            float phase=motion.advance(now,held,accept,step);
            if(step){page.step(step);refresh=true;}
            if(refresh){
                Canvas b(view.board);page.panel(b);view.mark();
                if(!page.count())view.setAction(SCAN);
            }
            float level=os._renderTargetRight && os.heDepth?osGet3DSliderState():0.f;
            if(refresh || motion.direction || fabsf(level-last3D)>.004f || now-lastPaint>250){
                view.draw(&page,phase);lastPaint=now;last3D=level;
            }
            else os.delayMillis(13);
            refresh=false;
        }
        view.waitRelease();
    }
    if(started){
        // View has drained its last stereo frame. Keep the right target
        // allocated so returning to the collection does not fragment VRAM.
        if(gfxIs3D())gfxSet3D(false);
        os.applyBackendSettings();
    }
    return started;
}
// HE saves belong to the game scripts. A translated edition can have
// different keys even when the console and launcher are in another language.
enum class NativeSave { Standard, DutchBR, LowerLeft };
NativeSave saveRoute(){
    const auto &game=ConfMan.get("gameid");
    if(game.equalsIgnoreCase("pajama3") || game.equalsIgnoreCase("puttcircus") || game.equalsIgnoreCase("puttrace") || game.equalsIgnoreCase("freddicove"))
        return NativeSave::LowerLeft;
    if(ConfMan.get("language").equalsIgnoreCase("nl") &&
       (game.equalsIgnoreCase("puttzoo") || game.equalsIgnoreCase("spyfox")))
        return NativeSave::DutchBR;
    return NativeSave::Standard;
}
// Show where to tap instead of injecting clicks into an unknown scene.
// Never choose a slot or manufacture a save while a game script is running.
bool saveDirections(View &view,bool load){
    view.waitRelease();
    Canvas b(view.board);b.panel();
    b.print(tr(load?LOAD:SAVE),160,19,19,270,purple);
    b.round(31,56,107,84,8,purple);
    b.round(35,60,99,76,5,0x443393,0x795abe);
    b.round(36,111,97,23,2,0x443393);
    b.round(38,114,19,19,9,0xffd12a);
    b.round(43,119,9,9,4,0xffffff);
    b.arrow(141,82,1);
    b.print("1   MENU",84,148,13,121,plum);
    b.print(string("2   ")+tr(load?LOAD:SAVE),238,148,13,121,plum);
    b.button(187,58,104,31,tr(SAVE),!load,13);
    b.button(187,100,104,31,tr(LOAD),load,13);
    b.button(42,178,236,34,string("A   ")+tr(RESUME),true,14);
    view.mark();view.draw();
    while(!view.closing){
        Input i;if(!view.input(i,true))return false;
        if(i.key(KEY_A|KEY_B|KEY_START) || i.tap(30,169,260,49))return true;
        view.os.delayMillis(12);
    }
    return false;
}

void hePause(Engine &engine){
    const NativeSave route=saveRoute();
    int selected=0,op=-1;
    {
        View view(true);
        view.waitRelease();
        const int menu[]={RESUME,SETTINGS,SAVE,LOAD,KEYBOARD,COLLECTION};
        bool exit=false;
        while(!exit && !view.closing){
            Canvas b(view.board);b.panel();
            b.print(tr(PAUSED),160,14,20,274,purple);
            for(const auto &item:library)if(item.domain==ConfMan.getActiveDomainName()){
                b.print(item.title,160,40,13,271,honey);break;
            }
            for(int j=0;j<6;j++){
                int x=22+142*(j%2),y=66+43*(j/2);
                b.button(x,y,134,34,tr(menu[j]),j==selected,14);
            }
            b.print(string("B  ")+tr(RESUME),160,198,13,266,plum);
            view.mark();view.draw();
            for(;;){
                Input i;if(!view.input(i,true)){exit=true;op=-2;break;}
                if(i.key(KEY_B|KEY_START) || i.tap(30,189,260,36)){exit=true;break;}
                if(i.key(KEY_UP|KEY_DOWN)){selected=wrap(selected+(i.key(KEY_UP)?-2:2),6);break;}
                if(i.key(KEY_LEFT|KEY_RIGHT)){selected^=1;break;}
                bool hit=i.key(KEY_A);
                for(int j=0;j<6;j++)if(i.tap(22+142*(j%2),66+43*(j/2),134,38)){selected=j;hit=true;}
                if(hit){
                    if(selected==1)settings(view);
                    else if((selected==2 || selected==3) && route==NativeSave::LowerLeft){
                        if(!saveDirections(view,selected==3))op=-2;
                        exit=true;
                    }
                    else if(selected!=5 || view.confirm(LEAVE)){op=selected;exit=true;}
                    break;
                }
                view.os.delayMillis(12);
            }
        }
        view.waitRelease();
    }
    Common::Event e;
    switch(op){
    // Use the game's own script hotkeys for HE (ScummVM issue 3210).
    case 2:
        if(route==NativeSave::DutchBR)keypress(Common::KEYCODE_b,'b');
        else keypress(Common::KEYCODE_s,'s');
        break;
    case 3:
        if(route==NativeSave::DutchBR)keypress(Common::KEYCODE_r,'r');
        else keypress(Common::KEYCODE_l,'l');
        break;
    case 4:e.type=Common::EVENT_VIRTUAL_KEYBOARD;g_system->getEventManager()->pushEvent(e);break;
    case 5:e.type=Common::EVENT_RETURN_TO_LAUNCHER;g_system->getEventManager()->pushEvent(e);break;
    case -2:e.type=Common::EVENT_QUIT;g_system->getEventManager()->pushEvent(e);break;
    default:break;
    }
}
} // N3DS
