#define _CRT_SECURE_NO_WARNINGS
#include "../src/display.h"
#include "../src/model.h"
#include <iostream>
#include <memory>
static void storage() {
    auto old=std::unique_ptr<control::StoreV3>(new control::StoreV3);
    control::defaults(old->catalog);
    old->catalog.count=1;auto &b=old->catalog.items[0];b.id=old->catalog.nextId++;
    strcpy(b.name,"Žluťoučký kůň");strcpy(b.signal.key,"NEC:32:0000000000000001");b.single=1;
    strcpy(old->network.ssid,"Přízemí");strcpy(old->network.mqttHost,"mqtt.example.org");
    old->screenTimeout=120;assert(control::valid(*old));
    auto current=std::unique_ptr<control::Store>(new control::Store);
    assert(control::valid(*current) && !strcmp(current->displayLanguage,"cs"));
    memcpy(current.get(),old.get(),sizeof(*old));
    assert(control::finishStoreLoad(*current,sizeof(*old)));
    assert(current->version==4 && !strcmp(current->displayLanguage,"cs"));
    assert(!memcmp(&current->catalog,&old->catalog,sizeof(old->catalog)));
    assert(!memcmp(&current->network,&old->network,sizeof(old->network)) && current->screenTimeout==120);
    for(const char *language:{"en","cs"}) {
        StaticJsonDocument<128> request;request["display_language"]=language;
        assert(!control::parseDisplayLanguage(request.as<JsonObjectConst>(),*current));
        std::vector<unsigned char> nvs(sizeof(*current));memcpy(nvs.data(),current.get(),nvs.size());
        auto restarted=std::unique_ptr<control::Store>(new control::Store);
        memcpy(restarted.get(),nvs.data(),nvs.size());
        assert(control::finishStoreLoad(*restarted,nvs.size()));
        assert(!strcmp(restarted->displayLanguage,language));
        assert(!strcmp(restarted->catalog.items[0].name,"Žluťoučký kůň"));
        current.swap(restarted);
    }
    StaticJsonDocument<128> request;
    assert(!control::parseDisplayLanguage(request.as<JsonObjectConst>(),*current)); // partial save
    for(const char *bad:{"CZ","de","","english"}) {
        request["display_language"]=bad;
        assert(control::parseDisplayLanguage(request.as<JsonObjectConst>(),*current));
    }
    request["display_language"]=42;
    assert(control::parseDisplayLanguage(request.as<JsonObjectConst>(),*current));
    control::BackupHeader h;h.scope=1;h.size=sizeof(*old);assert(control::backupSizeValid(h));
    h.size=sizeof(*current);assert(!control::backupSizeValid(h));
    memcpy(h.magic,"IRREM04",8);assert(control::backupSizeValid(h));
    --h.size;assert(!control::backupSizeValid(h));
    h.scope=0;h.size=sizeof(control::Catalog);assert(!control::backupSizeValid(h));
    memcpy(h.magic,"IRREM03",8);assert(control::backupSizeValid(h));
    memcpy(current.get(),old.get(),sizeof(*old));current->version=99;
    assert(!control::finishStoreLoad(*current,sizeof(*old)));
}
int main() {
    storage();
    TFT_eSPI lcd;
    StatusDisplay display(lcd);
    StatusDisplay::Lines lines{};
    strcpy(lines[0],"IRrem 0.2.2"); strcpy(lines[4],"IR: KLID");
    strcpy(lines[8],"Heslo: example-password");
    assert(display.begin()); display.draw(lines);
    assert(allocations==1 && transfers.size()==10);
    assert(transfers.front().height==20 && transfers.back().y==116);
    transfers.clear();
    for(int i=0;i<100;++i) display.draw(lines);
    assert(transfers.empty() && allocations==1); // no periodic redraw or allocation
    strcpy(lines[4],"IR: PRIJEM"); display.draw(lines);
    assert(transfers.size()==1 && transfers[0].y==56 && transfers[0].text=="IR: PRIJEM");
    transfers.clear();
    strcpy(lines[4],"IR: KLID"); lines[8][0]=0; display.draw(lines);
    assert(transfers.size()==2 && transfers[0].text=="IR: KLID" && transfers[1].text.empty());
    transfers.clear();
    const char *name="Žluťoučký kůň";
    for(const char *lang:{"cs","en"})for(unsigned state=0;state<128;state++) {
        StatusDisplay::compose(lines,lang,"0.3.3",state&1,"Přízemí",state&1?"192.0.2.1":"--",
            state&2,state&4,state&8,state&16,state&32,name,"irrem",state&64?"IRrem-demo":"");
        for(unsigned i=0;i<StatusDisplay::Rows;i++) {
            const char *p=lines[i];unsigned count=0;
            while(*p){assert(lcdText::next(p)!='?');++count;}
            assert(count<=StatusDisplay::VisibleColumns);
        }
        assert(strstr(lines[5],name));
        display.draw(lines);transfers.clear();
    }
    assert(accentPixels>0);
    unsigned accent;
    const char *letters="áčďéěíňóřšťúůýžÁČĎÉĚÍŇÓŘŠŤÚŮÝŽ";
    for(unsigned i=0;*letters;i++)assert(lcdText::base(lcdText::next(letters),accent)=="acdeeinorstuuyzACDEEINORSTUUYZ"[i] && accent);
    StatusDisplay::compose(lines,"en","0.3.3",false,"","--",false,false,false,false,false,
        "Žluťoučký kůň Žluťoučký kůň Žluťoučký kůň","abcdefghijklmnopqrstuvwxyz123456","");
    assert(!strcmp(lines[1],"Wi-Fi: Set up on web"));
    assert(!strcmp(lines[3],"MQTT: OFF  NTP: WAIT"));
    assert(!strcmp(lines[4],"IR: IDLE"));
    const char *p=lines[5];unsigned cells=0;while(*p){assert(lcdText::next(p)!='?');++cells;}assert(cells==39);
    assert(!strcmp(lines[6],"abcdefghijklmnopqrstuvwxyz123456.local"));
    display.draw(lines);transfers.clear();display.draw(lines);assert(transfers.empty());
    allocationFails=true; StatusDisplay failed(lcd);
    assert(!failed.begin()); failed.draw(lines); assert(transfers.empty());
    std::cout << "LCD: cs/en, Czech glyphs, row bounds, no flicker, v3 migration, saved language/restart, backup formats and user names OK\n";
}
