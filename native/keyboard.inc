// Touch-screen keyboard for names, save slots and HE command keys.
// Deliver one pair per engine step. A batch of characters in one poll would
// leave only the last character in the SCUMM key latch.
namespace {
struct PendingKey {Common::KeyState key;string name;};
vector<PendingKey> buffered;
size_t atKey=0;
uint32_t dueAt=0;
bool releaseKey=false;
void clearTyping(){
    buffered.clear();atKey=0;releaseKey=false;dueAt=0;
}
struct KeyTile {
    int x,y,w;
    string name;
    int action;
};
}
bool heNextKey(Common::Event &event){
    if(atKey>=buffered.size())return false;
    uint32_t now=g_system->getMillis();
    if(dueAt && int32_t(now-dueAt)<0)return false;
    event.type=releaseKey?Common::EVENT_KEYUP:Common::EVENT_KEYDOWN;
    event.kbd=buffered[atKey].key;
    if(releaseKey)++atKey;
    dueAt=now+(releaseKey?72:31);
    releaseKey=!releaseKey;
    if(atKey==buffered.size())clearTyping();
    return true;
}
void heKeyboard(){
    View v(true);
    v.waitRelease();
    int selected=10;
    bool upper=false,special=false;
    vector<PendingKey> keys;
    enum {SHIFT=900,ALT,BACKKEY,OK,CANCEL};
    while(!v.closing){
        Canvas b(v.board);
        b.panel();
        b.round(18,15,284,28,12,purple,plum);
        string line;
        for(auto &k:keys)line+=k.name;
        if(!line.empty())b.print(line+"_",27,20,14,266,white,-1);
        else b.print(tr(KEYBOARD),160,20,15,270,white);
        const char *normal[]={"1234567890","qwertyuiop","asdfghjkl'","zxcvbnm,.-"};
        const char *symbols[]={"!@#$%^&*()","<>?+[]{}/=",":;~_|\"\\`!?","0123456789"};
        vector<KeyTile> tiles;
        for(int r=0;r<4;r++)for(int col=0;col<10;col++){
            int c=(special?symbols:normal)[r][col];
            if(upper && c>='a' && c<='z')c-=32;
            tiles.push_back({17+29*col,49+28*r,26,string(1,char(c)),c});
        }
        tiles.push_back({17,161,52,upper?"ABC":"abc",SHIFT});
        tiles.push_back({72,161,45,special?"abc":"#+=",ALT});
        tiles.push_back({120,161,97,tr(SPACE),32});
        tiles.push_back({220,161,38,"<-",BACKKEY});
        tiles.push_back({261,161,42,"Enter",13});
        tiles.push_back({17,190,43,"Esc",27});
        tiles.push_back({64,190,37,"Tab",9});
        tiles.push_back({104,190,40,"F1",Common::KEYCODE_F1});
        tiles.push_back({147,190,40,"F5",Common::KEYCODE_F5});
        tiles.push_back({190,190,113,tr(DONE),OK});
        for(int k=0;k<int(tiles.size());k++){
            const auto &t=tiles[k];
            bool active=k==selected;
            b.round(t.x,t.y+2,t.w,23,7,active?0x441159:0xcaa569);
            b.round(t.x,t.y,t.w,23,7,active?0x803dab:k==49?0xffef6a:0xffffff,
                    active?purple:k==49?0xffc028:0xffe8b3);
            b.print(t.name,t.x+t.w/2,t.y+3,14,t.w-3,active?white:ink);
        }
        v.mark();v.draw();
        int action=0;
        for(;;){
            Input i;if(!v.input(i,true))return;
            if(i.key(KEY_B|KEY_SELECT))return;
            if(i.key(KEY_START))action=OK;
            else if(i.key(KEY_Y))action=SHIFT;
            else if(i.key(KEY_X))action=BACKKEY;
            else if(i.key(KEY_A))action=tiles[selected].action;
            else if(i.key(KEY_LEFT|KEY_RIGHT)){
                int a=selected<40?10:5;
                selected=selected/a*a+wrap(selected%a+(i.key(KEY_RIGHT)?1:-1),a);break;
            }else if(i.key(KEY_UP|KEY_DOWN)){
                int r=selected<40?selected/10:4+(selected-40)/5;
                int dest=wrap(r+(i.key(KEY_DOWN)?1:-1),6);
                int pos=tiles[selected].x+tiles[selected].w/2;
                int d=500;
                for(int j=0;j<int(tiles.size());j++){
                    if((j<40?j/10:4+(j-40)/5)!=dest)continue;
                    int delta=abs(pos-tiles[j].x-tiles[j].w/2);
                    if(delta<d){d=delta;selected=j;}
                }break;
            }else{
                for(int j=0;j<int(tiles.size());j++){
                    auto &t=tiles[j];
                    if(i.tap(t.x-1,t.y-1,t.w+3,28)){action=t.action;selected=j;break;}
                }
            }
            if(action)break;
            v.os.delayMillis(12);
        }
        if(!action)continue;
        if(action==SHIFT){upper=!upper;continue;}
        if(action==ALT){special=!special;continue;}
        if(action==BACKKEY && !keys.empty()){keys.pop_back();continue;}
        if(action==OK){v.waitRelease();break;}
        if(action==BACKKEY)action=8;
        if(keys.size()>=48)continue;
        bool cap=action>='A' && action<='Z';
        int ascii=action>=Common::KEYCODE_F1?int(Common::ASCII_F1)+action-int(Common::KEYCODE_F1):action;
        string text=ascii==13?" [Enter]":ascii==27?" [Esc]":ascii==8?" <-":ascii==9?" [Tab]":ascii>=128?" [F"+num(action-Common::KEYCODE_F1+1)+"]":string(1,char(ascii));
        keys.push_back({Common::KeyState(Common::KeyCode(cap?action+32:action),uint16_t(ascii),cap?Common::KBD_SHIFT:0),text});
    }
    if(!v.closing){clearTyping();buffered.swap(keys);}
}
