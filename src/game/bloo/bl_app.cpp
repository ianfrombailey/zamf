#include "bl_app.h"
#include "PortFrame.h"
#include "GLES2/gl2.h"

#include "bl_filemgr.h"
#include "bl_material.h"
#include "bl_text_manager.h"
#include "bl_fontrenderer.h"
#include "bl_2dscene.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_memcheck.h"
#include "bl_networkmanager.h"
#include "bl_rendermanager.h"
#include "bl_soundmanager.h"
#include "bl_stringmanager.h"
#include "bl_resourcemgr.h"
#include "bl_spriterenderer.h"
#include "bl_tapjoyconnect.h"
#include "jni.h"
#include "zombie_game.h"

#include <cstdlib>
#include <cstring>


// 003feca8
IGame* IGame::s_pGame;

// damage type names (003fecac..003fecbc), set by this object's static init 000c0074 (_INIT_1 000c0120); unused here.
static u32 s_damageNormal = BlHash("normal");
static u32 s_damageFire = BlHash("fire");
static u32 s_damageFrost = BlHash("frost");
static u32 s_damageElectric = BlHash("electric");
static u32 s_damagePoison = BlHash("poison");

// 003ff4e4
static char s_appVersion[32];
// 003ff504
static char s_appName[128];
// 003ff584
static char s_deviceID[128];
// 003ff604
static char s_deviceLanguage[32];

// 003fe010: the content scale against the 1280x768 layout
static f32 s_contentScale = 1.0f;
// 003feccc
static f32 s_screenHeight;
// 003fecd0
static f32 s_screenWidth;
// 003fecd4
static char s_dataDir[516];
// 003feed8
static char s_cacheDir[516];
// 003ff0dc
static char s_externalCacheDir[516];
// 003ff2e0
static char s_externalFilesDir[516];
// the loading screen, 0x34 bytes on arm, allocated by AppCreate and filled by L_LoadSceneProcess.
struct LoadingView {
    u32 m_renderbuffer;         // +00
    blTTFont* m_pFont;          // +04
    void* m_pFontRenderer;      // +08
    blMaterial* m_pMaterial;    // +0c
    u32 m_10;
    u32 m_14;
    bl2DScene* m_pScene;        // +18
    blMaterial* m_pMaterial2;   // +1c
    void* m_pSpriteRenderer;    // +20
    u32 m_frame;                // +24: of the scene's first animation
    u32 m_28;
    u32 m_2c;
    u32 m_30;
};
CHECK_SIZE(LoadingView, 0x34);
CHECK_OFFSET(LoadingView, m_pScene, 0x18);

// 003ff624
static LoadingView* s_pLoadingView;
// 003ff628: the game's Create has run
static u32 s_gameCreated;
// 003ff62c: the game updates and renders
static u32 s_gameRunning;
// 003ff630: the last update showed the forced download progress
static u32 s_wasForceDownloading;
// 003fecc0
static u32 s_fpsStartTime;
// 003fecc4
static f32 s_lastFPS;
// 003fecc8
static u32 s_fpsFrames;
// 003ff634
static u32 s_lastFrameTime;
// 0037d628
static const blVec3 s_zeroVec3 = {0.0f, 0.0f, 0.0f};

// 003fec98
JavaVM* s_pBlJNI_Vm;
// 003fec9c
JNIEnv* s_pBlJNI_Env;
// 003feca4: the java PlayGameServicesGlu class, as a global reference
jobject gpgs;

// 003feca0: the java BlammoRenderer, as a global reference
jobject s_BlJNI_jobj;

// 000bd880
void IGame::SetGame(IGame* game)
{
    s_pGame = game;
}

// 000bd89c
IGame* IGame::GetGame()
{
    return s_pGame;
}

// 000bd908
u32 BlGetAppMajorVersionFromString(const char* version)
{
    char text[32];
    BlStrCpy(text, version, sizeof(text));
    char* token = strtok(text, ".");
    return token != nullptr ? atoi(token) : 0;
}

// 000bd980
u32 BlGetAppMinorVersionFromString(const char* version)
{
    char text[32];
    BlStrCpy(text, version, sizeof(text));
    char* token = strtok(text, ".");
    if (token != nullptr) {
        token = strtok(nullptr, ".");
        if (token != nullptr)
            return atoi(token);
    }
    return 0;
}

