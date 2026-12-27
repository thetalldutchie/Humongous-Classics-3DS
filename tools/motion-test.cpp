#include <initializer_list>
#include "../native/carousel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
    using namespace N3DS;
    for(int count=2;count<=56;count++)for(int dir:{-1,1})for(int tick:{8,13,16,17,26,32}){
        HECarousel sc;
        int idx=count-1, pos=0,step=0;
        double prev=0;
        for(unsigned t=0;t<31020;t+=tick){
            int held=t<30000?dir:0;
            sc.press(t==0?dir:0,held,t,false);
            float offset=sc.advance(t,held,false,step);
            assert(fabs(offset)<=1.00001);
            idx=(idx+step+count)%count;pos+=step;
            assert(idx==((count-1+pos)%count+count)%count);
            double distance=(pos+offset)*dir;
            assert(distance-prev >= -1e-5 && distance-prev<.32);
            prev=distance;
        }
        assert(!sc.direction && pos*dir>=140);
    }
    for(unsigned t=0;t<290;t++){
        HECarousel s;int pos=0,step;
        for(unsigned p=0;p<600;p+=5){
            s.press(!p?1:0,p<t?1:0,p,false);s.advance(p,p<t?1:0,false,step);pos+=step;
        }
        assert(pos==1 && !s.direction);
    }
    puts("Smooth virtual loop, 2 to 56 entries, both directions, 6 frame intervals. Tap and hold passed.");
}
