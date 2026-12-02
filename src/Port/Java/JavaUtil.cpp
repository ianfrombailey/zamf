// the java library classes the game touches through jni.
#include "HostJni.h"

using namespace port::jni;

static const bool s_declared = (DeclareClass("java/lang/String"), DeclareClass("java/util/HashMap"), true);

PORT_JAVA_METHOD("java/util/HashMap", "<init>", "(I)V")
{
    jvalue value;
    value.j = 0;
    return value;
}

PORT_JAVA_METHOD("java/util/HashMap", "put", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;")
{
    jvalue value;
    value.j = 0;
    Ref* map = ToRef(self);
    if (map == nullptr)
        return value;
    std::string key = Text(static_cast<jstring>(args[0].l));
    std::string text = Text(static_cast<jstring>(args[1].l));
    for (auto& entry : map->entries) {
        if (entry.first == key) {
            value.l = NewString(entry.second.c_str());
            entry.second = text;
            return value;
        }
    }
    map->entries.emplace_back(key, text);
    return value;
}
