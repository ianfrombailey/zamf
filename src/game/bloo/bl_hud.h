// a hud: a named set of hud elements under one parent scene object (bl_hud.cpp). ARM size 0x18.
#pragma once

#include "bl_hashtable.h"
#include "bl_hudelements.h"

class blSceneObject;

class Hud {
public:
    Hud();
    virtual ~Hud();
    virtual void Init();
    virtual void Show();
    virtual void Hide();

    void Create(u32 id);
    void Unload();
    void SetID(u32 id);
    u32 GetID();
    void SetParent(blSceneObject* parent);
    blSceneObject* GetParentObj();
    int ElementVisible(u32 id);
    bool ContainsElement(u32 id);
    void HideElement(u32 id);
    void ShowElement(u32 id);
    CHudElement* AddElement(CHudElement* element);
    CHudElement* AddElementRaw(CHudElement* element);
    CHudElement* AddElement(CHudElement* element, CHudElement* parent);
    int RemoveElement(u32 id);
    CHudElement* GetElement(u32 id);
    void Clear();

    // 000c7874
    int Visible() { return m_visible; }

    blSceneObject* m_pParent;                    // 0x04
    blHashTable<CHudElement*, 4>* m_pElements;   // 0x08
    int m_visible;                               // 0x0c
    u32 m_id;                                    // 0x14
};
