// lazily created singletons. the header's name is not known; the template's members are the arm build's.
#pragma once

#include "bl.h"

template <class T>
class blSingleton {
public:
    // 001c4c84 (EpisodeManager), one per singleton.
    blSingleton() { s_pInstance = nullptr; }

    // 000bfeac (blStringManager), 000bfed4 (blRenderManager), 000bfefc (blNetworkManager), 000bff44 (blSoundManager)
    static T* Instance()
    {
        if (s_pInstance == nullptr)
            Create();
        return s_pInstance;
    }

    // 000bff6c (blStringManager), 000bffac (blRenderManager), 000bfff0 (blNetworkManager), 000c0034 (blSoundManager)
    static void Create()
    {
        if (s_pInstance == nullptr)
            s_pInstance = new T();
    }

    // 000bfe8c (blStringManager), 000bff24 (blSoundManager)
    static bool Exists() { return s_pInstance != nullptr ? true : false; }

    // 00315b8c (blNetworkManager), 00315bbc (blBufferManager), 00315bec (blRenderManager)
    static void Destroy()
    {
        T* instance = s_pInstance;
        if (s_pInstance != nullptr)
            delete instance;
        s_pInstance = nullptr;
    }

    // 00316780 (blTimer), one per singleton with an Init.
    static void PostLoad()
    {
        if (s_pInstance != nullptr)
            s_pInstance->Init();
    }

    static T* s_pInstance;
};

template <class T>
T* blSingleton<T>::s_pInstance;
