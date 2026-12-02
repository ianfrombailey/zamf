#include "bl_gameobject.h"

// 003ff704, set by this object's static init 000cdf4c (_INIT_4 000cdf90).
u32 kSerialization_NetworkDataTypeID = BlHash("serialization_network_data");

// 000cd95c
blGameObject::blGameObject()
{
}

// 000cd988
blGameObject::~blGameObject()
{
}

static void L_ResetGameObject(blGameObject* object)
{
    object->m_transform.a = 1.0f;
    object->m_transform.b = 0.0f;
    object->m_transform.c = 0.0f;
    object->m_transform.d = 1.0f;
    object->m_transform.tx = 0.0f;
    object->m_transform.ty = 0.0f;
    object->m_touchable = 1;
    object->m_width = 0.0f;
    object->m_height = 0.0f;
}

// 000cd9e8
void blGameObject::CreateGO()
{
    CreateEH();
    L_ResetGameObject(this);
}

// 000cda34
void blGameObject::DestroyGO()
{
    L_ResetGameObject(this);
    DestroyEH();
}

// 000cda80
int blGameObject::UnderTouch(blVec2 point)
{
    return 0;
}

// 000cda94
void blGameObject::SetPosition(blVec2 position)
{
    m_transform.tx = position.x;
    m_transform.ty = position.y;
}

// 000cdab4
void blGameObject::SetPosition(f32 x, f32 y)
{
    m_transform.tx = x;
    m_transform.ty = y;
}

// 000cdad4
blVec2 blGameObject::GetPosition()
{
    blVec2 position = {m_transform.tx, m_transform.ty};
    return position;
}

// 000cdaf4
f32 blGameObject::GetWidth()
{
    return m_width * m_transform.a;
}

// 000cdb1c
f32 blGameObject::GetHeight()
{
    return m_height * m_transform.d;
}

// 000cdb44
blVec2 blGameObject::GetDims()
{
    blVec2 dims;
    dims.x = GetWidth();
    dims.y = GetHeight();
    return dims;
}

// 000cdb80
blVec2 blGameObject::GetRealDims()
{
    blVec2 dims;
    dims.x = GetRealWidth();
    dims.y = GetRealHeight();
    return dims;
}

// 000cdbb0
void blGameObject::SetWidth(f32 width)
{
    m_width = width;
}

// 000cdbc4
void blGameObject::SetHeight(f32 height)
{
    m_height = height;
}

// 000cdbd8
f32 blGameObject::GetRealWidth()
{
    return m_width;
}

// 000cdbec
f32 blGameObject::GetRealHeight()
{
    return m_height;
}

// 000cdc00
blMat2x3 blGameObject::GetTransform()
{
    return m_transform;
}

// 000cdc20: centred on the position, sized by the scaled dims.
blRect blGameObject::GetBounds()
{
    blRect bounds;
    bounds.min.x = m_transform.tx - (m_width * m_transform.a) / 2.0f;
    bounds.min.y = m_transform.ty - (m_height * m_transform.d) / 2.0f;
    bounds.max.x = m_transform.tx + (m_width * m_transform.a) / 2.0f;
    bounds.max.y = m_transform.ty + (m_height * m_transform.d) / 2.0f;
    return bounds;
}

// 000c0adc
void blGameObject::SetX(f32 x)
{
    m_transform.tx = x;
}

// 000c0af0
void blGameObject::SetY(f32 y)
{
    m_transform.ty = y;
}

// 000c0b04
void blGameObject::SetTouchable(int touchable)
{
    m_touchable = touchable;
}

// 000cb688
int blGameObject::GetTouchable()
{
    return m_touchable;
}

// 000e6440
void blGameObject::SetTransform(blMat2x3 transform)
{
    m_transform = transform;
}
