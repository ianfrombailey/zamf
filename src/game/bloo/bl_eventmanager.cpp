#include "bl_eventmanager.h"

#include "bl_app.h"
#include "bl_rendermanager.h"
#include "bl_sceneobject.h"
#include "bl_scenenode.h"
#include "bl_func.h"
#include "bl_textureatlas.h"

// 003ff6f8: cleared on every touch down, never read here.
static u32 s_unknown3ff6f8;

// 000cb740
blEventManager::blEventManager()
{
    m_pActiveDown = nullptr;
    m_pActiveUp = nullptr;
    m_touchPos = {0.0f, 0.0f};
    m_downPos = {0.0f, 0.0f};
    m_downTime = 0;
    m_lastTouchPos = {0.0f, 0.0f};
    m_unknown24 = 0;
    m_pNodes = nullptr;
    m_touchId = 0;
    m_pNodes = new blMutableArray<blSceneNode*>();
    m_pNodes->EnsureCapacity(0x10);
    while (!m_exclusive.IsEmpty())
        m_exclusive.Pop();
}

// 000cb810
blEventManager::~blEventManager()
{
    if (m_pNodes != nullptr) {
        delete m_pNodes;
        m_pNodes = nullptr;
    }
}

// 000c0c80
void blEventManager::ResetActiveTargets()
{
    m_pActiveDown = nullptr;
    m_pActiveUp = nullptr;
}

// 000cb728
blVec2 blEventManager::GetTouchPos()
{
    return m_touchPos;
}

// 0017e800
blVec2 blEventManager::GetLastTouchPos()
{
    return m_lastTouchPos;
}

// 000e65c8
blSceneObject* blEventManager::GetActiveDownTarget()
{
    return m_pActiveDown;
}

// 000e65d8
blSceneObject* blEventManager::GetActiveUpTarget()
{
    return m_pActiveUp;
}

// a node with no parent is a sprite replacement: its first registered parent's node, unless that is the root.
static blSceneNode* L_ReplacementParentNode(blSceneNode* node)
{
    blSceneObject* parent = node->GetObject()->GetRegisteredParentAt(0);
    blSceneNode* parentNode = nullptr;
    if (parent != nullptr)
        parentNode = parent->GetNode();
    if (parentNode != nullptr && IGame::GetGrandParent()->GetNode() != parentNode)
        return parentNode;
    return nullptr;
}

// 000cb86c: only the first touch is followed. a touch on a sprite replacement raises up the replacement's own
// branch before the render pass and is also remembered for the render manager's sprite checks.
void blEventManager::HandleTouchDown(blVec2 position, u32 touchId)
{
    if (m_touchId != 0)
        return;
    s_unknown3ff6f8 = 0;
    m_touchId = touchId;
    m_pActiveUp = nullptr;
    int replaced = 0;
    m_touchPos = position;
    blSceneNode* first = FindChildUnderTouch(IGame::GetGrandParent()->GetNode());
    if (first != nullptr) {
        for (blSceneNode* node = first; node != nullptr && node->GetObject() != IGame::GetGrandParent();
             node = node->GetParentNode()) {
            if (node != nullptr && node->GetParentNode() == nullptr) {
                blSceneNode* parentNode = L_ReplacementParentNode(node);
                if (parentNode != nullptr) {
                    m_pNodes->PushBack(parentNode);
                    replaced = 1;
                    break;
                }
            }
        }
        m_downPos = position;
        m_downTime = BlGetTimeInMs(1);
        m_pActiveDown = first->GetObject();
        first->GetObject()->RemoveEventCallback(1, this, &blEventManager::OnObjectDestroyed);
        first->GetObject()->AddEventCallback(1, this, &blEventManager::OnObjectDestroyed, nullptr);
        if (replaced != 0) {
            for (blSceneNode* node = first; node != nullptr && node->GetObject() != IGame::GetGrandParent() &&
                 node->GetParentNode() != nullptr;
                 node = node->GetParentNode()) {
                if (node->GetObject()->GetTouchable() != 0) {
                    blTouchEvent event(kBlEventTouchDown, position, node->GetObject());
                    node->GetObject()->RaiseEvent(&event);
                }
            }
        }
        blRenderManager::Instance()->ProcessTouchDown();
        blRenderManager::Instance()->ProcessTouchMove();
        blRenderManager::Instance()->Render();
        if (replaced == 0) {
            for (blSceneNode* node = first; node != nullptr && node->GetObject() != IGame::GetGrandParent();
                 node = node->GetParentNode()) {
                if (node->GetObject()->GetTouchable() != 0) {
                    blTouchEvent event(kBlEventTouchDown, position, node->GetObject());
                    node->GetObject()->RaiseEvent(&event);
                }
            }
        }
    }
    blTouchEvent event(kBlEventTouchDown, position, IGame::GetGrandParent());
    IGame::GetGrandParent()->RaiseEvent(&event);
}

