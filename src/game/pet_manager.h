// the pet manager (pet_manager.cpp, object name not known: it sits between pet.cpp and promo_hud.cpp).
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"

class PetManager : public blSingleton<PetManager> {
public:
    // 0030bf9c
    PetManager() {}
    // 0030bfb4
    ~PetManager() { CleanUp(); }

    static void Init();
    static void CleanUp();
};
