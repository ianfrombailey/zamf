#include "bl_inapppurchase.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "jni.h"

#include <cstdlib>

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// game side, object not known yet: set when a purchase comes in or one was started.
int iapIncoming;
int iapJustMade;

// copies of the file statics from jni/src/zamf_utilities.h that this object holds.

// 00403d60
static u32 s_damageNormal = BlHash("normal");
// 00403d64
static u32 s_damageFire = BlHash("fire");
// 00403d68
static u32 s_damageFrost = BlHash("frost");
// 00403d6c
static u32 s_damageElectric = BlHash("electric");
// 00403d70
static u32 s_damagePoison = BlHash("poison");
// 00403d74
static u32 s_actionRepair = BlHash("action_repair_UNSAFE");
// 00403d78
static u32 s_actionEnergy = BlHash("action_energy_UNSAFE");
// 00403d7c
static u32 s_actionAmmo = BlHash("action_ammo_UNSAFE");
// 00403d80
static u32 s_actionReload = BlHash("action_reload_UNSAFE");
// 00403d84: colours, names unknown.
static u32 s_colours[30] = {
    BlColour_FromRGBA(0x47, 0x97, 0x12, 0xff), BlColour_FromRGBA(0x0d, 0x86, 0xa1, 0xff),
    BlColour_FromRGBA(0xc7, 0xc7, 0x12, 0xff), BlColour_FromRGBA(0xf7, 0xbc, 0x00, 0xff),
    BlColour_FromRGBA(0x97, 0x47, 0x12, 0xff), BlColour_FromRGBA(0x66, 0x66, 0x66, 0xff),
    BlColour_FromRGBA(0xa8, 0xa8, 0xa8, 0xff), BlColour_FromRGBA(0x00, 0x00, 0x00, 0xff),
    BlColour_FromRGBA(0x6f, 0x1e, 0x7b, 0xff), BlColour_FromRGBA(0xc7, 0x37, 0x96, 0xff),
    BlColour_FromRGBA(0x25, 0xa1, 0xbb, 0xff), BlColour_FromRGBA(0x25, 0xa1, 0xbb, 0xff),
    BlColour_FromRGBA(0x47, 0xde, 0xee, 0xff), BlColour_FromRGBA(0x47, 0xde, 0xee, 0xff),
    BlColour_FromRGBA(0x62, 0x30, 0x72, 0xff), BlColour_FromRGBA(0x62, 0x30, 0x72, 0xff),
    BlColour_FromRGBA(0xe6, 0x34, 0xa0, 0xff), BlColour_FromRGBA(0xe6, 0x34, 0xa0, 0xff),
    BlColour_FromRGBA(0x0a, 0x89, 0xa6, 0xff), BlColour_FromRGBA(0x0a, 0x89, 0xa6, 0xff),
    BlColour_FromRGBA(0x0e, 0xd3, 0xe5, 0xff), BlColour_FromRGBA(0x0e, 0xd3, 0xe5, 0xff),
    BlColour_FromRGBA(0xa3, 0x0a, 0x1f, 0xff), BlColour_FromRGBA(0xa3, 0x0a, 0x1f, 0xff),
    BlColour_FromRGBA(0xda, 0x11, 0x43, 0xff), BlColour_FromRGBA(0xda, 0x11, 0x43, 0xff),
    BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff), BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff),
    BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff), BlColour_FromRGBA(0x33, 0x33, 0x33, 0xff),
};

struct SIapProduct {
    int available; // 0x0
    u32 hash; // 0x4: hash of id
    char id[0x80]; // 0x8: store id with the suffix
    char name[0x80]; // 0x88
    char price[0x20]; // 0x108
    char description[0x80]; // 0x128
    u32 rewardType; // 0x1a8
    u32 rewardAmount; // 0x1ac
};
CHECK_SIZE(SIapProduct, 0x1b0);

struct SInAppPurchase {
    u32 count; // 0x0
    SIapProduct products[64]; // 0x4
    char suffix[0x80]; // 0x6c04
    BlIapQueryFunc queryDone; // 0x6c84
    BlIapQueryErrorFunc queryError; // 0x6c88
    void* queryContext; // 0x6c8c
    BlIapPurchaseFunc purchase; // 0x6c90
    BlIapPurchaseErrorFunc purchaseError; // 0x6c94
    BlIapPurchaseFunc restore; // 0x6c98
    BlIapAwardedFunc awarded; // 0x6c9c
    void* observerContext; // 0x6ca0
    u32 unused6ca4; // 0x6ca4
    f64 lastQueryTime; // 0x6ca8
    int querying; // 0x6cb0
    int observerSet; // 0x6cb4
    int unused6cb8; // 0x6cb8
    void* context; // 0x6cbc
};
CHECK_OFFSET(SInAppPurchase, suffix, 0x6c04);
CHECK_OFFSET(SInAppPurchase, lastQueryTime, 0x6ca8);
CHECK_SIZE(SInAppPurchase, 0x6cc0);

