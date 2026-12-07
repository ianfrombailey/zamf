// the first start: takes the game's files out of the player's apk (a zip), with a progress bar.
#include "PortApp.h"
#include "PortVita.h"

#include <vitaGL.h>
#include <zlib.h>

#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/message_dialog.h>
#include <psp2/power.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace port::vita {

namespace {

// where an apk is looked for
const char* const kApkDirs[] = {"ux0:data/zamf", "ux0:zamf"};
const char* const kPrefix = "assets/";
// the game's 2.0 data, the only one this port runs
const char* const kDataName = "assets/data.blpk";
const unsigned kDataSize = 39487336;
const unsigned kDataCrc = 0xb2438e25;
const size_t kChunk = 256 * 1024;

struct Entry {
    std::string name;
    unsigned method;
    unsigned crc;
    unsigned packed;
    unsigned size;
    unsigned header; // where its local header is
};

struct File {
    SceUID id = -1;
    File() = default;
    File(const File&) = delete;
    ~File() { Close(); }
    bool Open(const std::string& path, int flags)
    {
        Close();
        id = sceIoOpen(path.c_str(), flags, 0666);
        return id >= 0;
    }
    // false when the card did not take everything.
    bool Close()
    {
        int result = id >= 0 ? sceIoClose(id) : 0;
        id = -1;
        return result >= 0;
    }
    bool Read(void* data, size_t size) { return sceIoRead(id, data, size) == static_cast<int>(size); }
    bool Write(const void* data, size_t size) { return sceIoWrite(id, data, size) == static_cast<int>(size); }
};

unsigned L_Half(const unsigned char* p)
{
    return p[0] | p[1] << 8;
}

unsigned L_Word(const unsigned char* p)
{
    return L_Half(p) | L_Half(p + 2) << 16;
}

long long L_FileSize(const std::string& path)
{
    SceIoStat info;
    memset(&info, 0, sizeof(info));
    return sceIoGetstat(path.c_str(), &info) >= 0 ? static_cast<long long>(info.st_size) : -1;
}

bool L_IsApk(std::string name)
{
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return name.size() > 4 && name[0] != '.' && name.compare(name.size() - 4, 4, ".apk") == 0;
}

std::vector<std::string> L_Apks()
{
    std::vector<std::string> paths;
    for (const char* dir : kApkDirs) {
        SceUID id = sceIoDopen(dir);
        if (id < 0)
            continue;
        SceIoDirent entry;
        memset(&entry, 0, sizeof(entry));
        while (sceIoDread(id, &entry) > 0) {
            if (L_IsApk(entry.d_name))
                paths.push_back(std::string(dir) + "/" + entry.d_name);
        }
        sceIoDclose(id);
    }
    return paths;
}

// the zip's list of files, the assets only. false for a file that is not a zip.
bool L_ReadList(File& apk, std::vector<Entry>& entries)
{
    long long size = sceIoLseek(apk.id, 0, SCE_SEEK_END);
    // the end record, which a comment of up to 64 KB may follow
    size_t tailSize = static_cast<size_t>(std::min<long long>(size, 65557));
    if (tailSize < 22)
        return false;
    std::vector<unsigned char> tail(tailSize);
    sceIoLseek(apk.id, size - static_cast<long long>(tailSize), SCE_SEEK_SET);
    if (!apk.Read(tail.data(), tailSize))
        return false;
    size_t at = tailSize - 22;
    while (L_Word(&tail[at]) != 0x06054b50) {
        if (at-- == 0)
            return false;
    }
    unsigned listSize = L_Word(&tail[at + 12]);
    unsigned listAt = L_Word(&tail[at + 16]);
    if (listSize > size || listAt > size - listSize)
        return false;
    std::vector<unsigned char> list(listSize);
    sceIoLseek(apk.id, listAt, SCE_SEEK_SET);
    if (!apk.Read(list.data(), listSize))
        return false;
    for (size_t p = 0; p + 46 <= list.size() && L_Word(&list[p]) == 0x02014b50;) {
        size_t nameSize = L_Half(&list[p + 28]);
        size_t next = p + 46 + nameSize + L_Half(&list[p + 30]) + L_Half(&list[p + 32]);
        if (next > list.size())
            return false;
        Entry entry;
        entry.name.assign(reinterpret_cast<const char*>(&list[p + 46]), nameSize);
        entry.method = L_Half(&list[p + 10]);
        entry.crc = L_Word(&list[p + 16]);
        entry.packed = L_Word(&list[p + 20]);
        entry.size = L_Word(&list[p + 24]);
        entry.header = L_Word(&list[p + 42]);
        p = next;
        // the game's assets are all in the one folder
        std::string rest = entry.name.substr(std::min(entry.name.size(), strlen(kPrefix)));
        if (entry.name.rfind(kPrefix, 0) == 0 && !rest.empty() && rest.find_first_of("/\\:") == std::string::npos)
            entries.push_back(entry);
    }
    return true;
}

// the progress bar, over a black screen.
class Progress {
public:
    Progress()
    {
        SceMsgDialogProgressBarParam bar;
        memset(&bar, 0, sizeof(bar));
        bar.barType = SCE_MSG_DIALOG_PROGRESSBAR_TYPE_PERCENTAGE;
        bar.msg = reinterpret_cast<const SceChar8*>("Installing the game's files from your APK.\nThis is done once.");
        SceMsgDialogParam param;
        sceMsgDialogParamInit(&param);
        param.mode = SCE_MSG_DIALOG_MODE_PROGRESS_BAR;
        param.progBarParam = &bar;
        m_open = sceMsgDialogInit(&param) >= 0;
    }
    ~Progress()
    {
        if (!m_open)
            return;
        sceMsgDialogClose();
        while (sceMsgDialogGetStatus() == SCE_COMMON_DIALOG_STATUS_RUNNING)
            Draw();
        sceMsgDialogTerm();
    }
    void Set(unsigned long long done, unsigned long long total)
    {
        unsigned long long now = sceKernelGetProcessTimeWide();
        if (now - m_drawn < 50000)
            return;
        m_drawn = now;
        if (m_open)
            sceMsgDialogProgressBarSetValue(SCE_MSG_DIALOG_PROGRESSBAR_TARGET_BAR_DEFAULT,
                total != 0 ? static_cast<SceUInt32>(done * 100 / total) : 0);
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
        Draw();
    }

private:
    void Draw()
    {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        vglSwapBuffers(GL_TRUE);
    }
    bool m_open;
    unsigned long long m_drawn = 0;
};

enum class Result {
    Good,
    BadApk,
    BadCard,
};

// one file out of the apk, stored or deflated, checked against its crc.
Result L_Extract(File& apk, const Entry& entry, const std::string& path, Progress& progress, unsigned long long& done,
    unsigned long long total)
{
    unsigned char local[30];
    sceIoLseek(apk.id, entry.header, SCE_SEEK_SET);
    if (!apk.Read(local, sizeof(local)) || L_Word(local) != 0x04034b50 || (entry.method != 0 && entry.method != 8))
        return Result::BadApk;
    sceIoLseek(apk.id, L_Half(local + 26) + L_Half(local + 28), SCE_SEEK_CUR);
    File out;
    if (!out.Open(path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC))
        return Result::BadCard;

    z_stream stream;
    memset(&stream, 0, sizeof(stream));
    if (entry.method == 8 && inflateInit2(&stream, -MAX_WBITS) != Z_OK)
        return Result::BadApk;
    std::unique_ptr<z_stream, int (*)(z_streamp)> guard(entry.method == 8 ? &stream : nullptr, inflateEnd);
    std::vector<unsigned char> in(kChunk), unpacked(entry.method == 8 ? kChunk : 0);
    unsigned left = entry.packed, written = 0;
    uLong crc = crc32(0, nullptr, 0);
    auto put = [&](const unsigned char* data, unsigned size) {
        crc = crc32(crc, data, size);
        written += size;
        done += size;
        progress.Set(done, total);
        return out.Write(data, size);
    };
    while (left != 0) {
        unsigned size = std::min<unsigned>(left, kChunk);
        if (!apk.Read(in.data(), size))
            return Result::BadApk;
        left -= size;
        if (entry.method == 0) {
            if (!put(in.data(), size))
                return Result::BadCard;
            continue;
        }
        stream.next_in = in.data();
        stream.avail_in = size;
        int state;
        do {
            stream.next_out = unpacked.data();
            stream.avail_out = kChunk;
            state = inflate(&stream, Z_NO_FLUSH);
            if (state != Z_OK && state != Z_STREAM_END && state != Z_BUF_ERROR)
                return Result::BadApk;
            unsigned got = kChunk - stream.avail_out;
            if (written + got > entry.size)
                return Result::BadApk;
            if (got != 0 && !put(unpacked.data(), got))
                return Result::BadCard;
        } while (state == Z_OK && stream.avail_out == 0);
    }
    if (!out.Close())
        return Result::BadCard;
    return written == entry.size && crc == entry.crc ? Result::Good : Result::BadApk;
}

Result L_Install(File& apk, const std::vector<Entry>& entries)
{
    std::string dir = AssetsDir();
    sceIoMkdir(dir.c_str(), 0777);
    unsigned long long done = 0, total = 0;
    for (const Entry& entry : entries)
        total += entry.size;
    Progress progress;
    for (const Entry& entry : entries) {
        std::string path = dir + "/" + entry.name.substr(strlen(kPrefix));
        // a start that was cut short carries on; a file only gets its name once it is whole
        if (L_FileSize(path) == entry.size) {
            done += entry.size;
            continue;
        }
        std::string part = path + ".part";
        Result result = L_Extract(apk, entry, part, progress, done, total);
        if (result == Result::Good) {
            sceIoRemove(path.c_str());
            if (sceIoRename(part.c_str(), path.c_str()) < 0)
                result = Result::BadCard;
        }
        if (result != Result::Good) {
            sceIoRemove(part.c_str());
            Log("install: %s failed", entry.name.c_str());
            return result;
        }
    }
    return Result::Good;
}

}

