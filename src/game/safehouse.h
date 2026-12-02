// a safe house (safehouse.cpp): fortifying, the medkit station and the weapon repair station.
#pragma once

#include "bl.h"
#include "bloo/bl_event.h"

class blSceneObject;
class RepairHud;

class SafeHouse {
public:
    // a safe house's saved state, ARM size 0x40. it keeps the stations' scene objects (pointers on the host).
    struct SSaveData {
        u32 id;                         // 0x00
        u32 unknown4;                   // 0x04: fortified
        u32 unknown8;                   // 0x08: the workshop is repaired
        u32 workshopFixed;              // 0x0c
        u32 workshopTask;               // 0x10
        u32 workshopIcon;               // 0x14
        u32 workshopCost;               // 0x18
        blSceneObject* pWorkshop;       // 0x1c
        blSceneObject* pWorkshopButton; // 0x20
        u32 unknown24;                  // 0x24: the medkit is ready
        u32 medkitFixed;                // 0x28
        u32 medkitTask;                 // 0x2c
        u32 medkitIcon;                 // 0x30
        u32 medkitCost;                 // 0x34
        blSceneObject* pMedkit;         // 0x38
        blSceneObject* pMedkitButton;   // 0x3c
    };

    SafeHouse(u32 id);
    ~SafeHouse();
    void OnConflictingSaveData(blEvent* event);
    int TestMedKitBought();
    void TryGoldUnlock(blEvent* event);
    void TryCashUnlock(blEvent* event);
    void Fortify();
    void Refresh();
    void Enter();
    void SetupFort(const void* info);
    void Leave();
    void ClearSaveData();
    static void ShowTutorialArrows();
    static void HideTutorialArrows();
    static void DisplayArrows();
    void SetupMedkitStation(const void* info);
    void RefreshMedkit(blEvent* event);
    void RepairMedkitStation(int animate);
    void UseMedkitStation(blEvent* event);
    void SetupRepairWeaponStationTask(const void* info);
    void RepairWeaponStation(int animate);
    void OpenRepairWeaponStation(blEvent* event);
    u32 GetUniqueID();
    // 0019557c
    u32 GetFortifyCost() { return m_fortifyCost; }
    // 0019558c
    SSaveData* GetSaveData() { return m_pSaveData; }

    SSaveData* m_pSaveData;   // 0x00
    u32 m_uniqueID;           // 0x04
    int m_entered;            // 0x08
    u32 m_fortifyCost;        // 0x0c
    RepairHud* m_pRepairHud;  // 0x10
};
