// the game's save file: sections read at start and written back with any added at the last minute. ARM size 0x8a0.
#pragma once

#include "bl_callbackwrapper.h"
#include "bl_event.h"
#include "bl_guardedarray.h"
#include "bl_serializer.h"
#include "bl_singleton.h"

class blSerializationEvent : public blEvent {
public:
    // 000f3320: the user data is the destination buffer.
    blSerializationEvent(u32 type, blSerializeSection* section, void* destination)
    {
        m_pSender = nullptr;
        m_type = type;
        m_pSection = section;
        m_pUserData = destination;
    }

    blSerializeSection* m_pSection; // 0x0c
};

// the event a last minute section with another version raises.
enum {
    kBlEventSerializationVersion = 700,
};

class blSerializationManager : public blSingleton<blSerializationManager> {
public:
    // ARM size 0x20.
    struct SerializationData {
        // 000f3364
        SerializationData() {}
        // 000f337c
        ~SerializationData() {}

        // 000f446c
        SerializationData& operator=(const SerializationData& other)
        {
            section = other.section;
            callback = other.callback;
            return *this;
        }

        blSerializeSection section; // 0x00: id 0xffffffff for last minute data
        blCallbackWrapper callback; // 0x14
    };

    blSerializationManager();
    ~blSerializationManager();
    void SerializeIn(int compressed);
    void SerializeOut(int force);
    void AddLastMinuteData(u32 id, u32 version, u32 size, const u8* data);
    u32 GetLastMinuteDataSize(u32 id);
    blSerializeSection* FindSection(u32 id, u32 value1);
    void CheckForSaveFile();

    // 0030bc34
    int HasLoadedSaveFile() { return m_cloudChecked; }
    void CloudFileOpened(u32 modifiedTime);
    void RemoveCloudSave();
    void OnFileStampVersionConflict(blEvent* event);
    void CreateCloudFile();

    // instance: 000f44e0 (blSerializationManager). copies a last minute section of the same version, or lets the
    // callback convert it, then drops it; the reader goes once only the read sections are left.
    template <class T>
    int GetLastMinuteData(u32 id, u32 version, void* destination, T* object, void (T::*method)(blEvent*))
    {
        u32 i;
        for (i = 0; i < m_count; i++) {
            if (m_sections[i].section.id == 0xffffffff && m_sections[i].section.value1 == id)
                break;
        }
        if (i >= m_count)
            return 0;
        if (m_sections[i].section.value2 == version) {
            BlMemCpy(destination, m_sections[i].section.data, m_sections[i].section.size);
        } else {
            blCallbackWrapper callback;
            callback.Bind(object, method);
            blSerializationEvent event(kBlEventSerializationVersion, &m_sections[i].section, destination);
            callback.Call(&event);
            m_sections[i].section.value2 = event.m_pSection->value2;
        }
        m_sections.RemoveAt(i);
        m_count--;
        if (m_readerDone == 0 && m_readCount == m_count) {
            m_readerDone = 1;
            BlSerializeReader_Destroy(&m_reader);
        }
        return 1;
    }

    // instances: 00315950 (blTimer), one per saving class. an existing section is copied in when its version matches
    // or converted by the callback, then counted as read; a new one is added unbound.
    template <class D, class T>
    void RegisterSerializationData(u32 id, u32 name, u32 version, D* data, T* object, void (T::*method)(blEvent*))
    {
        SerializationData* found = reinterpret_cast<SerializationData*>(FindSection(id, name));
        if (found == nullptr) {
            SerializationData& entry = m_sections[m_count];
            entry.section.id = id;
            entry.section.value1 = name;
            entry.section.value2 = version;
            entry.section.size = sizeof(D);
            entry.section.data = reinterpret_cast<u8*>(data);
            m_count++;
            return;
        }
        found->callback.Bind(object, method);
        if (found->section.value2 == version) {
            BlMemCpy(data, found->section.data, sizeof(D));
            found->section.data = reinterpret_cast<u8*>(data);
        } else {
            blSerializationEvent event(kBlEventSerializationVersion, &found->section, data);
            found->callback.Call(&event);
            found->section.value2 = version;
            found->section.data = reinterpret_cast<u8*>(data);
            found->section.size = sizeof(D);
        }
        m_readCount++;
        if (m_readerDone == 0 && m_readCount == m_count) {
            m_readerDone = 1;
            BlSerializeReader_Destroy(&m_reader);
        }
    }

    static int s_status; // 003fc454: 0 idle, 1 made, 4 failed, 5 opening

    f64 m_nextCloudUpload;                          // 0x000: seconds since 1970
    void* m_pCloudFile;                             // 0x008
    u32 m_unknownC[11];                             // 0x00c
    blSerializeReader m_reader;                     // 0x038
    blSerializeWriter m_writer;                     // 0x064
    int m_cloudChecked;                             // 0x088
    int m_uploadOnOpen;                             // 0x08c
    u32 m_readCount;                                // 0x090: sections registered so far
    u32 m_count;                                    // 0x094
    blGuardedArray<SerializationData, 32> m_sections; // 0x098
    u32 m_count2;                                   // 0x498
    blGuardedArray<SerializationData, 32> m_sections2; // 0x49c: not used
    int m_readerDone;                               // 0x89c: the reader holds nothing
};
