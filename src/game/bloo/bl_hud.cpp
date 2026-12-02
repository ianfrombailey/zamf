#include "bl_hud.h"

#include "bl_debug.h"
#include "bl_scenenode.h"
#include "bl_sceneobject.h"

#include "zamf_utilities.h"

// 000d12d8
Hud::Hud()
{
    m_pParent = nullptr;
}

// 000d1300 (complete), 000d136c (deleting)
Hud::~Hud()
{
    if (m_pElements != nullptr)
        m_pElements->RemoveAll();
    if (m_pElements != nullptr) {
        delete m_pElements;
        m_pElements = nullptr;
    }
}

// 000d138c
void Hud::Init()
{
}

// 000d1394
void Hud::Create(u32 id)
{
    SetID(id);
    m_pElements = new blHashTable<CHudElement*, 4>(0x40);
    if (m_pElements == nullptr)
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0x33, false);
    m_visible = 0;
}

// 000d13f0
void Hud::Unload()
{
    u32 key;
    CHudElement** element = nullptr;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element, &key);
        if (*element != nullptr) {
            delete *element;
            *element = nullptr;
        }
    }
    m_pElements->RemoveAll();
}

// 000d1464
void Hud::SetID(u32 id)
{
    m_id = id;
}

// 000d1474
u32 Hud::GetID()
{
    return m_id;
}

// 000d1484
void Hud::SetParent(blSceneObject* parent)
{
    m_pParent = parent;
}

// 000d1494
blSceneObject* Hud::GetParentObj()
{
    return m_pParent;
}

// 000d14a4
int Hud::ElementVisible(u32 id)
{
    return (*m_pElements->GetItem(id))->Visible();
}

// 000d14d0
bool Hud::ContainsElement(u32 id)
{
    return m_pElements->ItemExists(id);
}

// 000d14f0
void Hud::HideElement(u32 id)
{
    (*m_pElements->GetItem(id))->Hide();
}

// 000d1518
void Hud::ShowElement(u32 id)
{
    (*m_pElements->GetItem(id))->Show();
}

// 000d1540
CHudElement* Hud::AddElement(CHudElement* element)
{
    return AddElement(element, nullptr);
}

// 000d1560: kept out of the parent's scene node.
CHudElement* Hud::AddElementRaw(CHudElement* element)
{
    element->m_pHud = this;
    element->m_pParent = nullptr;
    element->m_pObject->SetTouchable(1);
    element->m_pObject->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(2));
    element->m_pObject->SetPersistent(1);
    m_pElements->SetItem(element->m_id, element);
    return element;
}

// 000d15b4
CHudElement* Hud::AddElement(CHudElement* element, CHudElement* parent)
{
    element->m_pHud = this;
    element->m_pParent = parent;
    if (parent == nullptr && m_pParent != nullptr) {
        m_pParent->GetNode()->AddChild(element->m_pObject);
        element->m_pObject->SetVisible(m_visible);
        element->m_pObject->FlipY();
    }
    element->m_pObject->SetTouchable(1);
    element->m_pObject->SetPersistent(1);
    element->m_pObject->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(2));
    m_pElements->SetItem(element->m_id, element);
    return element;
}

// 000d164c
int Hud::RemoveElement(u32 id)
{
    CHudElement** item = m_pElements->GetItem(id);
    CHudElement* element = nullptr;
    if (item != nullptr)
        element = *item;
    m_pElements->RemoveItem(id);
    if (element != nullptr)
        delete element;
    return 1;
}

// 000d16ac
CHudElement* Hud::GetElement(u32 id)
{
    if (!m_pElements->ItemExists(id))
        return nullptr;
    return *m_pElements->GetItem(id);
}

// 000d16ec: removes while iterating, as the original.
void Hud::Clear()
{
    CHudElement** element = nullptr;
    u32 key = 0;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element, &key);
        RemoveElement(key);
    }
}

// 000d173c
void Hud::Hide()
{
    CHudElement** element = nullptr;
    u32 key = 0;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element, &key);
        HideElement(key);
    }
    m_visible = 0;
}

// 000d1794
void Hud::Show()
{
    CHudElement** element = nullptr;
    u32 key = 0;
    while (m_pElements->IterationHasNext(element)) {
        element = m_pElements->IterationNext(element, &key);
        ShowElement(key);
    }
    m_visible = 1;
}