// 000bda14
u32 BlGetAppPatchVersionFromString(const char* version)
{
    char text[32];
    BlStrCpy(text, version, sizeof(text));
    char* token = strtok(text, ".");
    if (token != nullptr) {
        token = strtok(nullptr, ".");
        if (token != nullptr) {
            token = strtok(nullptr, ".");
            if (token != nullptr)
                return atoi(token);
        }
    }
    return 0;
}

// 000bdac0
u32 BlConvertVersionStringToEncodedUInt(const char* version)
{
    u32 major = BlGetAppMajorVersionFromString(version);
    u32 minor = BlGetAppMinorVersionFromString(version);
    u32 patch = BlGetAppPatchVersionFromString(version);
    return (minor << 16) + patch + (major << 24);
}

// 000bdb08
u32 BlGetAppVersionAsEncodedUInt()
{
    return BlConvertVersionStringToEncodedUInt(BlGetAppVersion());
}

// 000bdb1c: the minor field is taken with a shift of 12, not 16, as in the original.
s32 BlCompareVersionEncodedUInt(u32 a, u32 b)
{
    u32 majorA = a >> 24;
    u32 minorA = (a & 0xff0000) >> 12;
    u32 patchA = a & 0xffff;
    u32 majorB = b >> 24;
    u32 minorB = (b & 0xff0000) >> 12;
    u32 patchB = b & 0xffff;
    if (majorA > majorB)
        return 1;
    if (majorA < majorB)
        return -1;
    if (minorA > minorB)
        return 1;
    if (minorA < minorB)
        return -1;
    if (patchA > patchB)
        return 1;
    if (patchA < patchB)
        return -1;
    return 0;
}

// 000bdbac
s32 BlCompareVersionStrings(const char* a, const char* b)
{
    u32 majorA = BlGetAppMajorVersionFromString(a);
    u32 minorA = BlGetAppMinorVersionFromString(a);
    u32 patchA = BlGetAppPatchVersionFromString(a);
    u32 majorB = BlGetAppMajorVersionFromString(b);
    u32 minorB = BlGetAppMinorVersionFromString(b);
    u32 patchB = BlGetAppPatchVersionFromString(b);
    if (majorA > majorB)
        return 1;
    if (majorA < majorB)
        return -1;
    if (minorA > minorB)
        return 1;
    if (minorA < minorB)
        return -1;
    if (patchA > patchB)
        return 1;
    if (patchA < patchB)
        return -1;
    return 0;
}

// 000bdc54
IGame* ZombieGame::CreateGame()
{
    IGame::SetGame(new ZombieGame());
    return IGame::GetGame();
}

// 000bdc90
void BlSetAppVersion(char* version)
{
    BlStrCpy(s_appVersion, version, sizeof(s_appVersion));
}

// 000bdcbc
const char* BlGetAppVersion()
{
    return s_appVersion;
}

// 000bdcc8
void BlSetAppName(char* name)
{
    BlStrCpy(s_appName, name, sizeof(s_appName));
}

// 000bdcf4
const char* BlGetAppName()
{
    return s_appName;
}

// 000bdd00
const char* BlGetDeviceID()
{
    return s_deviceID;
}

// 000bdd0c
void BlSetDeviceName(char* name)
{
}

// 000bdd14
const char* BlGetDeviceName()
{
    return "NULL";
}

// 000bdd20
void BlSetDeviceID(const char* id)
{
    BlStrCpy(s_deviceID, id, sizeof(s_deviceID));
    BlTapjoyConnect_SetUserId(BlGetTapjoyInstance(), id);
}

// 000bdd60
const char* BlGetDeviceLanguage()
{
    return s_deviceLanguage;
}

// 000bdd6c
ZombieGame* GetApp()
{
    return dynamic_cast<ZombieGame*>(IGame::GetGame());
}

// 000bdda4: asks the java renderer to present the frame.
void Android_SwapBuffer()
{
    bool attached = false;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    if (env == nullptr) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        attached = true;
    }
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "swapBuffer", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
}

