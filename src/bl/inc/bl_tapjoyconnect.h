// tapjoy offers and ads through java, from bl_tapjoyconnect.cpp.
#pragma once

#include "bl.h"

void BlTapjoyConnect_SetUserId(void* tapjoy, const char* id);
void BlTapjoyConnect_ShowOffers(void* tapjoy, u32 a, u32 b, const char* currency);
void BlTapjoyConnect_ActionComplete(const char* action);
int BlTapjoyConnect_Destroy(void* tapjoy);
void BlTapjoyConnect_ShowBannerAd(int show);
void BlTapjoyConnect_TriggerFeaturedInstall();
void BlTapjoyConnect_ShowFeaturedInstallAd();
// 00235078: the android build has no offer wall to show.
inline int BlTapjoyConnect_IsVisible(void* tapjoy)
{
    return 0;
}
