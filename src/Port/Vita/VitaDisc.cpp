// the player's 360 disc image, found at the start and read in place.
#include "PortApp.h"
#include "PortCensus.h"
#include "PortDisc.h"
#include "PortLock.h"
#include "VitaPort.h"
#include "Xdvdfs.h"

#include <vitaGL.h>

#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/message_dialog.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace {

struct Entry {
    std::string Key;  // the path in small letters
    std::string Name; // as the disc spells it, without its folders
    port::disc::Place Place;
};

std::string GImage; // empty when the files lie loose
std::atomic<SceUID> GFile{-1};
port::Lock GOpenLock;
std::vector<Entry> GEntries; // sorted by key

std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    while (!text.empty() && text.back() == '/')
        text.pop_back();
    return text;
}

bool ReadAll(SceUID file, uint64_t offset, void* data, size_t size)
{
    constexpr size_t most = 1024 * 1024;
    uint8_t* at = static_cast<uint8_t*>(data);
    while (size) {
        const int got = sceIoPread(file, at, static_cast<SceSize>(std::min(size, most)), static_cast<SceOff>(offset));
        if (got <= 0)
            return false;
        at += got;
        offset += static_cast<unsigned>(got);
        size -= static_cast<unsigned>(got);
    }
    return true;
}

class ImageSource : public port::xdvdfs::Source {
public:
    uint64_t Size() override
    {
        const SceOff size = sceIoLseek(GFile, 0, SCE_SEEK_END);
        return size > 0 ? static_cast<uint64_t>(size) : 0;
    }
    bool Read(uint64_t offset, void* data, size_t size) override { return ReadAll(GFile, offset, data, size); }
};

std::vector<std::string> FindImages()
{
    std::vector<std::string> paths;
    const SceUID folder = sceIoDopen(port::vita::Root);
    if (folder < 0)
        return paths;
    SceIoDirent entry;
    std::memset(&entry, 0, sizeof(entry));
    while (sceIoDread(folder, &entry) > 0) {
        const std::string name = Lower(entry.d_name);
        if (!SCE_S_ISDIR(entry.d_stat.st_mode) && name.size() > 4 && name[0] != '.' && name.compare(name.size() - 4, 4, ".iso") == 0)
            paths.push_back(std::string(port::vita::Root) + "/" + entry.d_name);
    }
    sceIoDclose(folder);
    return paths;
}

enum class Result { Good, Damaged, OtherGame };
Result Mount(const std::string& path)
{
    GFile = sceIoOpen(path.c_str(), SCE_O_RDONLY, 0);
    if (GFile < 0)
        return Result::Damaged;
    ImageSource source;
    port::xdvdfs::Image image(source);
    std::vector<port::xdvdfs::Entry> files;
    Result result = Result::Good;
    if (!image.Open() || !image.List(files))
        result = Result::Damaged;
    if (result == Result::Good) {
        for (const port::xdvdfs::Entry& file : files) {
            const uint64_t offset = image.Partition() + static_cast<uint64_t>(file.Sector) * port::xdvdfs::SectorSize;
            GEntries.push_back({Lower(file.Path), file.Path.substr(file.Path.rfind('/') + 1), {offset, file.Size, file.Folder}});
        }
        std::sort(GEntries.begin(), GEntries.end(), [](const Entry& a, const Entry& b) { return a.Key < b.Key; });
        GEntries.shrink_to_fit();
        port::disc::Place place;
        if (!port::disc::Find("default.xex", place) || !port::disc::Find("WarGame/CookedXenon", place) || !place.Folder)
            result = Result::OtherGame;
    }
    if (result != Result::Good) {
        GEntries.clear();
        sceIoClose(GFile.exchange(-1));
        return result;
    }
    GImage = path;
    port::vita::Log("disc: %s, %u files, partition at 0x%llx", path.c_str(), static_cast<unsigned>(GEntries.size()), static_cast<unsigned long long>(image.Partition()));
    return result;
}