// the loading font for the device language: a cjk font where there is one, the shared ncjk font for european
// languages, else calibri. zh-Hant also checks for the zh-hans file, as in the original.
static blTTFont* L_LoadLoadingFont()
{
    u32 language = BlHash(BlGetDeviceLanguage());
    if (BlHash("zh-Hans") == language && BlResourceMgr_BlFileExists("zh-hans_24.blfn"))
        return BlResourceMgr_LoadTTFontInt("zh-Hans_24.blfn", nullptr, nullptr, nullptr, __FILE__, __LINE__);
    if (BlHash("zh-Hant") == language && BlResourceMgr_BlFileExists("zh-hans_24.blfn"))
        return BlResourceMgr_LoadTTFontInt("zh-Hant_24.blfn", nullptr, nullptr, nullptr, __FILE__, __LINE__);
    if (BlHash("ja") == language && BlResourceMgr_BlFileExists("ja_24.blfn"))
        return BlResourceMgr_LoadTTFontInt("ja_24.blfn", nullptr, nullptr, nullptr, __FILE__, __LINE__);
    if (BlHash("ko") == language && BlResourceMgr_BlFileExists("ko_24.blfn"))
        return BlResourceMgr_LoadTTFontInt("ko_24.blfn", nullptr, nullptr, nullptr, __FILE__, __LINE__);
    if ((BlHash("fr") == language || BlHash("ru") == language || BlHash("pt") == language ||
            BlHash("it") == language || BlHash("de") == language || BlHash("es") == language) &&
        BlResourceMgr_BlFileExists("ncjk_24.blfn"))
        return BlResourceMgr_LoadTTFontInt("ncjk_24.blfn", nullptr, nullptr, nullptr, __FILE__, __LINE__);
    return BlResourceMgr_LoadTTFontInt("calibrib_28px_medium.blfn", nullptr, nullptr, nullptr, __FILE__, __LINE__);
}

// 0037d664
static const blMat2x3 s_identityMatrix = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
// 0037d644
static const blVec2 s_unitScale = {1.0f, 1.0f};

