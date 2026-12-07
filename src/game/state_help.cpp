// the help menu: links out, the device id (copied to the clipboard) and the app version.
#include "state_help.h"
#include "PortConfig.h"

#include "Decomp.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "global.h"
#include "zamf_utilities.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"

// 00265514 (emitted in state_settings' object)
HelpState::HelpState()
{
    m_pScene = nullptr;
}

// 00233e34 (00233e18 thunk)
void HelpState::Init()
{
    char version[0x80];
    m_pScene = blSceneObject::CreateAsBl2D("help_menu.bl2d", kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pScene);
    m_pScene->SetTouchable(1);
    m_pScene->FlipY();
    m_pScene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    m_pScene->SetPosition((f32)(BlGraphics_GetScreenWidth() >> 1), (f32)(BlGraphics_GetScreenHeight() >> 1));
    blSingleton<blEffectManager>::Instance()->MakeButton<HelpState>(m_pScene, BlHash("close_btn"),
        BlHash("close_btn_down"), this, &HelpState::HandleButtonTouch, BlHash("close_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<HelpState>(m_pScene, BlHash("facebook_btn"),
        BlHash("facebook_btn_down"), this, &HelpState::HandleButtonTouch, BlHash("facebook_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<HelpState>(m_pScene, BlHash("privacy_btn"),
        BlHash("privacy_btn_down"), this, &HelpState::HandleButtonTouch, BlHash("privacy_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<HelpState>(m_pScene, BlHash("copyid_btn"),
        BlHash("copyid_btn_down"), this, &HelpState::HandleButtonTouch, BlHash("copyid_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    blSingleton<blEffectManager>::Instance()->MakeButton<HelpState>(m_pScene, BlHash("support_btn"),
        BlHash("support_btn_down"), this, &HelpState::HandleButtonTouch, BlHash("support_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    // faithful: the licensing button is named privacy_btn
    blSingleton<blEffectManager>::Instance()->MakeButton<HelpState>(m_pScene, BlHash("licensing_btn"),
        BlHash("licensing_btn_down"), this, &HelpState::HandleButtonTouch, BlHash("privacy_btn"), nullptr, 0, 0,
        blEffectManager::kDefaultButtonSound);
    ReplaceSpriteWithText(m_pScene,
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Help & Support", 0x81), BlHash("help_title"),
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene,
        blSingleton<blStringManager>::Instance()->GetLocalizedString("privacy/terms", 0x81), BlHash("privacy_text"),
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene,
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Facebook Page", 0x81), BlHash("facebook_text"),
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, blSingleton<blStringManager>::Instance()->GetLocalizedString("Support", 0x81),
        BlHash("support_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, blSingleton<blStringManager>::Instance()->GetLocalizedString("Copy ID", 0x81),
        BlHash("copyid_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene,
        blSingleton<blStringManager>::Instance()->GetLocalizedString("open source licensing", 0x81),
        BlHash("licensing_text"), GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 1);
    ReplaceSpriteWithText(m_pScene, BlGetDeviceID(), BlHash("id_name"), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 1);
    BlStrPrintf(__FILE__, __LINE__, version, 0x80, "ZAMF v%s", BlGetAppVersion());
    ReplaceSpriteWithText(m_pScene, version, BlHash("game_version_number"), GetDefaultFontForDevice(),
        kZAMF_DefaultFontMaterial, 1);
    // port: no facebook page link on the ports (user decision).
    if (!PortConfig_Facebook()) {
        blSingleton<blEffectManager>::Instance()->DisableButton(m_pScene, BlHash("facebook_btn"), 1);
        m_pScene->HideBl2DSprite(BlHash("facebook_text"));
    }
}

// 0023452c (00234510 thunk)
void HelpState::Cleanup()
{
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
}

// 00234574 (00234558 thunk)
void HelpState::Pause()
{
}

// 00234598 (0023457c thunk)
void HelpState::Resume()
{
}

// 002345c4 (002345a0 thunk)
void HelpState::Update(IGame* game)
{
}

// 002345f0 (002345d0 thunk)
blSceneObject* HelpState::GetMainScene() const
{
    return m_pScene;
}

// 00234600
void HelpState::HandleButtonTouch(blEvent* event)
{
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == BlHash("close_btn") || sprite == BlHash("close_btn_down")) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::PopTransitionCallback, nullptr);
    } else if (sprite == BlHash("copyid_btn") || sprite == BlHash("copyid_btn_down")) {
        BlCopyStringToClipboard(BlGetDeviceID());
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = blSingleton<blStringManager>::Instance()->GetLocalizedString("Device ID Copied", 0x81);
        popup->ShowOKPopup(title, blSingleton<blStringManager>::Instance()->GetLocalizedString(
                                      "Your device ID has been copied into the clip board.", 0x81));
    } else if (sprite == BlHash("privacy_btn") || sprite == BlHash("privacy_btn_down")) {
        BlOpenUrl("http://www.glu.com/privacy");
    } else if (sprite == BlHash("support_btn") || sprite == BlHash("support_btn_down")) {
        BlOpenUrl("http://www.glu.com/support");
    } else if (sprite == BlHash("facebook_btn") || sprite == BlHash("facebook_btn_down")) {
        BlOpenUrl("http://www.facebook.com/156965851130038");
    } else if (sprite == BlHash("licensing_btn") || sprite == BlHash("licensing_btn_down")) {
        BlShowLicensingDialog();
    }
}

// 00234870 (00234850 thunk)
int HelpState::HandleBackKey()
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pScene, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(&blStateManager::PopTransitionCallback, nullptr);
    return 1;
}
