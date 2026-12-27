#ifndef HECOLLECTION_CAROUSEL_H
#define HECOLLECTION_CAROUSEL_H
#include <stdint.h>
namespace N3DS {
// A tap always selects exactly one item. Keep the desktop preview's short
// first-tap pause, then coast through the wrapped list at constant speed.
// Direction changes queue a single next step. Carry excess milliseconds over
// each boundary so storage reads and the double-screen UI don't reset phase.
struct HECarousel {
    int direction=0, pending=0;
    uint32_t t0=0, repeat=0;
    bool cruising=false,launching=false;
    float braking=1.f;
    void reset(){*this=HECarousel();}
    void arm(int dir,uint32_t now,bool autoRepeat){
        direction=dir; t0=now; cruising=launching=autoRepeat; braking=1.f;
    }
    void press(int arrow,int held,uint32_t now,bool accepting){
        if(accepting){pending=0;return;}
        if(arrow){
            repeat=now+310;
            if(direction)pending=arrow;
            else arm(arrow,now,false);
        }else if(!direction && held && int32_t(now-repeat)>=0)arm(held,now,true);
    }
    // Return a signed tile offset, and exactly one index update when crossing a boundary.
    float advance(uint32_t now,int held,bool accepting,int &step){
        step=0;
        if(!direction)return 0.f;
        const uint32_t interval=cruising?207:219;
        uint32_t dt=now-t0;
        bool keep=cruising && !pending && !accepting && held==direction && braking==1.f;
        if(dt>=interval){
            step=direction;
            if(keep){
                launching=false;
                dt-=interval;
                if(dt>=interval)dt=0; // the console may have been suspended
                t0=now-dt;
            }else{
                int next=accepting?0:pending;
                reset();
                if(next){arm(next,now,false);repeat=now+310;}
                else repeat=now+91;
                return 0.f;
            }
        }
        float p=dt/(float)interval;
        if(!cruising)return direction*p*p*(3.f-2.f*p);
        float offset=launching?p*p*(2.f-p):p;
        if(!keep && braking==1.f)braking=offset;
        if(braking<1.f){
            // Preserve velocity when the button is released, then ease to rest.
            float u=(offset-braking)/(1.f-braking);
            offset=braking+(1.f-braking)*u*(1.f+u*(1.f-u));
        }
        return direction*offset;
    }
};
}
#endif