// 000bde58: the first call loads the loading screen (ui material, sprite renderer, scene, font); later calls draw it
// with progress (a f32, below 0 for none; a null progress hides the bar), the percentage and the loading tip.
blErrorCode L_LoadSceneProcess(void* progress)
{
    char percent[32];
    char percentText[32];
    char tip[516];
    LoadingView* view = s_pLoadingView;
    if (view == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (view->m_pScene == nullptr) {
        view->m_pMaterial2 = BlResourceMgr_LoadMaterialInt("ui.blmt", nullptr, nullptr, __FILE__, __LINE__);
        if (s_pLoadingView->m_pMaterial2 == nullptr)
            return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
        if (s_pLoadingView->m_pSpriteRenderer == nullptr)
            s_pLoadingView->m_pSpriteRenderer = BlSpriteRenderer_Create(0x20, 0, 0);
        if (BlHash(BlGetDeviceLanguage()) == BlHash("en"))
            s_pLoadingView->m_pScene =
                BlResourceMgr_Load2DSceneInt("loading_screen.bl2d", nullptr, nullptr, nullptr, __FILE__, __LINE__);
        else
            s_pLoadingView->m_pScene = BlResourceMgr_Load2DSceneInt("loading_screen_multi.bl2d", nullptr, nullptr,
                nullptr, __FILE__, __LINE__);
        if (s_pLoadingView->m_pScene == nullptr)
            return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
        s_pLoadingView->m_pFont = L_LoadLoadingFont();
        s_pLoadingView->m_pMaterial = BlResourceMgr_LoadMaterialInt("fontmat.blmt", nullptr, nullptr, __FILE__, __LINE__);
        if (s_pLoadingView->m_pFontRenderer == nullptr)
            s_pLoadingView->m_pFontRenderer = blSingleton<blRenderManager>::Instance()->GetFontRenderer();
        s_pLoadingView->m_frame = 0;
        return kBlErrorSuccess;
    }
    bl2DScene* scene = s_pLoadingView->m_pScene;
    u32 background = scene->unknown48;
    glClearColor(static_cast<f32>(BlColour_GetR(background)) / 255.0f,
        static_cast<f32>(BlColour_GetG(background)) / 255.0f, static_cast<f32>(BlColour_GetB(background)) / 255.0f,
        1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    blMat2x3 matrix = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    matrix.ty = static_cast<f32>(scene->height);
    matrix.d = -1.0f;
    matrix.tx = matrix.tx +
        (static_cast<f32>(BlGraphics_GetScreenWidth()) - static_cast<f32>(scene->width)) * 0.5f;
    matrix.ty = matrix.ty +
        (static_cast<f32>(BlGraphics_GetScreenHeight()) - static_cast<f32>(scene->height)) * 0.5f;
    Bl2DScene_UpdateAnimation(scene, 0, s_pLoadingView->m_frame, &matrix);
    bl2DSceneFrame* progressNode = Bl2DScene_GetNodeFrameByName(s_pLoadingView->m_pScene, BlHash("progress"), nullptr, 0);
    bl2DSceneFrame* barMiddle = Bl2DScene_GetNodeFrameByName(s_pLoadingView->m_pScene, BlHash("bar_middle"), nullptr, 0);
    bl2DSceneFrame* barRight = Bl2DScene_GetNodeFrameByName(s_pLoadingView->m_pScene, BlHash("bar_right"), nullptr, 0);
    blRect progressBounds = Bl2DScene_GetBoundsByName(s_pLoadingView->m_pScene, BlHash("progress"));
    blRect barBounds = Bl2DScene_GetBoundsByName(s_pLoadingView->m_pScene, BlHash("bar_middle"));
    f32 amount = -1.0f;
    if (progress == nullptr) {
        Bl2DScene_HideNodeByName(s_pLoadingView->m_pScene, BlHash("bar_middle"));
        Bl2DScene_HideNodeByName(s_pLoadingView->m_pScene, BlHash("bar_right"));
        Bl2DScene_HideNodeByName(s_pLoadingView->m_pScene, BlHash("bar_left"));
    } else {
        amount = *static_cast<f32*>(progress);
    }
    if (amount >= 0.0f) {
        barMiddle->transform.a = barMiddle->transform.a * amount;
        double right = barRight->transform.tx;
        f32 barWidth = BlRect_GetDimensions(barBounds).x * amount;
        barRight->transform.tx = static_cast<f32>(right + (static_cast<double>(barWidth) + 0.5));
        barRight->transform.tx = barRight->transform.tx - 180.0f;
        BlStrPrintf(__FILE__, __LINE__, percent, sizeof(percent), "%d%%", static_cast<int>(amount * 100.0f));
    } else {
        BlStrPrintf(__FILE__, __LINE__, percent, sizeof(percent), "");
    }
    Bl2DScene_Render(s_pLoadingView->m_pScene, s_pLoadingView->m_pSpriteRenderer, s_pLoadingView->m_pMaterial2);
    s_pLoadingView->m_frame++;
    if (s_pLoadingView->m_frame >= Bl2DScene_GetAnimationFrameCountByIndex(s_pLoadingView->m_pScene, 0))
        s_pLoadingView->m_frame = 0;
    blVec2 tipPosition;
    tipPosition.x = static_cast<f32>(BlGraphics_GetScreenWidth()) * 0.5f;
    tipPosition.y = static_cast<f32>(BlGraphics_GetScreenHeight()) * 0.25f;
    BlFontRenderer_Begin(s_pLoadingView->m_pFontRenderer, s_pLoadingView->m_pMaterial, s_pLoadingView->m_pFont);
    IGame* game = reinterpret_cast<IGame*>(GetApp());
    if (!blSingleton<blStringManager>::Exists()) {
        BlStrCpy(percentText, percent, sizeof(percentText));
        BlStrCpy(tip, static_cast<const char*>(game->GetToolTip()), sizeof(tip));
    } else {
        BlStrCpy(percentText, blSingleton<blStringManager>::Instance()->GetLocalizedString(percent, 0x81),
            sizeof(percentText));
        BlStrCpy(tip,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                static_cast<const char*>(game->GetToolTip()), 0x81),
            sizeof(tip));
    }
    if (progressNode != nullptr) {
        blVec2 position = {progressNode->transform.tx, progressNode->transform.ty};
        BlTextManager_WriteImmediate(s_pLoadingView->m_pFontRenderer, s_pLoadingView->m_pFont, percentText, position,
            kBlAnchorTopLeft, BlRect_GetDimensions(progressBounds).x, kBlTextAlignLeft, progressNode->colour,
            progressNode->colour, 0xff666666, nullptr, s_identityMatrix, s_unitScale);
    }
    BlTextManager_WriteImmediate(s_pLoadingView->m_pFontRenderer, s_pLoadingView->m_pFont, tip, tipPosition,
        kBlAnchorCenter, static_cast<f32>(BlGraphics_GetScreenWidth()) * 0.75f, kBlTextAlignCenter, 0xffffffff,
        0xffffffff, 0xff666666, nullptr, s_identityMatrix, s_unitScale);
    BlFontRenderer_End(s_pLoadingView->m_pFontRenderer);
    glBindRenderbuffer(GL_RENDERBUFFER, s_pLoadingView->m_renderbuffer);
    Android_SwapBuffer();
    return kBlErrorSuccess;
}

// 000beaa0: java's ShowOSPopup takes (title, message, button), so this takes the message first.
bool BlApp_ShowOSPopup(const char* message, const char* title, const char* button)
{
    bool attached = false;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    if (env == nullptr) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        attached = true;
    }
    jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(rendererClass, "ShowOSPopup",
        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    jstring messageString = env->NewStringUTF(message);
    jstring titleString = env->NewStringUTF(title);
    jstring buttonString = env->NewStringUTF(button);
    env->CallVoidMethod(s_BlJNI_jobj, method, titleString, messageString, buttonString);
    env->DeleteLocalRef(buttonString);
    env->DeleteLocalRef(titleString);
    env->DeleteLocalRef(messageString);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return true;
}

// 000bebb8
bool BlApp_ShowOSPopup(const char* message, const char* title)
{
    return BlApp_ShowOSPopup(message, title, "OK");
}

// 000bebe0
bool BlApp_HasReceivedMemoryWarning()
{
    return false;
}

// 000bebe8
void* BlGetTapjoyInstance()
{
    return nullptr;
}

// 000bebf0
void* BlGetPlayHavenInstance()
{
    return nullptr;
}

// 000bebf8
u32 BlApp_GetNumLaunchOptions()
{
    return 0;
}

// 000bec00
void BlApp_ResetLaunchOptions()
{
}

// 000bec04
const char* BlApp_GetLaunchOption(u32 index)
{
    return nullptr;
}

// 000bec10
void BlApp_SetBadgeCount(u32 count)
{
}

// 000bec18
f32 BlApp_GetLastFPS()
{
    return s_lastFPS;
}

// 000bec28: game files sit in the app's data directory.
blErrorCode BlFileMgr_FindFilePathFromResource(char* path, u32 size, const char* name)
{
    BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_dataDir, name);
    return BlFileMgr_FileExists(path, 1) == 0 ? kBlErrorFileNotFound : kBlErrorSuccess;
}

