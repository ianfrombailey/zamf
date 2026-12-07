#include "bl_hudelements.h"
#include "../hud_element_types.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "bl_hud.h"
#include "bl_effectmanager.h"
#include "bl_hudmanager.h"
#include "bl_objectmanager.h"
#include "bl_rendermanager.h"
#include "bl_scenenode.h"
#include "bl_sceneobject.h"

// 000d2270
int CHudElement::IsObserver()
{
    return 0;
}

// 000d227c
CHudElement::CHudElement()
{
    m_id = 0;
    m_pObject = nullptr;
    m_unknown14 = 4;
    m_pHud = nullptr;
    m_pParent = nullptr;
    m_pArrow = nullptr;
    m_highlight = 0;
}

// 000d22c8
CHudElement::CHudElement(const char* name, blSceneObject* object)
{
    m_id = BlHash(name);
    m_pHud = nullptr;
    m_pObject = object;
    m_pParent = nullptr;
    m_unknown14 = 4;
    m_highlight = 0;
    m_pArrow = nullptr;
}

// 000d2324
CHudElement::CHudElement(u32 id, blSceneObject* object)
{
    m_id = id;
    m_pHud = nullptr;
    m_pObject = object;
    m_pParent = nullptr;
    m_unknown14 = 4;
    m_highlight = 0;
    m_pArrow = nullptr;
}

// 000d2374 (complete), 000d242c (deleting)
CHudElement::~CHudElement()
{
    if (m_pObject != nullptr) {
        m_pObject->SetPersistent(0);
        if (m_pObject != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pObject);
            m_pObject = nullptr;
        }
    }
    if (m_pArrow != nullptr) {
        m_pArrow->SetPersistent(0);
        if (m_pArrow != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pArrow);
            m_pArrow = nullptr;
        }
    }
    m_id = 0;
    m_pHud = nullptr;
    m_pParent = nullptr;
}

// 000d244c: places the object's centre at the anchor point of its parent element (the screen without one).
void CHudElement::SetAnchorPosition(bl2DAnchor anchor)
{
    blVec2 position = {0.0f, 0.0f};
    position = blHudManager::GetAnchorPositionInElement(m_pParent, anchor);
    f32 width = m_pObject->GetWidth();
    f32 height = -m_pObject->GetHeight();
    switch (static_cast<u32>(anchor)) {
    case 0:
        position.x += width * 0.5f;
        position.y -= height * 0.5f;
        break;
    case 1:
        position.y -= height * 0.5f;
        break;
    case 2:
        position.x -= width * 0.5f;
        position.y -= height * 0.5f;
        break;
    case 3:
        position.x += width * 0.5f;
        break;
    case 4:
        break;
    case 5:
        position.x -= width * 0.5f;
        break;
    case 6:
        position.x += width * 0.5f;
        position.y += height * 0.5f;
        break;
    case 7:
        position.y += height * 0.5f;
        break;
    case 8:
        position.x -= width * 0.5f;
        position.y += height * 0.5f;
        break;
    }
    m_pObject->SetPosition(position);
}

// 000d267c: the element's sprite replaces the marker sprite in its parent element.
void CHudElement::SetMarkerPosition(u32 marker)
{
    if (m_pParent != nullptr)
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pParent->m_pObject, marker, m_pObject);
    else
        BlDebug_PushError(kBlErrorBadOperation, __FILE__, 0x8c, false);
}

// 000d26c0
void CHudElement::SetPosition(blVec2 position)
{
    m_pObject->SetPosition(position);
}

// 000d26e4
void CHudElement::Show()
{
    m_pObject->SetVisible(1);
}

// 000d26fc
void CHudElement::Hide()
{
    m_pObject->SetVisible(0);
}

// 000d2714
int CHudElement::Visible()
{
    return m_pObject->IsVisible(0);
}

// 000d2730: blinks every 500 ms while highlighted; a counted highlight ends after that many blinks.
void CHudElement::Update()
{
    if (m_highlight == 0)
        return;
    m_highlightTime = m_highlightTime + 40.0f;
    if (m_highlightTime >= 500.0f) {
        m_highlightTime = 0.0f;
        if (!m_pObject->IsVisible(0)) {
            Show();
            if (m_highlightCount != 0) {
                m_highlightCount--;
                if (m_highlightCount == 0)
                    m_highlight = 0;
            }
        } else {
            Hide();
        }
    }
}

// 000d27dc: 0 toggles an endless blink, a count starts one that stops by itself.
void CHudElement::Highlight(u32 count)
{
    if (count == 0 && m_highlight != 0) {
        m_highlight = 0;
        m_highlightTime = 0.0f;
    } else if (count == 0 && m_highlight == 0) {
        m_highlight = 1;
        m_highlightCount = 0;
    } else if (count != 0 && m_highlight == 0) {
        m_highlightCount = count;
        m_highlight = 1;
    }
}

// 000d283c
void CHudElement::ShowTutorialArrow(const char* name, u32 unknown, u32 atlas, u32 batch, blVec2 position, int downsideUp)
{
    if (m_pArrow == nullptr) {
        m_pArrow = blSceneObject::CreateAsBl2D(name, unknown, atlas, batch);
        m_pObject->GetNode()->AddChild(m_pArrow);
        if (downsideUp != 0) {
            m_pArrow->ShowBl2DSprite(BlHash("downsideup"), 0);
            m_pArrow->HideBl2DSprite(BlHash("upsidedown"));
        } else {
            m_pArrow->FlipY();
            m_pArrow->ShowBl2DSprite(BlHash("upsidedown"), 0);
            m_pArrow->HideBl2DSprite(BlHash("downsideup"));
        }
        m_pArrow->SetPosition(position);
    } else {
        m_pArrow->SetVisible(1);
        m_pArrow->SetPosition(position);
    }
}

