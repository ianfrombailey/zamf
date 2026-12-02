#include "bl_graph.h"

#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"

namespace bloo {

// 'ZFEG'
static const u32 kGraphFileMagic = 0x4745465a;
// marks an unset name or req in the file.
static const u32 kGraphUnset = 0x13ad;

// 000ce068: the file is a count, then per node its edge count, nine 7-word edges and its name. the edge node
// pointers are file words until Reconnect.
blErrorCode BlGraph::ParseGraph(const char* path)
{
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, kGraphFileMagic, 1, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u32* src = data + 1;
    blGraphNode node;
    for (u32 i = 0; i < data[0]; i++) {
        BlMemZero(&node, sizeof(node));
        node.numEdges = src[0];
        for (u32 j = 0; j < 9; j++) {
            const u32* edge = src + 1 + j * 7;
            node.edges[j].node = reinterpret_cast<blGraphNode*>(static_cast<uintptr_t>(edge[0]));
            node.edges[j].name = edge[1];
            node.edges[j].weight = edge[2];
            for (u32 k = 0; k < 4; k++)
                node.edges[j].reqs[k] = edge[3 + k];
        }
        node.name = src[0x40];
        node.unknown104 = 0;
        m_nodes.PushBack(node);
        src += 0x42;
    }
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 000ce170: links every edge to its node. false for a bad node or edge, or an edge to no node.
bool BlGraph::Reconnect()
{
    bool failed = false;
    for (u32 i = 0; i < m_nodes.GetNumItems() && !failed; i++) {
        blGraphNode* node = &m_nodes[i];
        if (node->name == 0 || node->name == kGraphUnset || node->numEdges > 9) {
            failed = true;
            continue;
        }
        for (u32 j = 0; j < node->numEdges && !failed; j++) {
            blGraphNode::EdgeNode* edge = &node->edges[j];
            if (edge->name == 0 || edge->reqs[0] == kGraphUnset || edge->weight == 0 || edge->name == node->name) {
                failed = true;
                continue;
            }
            for (u32 k = 0; k < m_nodes.GetNumItems() && !failed; k++) {
                if (node->name != m_nodes[k].name && edge->name == m_nodes[k].name)
                    edge->node = &m_nodes[k];
            }
            if (edge->node == nullptr)
                failed = true;
        }
    }
    return !failed;
}

// 000ce324
int BlGraph::NodeConnectsNode(const blGraphNode* node, const blGraphNode* other)
{
    for (u32 i = 0; i < node->numEdges; i++) {
        if (node->edges[i].name == other->name)
            return 1;
    }
    return 0;
}

// 000ce380: stops at an item whose next is itself.
int BlGraph::nodeNameOnList(u32 name, List* list, List::ListNode*& found)
{
    for (List::ListItr* itr = list->GetHead(); itr != nullptr && itr->next != itr; itr = itr->next) {
        if (itr->node->node->name == name) {
            found = itr->node;
            return 1;
        }
    }
    found = nullptr;
    return 0;
}

// 000ce3e8: depth first from node towards m_target; the cost of the path found, or -1. every child is searched
// even after a path is found, and the last found cost wins.
int BlGraph::Search(List::ListNode* node, List::ListNode* after)
{
    int result = -1;
    m_path.Insert(node, after);
    if (node->node->name == m_target)
        return node->cost;
    int added = 0;
    blGraphNode* graphNode = node->node;
    for (u32 i = 0; i < graphNode->numEdges; i++) {
        u32 name = graphNode->edges[i].name;
        s32 cost = static_cast<s32>(graphNode->edges[i].weight) + node->cost;
        if (MeetsEdgeReq(graphNode->edges[i].reqs[0]) == 0 || MeetsEdgeReq(graphNode->edges[i].reqs[1]) == 0)
            continue;
        List::ListNode* found;
        if (nodeNameOnList(name, &m_path, found) != 0 || nodeNameOnList(name, &m_closed, found) != 0 ||
            nodeNameOnList(name, &m_open, found) != 0)
            continue;
        blGraphNode* next = nullptr;
        for (u32 j = 0; j < m_nodes.GetNumItems() && next == nullptr; j++) {
            if (m_nodes[j].name == name)
                next = &m_nodes[j];
        }
        List::ListNode* child = new List::ListNode();
        child->cost = cost;
        child->node = next;
        m_open.Push_Back(child);
        added = 1;
    }
    if (added != 0) {
        List::ListItr* itr = m_open.GetTail()->prev;
        while (itr != nullptr && itr->node != nullptr && itr->node != node) {
            int found = Search(itr->node, node);
            m_open.Remove(itr->node);
            if (found >= 0)
                result = found;
            itr = m_open.GetTail()->prev;
        }
    }
    if (result < 0) {
        m_closed.Push_Back(node);
        m_path.Remove(node);
    }
    return result;
}

// 000ce6dc
void BlGraph::ClearLists()
{
    for (List::ListItr* itr = m_open.GetHead(); itr != nullptr && itr != m_open.GetTail(); itr = itr->next) {
        m_closed.Remove(itr->node);
        m_path.Remove(itr->node);
    }
    m_open.Clear();
    for (List::ListItr* itr = m_closed.GetHead(); itr != nullptr && itr != m_closed.GetTail(); itr = itr->next)
        m_path.Remove(itr->node);
    m_closed.Clear();
    m_path.Clear();
}

// 000ce7ac: the path from the start node to name, or null.
BlGraph::List* BlGraph::FindNode(u32 name)
{
    if (m_pStart == nullptr)
        return nullptr;
    ClearLists();
    m_target = name;
    List::ListNode* start = new List::ListNode();
    start->cost = 0;
    start->node = m_pStart;
    if (Search(start, nullptr) < 0)
        return nullptr;
    return &m_path;
}

} // namespace bloo
