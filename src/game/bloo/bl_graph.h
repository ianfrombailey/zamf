// a graph of named nodes loaded from a 'ZFEG' file, searched depth first for a path. from bl_graph.cpp.
#pragma once

#include "bl_guardedarray.h"
#include "bl_mutablearray.h"

namespace bloo {

struct blGraphNode {
    // an edge to the node named name. ARM size 0x1c.
    struct EdgeNode {
        // 000cdfa4
        EdgeNode()
        {
            node = nullptr;
            name = 0;
            weight = 0;
            for (u32 i = 0; i < 4; i++)
                reqs[i] = 0;
        }

        blGraphNode* node; // 0x00: set by Reconnect
        u32 name; // 0x04
        u32 weight; // 0x08
        blGuardedArray<u32, 4> reqs; // 0x0c: the first two are checked with MeetsEdgeReq
    };

    // 000ce024
    blGraphNode()
    {
        numEdges = 0;
        name = 0;
    }

    u32 numEdges; // 0x000
    blGuardedArray<EdgeNode, 9> edges; // 0x004
    u32 name; // 0x100
    u32 unknown104; // 0x104
};
CHECK_OFFSET(blGraphNode, name, 0x100);
CHECK_SIZE(blGraphNode, 0x108);

struct blGraphIterator {
    // 000ce04c
    blGraphIterator()
    {
        node = nullptr;
        cost = -1;
    }

    blGraphNode* node; // 0x0
    s32 cost; // 0x4
};

// a list of owned nodes with an end item, whose prev is the last item.
template <class T> class blShittyList {
public:
    struct ListNode : public T {
        // 000ce6c4
        ListNode() {}
    };

    struct ListItr {
        // 001c725c
        ListItr()
        {
            node = nullptr;
            next = nullptr;
            prev = nullptr;
        }

        // 000cec28
        ListItr(ListNode* value)
        {
            node = value;
            next = nullptr;
            prev = nullptr;
        }

        // 000ce830
        ~ListItr()
        {
            if (node != nullptr) {
                delete node;
                node = nullptr;
            }
        }

        ListNode* node; // 0x0
        ListItr* next; // 0x4
        ListItr* prev; // 0x8
    };

    // 001c4a38
    blShittyList()
    {
        m_pHead = nullptr;
        m_end.next = &m_end;
    }

    // 000ce944
    ListItr* GetHead() { return m_pHead; }

    // 000cea60
    ListItr* GetTail() { return &m_end; }

    // 000cebd8
    ListItr* Get(ListNode* node)
    {
        if (node == nullptr)
            return nullptr;
        for (ListItr* itr = m_pHead; itr != nullptr && itr != &m_end; itr = itr->next) {
            if (itr->node == node)
                return itr;
        }
        return nullptr;
    }

    // 000ce954: puts node after the item holding after, or first. as a first item it takes the old head's next.
    void Insert(ListNode* node, ListNode* after)
    {
        ListItr* previous = Get(after);
        ListItr* itr = Get(node);
        if (itr == nullptr)
            itr = new ListItr(node);
        itr->prev = previous;
        if (previous == nullptr) {
            if (m_pHead == nullptr) {
                itr->next = &m_end;
            } else {
                itr->next = m_pHead->next;
                m_pHead->prev = itr;
            }
            m_pHead = itr;
        } else {
            itr->next = previous->next;
            previous->next = itr;
        }
    }

    // 000ce9f0
    void Push_Back(ListNode* node)
    {
        ListItr* itr = Get(node);
        if (itr == nullptr)
            itr = new ListItr(node);
        if (m_end.prev == nullptr) {
            m_pHead = itr;
        } else {
            itr->prev = m_end.prev;
            itr->prev->next = itr;
        }
        m_end.prev = itr;
        itr->next = &m_end;
    }

    // 000cea70: unlinks the item and keeps it. a removed head is replaced by its prev, as in the original.
    void Remove(ListNode* node)
    {
        ListItr* itr = Get(node);
        if (itr == nullptr || itr->next == nullptr)
            return;
        if (m_pHead == itr)
            m_pHead = itr->prev;
        else
            itr->prev->next = itr->next;
        itr->next->prev = itr->prev;
        itr->prev = nullptr;
        itr->next = itr->prev;
    }

    // 000cead4
    void Clear()
    {
        ListItr* itr = m_pHead;
        while (itr != nullptr && itr != &m_end) {
            ListItr* next = itr->next;
            if (itr != nullptr)
                delete itr;
            itr = next;
        }
        m_pHead = nullptr;
        m_end.prev = nullptr;
    }

    ListItr* m_pHead; // 0x0
    ListItr m_end; // 0x4
};

int MeetsEdgeReq(u32 req);

class BlGraph {
public:
    typedef blShittyList<blGraphIterator> List;

    // 001aad5c
    BlGraph()
    {
        m_pStart = nullptr;
        m_unknown38 = 0;
    }

    blErrorCode ParseGraph(const char* path);
    bool Reconnect();
    int NodeConnectsNode(const blGraphNode* node, const blGraphNode* other);
    int nodeNameOnList(u32 name, List* list, List::ListNode*& found);
    int Search(List::ListNode* node, List::ListNode* after);
    void ClearLists();
    List* FindNode(u32 name);

    u32 m_target; // 0x00
    List m_path; // 0x04
    List m_open; // 0x14
    List m_closed; // 0x24
    blGraphNode* m_pStart; // 0x34
    u32 m_unknown38; // 0x38
    blMutableArray<blGraphNode> m_nodes; // 0x3c
};
CHECK_OFFSET(BlGraph, m_pStart, 0x34);
CHECK_OFFSET(BlGraph, m_nodes, 0x3c);

} // namespace bloo
