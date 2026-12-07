// the game state stack (bl_statemanager.cpp). a state pushed or changed to starts on the next Update.
#pragma once

#include "bl_singleton.h"
#include "bl_stack.h"

class blEvent;
class blSceneObject;
class blStateManager;
class IGame;

// a screen of the game. ARM size 4 (the vtable).
class blGameState {
public:
    // 001aac40
    blGameState() {}

    virtual void Init() = 0;
    virtual void Cleanup() = 0;
    virtual void Pause() = 0;
    virtual void Resume() = 0;
    virtual void Update(IGame* game) = 0;
    virtual blSceneObject* GetMainScene() const = 0;
    // 001aac34
    virtual int HandleBackKey() { return 0; }

    void ChangeState(blStateManager* manager, blGameState* state);
};

class blStateManager : public blSingleton<blStateManager> {
public:
    blStateManager();
    ~blStateManager();
    void Init();
    void Cleanup();
    void Clear();
    void ChangeState(blGameState* state);
    void PushState(blGameState* state);
    void PopState();
    void Update();
    // tween callbacks: the state is the event's user data.
    static void PushTransitionCallback(blEvent* event);
    static void ChangeTransitionCallback(blEvent* event);
    static void ClearTransitionCallback(blEvent* event);
    static void PopTransitionCallback(blEvent* event);
    blGameState* CurrentState();
    blGameState* NextState();

    blStack<blGameState*, 32> m_states; // 0x00
    u32 m_unknownC;                     // 0x0c
    blGameState* m_pNextState;          // 0x10: pushed and started by the next Update
};
