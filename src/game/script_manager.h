// the script manager (script_manager.cpp, object name not known): the scripts a marker or cutscene can run, each a
// set of callbacks taking a blEvent whose type is the script name and whose user data is the marker.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_callbackwrapper.h"

// ARM size 0x2c4.
class ScriptManager : public blSingleton<ScriptManager> {
public:
    // ARM size 0x58.
    struct SScript {
        u32 m_name;                   // 0x00
        blCallbackWrapper m_create;   // 0x04
        blCallbackWrapper m_destroy;  // 0x10
        blCallbackWrapper m_update;   // 0x1c
        blCallbackWrapper m_activate; // 0x28
        blCallbackWrapper m_complete; // 0x34
        blCallbackWrapper m_clear;    // 0x40: ResetAllScriptData, called with no event
        blCallbackWrapper m_byMarker; // 0x4c: replaces the event's user data when the marker is the script's
    };

    ScriptManager();
    ~ScriptManager();
    void Init();
    // the marker is a hash or, for cutscene scripts, the scene object; uintptr_t keeps the pointer on 64-bit hosts.
    void Create(u32 script, uintptr_t marker);
    void Complete(u32 script, u32 marker);
    void Activate(u32 script, u32 marker);
    void Update(u32 script, void* data);
    u32 HasScript(u32 script);
    void ResetAllScriptData();
    void Destroy(u32 script);
    u32 ScriptNameByMarker(u32 marker);
    // 0030c12c
    static void Create() { blSingleton<ScriptManager>::Create(); }
    // 0030c134
    static void Destroy() { blSingleton<ScriptManager>::Destroy(); }

    // 00212184 (HelicopterScript), 0021229c (TutFleeScript), 002123b4 (GenericScript)
    template <class T>
    void Register(u32 name, T* object, void (T::*create)(blEvent*), void (T::*destroy)(blEvent*),
        void (T::*activate)(blEvent*), void (T::*complete)(blEvent*), void (T::*update)(blEvent*),
        void (T::*clear)(blEvent*), void (T::*byMarker)(blEvent*))
    {
        SScript script;
        script.m_name = name;
        script.m_create.Bind(object, create);
        script.m_destroy.Bind(object, destroy);
        script.m_update.Bind(object, update);
        script.m_activate.Bind(object, activate);
        script.m_complete.Bind(object, complete);
        script.m_clear.Bind(object, clear);
        script.m_byMarker.Bind(object, byMarker);
        m_scripts[m_count++] = script;
    }

    u32 m_count;                         // 0x00
    blGuardedArray<SScript, 8> m_scripts; // 0x04
};

CHECK_OFFSET(ScriptManager, m_scripts, 0x4);
