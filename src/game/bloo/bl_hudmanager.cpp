#include "bl_hudmanager.h"

#include "bl_app.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_sceneobject.h"

// 000d2964
blHudManager::blHudManager()
{
    Init();
}

// 000d2990
blHudManager::~blHudManager()
{
    CleanUp();
    if (m_pHuds != nullptr) {
        delete m_pHuds;
        m_pHuds = nullptr;
    }
}

// 000d29dc
void blHudManager::Init()
{
    m_pHuds = new blHashTable<Hud*, 4>(8);
    if (m_pHuds == nullptr)
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0x2a, false);
}

// 000d2a28
void blHudManager::CleanUp()
{
    u32 key;
    Hud** hud = nullptr;
    while (m_pHuds->IterationHasNext(hud)) {
        hud = m_pHuds->IterationNext(hud, &key);
        if (*hud != nullptr) {
            (*hud)->Unload();
            if (*hud != nullptr) {
                delete *hud;
                *hud = nullptr;
            }
        }
    }
    m_pHuds->RemoveAll();
}

// 000d2aac: a hud with no parent goes under the game's grand parent.
blErrorCode blHudManager::InitializeHUD(Hud* hud)
{
    if (hud == nullptr)
        return kBlErrorBadHandle;
    u32 id = hud->GetID();
    if (hud->GetParentObj() == nullptr)
        hud->SetParent(IGame::GetGrandParent());
    hud->Create(id);
    hud->Init();
    m_pHuds->SetItem(id, hud);
    return kBlErrorSuccess;
}

// 000d2b24
void blHudManager::UnloadHUD(u32 id)
{
    Hud* hud = *m_pHuds->GetItem(id);
    hud->Unload();
    m_pHuds->RemoveItem(id);
    if (hud != nullptr)
        delete hud;
}

// 000d2b7c
bool blHudManager::HasHUD(u32 id)
{
    return m_pHuds->ItemExists(id);
}

// 000d2b9c
Hud* blHudManager::GetHUD(u32 id)
{
    if (!HasHUD(id))
        return nullptr;
    return *m_pHuds->GetItem(id);
}

// 000d2bd8
void blHudManager::SwitchToHUD(u32 id)
{
    HideAll();
    (*m_pHuds->GetItem(id))->Show();
}

// 000d2c10
void blHudManager::ActivateHUD(u32 id)
{
    (*m_pHuds->GetItem(id))->Show();
}

// 000d2c40
void blHudManager::DeactivateHUD(u32 id)
{
    (*m_pHuds->GetItem(id))->Hide();
}

// 000d2c70
void blHudManager::HideAll()
{
    Hud** hud = nullptr;
    while (m_pHuds->IterationHasNext(hud)) {
        u32 key = 0;
        hud = m_pHuds->IterationNext(hud, &key);
        Hud* current = *hud;
        current->Hide();
    }
}

// 000d2cc8: only elements that say they are observers get updated.
void blHudManager::Update()
{
    Hud** hud = nullptr;
    while (m_pHuds->IterationHasNext(hud)) {
        u32 key = 0;
        hud = m_pHuds->IterationNext(hud, &key);
        Hud* current = *hud;
        if (current->Visible()) {
            CHudElement** element = nullptr;
            while (current->m_pElements->IterationHasNext(element)) {
                u32 elementKey = 0;
                element = current->m_pElements->IterationNext(element, &elementKey);
                CHudElement* e = *element;
                if (e->IsObserver())
                    e->Update();
            }
        }
    }
}

// 000d2d90: the screen rect stands in for a missing element.
blVec2 blHudManager::GetAnchorPositionInElement(const CHudElement* element, bl2DAnchor anchor)
{
    blVec2 point = {0.0f, 0.0f};
    blRect rect;
    if (element == nullptr)
        rect = BlGraphics_GetScreenRect();
    else
        rect = element->m_pObject->GetBounds();
    BlGetAnchorPointInRect(rect, anchor, point);
    return point;
}
