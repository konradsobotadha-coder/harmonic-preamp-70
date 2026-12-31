// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <string_view>

namespace ember {
enum class SwitchAxis { horizontal, vertical, push };
struct PanelSwitchState {
    SwitchAxis axis;
    const char* first;
    const char* second;
    bool firstSelected; // horizontal: left; vertical: up
    bool hasLamp;
    bool lampOn;
};
// Single source of truth for the engraved positions, lever direction and
// indicator logic. A bypassed master is not active; disabled EQ gates its filters.
inline constexpr PanelSwitchState panelSwitch(std::string_view id,bool value,bool eqEnabled=true) {
    if(id=="limit") return {SwitchAxis::horizontal,"COMP","LIMIT",!value,false,false};
    if(id=="bypass") return {SwitchAxis::horizontal,"IN","BYPASS",!value,true,!value};
    if(id=="agc") return {SwitchAxis::push,"ON","OFF",value,true,value};
    if(id=="hpOn"||id=="lpOn") return {SwitchAxis::vertical,"IN","OUT",value,true,value&&eqEnabled};
    if(id=="eqOn") return {SwitchAxis::vertical,"IN","OUT",value,true,value};
    return {SwitchAxis::horizontal,"ON","OFF",value,true,value};
}
}