// 000cbbb0: a quick release on the object touched down is a tap, or a swipe when it moved more than 100 or half
// the object's width. touchability is not checked on the way up.
void blEventManager::HandleTouchUp(blVec2 position, u32 touchId)
{
    if (m_touchId != touchId)
        return;
    m_touchId = 0;
    m_touchPos = position;
    blSceneNode* first = FindChildUnderTouch(IGame::GetGrandParent()->GetNode());
    if (first == nullptr)
        return;
    m_pActiveUp = first->GetObject();
    int replaced = 0;
    for (blSceneNode* node = first; node != nullptr && node->GetObject() != IGame::GetGrandParent();
         node = node->GetParentNode()) {
        if (node != nullptr && node->GetParentNode() == nullptr) {
            blSceneNode* parentNode = L_ReplacementParentNode(node);
            if (parentNode != nullptr) {
                m_pNodes->PushBack(parentNode);
                replaced = 1;
                break;
            }
        }
    }
    if (replaced != 0) {
        for (blSceneNode* node = first; node != nullptr && node->GetObject() != IGame::GetGrandParent() &&
             node->GetParentNode() != nullptr;
             node = node->GetParentNode()) {
            blTouchEvent event(kBlEventTouchUp, position, node->GetObject());
            node->GetObject()->RaiseEvent(&event);
        }
    }
    blRenderManager::Instance()->ProcessTouchUp();
    blRenderManager::Instance()->Render();
    if (replaced == 0) {
        for (blSceneNode* node = first; node != nullptr && node->GetObject() != IGame::GetGrandParent();
             node = node->GetParentNode()) {
            blTouchEvent event(kBlEventTouchUp, position, node->GetObject());
            node->GetObject()->RaiseEvent(&event);
        }
    }
    if (first != nullptr && first->GetObject() == m_pActiveDown) {
        if (static_cast<u32>(BlGetTimeInMs(1) - m_downTime) < 1000) {
            f32 distance = BlVec2_DistanceBetweenPoints(m_downPos, position);
            if (distance > 100.0f || m_pActiveDown->GetWidth() / 2.0f < distance) {
                f32 dx = m_downPos.x - position.x;
                f32 dy = m_downPos.y - position.y;
                u32 type;
                if (BlAbs(dx) > BlAbs(dy))
                    type = dx > 0.0f ? kBlEventSwipeLeft : kBlEventSwipeRight;
                else
                    type = dy < 0.0f ? kBlEventSwipeDown : kBlEventSwipeUp;
                blTouchEvent event(type, position, first->GetObject());
                first->GetObject()->RaiseEvent(&event);
            }
        }
        for (blSceneNode* node = first; node != nullptr; node = node->GetParentNode()) {
            blTouchEvent event(kBlEventTap, position, node->GetObject());
            node->GetObject()->RaiseEvent(&event);
        }
    }
    m_pActiveDown = nullptr;
    blTouchEvent event(kBlEventTouchUp, position, IGame::GetGrandParent());
    IGame::GetGrandParent()->RaiseEvent(&event);
}

// 000cc0a8: follows the first touch; moves inside the touched object go up its branch, then to the replacement
// parents (from the second one) and the root.
void blEventManager::HandleTouchMove(u32 count, const blVec2* positions, const u32* touchIds)
{
    if (m_touchId == 0)
        m_touchId = touchIds[0];
    if (m_pActiveDown == nullptr)
        return;
    bool found = false;
    for (u32 i = 0; i < count; i++) {
        if (touchIds[i] == m_touchId) {
            m_touchPos = positions[i];
            found = true;
        }
    }
    if (!found)
        m_touchId = 0;
    blRect bounds = m_pActiveDown->GetBounds();
    if (BlRect_ContainsPoint(bounds, m_touchPos)) {
        for (blSceneNode* node = m_pActiveDown->GetNode();
             node != nullptr && IGame::GetGrandParent()->GetNode() != node; node = node->GetParentNode()) {
            blTouchEvent event(kBlEventTouchMove, m_touchPos, node->GetObject());
            node->GetObject()->RaiseEvent(&event);
        }
        blRenderManager::Instance()->ProcessTouchMove();
    }
    for (u32 i = 1; i < m_pNodes->GetNumItems(); i++) {
        blSceneNode* node = (*m_pNodes)[i];
        blTouchEvent event(kBlEventTouchMove, m_touchPos, node->GetObject());
        node->GetObject()->RaiseEvent(&event);
    }
    blTouchEvent event(kBlEventTouchMove, m_touchPos, IGame::GetGrandParent());
    IGame::GetGrandParent()->RaiseEvent(&event);
}

