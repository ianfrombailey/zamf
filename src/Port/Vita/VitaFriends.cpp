// friend codes as files on the card, for sending to friends and the mac build: the player's own code is kept in
// ux0:data/zamf/my-friend-code.txt, and codes put in ux0:data/zamf/friends are added at the next start.
#include "PortApp.h"
#include "PortSocial.h"
#include "PortVita.h"

#include <cstdio>
#include <dirent.h>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace port::vita {

namespace {

const char* const kOwnCode = "ux0:data/zamf/my-friend-code.txt";
const char* const kFriendsDir = "ux0:data/zamf/friends";
const char* const kDoneDir = "ux0:data/zamf/friends/added";

std::string L_Read(const std::string& path)
{
    std::string text;
    FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr)
        return text;
    char chunk[1024];
    size_t count;
    while ((count = std::fread(chunk, 1, sizeof(chunk), file)) != 0)
        text.append(chunk, count);
    std::fclose(file);
    return text;
}

}

void AddFriendFiles()
{
    mkdir(kFriendsDir, 0777);
    mkdir(kDoneDir, 0777);
    std::vector<std::string> names;
    if (DIR* dir = opendir(kFriendsDir)) {
        while (dirent* entry = readdir(dir)) {
            std::string name = entry->d_name;
            if (name.size() > 4 && name[0] != '.' && name.compare(name.size() - 4, 4, ".txt") == 0)
                names.push_back(name);
        }
        closedir(dir);
    }
    for (const std::string& file : names) {
        std::string path = std::string(kFriendsDir) + "/" + file;
        std::string name;
        if (!social::AddFriendFromCode(L_Read(path), &name)) {
            ShowAlert("Friend Code", file + " is not a friend code.", "OK");
            continue;
        }
        // out of the way, or the old code would undo what meeting the friend later brings
        std::string done = std::string(kDoneDir) + "/" + file;
        std::remove(done.c_str());
        std::rename(path.c_str(), done.c_str());
        ShowAlert("Friend Added", name + " is now on your friends list.", "OK");
    }
}

void SaveFriendCode()
{
    static std::string s_saved = L_Read(kOwnCode);
    std::string code = social::MakeFriendCode();
    if (code.empty() || code == s_saved)
        return;
    if (FILE* file = std::fopen(kOwnCode, "wb")) {
        std::fputs(code.c_str(), file);
        std::fclose(file);
        s_saved = code;
    }
}

}