// 000bec84
blErrorCode BlFileMgr_FindFilePathFromDocuments(char* path, u32 size, const char* name)
{
    BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_dataDir, name);
    if (BlFileMgr_FileExists(path, 1) == 0) {
        BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_externalFilesDir, name);
        if (BlFileMgr_FileExists(path, 1) == 0)
            return kBlErrorFileNotFound;
    }
    return kBlErrorSuccess;
}

// 000bed28
blErrorCode BlFileMgr_FindFilePathFromCache(char* path, u32 size, const char* name)
{
    BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_externalCacheDir, name);
    if (BlFileMgr_FileExists(path, 1) == 0) {
        BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_cacheDir, name);
        if (BlFileMgr_FileExists(path, 1) == 0)
            return kBlErrorFileNotFound;
    }
    return kBlErrorSuccess;
}

// 000bedcc
blErrorCode BlFileMgr_FindFilePathFromTemp(char* path, u32 size, const char* name)
{
    BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_externalCacheDir, name);
    if (BlFileMgr_FileExists(path, 1) == 0) {
        BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_cacheDir, name);
        if (BlFileMgr_FileExists(path, 1) == 0)
            return kBlErrorFileNotFound;
    }
    return kBlErrorSuccess;
}

// 000bee70
blErrorCode BlFileMgr_GetDocumentsPath(char* path, u32 size, const char* name)
{
    if (name != nullptr)
        BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_dataDir, name);
    else
        BlStrCpy(path, s_dataDir, size);
    return kBlErrorSuccess;
}

// 000beee0: the external cache directory when it exists, else the internal one.
blErrorCode BlFileMgr_GetDownloadCachePath(char* path, u32 size, const char* name)
{
    BlStrCpy(path, s_externalCacheDir, size);
    if (BlFileMgr_DirectoryExists(path) != 0) {
        if (name != nullptr)
            BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_externalCacheDir, name);
        else
            BlStrCpy(path, s_externalCacheDir, size);
    } else {
        if (name != nullptr)
            BlStrPrintf(__FILE__, __LINE__, path, size, "%s/%s", s_cacheDir, name);
        else
            BlStrCpy(path, s_cacheDir, size);
    }
    return kBlErrorSuccess;
}

// 000befe0
blErrorCode BlFileMgr_GetTempPath(char* path, u32 size, const char* name)
{
    return BlFileMgr_GetDownloadCachePath(path, size, name);
}