std::string InstallGame()
{
    std::string marker = AssetsDir() + "/installed";
    if (L_FileSize(marker) >= 0 && L_FileSize(AssetsDir() + "/data.blpk") == kDataSize)
        return std::string();
    bool other = false, broken = false;
    for (const std::string& path : L_Apks()) {
        Log("install: trying %s", path.c_str());
        File apk;
        std::vector<Entry> entries;
        if (!apk.Open(path, SCE_O_RDONLY) || !L_ReadList(apk, entries)) {
            broken = true;
            continue;
        }
        auto data = std::find_if(entries.begin(), entries.end(), [](const Entry& e) { return e.name == kDataName; });
        if (data == entries.end() || data->size != kDataSize || data->crc != kDataCrc) {
            other = true;
            continue;
        }
        Result result = L_Install(apk, entries);
        if (result == Result::BadCard)
            return "The game's files could not be written. Make sure the memory card has 60 MB free, then start again.";
        if (result == Result::BadApk) {
            broken = true;
            continue;
        }
        File file;
        file.Open(marker, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC);
        Log("install: done, %u files", static_cast<unsigned>(entries.size()));
        return std::string();
    }
    if (broken)
        return "The APK is damaged. Copy it to ux0:data/zamf again, then start again.";
    if (other)
        return "That APK is not Zombies Ate My Friends 2.0. Copy the 2.0 APK to ux0:data/zamf, then start again.";
    return "Copy your Zombies Ate My Friends 2.0 APK to ux0:data/zamf, then start again.";
}

}
