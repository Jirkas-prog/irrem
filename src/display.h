#pragma once
#include <TFT_eSPI.h>
#include <cstring>
#include <cstdio>

namespace lcdText {
// UTF-8 is decoded only for rendering; stored names and MQTT payloads stay intact.
inline unsigned next(const char *&p) {
    unsigned c=static_cast<unsigned char>(*p++);
    if(c<128)return c;
    unsigned extra=c>=0xf0?3:c>=0xe0?2:c>=0xc2?1:0;
    if(!extra)return '?';
    unsigned value=c & (0x7f >> (extra+1));
    for(unsigned i=0;i<extra;i++) {
        unsigned b=static_cast<unsigned char>(*p);
        if((b&0xc0)!=0x80)return '?';
        value=(value<<6)|(b&63);++p;
    }
    return value;
}
inline void clip(char *s,unsigned cells) {
    const char *p=s;
    while(*p && cells--)next(p);
    s[p-s]=0;
}
// Accents occupy two spare pixels above the built-in 5x7 ASCII font.
// Original tiny accent shapes, no external font or extra framebuffer required.
inline char base(unsigned c,unsigned &accent) {
    const unsigned codes[]={0x00e1,0x010d,0x010f,0x00e9,0x011b,0x00ed,0x0148,0x00f3,0x0159,0x0161,0x0165,0x00fa,0x016f,0x00fd,0x017e,
                            0x00c1,0x010c,0x010e,0x00c9,0x011a,0x00cd,0x0147,0x00d3,0x0158,0x0160,0x0164,0x00da,0x016e,0x00dd,0x017d};
    const char letters[]="acdeeinorstuuyzACDEEINORSTUUYZ";
    const unsigned accents[]={1,2,2,1,2,1,2,1,2,2,2,1,3,1,2};
    accent=0;
    if(c>=32 && c<127)return static_cast<char>(c);
    for(unsigned i=0;i<30;i++)if(c==codes[i]){accent=accents[i%15];return letters[i];}
    return '?';
}
}

// One small row buffer (9.6 kB), reused for every change. The LCD never sees
// the erase/text drawing in progress, and unchanged rows generate no SPI traffic.
class StatusDisplay {
public:
    static constexpr unsigned Rows=10, Columns=128, VisibleColumns=39;
    using Lines=char[Rows][Columns];
    explicit StatusDisplay(TFT_eSPI &lcd): row(&lcd) {}
    bool begin() {
        row.setColorDepth(16);
        ready=row.createSprite(240,20)!=nullptr;
        row.setTextSize(1); row.setTextWrap(false);
        return ready;
    }
    static void compose(Lines &lines,const char *language,const char *version,bool connected,const char *ssid,
        const char *ip,bool mqttEnabled,bool mqtt,bool timeReady,bool learn,bool active,const char *button,
        const char *hostname,const char *ap) {
        const bool en=!strcmp(language,"en");
        memset(lines,0,sizeof(Lines));
        snprintf(lines[0],Columns,"IRrem %s",version);
        snprintf(lines[1],Columns,"Wi-Fi: %s",connected?ssid:*ssid?(en?"Connecting...":"Připojuji..."):(en?"Set up on web":"Nastavte na webu"));
        snprintf(lines[2],Columns,"IP: %s",ip);
        snprintf(lines[3],Columns,"MQTT: %s  NTP: %s",mqtt?"OK":!mqttEnabled?(en?"OFF":"VYPNUTO"):(en?"WAIT":"ČEKÁM"),timeReady?"OK":(en?"WAIT":"ČEKÁM"));
        snprintf(lines[4],Columns,"IR: %s",learn?(en?"LEARNING":"UČENÍ"):active?(en?"RECEIVING":"PŘÍJEM"):(en?"IDLE":"KLID"));
        snprintf(lines[5],Columns,"%s: %s",en?"Button":"Tlačítko",button);
        snprintf(lines[6],Columns,"%s.local",hostname);
        if(*ap) {
            snprintf(lines[7],Columns,"AP: %s",ap);
            snprintf(lines[8],Columns,"%s",en?"Open network - no password":"Otevřená síť - bez hesla");
            snprintf(lines[9],Columns,"Web: 192.168.4.1");
        }
        for(unsigned i=0;i<Rows;i++)lcdText::clip(lines[i],i?VisibleColumns:20);
    }
    void draw(const Lines &lines) {
        if(!ready) return;
        for(unsigned i=0;i<Rows;++i) {
            if(drawn && !strcmp(previous[i],lines[i])) continue;
            row.fillSprite(0x0863);
            row.setTextColor(i==0 ? 0x97F2 : TFT_WHITE,0x0863);
            if(i==0) {
                row.setCursor(4,2,2);row.print(lines[i]);
            } else {
                const char *p=lines[i];
                for(unsigned cell=0;*p && cell<VisibleColumns;cell++) {
                    unsigned accent;const char letter=lcdText::base(lcdText::next(p),accent);
                    const int x=4+cell*6;
                    row.setCursor(x,3,1);char text[]={letter,0};row.print(text);
                    if(accent) {
                        if(letter=='i')row.fillRect(x,3,5,1,0x0863);
                        if(accent==1){row.drawPixel(x+3,0,TFT_WHITE);row.drawPixel(x+2,1,TFT_WHITE);}
                        if(accent==2){row.drawPixel(x+1,0,TFT_WHITE);row.drawPixel(x+3,0,TFT_WHITE);row.drawPixel(x+2,1,TFT_WHITE);}
                        if(accent==3){row.drawPixel(x+2,0,TFT_WHITE);row.drawPixel(x+1,1,TFT_WHITE);row.drawPixel(x+3,1,TFT_WHITE);row.drawPixel(x+2,2,TFT_WHITE);}
                    }
                }
            }
            row.pushSprite(0,i==0 ? 0 : 20+(i-1)*12,0,0,240,i==0 ? 20 : 12);
            memcpy(previous[i],lines[i],Columns);
        }
        drawn=true;
    }
private:
    TFT_eSprite row;
    Lines previous{};
    bool ready=false,drawn=false;
};
