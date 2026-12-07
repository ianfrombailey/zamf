// the game state stack.
#include "bl_statemanager.h"
#include "bl_eventmanager.h"
#include "bl_popup.h"

// 000f4f74
void blGameState::ChangeState(blStateManager* manager, blGameState* state)
{
    manager->ChangeState(state);
}

// 000f4f90
blStateManager::blStateManager()
{
    m_unknownC = 0;
}

// 000f4fc0
blStateManager::~blStateManager() {}

// 000f4fec
void blStateManager::Init() {}

// 000f4ff4
void blStateManager::Cleanup()
{
    Clear();
}

// 000f5008
void blStateManager::Clear()
{
    blSingleton<blPopup>::Instance()->HidePopup();
    while (!m_states.IsEmpty()) {
        m_states.Top()->Cleanup();
        m_states.Pop();
    }
}

// 000f5050: the top state is cleaned up at once; the new one starts on the next Update. assumes a state is
// running.
void blStateManager::ChangeState(blGameState* state)
{
    blPopup::Instance()->HidePopup();
    m_states.Top()->Cleanup();
    m_states.Pop();
    m_pNextState = state;
}

// 000f508c: pauses the top state unless it is the one pushed again; the new one starts on the next Update.
void blStateManager::PushState(blGameState* state)
{
    blPopup::Instance()->HidePopup();
    if (!m_states.IsEmpty()) {
        if (m_states.Top() == state)
            return;
        m_states.Top()->Pause();
    }
    m_pNextState = state;
}

// 000f50f0
void blStateManager::PopState()
{
    blPopup::Instance()->HidePopup();
    if (!m_states.IsEmpty()) {
        m_states.Top()->Cleanup();
        m_states.Pop();
    }
    if (!m_states.IsEmpty())
        m_states.Top()->Resume();
}

// 000f5160
void blStateManager::Update()
{
    if (m_pNextState != nullptr) {
        m_states.Push(m_pNextState);
        m_pNextState = nullptr;
        m_states.Top()->Init();
        blEventManager::Instance()->ResetActiveTargets();
    }
    if (!m_states.IsEmpty())
        m_states.Top()->Update(nullptr);
}

// 000f51d0
void blStateManager::PushTransitionCallback(blEvent* event)
{
    Instance()->PushState(static_cast<blGameState*>(event->m_pUserData));
}

// 000f51f0
void blStateManager::ChangeTransitionCallback(blEvent* event)
{
    Instance()->ChangeState(static_cast<blGameState*>(event->m_pUserData));
}

// 000f5210
void blStateManager::ClearTransitionCallback(blEvent* event)
{
    Instance()->Clear();
    Instance()->PushState(static_cast<blGameState*>(event->m_pUserData));
}

// 000f523c
void blStateManager::PopTransitionCallback(blEvent* event)
{
    Instance()->PopState();
}

// 000f5254
blGameState* blStateManager::CurrentState()
{
    if (!m_states.IsEmpty())
        return m_states.Top();
    return nullptr;
}

// 000f5284
blGameState* blStateManager::NextState()
{
    return m_pNextState;
}
