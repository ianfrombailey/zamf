// com.glu.plugins.asocial.PlayGameServicesGlu in c++. the ports have no google services; the class stands for the
// port's own friend roster, so the game's play games friend flow (BlGameCenter_*) lists the player's real friends.
// achievements stay the game's own and are not sent anywhere.
#include "HostJni.h"
#include "PortSocial.h"

#include <string>
#include <vector>

using namespace port::jni;

// the natives the java plugin called back, in bl_gamecenter.cpp.
extern "C" void Java_com_glu_blammo_ASocialBlammoEnvironment_onNativePeopleLoaded(JNIEnv* env, jobject thiz,
    jboolean ok);
extern "C" void Java_com_glu_blammo_ASocialBlammoEnvironment_onNativeConnectToPGS(JNIEnv* env, jobject thiz,
    jboolean connected);

namespace {

const char* const kGpgs = "com/glu/plugins/asocial/PlayGameServicesGlu";

// the roster as it was when the game asked for the people playing
std::vector<port::social::Friend> s_people;

jvalue L_Value()
{
    jvalue value;
    value.j = 0;
    return value;
}

jvalue L_Int(jint i)
{
    jvalue value = L_Value();
    value.i = i;
    return value;
}

jvalue L_Bool(bool b)
{
    jvalue value = L_Value();
    value.z = b ? JNI_TRUE : JNI_FALSE;
    return value;
}

jvalue L_String(const std::string& text)
{
    jvalue value = L_Value();
    value.l = NewString(text.c_str());
    return value;
}

}

// GooglePlayServicesUtil SUCCESS
PORT_JAVA_METHOD(kGpgs, "IsPlayGameServicesAvailable", "()I")
{
    return L_Int(0);
}

PORT_JAVA_METHOD(kGpgs, "SignIn", "()V")
{
    Java_com_glu_blammo_ASocialBlammoEnvironment_onNativeConnectToPGS(env, nullptr, JNI_TRUE);
    return L_Value();
}

PORT_JAVA_METHOD(kGpgs, "SignIn", "(Z)V")
{
    Java_com_glu_blammo_ASocialBlammoEnvironment_onNativeConnectToPGS(env, nullptr, JNI_TRUE);
    return L_Value();
}

PORT_JAVA_METHOD(kGpgs, "SignedIn", "()Z")
{
    return L_Bool(true);
}

PORT_JAVA_METHOD(kGpgs, "GetCurrentPlayerID", "()Ljava/lang/String;")
{
    return L_String(port::social::PlayerId());
}

PORT_JAVA_METHOD(kGpgs, "GetDisplayName", "()Ljava/lang/String;")
{
    return L_String(port::social::PlayerName());
}

PORT_JAVA_METHOD(kGpgs, "GetPeoplePlayingApp", "()V")
{
    s_people = port::social::Friends();
    Java_com_glu_blammo_ASocialBlammoEnvironment_onNativePeopleLoaded(env, nullptr, JNI_TRUE);
    return L_Value();
}

PORT_JAVA_METHOD(kGpgs, "GetFriendsCount", "()I")
{
    return L_Int(static_cast<jint>(s_people.size()));
}

PORT_JAVA_METHOD(kGpgs, "GetFriendsIDAtIndex", "(I)Ljava/lang/String;")
{
    jint index = args[0].i;
    if (index < 0 || static_cast<size_t>(index) >= s_people.size())
        return L_Value();
    return L_String(s_people[static_cast<size_t>(index)].id);
}

PORT_JAVA_METHOD(kGpgs, "GetFriendsDisplayNameAtIndex", "(I)Ljava/lang/String;")
{
    jint index = args[0].i;
    if (index < 0 || static_cast<size_t>(index) >= s_people.size())
        return L_Value();
    return L_String(s_people[static_cast<size_t>(index)].name);
}

PORT_JAVA_METHOD(kGpgs, "UpdateAchievement", "(Ljava/lang/String;FZ)V")
{
    return L_Value();
}

PORT_JAVA_METHOD(kGpgs, "onShowAchievementsRequested", "()V")
{
    return L_Value();
}
