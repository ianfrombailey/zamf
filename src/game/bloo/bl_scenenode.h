// scene nodes: the tree links of a scene object (first child, next sibling, parent). ARM size 0x18 or more.
#pragma once

#include "bl.h"

class blSceneObject;

class blSceneNode {
public:
    blSceneNode();
    ~blSceneNode();
    void Create(blSceneObject* object);
    void Destroy();
    void AddChild(blSceneObject* child);
    void RemoveChild(blSceneObject* child);
    static blSceneNode* GetChildNodeByID(u32 id);
    blSceneNode* FindChildByID(blSceneNode* node, u32 id);
    int GetIndexOfChildNode(blSceneNode* child);
    blSceneNode* GetLastChild();
    blSceneNode* GetFirstChild();
    blSceneNode* GetNextSibling();
    blSceneNode* GetParentNode();
    blSceneObject* GetObject();
    void PrintChildrenMap();
    u32 GetNumChildren();

    blSceneObject* m_pObject;     // 0x00
    blSceneNode* m_pFirstChild;   // 0x04
    blSceneNode* m_pNextSibling;  // 0x08
    blSceneNode* m_pParent;       // 0x0c
    u32 m_childCount;             // 0x10
    int m_unknown14;              // 0x14: set by blSceneObject::Destroy, never read
};