// 00403dfc: the java callbacks find the store through it.
static SInAppPurchase* s_iap;

// 0011ad28: value and name are not used.
void* BlInAppPurchase_Create(u32 value, const char* name, void* context)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(malloc(sizeof(SInAppPurchase)));
    if (iap == nullptr)
        return nullptr;
    iap->count = 0;
    BlMemZero(iap->products, sizeof(iap->products));
    iap->queryDone = nullptr;
    iap->queryError = nullptr;
    iap->queryContext = nullptr;
    iap->purchase = nullptr;
    iap->purchaseError = nullptr;
    iap->observerContext = nullptr;
    iap->restore = nullptr;
    iap->context = context;
    iap->lastQueryTime = 0.0;
    iap->querying = 0;
    iap->observerSet = 0;
    iap->unused6cb8 = 0;
    iap->suffix[0] = '\0';
    BlStrPrintf(__FILE__, __LINE__, iap->suffix, sizeof(iap->suffix), "_%u", 1);
    s_iap = iap;
    return iap;
}

// 0011ae50
blErrorCode BlInAppPurchase_SetObserver(void* handle, BlIapPurchaseFunc purchase, BlIapPurchaseErrorFunc error,
                                        void* context, BlIapPurchaseFunc restore, BlIapAwardedFunc awarded)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    iap->purchase = purchase;
    iap->purchaseError = error;
    iap->observerContext = context;
    iap->observerSet = 1;
    iap->restore = restore;
    iap->awarded = awarded;
    return kBlErrorSuccess;
}

// 0011aeb0
void BlInAppPurchase_Destroy(void* iap)
{
    free(iap);
}

// 0011aec4
bool BlInAppPurchase_CanMakePurchases(void* iap)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "canMakePurchases", "()Z");
    return env->CallBooleanMethod(s_BlJNI_jobj, method) != 0;
}

// 0011af40: prices are asked again after an hour. the thread is only detached when the store is asked, as in the
// original.
blErrorCode BlInAppPurchase_QueryProducts(void* handle, BlIapQueryFunc done, BlIapQueryErrorFunc error, void* context)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (iap == nullptr)
        return kBlErrorBadOperation;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    env->PushLocalFrame(25);
    iap->queryDone = done;
    iap->queryError = error;
    iap->queryContext = context;
    if (!BlInAppPurchase_CanMakePurchases(iap)) {
        if (error != nullptr)
            error(iap, kBlErrorBadOperation, context);
        env->PopLocalFrame(nullptr);
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    }
    iap->querying = 1;
    jobjectArray ids = env->NewObjectArray(iap->count, env->FindClass("java/lang/String"), env->NewStringUTF(""));
    for (u32 i = 0; i < iap->count; i++)
        env->SetObjectArrayElement(ids, i, env->NewStringUTF(iap->products[i].id));
    f64 now = BlSecondsSinceReferenceDate(1);
    if (iap->lastQueryTime + 3600.0 >= now && BlInAppPurchase_GetNumAvailableProducts(iap) != 0) {
        if (done != nullptr)
            done(iap, context);
        env->PopLocalFrame(nullptr);
        return kBlErrorSuccess;
    }
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "queryStoreItems", "([Ljava/lang/String;)V");
    if (done != nullptr)
        done(iap, context);
    env->CallVoidMethod(s_BlJNI_jobj, method, ids);
    env->PopLocalFrame(nullptr);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return kBlErrorSuccess;
}

// 0011b1c0: market type 2 adds " WON" to the price.
void BlInAppPurchase_QueryStorePrice(char* price, jstring id)
{
    jboolean isCopy = 0;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "queryStorePrice", "(Ljava/lang/String;)Ljava/lang/String;");
    jstring result = static_cast<jstring>(env->CallObjectMethod(s_BlJNI_jobj, method, id));
    const char* text = env->GetStringUTFChars(result, &isCopy);
    BlStrCpy(price, text, 0x80);
    if (BlGetCurrentMarketType() == 2)
        BlStrCat(price, " WON", 0x80);
    env->ReleaseStringUTFChars(result, text);
}

// 0011b2ac
u32 BlInAppPurchase_GetNumProducts(void* handle)
{
    return static_cast<SInAppPurchase*>(handle)->count;
}

// 0011b2c0
u32 BlInAppPurchase_GetNumAvailableProducts(void* handle)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    u32 count = 0;
    for (u32 i = 0; i < iap->count; i++) {
        if (iap->products[i].available != 0)
            count++;
    }
    return count;
}