// 000bf004: on android the load runs at once; there is no load screen of its own.
blErrorCode BlLoadScreen_BeginLoad(const char* a, const char* b, blErrorCode (*load)(void*), void* context)
{
    blErrorCode error = kBlErrorSuccess;
    if (load != nullptr)
        load(context);
    else
        error = kBlErrorBadData;
    return error;
}

// 000bf030
bool BlLoadScreen_IsVisible()
{
    return false;
}

// 000bf038
void releaseLoadingView()
{
    if (s_pLoadingView == nullptr)
        return;
    if (s_pLoadingView->m_pScene != nullptr) {
        BlResourceMgr_Unload2DScene(s_pLoadingView->m_pScene, 1);
        s_pLoadingView->m_pScene = nullptr;
        BlResourceMgr_UnloadMaterial(s_pLoadingView->m_pMaterial2);
        s_pLoadingView->m_pMaterial2 = nullptr;
        BlSpriteRenderer_Destroy(s_pLoadingView->m_pSpriteRenderer);
        s_pLoadingView->m_pSpriteRenderer = nullptr;
        BlResourceMgr_UnloadTTFont(s_pLoadingView->m_pFont);
        s_pLoadingView->m_pFont = nullptr;
        BlResourceMgr_UnloadMaterial(s_pLoadingView->m_pMaterial);
        s_pLoadingView->m_pMaterial = nullptr;
    }
    if (s_pLoadingView != nullptr)
        free(s_pLoadingView);
    s_pLoadingView = nullptr;
}

// 000bf138: called by BlammoRenderer.onSurfaceChanged for every landscape surface; the game is made once. the
// locale string is never released, as in the original.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppCreate(JNIEnv* env, jobject thiz, jint width,
    jint height, jstring appName, jstring appVersion, jstring deviceId, jstring dataDir, jstring cacheDir,
    jstring externalCacheDir, jstring externalFilesDir, jboolean unused, jstring locale)
{
    jboolean isCopy;
    const char* appNameText = env->GetStringUTFChars(appName, &isCopy);
    const char* appVersionText = env->GetStringUTFChars(appVersion, &isCopy);
    const char* deviceIdText = env->GetStringUTFChars(deviceId, &isCopy);
    const char* localeText = env->GetStringUTFChars(locale, &isCopy);
    const char* dataDirText = env->GetStringUTFChars(dataDir, &isCopy);
    const char* cacheDirText = env->GetStringUTFChars(cacheDir, &isCopy);
    const char* externalCacheDirText = env->GetStringUTFChars(externalCacheDir, &isCopy);
    const char* externalFilesDirText = env->GetStringUTFChars(externalFilesDir, &isCopy);

    BlStrCpy(s_appName, appNameText, sizeof(s_appName));
    BlStrCpy(s_appVersion, appVersionText, sizeof(s_appVersion));
    BlStrCpy(s_deviceID, deviceIdText, sizeof(s_deviceID));
    BlStrCpy(s_deviceLanguage, localeText, sizeof(s_deviceLanguage));
    BlStrCpy(s_dataDir, dataDirText, sizeof(s_dataDir));
    BlStrCpy(s_cacheDir, cacheDirText, sizeof(s_cacheDir));
    BlStrCpy(s_externalCacheDir, externalCacheDirText, sizeof(s_externalCacheDir));
    BlStrCpy(s_externalFilesDir, externalFilesDirText, sizeof(s_externalFilesDir));

    s_contentScale = BlMin(768.0f / static_cast<f32>(height), 1280.0f / static_cast<f32>(width));
    s_screenHeight = static_cast<f32>(height);
    s_screenWidth = static_cast<f32>(width);
    s_screenWidth = static_cast<f32>(width);
    s_screenHeight = static_cast<f32>(height);
    blErrorCode error = BlApp_CreateGraphics(static_cast<u32>(s_screenWidth), static_cast<u32>(s_screenHeight),
        s_contentScale);
    (void)error;

    if (IGame::GetGame() == nullptr) {
        s_BlJNI_jobj = env->NewGlobalRef(thiz);
        BlSetMainThread();
        ZombieGame::CreateGame();
        IGame::GetGame()->CoreStart();
        BlResourceMgr_AddPackFile("data_load.blpk", 0, 0);
        // 0x34 on arm; the host size keeps the pointers whole
        s_pLoadingView = static_cast<LoadingView*>(malloc(sizeof(LoadingView)));
        BlMemZero(s_pLoadingView, sizeof(LoadingView));
        GetApp()->DownloadCheck();
        s_gameRunning = 0;
        s_gameCreated = 0;
        s_wasForceDownloading = 0;
    }

    env->ReleaseStringUTFChars(appName, appNameText);
    env->ReleaseStringUTFChars(appVersion, appVersionText);
    env->ReleaseStringUTFChars(deviceId, deviceIdText);
    env->ReleaseStringUTFChars(dataDir, dataDirText);
    env->ReleaseStringUTFChars(cacheDir, cacheDirText);
    env->ReleaseStringUTFChars(externalCacheDir, externalCacheDirText);
    env->ReleaseStringUTFChars(externalFilesDir, externalFilesDirText);
}