// 000cc278
void blEventManager::OnObjectDestroyed(blEvent* event)
{
    if (event->m_pSender == m_pActiveDown)
        m_pActiveDown = nullptr;
}

// 000cc294: the top visible, touchable object under the touch, searching sprite replacements too. with an
// exclusive object set, only its branch counts.
blSceneNode* blEventManager::FindChildUnderTouch(blSceneNode* node)
{
    if (node == nullptr)
        return nullptr;
    blSceneNode* top = nullptr;
    blSceneNode* child = node->GetFirstChild();
    while (child != nullptr) {
        int exclusive = 0;
        if (child == nullptr || child->GetObject() == nullptr)
            continue;
        if (node->GetObject() == IGame::GetGrandParent() && !m_exclusive.IsEmpty()) {
            // only the exclusive child of the root is checked.
            if (child->GetObject()->GetUniqueID() != m_exclusive.Top()) {
                child = child->GetNextSibling();
                continue;
            }
            exclusive = 1;
        }
        if (!m_exclusive.IsEmpty() && exclusive == 0) {
            child = child->GetNextSibling();
            continue;
        }
        if (child->GetObject()->IsVisible(0) == 0 || child->GetObject()->GetTouchable() == 0) {
            child = child->GetNextSibling();
            continue;
        }
        blSceneNode* found = nullptr;
        blHashTable<blSceneObject*, 4>* replacements =
            blRenderManager::Instance()->GetBl2DSpriteReplacementTable(child->GetObject()->GetUniqueID());
        if (replacements != nullptr) {
            blSceneObject** item = nullptr;
            u32 key;
            while (replacements->IterationHasNext(item) && found == nullptr) {
                item = replacements->IterationNext(item, &key);
                found = FindChildUnderTouch((*item)->GetNode());
            }
        }
        blRect bounds = child->GetObject()->GetBounds();
        int inside = BlRect_ContainsPoint(bounds, m_touchPos);
        if (inside != 0 && child->GetObject()->IsClipping() != 0) {
            blRect clip = child->GetObject()->GetFinalClippingRect();
            if (!BlRect_ContainsPoint(clip, m_touchPos))
                inside = 0;
        }
        if (found == nullptr && inside == 0 && child->GetFirstChild() == nullptr) {
            child = child->GetNextSibling();
            continue;
        }
        if (found == nullptr) {
            found = FindChildUnderTouch(child);
        } else {
            blSceneNode* deeper = FindChildUnderTouch(child);
            if (deeper != nullptr)
                found = deeper;
        }
        if (found == nullptr)
            found = child;
        if (inside != 0)
            top = FindTopChild(found, top);
        child = child->GetNextSibling();
    }
    if (top == nullptr) {
        for (blSceneNode* sibling = node->GetFirstChild(); sibling != nullptr; sibling = sibling->GetNextSibling()) {
            top = FindChildUnderTouch(sibling);
            if (top != nullptr)
                break;
        }
    }
    if (!m_exclusive.IsEmpty()) {
        int inExclusive = 0;
        for (blSceneNode* up = top; up != nullptr && inExclusive == 0; up = up->GetParentNode()) {
            if (up->GetObject() != nullptr && up->GetObject()->GetUniqueID() == m_exclusive.Top())
                inExclusive = 1;
        }
        if (inExclusive == 0)
            top = nullptr;
    }
    return top;
}