// 0011b310
u32 BlInAppPurchase_LookupProductIndexById(void* handle, u32 hash)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    for (u32 i = 0; i < iap->count; i++) {
        if (iap->products[i].hash == hash)
            return i;
    }
    return 0xffffffff;
}

// 0011b360
const char* BlInAppPurchase_GetProductId(void* handle, u32 index)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index < iap->count)
        return iap->products[index].id;
    return "";
}

// 0011b39c
const char* BlInAppPurchase_GetProductPrice(void* handle, u32 index)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index < iap->count)
        return iap->products[index].price;
    return "unavailable";
}

// 0011b3d8
const char* BlInAppPurchase_GetProductName(void* handle, u32 index)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index < iap->count)
        return iap->products[index].name;
    return "unavailable";
}

// 0011b414
const char* BlInAppPurchase_GetProductDesc(void* handle, u32 index)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index < iap->count)
        return iap->products[index].description;
    return "unavailable";
}

// 0011b450
u32 BlInAppPurchase_GetProductRewardType(void* handle, u32 index)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index < iap->count)
        return iap->products[index].rewardType;
    return 0;
}

// 0011b488
u32 BlInAppPurchase_GetProductRewardAmount(void* handle, u32 index)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index < iap->count)
        return iap->products[index].rewardAmount;
    return 0;
}

// 0011b4c0: the store id is the given id with the suffix.
blErrorCode BlInAppPurchase_AddProduct(void* handle, const char* id, u32 rewardType, u32 rewardAmount, const char* name,
                                       const char* description)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (iap->count >= 0x40)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    SIapProduct& product = iap->products[iap->count];
    product.available = 1;
    BlStrCpy(product.name, name, sizeof(product.name));
    BlStrCpy(product.description, description, sizeof(product.description));
    BlStrCpy(product.id, id, sizeof(product.id));
    BlStrCpy(product.price, "", sizeof(product.price));
    BlStrPrintf(__FILE__, __LINE__, product.id, sizeof(product.id), "%s%s", id, iap->suffix);
    product.hash = BlHash(product.id);
    product.rewardType = rewardType;
    product.rewardAmount = rewardAmount;
    iap->count++;
    return kBlErrorSuccess;
}

// 0011b614
blErrorCode BlInAppPurchase_SetRewardType(void* handle, u32 index, u32 rewardType, u32 rewardAmount)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index >= iap->count)
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    iap->products[index].rewardType = rewardType;
    iap->products[index].rewardAmount = rewardAmount;
    return kBlErrorSuccess;
}

// 0011b68c: the store pointer goes to java as an int and comes back in marketResponse.
blErrorCode BlInAppPurchase_MakePurchase(void* handle, u32 index, BlIapPurchaseFunc purchase,
                                         BlIapPurchaseErrorFunc error, void* context, BlIapPurchaseFunc restore)
{
    SInAppPurchase* iap = static_cast<SInAppPurchase*>(handle);
    if (index >= iap->count) {
        if (error != nullptr)
            error(iap, kBlErrorItemNotFound, context, index);
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    }
    iap->purchase = purchase;
    iap->purchaseError = error;
    iap->observerContext = context;
    iap->restore = restore;
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    jstring id = env->NewStringUTF(iap->products[index].id);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "makePurchase", "(Ljava/lang/String;I)Z");
    env->CallBooleanMethod(s_BlJNI_jobj, method, id, static_cast<jint>(reinterpret_cast<intptr_t>(iap)));
    iapJustMade = 1;
    env->DeleteLocalRef(id);
    return kBlErrorSuccess;
}

// 0011b7cc: the callbacks are not stored. the original returns a leftover register after detaching.
blErrorCode BlInAppPurchase_RestorePurchases(void* iap, BlIapPurchaseFunc purchase, BlIapPurchaseErrorFunc error,
                                             void* context, BlIapPurchaseFunc restore)
{
    JNIEnv* env;
    s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
    bool attached = env == nullptr;
    if (attached)
        s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
    jclass clazz = env->GetObjectClass(s_BlJNI_jobj);
    jmethodID method = env->GetMethodID(clazz, "restorePurchases", "()V");
    env->CallVoidMethod(s_BlJNI_jobj, method);
    if (attached)
        s_pBlJNI_Vm->DetachCurrentThread();
    return kBlErrorSuccess;
}

