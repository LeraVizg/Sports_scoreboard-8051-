#include <8051.h>

__sbit __at (0xB0) S1;
__sbit __at (0xB1) S2;
__sbit __at (0xB2) S3;
__sbit __at (0xB5) S4;
__sbit __at (0x91) S5;
__sbit __at (0x92) S6;
__sbit __at (0x93) S7;
__sbit __at (0x94) S8;
__sbit __at (0x95) S9;

__sbit __at (0xB3) UP1;
__sbit __at (0xB4) DOWN1;
__sbit __at (0xB6) UP2;
__sbit __at (0xB7) DOWN2;
__sbit __at (0x90) RESET_BTN;
__sbit __at (0x96) PAUSE_BTN;
__sbit __at (0x87) DP_TIMER;

static const unsigned char seg[10] =
{0xC0,0xF9,0xA4,0xB0,0x99,0x92,0x82,0xF8,0x80,0x90};

#define DB_TICKS 1
#define MUX_STEPS 8

volatile unsigned char v1=0, v2=0;
volatile unsigned char rounds=1, mm=3, ss=0;
volatile unsigned char mux=0;
volatile unsigned int tick_cnt=0;
volatile __bit paused=0;

static void all_off(void){ S1=0;S2=0;S3=0;S4=0;S5=0;S6=0;S7=0;S8=0;S9=0; }

void timer0_isr(void) __interrupt (1){
    TH0=0xFE; TL0=0x0C;
    if(++tick_cnt>=2000){
        tick_cnt=0;
        if(!paused){
            if(!(rounds==3 && mm==0 && ss==0)){
                if(ss>0) ss--;
                else{
                    if(mm>0){ mm--; ss=59; }
                    else{
                        if(rounds<3){ rounds++; mm=3; ss=0; }
                    }
                }
            }
        }
    }
    P0 = (seg[rounds] & 0x7F);
    all_off();
    switch(mux){
        case 0:  P2=seg[v1/10]; S1=1; break;
        case 1:  P2=seg[v1%10]; S2=1; break;
        case 2:  P2=seg[v2/10]; S3=1; break;
        case 3:  P2=seg[v2%10]; S4=1; break;
        case 4:  P2=seg[mm/10]; S6=1; break;
        case 5:  P2=seg[mm%10]; S7=1; break;
        case 6:  P2=seg[ss/10]; S8=1; break;
        case 7:  P2=seg[ss%10]; S9=1; break;
    }
    mux++; if(mux>=MUX_STEPS) mux=0;
}

static void init(void){
    P0=0xFF;
    P2=0xFF;
    S1=S2=S3=S4=S5=S6=S7=S8=S9=0;
    TMOD=(TMOD&0xF0)|0x01;
    TH0=0xFE; TL0=0x0C;
    ET0=1; EA=1; TR0=1;
    P1|=0x7F;
    DP_TIMER = 0;
}

void main(void){
    unsigned char u1=0,d1=0,u2=0,d2=0,r_cnt=0,p_cnt=0;
    __bit uh1=0,dh1=0,uh2=0,dh2=0,r_hold=0,p_hold=0;
    __bit evu1=0,evd1=0,evu2=0,evd2=0,r_evt=0,p_evt=0;

    init();

    while(1){
        if(UP1==0){ if(u1<DB_TICKS) u1++; else if(!uh1){ evu1=1; uh1=1; } } else { u1=0; uh1=0; }
        if(DOWN1==0){ if(d1<DB_TICKS) d1++; else if(!dh1){ evd1=1; dh1=1; } } else { d1=0; dh1=0; }
        if(UP2==0){ if(u2<DB_TICKS) u2++; else if(!uh2){ evu2=1; uh2=1; } } else { u2=0; uh2=0; }
        if(DOWN2==0){ if(d2<DB_TICKS) d2++; else if(!dh2){ evd2=1; dh2=1; } } else { d2=0; dh2=0; }
        if(RESET_BTN==0){ if(r_cnt<DB_TICKS) r_cnt++; else if(!r_hold){ r_evt=1; r_hold=1; } } else { r_cnt=0; r_hold=0; }
        if(PAUSE_BTN==0){ if(p_cnt<DB_TICKS) p_cnt++; else if(!p_hold){ p_evt=1; p_hold=1; } } else { p_cnt=0; p_hold=0; }

        if(evu1){ unsigned char nv=v1+1; if(nv>=100) nv=0; v1=nv; evu1=0; }
        if(evd1){ if(v1>0) v1--; evd1=0; }
        if(evu2){ unsigned char nv=v2+1; if(nv>=100) nv=0; v2=nv; evu2=0; }
        if(evd2){ if(v2>0) v2--; evd2=0; }
        if(r_evt){ v1=0; v2=0; rounds=1; mm=3; ss=0; r_evt=0; }
        if(p_evt){ paused=!paused; p_evt=0; }
    }
}
