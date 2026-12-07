// the huds by id (bl_hudmanager.cpp). ARM size 4.
#pragma once

#include "bl_hashtable.h"
#include "bl_hud.h"
#include "bl_singleton.h"

class blHudManager : public blSingleton<blHudManager> {
public:
    blHudManager();
    ~blHudManager();
    void Init();
    void CleanUp();
    blErrorCode InitializeHUD(Hud* hud);
    void UnloadHUD(u32 id);
    bool HasHUD(u32 id);
    Hud* GetHUD(u32 id);
    void SwitchToHUD(u32 id);
    void ActivateHUD(u32 id);
    void DeactivateHUD(u32 id);
    void HideAll();
    void Update();
    static blVec2 GetAnchorPositionInElement(const CHudElement* element, bl2DAnchor anchor);

    blHashTable<Hud*, 4>* m_pHuds; // 0x00
};
