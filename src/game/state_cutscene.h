// the cut-scene state (state_cutscene.cpp): plays episodeN.zfcs, a list of scene, animation, sound, script and text
// commands.
#pragma once

#include "bl.h"
#include "bl_mutablearray.h"
#include "bl_stringtable.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class DPlayer;
class blEvent;
class blSceneObject;

// a cut-scene command, ARM size 0x14.
struct CutSceneCommand {
    u32 type;         // 0x00: hash of load, play, stop, loop, fadein, fadeout, replace, run, sfx, music
    u32 delay;        // 0x04: ms to wait before the next command (0: wait for the command)
    u32 param;        // 0x08: anim state flag, sound loop count
    const char* text; // 0x0c: the caption, lines split by '|'
    const char* name; // 0x10: the scene, animation, sprite, script or sound
};

class CutSceneState : public virtual blGameState, public blSingleton<CutSceneState> {
public:
    CutSceneState();
    ~CutSceneState();
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    void HandleTouch(blEvent* event);
    void SkipCutScene(blEvent* event);
    void Bail(blEvent* event);
    void ContinueCB(blEvent* event);
    void UnloadedCallback(blEvent* event);
    blErrorCode SerializeIn(const char* file);
    int HandleBackKey() override;

    blSceneObject* m_pScene;                  // 0x004
    blSceneObject* m_pSkip;                   // 0x008: skip_cinematic.bl2d
    blSceneObject* m_pText;                   // 0x00c
    DPlayer* m_pPlayer;                       // 0x010
    u32 m_music;                              // 0x014: the playing music's hash
    u32 m_command;                            // 0x018: the next command
    int m_waiting;                            // 0x01c
    u32 m_line;                               // 0x020: the next caption line
    u32 m_script;                             // 0x024: the running script's hash
    char m_text[0x100];                       // 0x028: the caption, split in place
    char m_sceneName[0x80];                   // 0x128
    blMutableArray<CutSceneCommand> m_commands; // 0x1a8
    blMutableArray<char*> m_lines;            // 0x1b4
    blStringTable m_strings;                  // 0x1c0
};
CHECK_OFFSET(CutSceneState, m_commands, 0x1a8);
CHECK_OFFSET(CutSceneState, m_strings, 0x1c0);
