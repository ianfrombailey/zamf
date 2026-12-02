#include "bl_scenenode.h"

#include "bl_app.h"
#include "bl_sceneobject.h"
#include "bl_sceneobjectmanager.h"

// 000ed1dc
blSceneNode::blSceneNode()
{
}

// 000ed1e8
blSceneNode::~blSceneNode()
{
}

// 000ed1f4
void blSceneNode::Create(blSceneObject* object)
{
    m_pObject = object;
    m_pFirstChild = nullptr;
    m_pNextSibling = nullptr;
    m_pParent = nullptr;
    m_childCount = 0;
}

// 000ed21c: leaves its parent and destroys its children, except persistent ones (which are only unlinked).
void blSceneNode::Destroy()
{
    if (m_pParent != nullptr)
        m_pParent->RemoveChild(m_pObject);
    blSceneNode* child = m_pFirstChild;
    while (child != nullptr) {
        blSceneNode* next = child->m_pNextSibling;
        if (child->m_pObject->IsPersistent() == 0) {
            if (child->m_pObject != nullptr) {
                child->m_pObject->CleanUp();
                blSingleton<blSceneObjectManager>::Instance()->DestroySceneObject(child->m_pObject);
            }
        } else {
            child->m_pParent = nullptr;
            child->m_pNextSibling = nullptr;
        }
        child = next;
    }
    m_pFirstChild = nullptr;
}

// 000ed2ac: appends at the end, moving the child from any old parent.
void blSceneNode::AddChild(blSceneObject* child)
{
    if (child == nullptr || child->GetNode() == this)
        return;
    m_childCount++;
    if (child->GetNode()->m_pParent != nullptr)
        child->GetNode()->m_pParent->RemoveChild(child);
    child->GetNode()->m_pParent = this;
    if (m_pFirstChild == nullptr) {
        m_pFirstChild = child->GetNode();
        return;
    }
    blSceneNode* last = m_pFirstChild;
    while (last->m_pNextSibling != nullptr)
        last = last->m_pNextSibling;
    last->m_pNextSibling = child->GetNode();
}

// 000ed36c
void blSceneNode::RemoveChild(blSceneObject* child)
{
    if (child == nullptr || m_pFirstChild == nullptr)
        return;
    child->SetSubRender(0);
    if (m_pFirstChild == child->GetNode()) {
        m_childCount--;
        m_pFirstChild = child->GetNode()->m_pNextSibling;
        child->GetNode()->m_pParent = nullptr;
        child->GetNode()->m_pNextSibling = nullptr;
        return;
    }
    for (blSceneNode* node = m_pFirstChild; node->m_pNextSibling != nullptr; node = node->m_pNextSibling) {
        if (node->m_pNextSibling == child->GetNode()) {
            m_childCount--;
            node->m_pNextSibling = child->GetNode()->m_pNextSibling;
            child->GetNode()->m_pParent = nullptr;
            child->GetNode()->m_pNextSibling = nullptr;
            return;
        }
    }
}

// 000ed458: searches the whole scene from the grand parent.
blSceneNode* blSceneNode::GetChildNodeByID(u32 id)
{
    blSceneNode* root = IGame::GetGrandParent()->GetNode();
    return root->FindChildByID(IGame::GetGrandParent()->GetNode(), id);
}

// 000ed494: depth first.
blSceneNode* blSceneNode::FindChildByID(blSceneNode* node, u32 id)
{
    for (blSceneNode* child = node->m_pFirstChild; child != nullptr; child = child->m_pNextSibling) {
        if (child->m_pObject->GetUniqueID() == id)
            return child;
        blSceneNode* found = FindChildByID(child, id);
        if (found != nullptr)
            return found;
    }
    return nullptr;
}

// 000ed500
int blSceneNode::GetIndexOfChildNode(blSceneNode* child)
{
    int index = 0;
    for (blSceneNode* node = m_pFirstChild; node != nullptr; node = node->GetNextSibling()) {
        if (node == child)
            return index;
        index++;
    }
    return -1;
}

// 000ed548
blSceneNode* blSceneNode::GetLastChild()
{
    blSceneNode* last = m_pFirstChild;
    for (blSceneNode* node = last; node != nullptr; node = node->GetNextSibling())
        last = node;
    return last;
}

// 000ed580
blSceneNode* blSceneNode::GetFirstChild()
{
    return m_pFirstChild;
}

// 000ed590
blSceneNode* blSceneNode::GetNextSibling()
{
    return m_pNextSibling;
}

// 000ed5a0
blSceneNode* blSceneNode::GetParentNode()
{
    return m_pParent;
}

// 000ed5b0
blSceneObject* blSceneNode::GetObject()
{
    return m_pObject;
}

// 000ed5c0
void blSceneNode::PrintChildrenMap()
{
}

// 000ed5c8
u32 blSceneNode::GetNumChildren()
{
    return m_childCount;
}