// 000bf508
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppDestroy(JNIEnv* env, jobject thiz)
{
    IGame::GetGame()->Destroy();
    BlApp_DestroyResourceMgr();
    env->DeleteGlobalRef(s_BlJNI_jobj);
}

// 000bf544: restarts the game when asked, runs the asset updater's loading screen, holds the frame to 30 fps, counts
// fps and updates the game.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppUpdate(JNIEnv* env, jobject thiz)
{
    if ((s_pLoadingView == nullptr || s_pLoadingView->m_pScene == nullptr) && GetApp()->ShouldRestart()) {
        if (s_gameCreated == 0)
            GetApp()->DestroyDownloadCheck();
        else
            IGame::GetGame()->Destroy();
        BlMemCheck_Finish();
        BlSetMainThread();
        IGame::GetGame()->Create(static_cast<u32>(s_screenWidth), static_cast<u32>(s_screenHeight), L_LoadSceneProcess);
        releaseLoadingView();
        s_gameRunning = 1;
        s_gameCreated = 1;
        blSingleton<blNetworkManager>::Instance()->ResetUpdater();
    }

    if (blSingleton<blNetworkManager>::Instance()->IsForceDownloading()) {
        blSingleton<blNetworkManager>::Instance()->LockUpdateMutex();
        blSingleton<blNetworkManager>::Instance()->Update();
        blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
        f32 progress = blSingleton<blNetworkManager>::Instance()->GetUpdaterDownloadPercentComplete();
        L_LoadSceneProcess(&progress);
        s_wasForceDownloading = 1;
    } else if (s_wasForceDownloading != 0) {
        releaseLoadingView();
        s_wasForceDownloading = 0;
    } else if (blSingleton<blNetworkManager>::Instance()->GetUpdaterState() == 5) {
        f32 progress = blSingleton<blNetworkManager>::Instance()->GetUpdaterDownloadPercentComplete();
        L_LoadSceneProcess(&progress);
        s_gameRunning = 0;
    } else if (blSingleton<blNetworkManager>::Instance()->GetUpdaterState() == 6) {
        releaseLoadingView();
    } else if (blSingleton<blNetworkManager>::Instance()->GetUpdaterState() == 4) {
        blSingleton<blNetworkManager>::Instance()->LockUpdateMutex();
        blSingleton<blNetworkManager>::Instance()->Update();
        blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
        if (s_gameCreated == 0) {
            blSingleton<blNetworkManager>::Instance()->LockUpdateMutex();
            blSingleton<blNetworkManager>::Instance()->Update();
            blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
            if (blSingleton<blNetworkManager>::Instance()->GetUpdaterState() != 6)
                return;
            GetApp()->DestroyDownloadCheck();
            IGame::GetGame()->Create(static_cast<u32>(s_screenWidth), static_cast<u32>(s_screenHeight),
                L_LoadSceneProcess);
            releaseLoadingView();
            s_gameRunning = 1;
            s_gameCreated = 1;
            return;
        }
    } else if (blSingleton<blNetworkManager>::Instance()->GetUpdaterState() == 1) {
        blSingleton<blNetworkManager>::Instance()->LockUpdateMutex();
        blSingleton<blNetworkManager>::Instance()->Update();
        blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
    }

    u32 now = BlGetTimeInMs(1);
    if (s_lastFrameTime == 0)
        s_lastFrameTime = now;
    while (static_cast<f32>(now - s_lastFrameTime) < PortFrame_MinMs()) // port: 33.333332f in the original
        now = BlGetTimeInMs(1);
    PortFrame_Begin(now - s_lastFrameTime);

    if (s_fpsStartTime + 1000 < now) {
        s_lastFPS = static_cast<f32>(s_fpsFrames) / (static_cast<f32>(now - s_fpsStartTime) * 0.001f);
        s_fpsFrames = 0;
        s_fpsStartTime = now;
    } else {
        s_fpsFrames++;
    }

    if (s_gameRunning != 0) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        IGame::GetGame()->Update(s_zeroVec3);
    }
    s_lastFrameTime = now;
}