[[noreturn]] void Fail(const char* text)
{
    port::vita::Log("disc: %s", text);
    vglInitExtended(0, 960, 544, 24 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
    SceMsgDialogUserMessageParam message;
    std::memset(&message, 0, sizeof(message));
    message.buttonType = SCE_MSG_DIALOG_BUTTON_TYPE_OK;
    message.msg = reinterpret_cast<const SceChar8*>(text);
    SceMsgDialogParam param;
    sceMsgDialogParamInit(&param);
    param.mode = SCE_MSG_DIALOG_MODE_USER_MSG;
    param.userMsgParam = &message;
    if (sceMsgDialogInit(&param) >= 0) {
        while (sceMsgDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED) {
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            vglSwapBuffers(GL_TRUE);
        }
        sceMsgDialogTerm();
    }
    port::ExitApp(0);
}

}

namespace port::vita {

void FindDisc()
{
    bool damaged = false, other = false;
    for (const std::string& path : FindImages()) {
        const Result result = Mount(path);
        if (result == Result::Good)
            return;
        Log("disc: %s is %s", path.c_str(), result == Result::Damaged ? "not a whole image" : "another game's");
        (result == Result::Damaged ? damaged : other) = true;
    }
    SceIoStat info;
    if (sceIoGetstat((std::string(Root) + "/game/default.xex").c_str(), &info) >= 0) {
        Log("disc: loose files in %s/game", Root);
        return;
    }
    if (damaged)
        Fail("The disc image in ux0:data/emergenceday could not be read. It must be a whole Xbox 360 disc image (.iso). Copy it again, then start again.");
    if (other)
        Fail("The disc image in ux0:data/emergenceday is not Gears of War for Xbox 360.");
    Fail("Put your Gears of War Xbox 360 disc image (.iso) in ux0:data/emergenceday, then start again.");
}

}

namespace port::disc {

bool Find(const std::string& path, Place& place)
{
    const std::string key = Lower(path);
    if (key.empty()) {
        place = {0, 0, true};
        return true;
    }
    const auto found = std::lower_bound(GEntries.begin(), GEntries.end(), key, [](const Entry& entry, const std::string& wanted) { return entry.Key < wanted; });
    if (found == GEntries.end() || found->Key != key)
        return false;
    place = found->Place;
    return true;
}

void List(const std::string& folder, const std::function<void(const char* name, const Place& place)>& each)
{
    std::string start = Lower(folder);
    if (!start.empty())
        start += '/';
    for (const Entry& entry : GEntries)
        if (entry.Key.compare(0, start.size(), start) == 0 && entry.Key.find('/', start.size()) == std::string::npos)
            each(entry.Name.c_str(), entry.Place);
}

bool Read(uint64_t offset, void* data, uint32_t size)
{
    CENSUS_SCOPE("files/disc", "reads from the image");
    CENSUS_ADD("files/disc", "bytes read from the image", size);
    // an open file does not outlive the vita's sleep, and the card needs a moment after it. the first thread that sees it opens
    // it again. a read that fails here ends the game, so it has ten seconds
    constexpr int tries = 50;
    for (int i = 0; i < tries; i++) {
        const SceUID file = GFile;
        if (file >= 0 && ReadAll(file, offset, data, size))
            return true;
        if (i > 1)
            sceKernelDelayThread(200 * 1000);
        const std::lock_guard<port::Lock> lock(GOpenLock);
        if (GFile == file) {
            if (file >= 0)
                sceIoClose(file);
            GFile = sceIoOpen(GImage.c_str(), SCE_O_RDONLY, 0);
            port::vita::Log("disc: opened again (0x%08x)", static_cast<unsigned>(GFile.load()));
        }
    }
    port::vita::Log("disc: %u bytes at 0x%llx could not be read", static_cast<unsigned>(size), static_cast<unsigned long long>(offset));
    return false;
}

}

const char* port::GameRoot()
{
    static const std::string loose = std::string(vita::Root) + "/game";
    return GImage.empty() ? loose.c_str() : disc::Root;
}
