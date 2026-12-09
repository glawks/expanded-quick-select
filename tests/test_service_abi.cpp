#include "expanded_quick_select/wheel_bridge.h"
#include <cassert>
#include <cstring>
#include <type_traits>
static int page(uint32_t event,uint32_t held,eqs_wheel_page_v2* out) {
    if(event==EQS_WHEEL_END) return 1;
    if(!out || out->size<sizeof(*out)) return 0;
    out->page_index=(held&8)?1:0; out->page_count=2; return 1;
}
static int ready(){return 1;}
static int native_font(){return 1;}
int main(){
    static_assert(std::is_standard_layout_v<eqs_wheel_service_v1>);
    static_assert(std::is_standard_layout_v<eqs_wheel_owner_v1>);
    static_assert(std::is_standard_layout_v<eqs_label_style_v1>);
    eqs_label_style_v1 l{sizeof(l),native_font};
    if(l.size<sizeof(eqs_label_style_v1) || !l.native_font()) return 1;
    eqs_wheel_service_v1 s{sizeof(s),page};
    eqs_wheel_owner_v1 o{sizeof(o),ready};
    eqs_wheel_page_v2 p{}; p.size=sizeof(p);
    if(!o.ready() || !s.page(EQS_WHEEL_BEGIN,16,&p) || p.page_index!=0 ||
       !s.page(EQS_WHEEL_UPDATE,24,&p) || p.page_index!=1 ||
       !s.page(EQS_WHEEL_END,0,nullptr)) return 1;
    return 0;
}
