#include "Game/armory.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    strike_weapon_catalog c;
    strike_weapon_catalog_default(&c);
    sl_expand(&c); sl_expand(&c);
    assert(c.count==17);
    sl_inventory bag={.knife=15,.gloves=3},copy;
    bag.item[6]=(sl_style){5,3,2};
    bag.item[12].finish=7;
    assert(sl_inventory_save(&bag,&c,"styles.test"));
    sl_inventory_load(&copy,&c,"styles.test");
    assert(copy.item[12].finish==7 && copy.item[0].finish==0);
    assert(copy.knife==15 && copy.gloves==3 && copy.item[6].emblem==2 &&
           copy.item[6].wear==3 && copy.item[6].finish==5);
    remove("styles.test");
    for(size_t i=0;i<c.count;i++){
        for(int hz=64;hz<=128;hz*=2){
            strike_weapon a;
            strike_weapon_init(&a,&c.items[i],67);
            strike_weapon_equip(&a);
            int ticks=0;
            while((float)ticks/(float)hz<a.equip_duration){
                assert(!strike_weapon_fire(&a) && a.mag==a.def.mag_size);
                strike_weapon_update(&a,1.f/(float)hz);
                ticks++;
            }
            assert(strike_weapon_equip_progress(&a)==1 && strike_weapon_fire(&a));
            float cycle=a.cooldown;
            strike_weapon_equip(&a);
            assert(a.cooldown>=cycle && !strike_weapon_fire(&a));
        }
        strike_weapon w;
        strike_weapon_init(&w,&c.items[i],67);
        assert(strike_weapon_fire(&w));
        if(!w.def.melee){
            assert(strike_weapon_start_reload(&w));
            strike_weapon_update(&w,5);
            assert(w.mag==w.def.mag_size);
        }
    }
    puts("armory: 17 weapons and saved cosmetics passed");
}