// 000bf990
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppRender(JNIEnv* env, jobject thiz)
{
    if ((s_pLoadingView == nullptr || s_pLoadingView->m_pScene == nullptr) && s_gameRunning != 0) {
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        IGame::GetGame()->Render();
    }
}

// 000bf9f8: java gives the touch in surface pixels with y down; the game wants the 1280x768 layout with y up.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppTouchDown(JNIEnv* env, jobject thiz, jfloat x,
    jfloat y, jint id, jint index)
{
    blVec2 position;
    position.x = s_contentScale * x * s_screenWidth / s_screenWidth;
    position.y = (s_screenHeight - y) * s_contentScale * s_screenHeight / s_screenHeight;
    IGame::GetGame()->TouchDown(position, id, index);
}

// 000bfac4
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppTouchUp(JNIEnv* env, jobject thiz, jfloat x,
    jfloat y, jint id, jint index, jint tapCount)
{
    blVec2 position;
    position.x = s_contentScale * x * s_screenWidth / s_screenWidth;
    position.y = (s_screenHeight - y) * s_contentScale * s_screenHeight / s_screenHeight;
    IGame::GetGame()->TouchUp(position, id, index, tapCount);
}

// 000bfb94: the points go in a stack array of count entries, as in the original.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppTouchMove(JNIEnv* env, jobject thiz,
    jint count, jfloatArray xArray, jfloatArray yArray, jintArray idArray)
{
    jfloat* xs = env->GetFloatArrayElements(xArray, nullptr);
    jfloat* ys = env->GetFloatArrayElements(yArray, nullptr);
    jint* ids = env->GetIntArrayElements(idArray, nullptr);
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wvla-cxx-extension"
    blVec2 points[count];
#pragma clang diagnostic pop
    for (u32 i = 0; i < static_cast<u32>(count); i++) {
        points[i].x = xs[i] * s_contentScale * s_screenWidth / s_screenWidth;
        points[i].y = (s_screenHeight - ys[i]) * s_contentScale * s_screenHeight / s_screenHeight;
    }
    IGame::GetGame()->TouchMove(count, points, reinterpret_cast<const u32*>(ids));
    env->ReleaseFloatArrayElements(xArray, xs, 0);
    env->ReleaseFloatArrayElements(yArray, ys, 0);
    env->ReleaseIntArrayElements(idArray, ids, 0);
}

// 000bfd80
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppPause(JNIEnv* env, jobject thiz)
{
    IGame::GetGame()->LoseFocus();
}

// 000bfd9c
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AppResume(JNIEnv* env, jobject thiz,
    jboolean a)
{
    if (blSingleton<blSoundManager>::Exists())
        blSingleton<blSoundManager>::Instance()->ResumeAllSound();
    IGame::GetGame()->GainFocus(a);
}

// 000bfdd8: event 100 pauses all sound; any other event goes to the game as a key.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_BlammoRenderer_AndroidEvent(JNIEnv* env, jobject thiz,
    jint event)
{
    if (event == 100) {
        if (blSingleton<blSoundManager>::Exists())
            blSingleton<blSoundManager>::Instance()->PauseAllSound();
    } else {
        IGame::GetGame()->KeyDown(event);
    }
}

// 000bfe14
extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved)
{
    s_pBlJNI_Vm = vm;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&s_pBlJNI_Env), 0x10004);
    gpgs = s_pBlJNI_Env->NewGlobalRef(s_pBlJNI_Env->FindClass("com/glu/plugins/asocial/PlayGameServicesGlu"));
    return 0x10004;
}

// 000bf128
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_Blammo_receivedNotification(JNIEnv* env, jobject thiz, jint a,
    jint b)
{
}

// the scene root (a game global; its owning object is not known).
blSceneObject* IGame::s_pGrandParent;

// 000c115c
blSceneObject* IGame::GetGrandParent()
{
    return s_pGrandParent;
}

blSceneObject* IGame::s_pWorldObject;

// 000c3ebc
blSceneObject* IGame::GetWorldObject()
{
    return s_pWorldObject;
}
