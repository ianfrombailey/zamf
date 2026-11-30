// the class is inline in bl_jsonprocessor.h; these are the out of line copies (000d84e0.. and 0010002c..).
#include "bl_jsonprocessor.h"

#include "libjson.h"

// 000d84e0
blJSONProcessor::blJSONProcessor()
{
    BlMemZero(m_output, sizeof(m_output));
    DumpAllJSONNodes();
}

// 000d851c
blJSONProcessor::~blJSONProcessor()
{
    BlMemZero(m_output, sizeof(m_output));
    DumpAllJSONNodes();
}

// 000d8558
void blJSONProcessor::PushJArray(void* array)
{
    json_push_back(static_cast<JSONNODE*>(m_nodes.Top()), static_cast<JSONNODE*>(array));
}

// 000d857c
void* blJSONProcessor::CreateJArray(const char* name)
{
    JSONNODE* array = json_new(JSON_ARRAY);
    json_set_name(array, name);
    return array;
}

// 000d85a4
void blJSONProcessor::PushJArrayEntry(void* array, const char* value)
{
    json_push_back(static_cast<JSONNODE*>(array), json_new_a("", value));
}

// 0010002c: the root node keeps no name.
void blJSONProcessor::OpenJNode(const char* name)
{
    JSONNODE* node = json_new(JSON_NODE);
    if (!m_nodes.IsEmpty())
        json_set_name(node, name);
    m_nodes.Push(node);
}

// 00100070
void blJSONProcessor::OpenJArray(const char* name)
{
    JSONNODE* array = json_new(JSON_ARRAY);
    bool named = name != nullptr && BlStrLen(name) != 0;
    if (named)
        json_set_name(array, name);
    m_nodes.Push(array);
}

// 001000bc: the last one closed goes back on the stack as the root.
void blJSONProcessor::CloseJArray()
{
    void* array = m_nodes.Pop();
    if (!m_nodes.IsEmpty())
        json_push_back(static_cast<JSONNODE*>(m_nodes.Top()), static_cast<JSONNODE*>(array));
    else
        m_nodes.Push(array);
}

// 0010010c
void blJSONProcessor::PushJNode(const char* name, char* value)
{
    JSONNODE* parent = static_cast<JSONNODE*>(m_nodes.Top());
    json_push_back(parent, json_new_a(name, value));
}

// 0010013c
void blJSONProcessor::PushJNode(const char* name, const char* value)
{
    JSONNODE* parent = static_cast<JSONNODE*>(m_nodes.Top());
    json_push_back(parent, json_new_a(name, value));
}

// 0010016c
void blJSONProcessor::PushJNode(const char* name, u32 value)
{
    JSONNODE* parent = static_cast<JSONNODE*>(m_nodes.Top());
    json_push_back(parent, json_new_i(name, value));
}

// 002fa774
void blJSONProcessor::PushJNode(const char* name, int value)
{
    JSONNODE* parent = static_cast<JSONNODE*>(m_nodes.Top());
    json_push_back(parent, json_new_i(name, value));
}

// 0010019c: the value goes through a float first.
void blJSONProcessor::PushJNode(const char* name, f64 value)
{
    f32 narrowed = static_cast<f32>(value);
    JSONNODE* parent = static_cast<JSONNODE*>(m_nodes.Top());
    json_push_back(parent, json_new_f(name, narrowed));
}

// 001001e4
void blJSONProcessor::PushJNode(const char* name, const u8* data, u32 size)
{
    JSONNODE* node = json_new(JSON_NODE);
    json_set_name(node, name);
    json_set_binary(node, data, size);
    json_push_back(static_cast<JSONNODE*>(m_nodes.Top()), node);
}

// 00100230
void blJSONProcessor::CloseJNode()
{
    void* node = m_nodes.Pop();
    if (!m_nodes.IsEmpty())
        json_push_back(static_cast<JSONNODE*>(m_nodes.Top()), static_cast<JSONNODE*>(node));
    else
        m_nodes.Push(node);
}

// 00100280
bool blJSONProcessor::HasPendingNodes()
{
    return !m_nodes.IsEmpty();
}

// 000d85d4: writes the root into the output and frees every node.
u32 blJSONProcessor::BuildJSON()
{
    BlMemZero(m_output, sizeof(m_output));
    if (m_nodes.IsEmpty())
        return 0;
    JSONNODE* root = static_cast<JSONNODE*>(m_nodes.Pop());
    json_char* text = json_write(root);
    BlStrCpy(m_output, text, sizeof(m_output));
    u32 length = BlStrLen(m_output);
    json_delete(root);
    DumpAllJSONNodes();
    return length;
}

// 000d8664
const char* blJSONProcessor::GetJSONOutput()
{
    return m_output;
}

// 000d8674: only the top node is deleted (it owns its children once closed); the rest are dropped.
void blJSONProcessor::DumpAllJSONNodes()
{
    if (m_nodes.IsEmpty())
        return;
    JSONNODE* top = static_cast<JSONNODE*>(m_nodes.Pop());
    while (!m_nodes.IsEmpty())
        m_nodes.Pop();
    json_delete(top);
}
