#include "script_manager.h"

#include "generic_script.h"
#include "helicopter_script.h"
#include "tut_flee_script.h"

// 00211808
ScriptManager::ScriptManager()
{
    m_count = 0;
}

// 0021183c
ScriptManager::~ScriptManager()
{
    blSingleton<GenericScript>::Destroy();
}

// 00211878
void ScriptManager::Init()
{
    blSingleton<GenericScript>::Create();
    GenericScript* generic = blSingleton<GenericScript>::Instance();

    Register<HelicopterScript>(BlHash("helicopter_script"), new HelicopterScript(), &HelicopterScript::Create,
        &HelicopterScript::Destroy, &HelicopterScript::Activate, &HelicopterScript::Complete,
        &HelicopterScript::Update, &HelicopterScript::ClearData, &HelicopterScript::GetScriptByMarker);
    Register<TutFleeScript>(BlHash("tut_fleeing"), new TutFleeScript(), &TutFleeScript::Create,
        &TutFleeScript::Destroy, &TutFleeScript::Activate, &TutFleeScript::Complete, &TutFleeScript::Update,
        &TutFleeScript::Activate, &TutFleeScript::GetScriptByMarker);
    Register<GenericScript>(BlHash("halloween_script"), generic, &GenericScript::Create, &GenericScript::Destroy,
        &GenericScript::Activate, &GenericScript::Complete, &GenericScript::Update, &GenericScript::ClearData,
        &GenericScript::GetScriptByMarker);
    Register<GenericScript>(BlHash("christmas_script"), generic, &GenericScript::Create, &GenericScript::Destroy,
        &GenericScript::Activate, &GenericScript::Complete, &GenericScript::Update, &GenericScript::ClearData,
        &GenericScript::GetScriptByMarker);
}

// 00211cc4
void ScriptManager::Create(u32 script, uintptr_t marker)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_scripts[i].m_name == script) {
            blEvent event;
            event.m_type = script;
            event.m_pUserData = reinterpret_cast<void*>(marker);
            m_scripts[i].m_create.Call(&event);
            return;
        }
    }
}

// 00211d44
void ScriptManager::Complete(u32 script, u32 marker)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_scripts[i].m_name == script) {
            blEvent event;
            event.m_type = script;
            event.m_pUserData = reinterpret_cast<void*>(static_cast<uintptr_t>(marker));
            m_scripts[i].m_complete.Call(&event);
            return;
        }
    }
}

// 00211dc4
void ScriptManager::Activate(u32 script, u32 marker)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_scripts[i].m_name == script) {
            blEvent event;
            event.m_type = script;
            event.m_pUserData = reinterpret_cast<void*>(static_cast<uintptr_t>(marker));
            m_scripts[i].m_activate.Call(&event);
            return;
        }
    }
}

// 00211e44
void ScriptManager::Update(u32 script, void* data)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_scripts[i].m_name == script) {
            blEvent event;
            event.m_type = script;
            event.m_pUserData = data;
            m_scripts[i].m_update.Call(&event);
            return;
        }
    }
}

// 00211ec4
u32 ScriptManager::HasScript(u32 script)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_scripts[i].m_name == script)
            return 1;
    }
    return 0;
}

// 00211f18
void ScriptManager::ResetAllScriptData()
{
    for (u32 i = 0; i < m_count; i++)
        m_scripts[i].m_clear.Call(nullptr);
}

// 00211f5c: an unknown script destroys the generic script singleton instead.
void ScriptManager::Destroy(u32 script)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_scripts[i].m_name == script) {
            blEvent event;
            event.m_type = script;
            m_scripts[i].m_destroy.Call(&event);
            return;
        }
    }
    blSingleton<GenericScript>::Destroy();
}

// 00211fd8: asks each script in turn; one that owns the marker swaps the event's user data for its own data.
u32 ScriptManager::ScriptNameByMarker(u32 marker)
{
    void* const markerData = reinterpret_cast<void*>(static_cast<uintptr_t>(marker));
    for (u32 i = 0; i < m_count; i++) {
        if (m_scripts[i].m_name != 0) {
            blEvent event;
            event.m_type = m_scripts[i].m_name;
            event.m_pUserData = markerData;
            m_scripts[i].m_byMarker.Call(&event);
            if (event.m_pUserData != nullptr && event.m_pUserData != markerData)
                return m_scripts[i].m_name;
        }
    }
    return 0;
}
