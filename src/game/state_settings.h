// the settings menu state (state_settings.cpp): sound, notifications, facebook, help, privacy, restart and quit.
#pragma once

#include "bl.h"
#include "Decomp.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blEvent;
class blSceneObject;

class SettingsState : public virtual blGameState, public blSingleton<SettingsState> {
public:
    SettingsState();
    ~SettingsState();
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    int HandleBackKey() override;
    void WaitOnIssueReporter();
    void EndWaitOnIssueReporter();
    void HandleButtonTouch(blEvent* event);
    void OnFadeOutCB(blEvent* event);
    void OnMenuConfirm(blEvent* event);
    void OnResetConfirm(blEvent* event);
    void RefreshFacebookOnNextUpdate(blEvent* event);
    void RefreshFacebook(blEvent* event);
    void OnFaceBookTouch(blEvent* event);
    void OnTouchIssue(blEvent* event);
    void OnExpireIssue(blEvent* event);

    blSceneObject* m_pScene;              // 0x04: settings_menu.bl2d
    blSceneObject* m_pSoundText;          // 0x08
    blSceneObject* m_pNotificationsText;  // 0x0c
    blSceneObject* m_pFacebookText;       // 0x10
    blSceneObject* m_pFacebookName;       // 0x14
    blSceneObject* m_pCloseButton;        // 0x18: close_btn.bl2d, closes the issue reporter
    blSceneObject* m_pIssueText;          // 0x1c: "Please Wait..."
    u32 m_unknown20;                      // 0x20
    u32 m_unknown24;                      // 0x24
    int m_issueTouched;                   // 0x28
    int m_refreshFacebook;                // 0x2c
};
CHECK_OFFSET(SettingsState, m_pScene, 0x4);
CHECK_OFFSET(SettingsState, m_refreshFacebook, 0x2c);