// 0011b88c: the string is only released when nothing is awarded, as in the original.
extern "C" JNIEXPORT jint JNICALL Java_com_glu_blammo_Blammo_awardAsyncPurchase(JNIEnv* env, jobject obj,
                                                                               jstring productId)
{
    jboolean isCopy;
    iapIncoming = 1;
    const char* text = env->GetStringUTFChars(productId, &isCopy);
    SInAppPurchase* iap = s_iap;
    if (iap == nullptr)
        return 0;
    u32 hash = BlHash(text);
    u32 index = BlInAppPurchase_LookupProductIndexById(iap, hash);
    if (index < iap->count && iap->restore != nullptr) {
        iap->restore(iap, iap->observerContext, index, hash, iap->products[index].rewardType,
                     iap->products[index].rewardAmount, nullptr, 0);
        return 1;
    }
    env->ReleaseStringUTFChars(productId, text);
    return 0;
}

// 0011b980: store is the int given to makePurchase.
extern "C" JNIEXPORT jint JNICALL Java_com_glu_blammo_Blammo_marketResponse(JNIEnv* env, jobject obj,
                                                                           jstring productId, jint store,
                                                                           jboolean ok)
{
    jboolean isCopy;
    const char* text = env->GetStringUTFChars(productId, &isCopy);
    SInAppPurchase* iap = reinterpret_cast<SInAppPurchase*>(static_cast<intptr_t>(store));
    u32 hash = BlHash(text);
    u32 index = BlInAppPurchase_LookupProductIndexById(iap, hash);
    if (ok == 0) {
        if (index < iap->count && iap->purchaseError != nullptr)
            iap->purchaseError(iap, kBlErrorBadOperation, iap->observerContext, index);
    } else if (index < iap->count && iap->purchase != nullptr) {
        iap->purchase(iap, iap->observerContext, index, hash, iap->products[index].rewardType,
                      iap->products[index].rewardAmount, nullptr, 0);
    }
    env->ReleaseStringUTFChars(productId, text);
    return 1;
}

// 0011ba84
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_Blammo_notifyAsyncAwarded(JNIEnv* env, jobject obj,
                                                                               jboolean awarded)
{
    if (s_iap->awarded != nullptr)
        s_iap->awarded(s_iap, s_iap->observerContext, awarded != 0);
}

// 0011bad4
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_Blammo_dismissPleaseWait(JNIEnv* env, jobject obj)
{
    iapIncoming = 1;
}

// 0011baf4
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_Blammo_refreshIAP(JNIEnv* env, jobject obj)
{
    // blSingleton<blIapManager>::Exists() then Instance()->RefreshIAP(); the singleton header is game side.
    NOT_DECOMPILED(0x0011baf4);
}

// 0011bb14: a string whose product is unknown is not released, as in the original.
extern "C" JNIEXPORT void JNICALL Java_com_glu_blammo_Blammo_onQueryStoreItemsResponse(JNIEnv* env, jobject obj,
                                                                                      jobjectArray ids)
{
    jboolean isCopy;
    SInAppPurchase* iap = s_iap;
    int count = env->GetArrayLength(ids);
    for (int i = 0; i < count; i++) {
        jstring id = static_cast<jstring>(env->GetObjectArrayElement(ids, i));
        const char* text = env->GetStringUTFChars(id, &isCopy);
        u32 index = BlInAppPurchase_LookupProductIndexById(iap, BlHash(text));
        if (index != 0xffffffff) {
            BlInAppPurchase_QueryStorePrice(iap->products[index].price, id);
            env->ReleaseStringUTFChars(id, text);
        }
    }
    if (iap->queryDone != nullptr)
        iap->queryDone(iap, iap->queryContext);
    iap->lastQueryTime = BlSecondsSinceReferenceDate(0);
    iap->querying = 0;
}

// 0011bc28
extern "C" JNIEXPORT jint JNICALL Java_com_glu_blammo_Blammo_onPurchaseResponse(JNIEnv* env, jobject obj,
                                                                               jboolean ok, jstring productId)
{
    SInAppPurchase* iap = s_iap;
    const char* text = env->GetStringUTFChars(productId, nullptr);
    u32 hash = BlHash(text);
    u32 index = BlInAppPurchase_LookupProductIndexById(iap, hash);
    if (index < iap->count) {
        if (ok == 0 && iap->purchaseError != nullptr) {
            iap->purchaseError(iap, kBlErrorBadOperation, iap->observerContext, index);
            env->ReleaseStringUTFChars(productId, text);
            return 1;
        }
        if (ok != 0 && iap->purchase != nullptr) {
            iap->purchase(iap, iap->observerContext, index, hash, iap->products[index].rewardType,
                          iap->products[index].rewardAmount, nullptr, 0);
            env->ReleaseStringUTFChars(productId, text);
            return 1;
        }
    }
    env->ReleaseStringUTFChars(productId, text);
    return 0;
}