// which of two siblings is drawn on top: render depth 3, then 2, win; otherwise the later child.
static blSceneNode* L_TopByIndex(blSceneNode* a, blSceneNode* b, u32 indexA, u32 indexB)
{
    u32 depthA = a->GetObject()->GetRenderDepth();
    u32 depthB = b->GetObject()->GetRenderDepth();
    if (depthA == 3 && depthB != 3)
        return a;
    if (depthB == 3 && depthA != 3)
        return b;
    if (depthA == 2 && depthB != 2)
        return a;
    if (depthB == 2 && depthA != 2)
        return b;
    if (depthA == 3 && depthB == 3)
        return indexA > indexB ? a : b;
    if (depthA == 2 && depthB == 2)
        return indexA > indexB ? a : b;
    return indexA > indexB ? a : b;
}

// 000cc63c: the one of two nodes drawn on top.
blSceneNode* blEventManager::FindTopChild(blSceneNode* a, blSceneNode* b)
{
    if (a == b)
        return a;
    if (a != nullptr && b == nullptr)
        return a;
    if (b != nullptr && a == nullptr)
        return b;
    if (a->GetObject()->IsForcedToMainRenderer() != 0 && b->GetObject()->IsForcedToMainRenderer() == 0)
        return a;
    if (b->GetObject()->IsForcedToMainRenderer() != 0 && a->GetObject()->IsForcedToMainRenderer() == 0)
        return b;
    if (a->GetObject()->GetRenderDepth() != b->GetObject()->GetRenderDepth())
        return static_cast<int>(a->GetObject()->GetRenderDepth()) > static_cast<int>(b->GetObject()->GetRenderDepth())
            ? a
            : b;
    // siblings somewhere up both branches.
    for (blSceneNode* upA = a; upA != nullptr; upA = upA->GetParentNode()) {
        for (blSceneNode* upB = b; upB != nullptr && upB != upA; upB = upB->GetParentNode()) {
            if (upA->GetParentNode() != nullptr && upA->GetParentNode() == upB->GetParentNode()) {
                u32 indexA = upA->GetParentNode()->GetIndexOfChildNode(upA);
                u32 indexB = upB->GetParentNode()->GetIndexOfChildNode(upB);
                return L_TopByIndex(a, b, indexA, indexB);
            }
        }
    }
    u32 levelsA = 0;
    u32 levelsB = 0;
    for (blSceneNode* up = a->GetParentNode(); up != nullptr; up = up->GetParentNode())
        levelsA++;
    for (blSceneNode* up = b->GetParentNode(); up != nullptr; up = up->GetParentNode())
        levelsB++;
    if (levelsA != levelsB)
        return levelsA > levelsB ? b : a;
    // the common ancestor; the child before it on b's side is not reset per pass.
    blSceneNode* prevA = nullptr;
    blSceneNode* prevB = nullptr;
    for (blSceneNode* upA = a; upA != nullptr; upA = upA->GetParentNode()) {
        for (blSceneNode* upB = b; upB != nullptr; upB = upB->GetParentNode()) {
            if (upA == upB) {
                u32 indexA = upA->GetIndexOfChildNode(prevA);
                u32 indexB = upA->GetIndexOfChildNode(prevB);
                return L_TopByIndex(a, b, indexA, indexB);
            }
            prevB = upB;
        }
        prevA = upA;
    }
    return a;
}

// 000cca50
void blEventManager::ClearNodeList()
{
    m_pNodes->RemoveAllItems();
}

// 000cca64: also for each remembered replacement parent.
void blEventManager::RenderManager_TouchDownCheck(blSceneObject* object, blSceneObject* scene,
    blSceneObject* replacement, const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect)
{
    RenderManager_TouchDown(object, scene, replacement, bl2DScene, sprite, check, rect);
    for (u32 i = 0; i < m_pNodes->GetNumItems(); i++)
        RenderManager_TouchDown((*m_pNodes)[i]->GetObject(), scene, replacement, bl2DScene, sprite, check, rect);
}

// 000ccaf0
void blEventManager::RenderManager_TouchUpCheck(blSceneObject* object, blSceneObject* scene,
    blSceneObject* replacement, const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect)
{
    RenderManager_TouchUp(object, scene, replacement, bl2DScene, sprite, check, rect);
    for (u32 i = 0; i < m_pNodes->GetNumItems(); i++)
        RenderManager_TouchUp((*m_pNodes)[i]->GetObject(), scene, replacement, bl2DScene, sprite, check, rect);
}