// 000d2944
void CHudElement::HideTutorialArrow()
{
    if (m_pArrow != nullptr)
        m_pArrow->SetVisible(0);
}

// 0015b24c: a colour button when unknown2 is set, else a sprite button (named -1 when unknown1 is set).
CWrappedButtonElement::CWrappedButtonElement(u32 id, blSceneObject* object, u32 downSprite, u32 upSprite,
    int unknown1, int unknown2, u32 sound)
    : CHudElement(id, object)
{
    if (unknown2 != 0)
        blSingleton<blEffectManager>::Instance()->MakeButtonColoured(object, upSprite, downSprite, this,
            &CWrappedButtonElement::ButtonCallback, 0, nullptr, sound);
    else if (unknown1 != 0)
        blSingleton<blEffectManager>::Instance()->MakeButton(object, upSprite, downSprite, this,
            &CWrappedButtonElement::ButtonCallback, (u32)-1, nullptr, 0, 0, sound);
    else
        blSingleton<blEffectManager>::Instance()->MakeButton(object, upSprite, downSprite, this,
            &CWrappedButtonElement::ButtonCallback, 0, nullptr, 0, 0, sound);
    m_downSprite = downSprite;
    m_sprite = upSprite;
    m_pCallbackData = nullptr;
    m_enabled = 1;
    m_pButton = object;
}

// 0015b3b8 (deleting 0015b45c)
CWrappedButtonElement::~CWrappedButtonElement()
{
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pObject, m_sprite);
    m_callback.Clear();
    m_downSprite = 0;
    m_sprite = 0;
    m_pCallbackData = nullptr;
    m_enabled = 0;
    m_pObject = nullptr;
}

// 0015b47c: passes a press (0x3ea) on with the attached data and the button object.
void CWrappedButtonElement::ButtonCallback(blEvent* event)
{
    if (!m_callback.Exists())
        return;
    blCustomButtonEvent press(0x3ea, m_pCallbackData, m_pButton);
    m_callback.Call(&press);
}

// 0019540c
void CWrappedButtonElement::Enable()
{
    blSingleton<blEffectManager>::Instance()->EnableButton(m_pObject, m_sprite);
    m_enabled = 1;
}

// 00195438
void CWrappedButtonElement::Disable(int hide)
{
    blSingleton<blEffectManager>::Instance()->DisableButton(m_pObject, m_sprite, hide);
    m_enabled = 0;
}

// 00195460
int CWrappedButtonElement::IsEnabled()
{
    return m_enabled;
}

// 0015b4c4
CHudElement* blHudElementFactory::NewHUDElement(u32 id, blSceneObject* object)
{
    CHudElement* element = new CHudElement();
    element->m_id = id;
    element->m_pObject = object;
    return element;
}

// 0015b500
CHudElement* blHudElementFactory::NewHUDElement(const char* name, blSceneObject* object)
{
    return NewHUDElement(BlHash(name), object);
}

// 0015b52c
CObservingHudElement<char*>* blHudElementFactory::NewCharTextElement(const char* name, blSceneObject* object)
{
    CTextHudElement<char*>* element = new CTextHudElement<char*>();
    element->m_id = BlHash(name);
    element->m_pObject = object;
    element->SetFieldLength(0x80);
    return element;
}

// 0015b57c
CWrappedButtonElement* blHudElementFactory::NewWrappedButtonElement(const char* name, blSceneObject* object,
    u32 downSprite, u32 upSprite, int unknown1, int unknown2, u32 sound)
{
    return new CWrappedButtonElement(BlHash(name), object, downSprite, upSprite, unknown1, unknown2, sound);
}

// 00195470
CHudElement* blHudElementFactory::NewIntElement(const char* name, blSceneObject* object)
{
    CTextHudElement<int>* element = new CTextHudElement<int>();
    element->m_id = BlHash(name);
    element->m_pObject = object;
    element->SetFieldLength(0x80);
    return element;
}

// 001954c0
CHudElement* blHudElementFactory::NewProgressIntElement(const char* name, blSceneObject* object)
{
    CProgressBarHudElement<int>* element = new CProgressBarHudElement<int>();
    element->m_id = BlHash(name);
    element->m_pObject = object;
    return element;
}

// 00195504
CHudElement* blHudElementFactory::NewCounterElement(const char* name, blSceneObject* object)
{
    CCounterHudElement<u32>* element = new CCounterHudElement<u32>();
    element->m_id = BlHash(name);
    element->m_pObject = object;
    element->SetFieldLength(0x80);
    return element;
}

// 001cb1ec
CHudElement* blHudElementFactory::NewUIntElement(const char* name, blSceneObject* object)
{
    CTextHudElement<u32>* element = new CTextHudElement<u32>();
    element->m_id = BlHash(name);
    element->m_pObject = object;
    element->SetFieldLength(0x80);
    return element;
}

// 001cb23c
CHudElement* blHudElementFactory::NewProgressElement(const char* name, blSceneObject* object)
{
    CProgressBarHudElement<u32>* element = new CProgressBarHudElement<u32>();
    element->m_id = BlHash(name);
    element->m_pObject = object;
    return element;
}
