// game objects: an event handler with a transform and a size. ARM size 0x3fc.
#pragma once

#include "bl_eventhandler.h"

class blGameObject : public blEventHandler<40> {
public:
    blGameObject();
    virtual ~blGameObject();
    virtual int UnderTouch(blVec2 point);
    virtual f32 GetWidth();
    virtual f32 GetHeight();
    virtual blVec2 GetPosition();
    virtual blMat2x3 GetTransform();
    virtual blRect GetBounds();

    void CreateGO();
    void DestroyGO();
    void SetPosition(blVec2 position);
    void SetPosition(f32 x, f32 y);
    blVec2 GetDims();
    blVec2 GetRealDims();
    void SetWidth(f32 width);
    void SetHeight(f32 height);
    f32 GetRealWidth();
    f32 GetRealHeight();
    void SetX(f32 x);
    void SetY(f32 y);
    void SetTouchable(int touchable);
    int GetTouchable();
    void SetTransform(blMat2x3 transform);

    blMat2x3 m_transform; // 0x3d8: the scale and rotation part sizes the object
    f32 m_width;          // 0x3f0
    f32 m_height;         // 0x3f4
    int m_touchable;      // 0x3f8
};