// whether the 2d scene being drawn belongs to the touched object or its 2d scene parent.
static bool L_IsTouchedScene(blSceneObject* object, blSceneObject* scene, const bl2DScene* bl2DScene, bool found)
{
    blSceneObject::SBl2DInfo* info = object->GetBl2DInfo();
    if (info != nullptr && info->pScene == bl2DScene)
        found = true;
    if (!found && scene->GetRenderStyle() == 2 && scene->IsParent(object) != 0) {
        info = scene->GetBl2DInfo();
        if (info != nullptr && info->pScene == bl2DScene)
            found = true;
    }
    return found;
}

// the replacement object gets the plain touch and the sprite touch, unless clipped away.
static int L_RaiseOnReplacement(blSceneObject* replacement, u32 type, u32 spriteType, blVec2 position)
{
    int raise = 1;
    if (replacement != nullptr) {
        if (replacement->IsClipping() != 0) {
            blRect clip = replacement->GetFinalClippingRect();
            if (!BlRect_ContainsPoint(clip, position))
                raise = 0;
        }
        if (raise != 0) {
            blTouchEvent event(type, position, replacement);
            replacement->RaiseEvent(&event);
            blTouchEvent spriteEvent(spriteType, position, replacement);
            replacement->RaiseEvent(&spriteEvent);
        }
    }
    return raise;
}

// 000ccb7c: called by the render manager for each 2d scene sprite drawn while a touch is being processed.
void blEventManager::RenderManager_TouchDown(blSceneObject* object, blSceneObject* scene,
    blSceneObject* replacement, const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect)
{
    if (replacement != nullptr && replacement->GetRenderStyle() == 1)
        return;
    blRenderManager* renderManager = blRenderManager::Instance();
    blVec2 position = GetTouchPos();
    if (check == 0 || object->GetRenderStyle() != 2)
        return;
    bool found = L_IsTouchedScene(object, scene, bl2DScene, false);
    if (replacement != nullptr && replacement->IsForcedToMainRenderer() != 0)
        rect = replacement->GetBounds();
    if (!found || !BlRect_ContainsPoint(rect, position))
        return;
    if (renderManager->IsProcessingDown() != 0) {
        if (L_RaiseOnReplacement(replacement, kBlEventTouchDown, kBlEventSpriteTouchDown, position) != 0) {
            bl2dSceneSpriteEvent event(kBlEventSpriteTouchDown, scene, sprite.id, position);
            scene->RaiseEvent(&event);
        }
    }
    if (renderManager->IsProcessingMove() != 0) {
        if (L_RaiseOnReplacement(replacement, kBlEventTouchMove, kBlEventSpriteTouchMove, position) != 0) {
            bl2dSceneSpriteEvent event(kBlEventSpriteTouchMove, scene, sprite.id, position);
            scene->RaiseEvent(&event);
            renderManager->PushBl2DSpriteUnderTouch(sprite.id);
        }
    }
}

// 000cce74: the found flag reuses the check argument, so any checked sprite in the rect counts.
void blEventManager::RenderManager_TouchUp(blSceneObject* object, blSceneObject* scene,
    blSceneObject* replacement, const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect)
{
    if (replacement != nullptr && replacement->GetRenderStyle() == 1)
        return;
    blRenderManager* renderManager = blRenderManager::Instance();
    blVec2 position = GetTouchPos();
    if (replacement != nullptr && replacement->IsForcedToMainRenderer() != 0)
        rect = replacement->GetBounds();
    if (check != 0 && object->GetRenderStyle() == 2) {
        check = L_IsTouchedScene(object, scene, bl2DScene, check != 0) ? 1 : 0;
        if (check != 0 && BlRect_ContainsPoint(rect, position) && renderManager->IsProcessingUp() != 0) {
            if (L_RaiseOnReplacement(replacement, kBlEventTouchUp, kBlEventSpriteTouchUp, position) != 0) {
                bl2dSceneSpriteEvent event(kBlEventSpriteTouchUp, scene, sprite.id, position);
                scene->RaiseEvent(&event);
            }
        }
    }
    m_lastTouchPos = m_touchPos;
}

// 000dcd4c: the same object is not pushed twice in a row.
void blEventManager::PushExclusivetouch(u32 id)
{
    if (m_exclusive.IsEmpty() || m_exclusive.Top() != id)
        m_exclusive.Push(id);
}

// 000dcd94
void blEventManager::PopExclusivetouch()
{
    if (!m_exclusive.IsEmpty())
        m_exclusive.Pop();
}
