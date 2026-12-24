// the first start: when the game folder is not there, the game's files come out of the player's 360 disc image.
#include "PortApp.h"
#include "VitaPort.h"
#include "Stfs.h"
#include "Xdvdfs.h"

#include <vitaGL.h>

#include <psp2/appmgr.h>
#include <psp2/io/devctl.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/message_dialog.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace port::vita {

namespace {

// where a disc image is looked for
const char* const IsoFolders[] = {"ux0:data/emergenceday", "ux0:emergenceday"};
// there while an extraction is not finished
const char* const MarkerName = "/extracting";
constexpr size_t Chunk = 1024 * 1024;
// room left over on the card past the game's files
constexpr unsigned long long Spare = 64ull * 1024 * 1024;

class IsoSource : public xdvdfs::Source {
public:
    // read only: the player's image is never changed
    explicit IsoSource(const std::string& path) : m_id(sceIoOpen(path.c_str(), SCE_O_RDONLY, 0)) {}
    ~IsoSource() override
    {
        if (m_id >= 0)
            sceIoClose(m_id);
    }
    bool Good() const { return m_id >= 0; }
    uint64_t Size() override
    {
        const SceOff size = sceIoLseek(m_id, 0, SCE_SEEK_END);
        return size > 0 ? static_cast<uint64_t>(size) : 0;
    }
    bool Read(uint64_t offset, void* data, size_t size) override
    {
        uint8_t* at = static_cast<uint8_t*>(data);
        while (size != 0) {
            const int got = sceIoPread(m_id, at, static_cast<SceSize>(std::min<size_t>(size, Chunk)), static_cast<SceOff>(offset));
            if (got <= 0)
                return false;
            at += got;
            offset += static_cast<unsigned>(got);
            size -= static_cast<unsigned>(got);
        }
        return true;
    }

private:
    SceUID m_id;
};

long long FileSize(const std::string& path)
{
    SceIoStat info;
    std::memset(&info, 0, sizeof(info));
    if (sceIoGetstat(path.c_str(), &info) < 0 || SCE_S_ISDIR(info.st_mode))
        return -1;
    return static_cast<long long>(info.st_size);
}

bool IsFolder(const std::string& path)
{
    SceIoStat info;
    std::memset(&info, 0, sizeof(info));
    return sceIoGetstat(path.c_str(), &info) >= 0 && SCE_S_ISDIR(info.st_mode);
}

double Gigabytes(unsigned long long bytes)
{
    return bytes / (1024.0 * 1024.0 * 1024.0);
}

std::vector<std::string> FindIsos()
{
    std::vector<std::string> paths;
    for (const char* folder : IsoFolders) {
        const SceUID id = sceIoDopen(folder);
        if (id < 0)
            continue;
        SceIoDirent entry;
        std::memset(&entry, 0, sizeof(entry));
        while (sceIoDread(id, &entry) > 0) {
            std::string name = entry.d_name;
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (!SCE_S_ISDIR(entry.d_stat.st_mode) && name.size() > 4 && name[0] != '.' && name.compare(name.size() - 4, 4, ".iso") == 0)
                paths.push_back(std::string(folder) + "/" + entry.d_name);
        }
        sceIoDclose(id);
    }
    return paths;
}

// vitaGL, only for the dialogs: after an extraction the app starts again, so the game's own set up is untouched
void OpenGraphics()
{
    static bool open;
    if (open)
        return;
    open = true;
    vglInitExtended(0, 960, 544, 24 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
}

void DrawFrame()
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    vglSwapBuffers(GL_TRUE);
}

void ShowMessage(const std::string& text)
{
    Log("install: %s", text.c_str());
    OpenGraphics();
    SceMsgDialogUserMessageParam message;
    std::memset(&message, 0, sizeof(message));
    message.buttonType = SCE_MSG_DIALOG_BUTTON_TYPE_OK;
    message.msg = reinterpret_cast<const SceChar8*>(text.c_str());
    SceMsgDialogParam param;
    sceMsgDialogParamInit(&param);
    param.mode = SCE_MSG_DIALOG_MODE_USER_MSG;
    param.userMsgParam = &message;
    const int result = sceMsgDialogInit(&param);
    if (result < 0) {
        Log("install: no dialog (0x%08x)", static_cast<unsigned>(result));
        return;
    }
    while (sceMsgDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED)
        DrawFrame();
    sceMsgDialogTerm();
}

[[noreturn]] void Fail(const std::string& text)
{
    ShowMessage(text);
    ExitApp(0);
}

// the progress bar dialog, over a black screen
class Progress {
public:
    Progress()
    {
        OpenGraphics();
        SceMsgDialogProgressBarParam bar;
        std::memset(&bar, 0, sizeof(bar));
        bar.barType = SCE_MSG_DIALOG_PROGRESSBAR_TYPE_PERCENTAGE;
        bar.msg = reinterpret_cast<const SceChar8*>("Extracting the game from your disc image.\nThis is done once.");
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
            DrawFrame();
        sceMsgDialogTerm();
    }
    void Set(unsigned long long done, unsigned long long total)
    {
        const unsigned long long now = sceKernelGetProcessTimeWide();
        if (now - m_drawn < 50000)
            return;
        m_drawn = now;
        // the screen and the card stay on while it runs
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
        if (m_open) {
            sceMsgDialogProgressBarSetValue(SCE_MSG_DIALOG_PROGRESSBAR_TARGET_BAR_DEFAULT,
                                            total != 0 ? static_cast<SceUInt32>(done * 100 / total) : 0);
            if (now - m_texted >= 1000000) {
                m_texted = now;
                char text[160];
                std::snprintf(text, sizeof(text), "Extracting the game from your disc image.\nThis is done once.\n\n%.2f of %.2f GB",
                              Gigabytes(done), Gigabytes(total));
                sceMsgDialogProgressBarSetMsg(SCE_MSG_DIALOG_PROGRESSBAR_TARGET_BAR_DEFAULT, reinterpret_cast<const SceChar8*>(text));
            }
        }
        DrawFrame();
    }

private:
    bool m_open;
    unsigned long long m_drawn = 0;
    unsigned long long m_texted = 0;
};

enum class Result { Good, BadIso, BadCard };

// one file, written under a .part name and renamed once whole
Result ExtractFile(xdvdfs::Image& image, const xdvdfs::Entry& entry, const std::string& path, std::vector<uint8_t>& buffer,
                   Progress& progress, unsigned long long& done, unsigned long long total)
{
    const std::string part = path + ".part";
    const SceUID out = sceIoOpen(part.c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (out < 0)
        return Result::BadCard;
    Result result = Result::Good;
    for (uint32_t at = 0; at < entry.Size && result == Result::Good;) {
        const size_t size = std::min<size_t>(buffer.size(), entry.Size - at);
        if (!image.ReadFile(entry, at, buffer.data(), size)) {
            result = Result::BadIso;
            break;
        }
        if (sceIoWrite(out, buffer.data(), static_cast<SceSize>(size)) != static_cast<int>(size))
            result = Result::BadCard;
        at += static_cast<uint32_t>(size);
        done += size;
        progress.Set(done, total);
    }
    if (sceIoClose(out) < 0 && result == Result::Good)
        result = Result::BadCard;
    if (result == Result::Good) {
        sceIoRemove(path.c_str());
        if (sceIoRename(part.c_str(), path.c_str()) < 0)
            result = Result::BadCard;
    }
    if (result != Result::Good) {
        sceIoRemove(part.c_str());
        Log("install: %s failed (%s)", entry.Path.c_str(), result == Result::BadIso ? "image" : "card");
    }
    return result;
}

bool HasGame(const std::vector<xdvdfs::Entry>& entries)
{
    bool xex = false, data = false;
    for (const xdvdfs::Entry& entry : entries) {
        xex |= !entry.Folder && entry.Path == "default.xex";
        data |= entry.Folder && entry.Path == "Data";
    }
    return xex && data;
}

// the whole game partition into the game folder. a start that was cut short carries on from the files already whole.
Result Extract(xdvdfs::Image& image, const std::vector<xdvdfs::Entry>& entries, const std::string& root)
{
    unsigned long long total = 0, left = 0;
    for (const xdvdfs::Entry& entry : entries) {
        if (entry.Folder)
            continue;
        total += entry.Size;
        if (FileSize(root + "/" + entry.Path) != entry.Size)
            left += entry.Size;
    }
    SceIoDevInfo card;
    std::memset(&card, 0, sizeof(card));
    const int asked = sceIoDevctl("ux0:", 0x3001, nullptr, 0, &card, sizeof(card));
    Log("install: %u files, %llu bytes, %llu left to write; ux0 free %lld (0x%08x)", static_cast<unsigned>(entries.size()), total, left,
        static_cast<long long>(card.free_size), static_cast<unsigned>(asked));
    if (asked >= 0 && static_cast<unsigned long long>(card.free_size) < left + Spare) {
        char text[256];
        std::snprintf(text, sizeof(text),
                      "Extracting the game needs %.1f GB free on ux0, and there is %.1f GB free. Free some space, then start again.",
                      Gigabytes(left + Spare), Gigabytes(static_cast<unsigned long long>(card.free_size)));
        Fail(text);
    }

    sceIoMkdir(root.c_str(), 0777);
    const std::string marker = root + MarkerName;
    const SceUID mark = sceIoOpen(marker.c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (mark < 0)
        return Result::BadCard;
    sceIoClose(mark);

    std::vector<uint8_t> buffer(Chunk);
    unsigned long long done = 0;
    Progress progress;
    for (const xdvdfs::Entry& entry : entries) {
        const std::string path = root + "/" + entry.Path;
        if (entry.Folder) {
            if (!IsFolder(path) && sceIoMkdir(path.c_str(), 0777) < 0)
                return Result::BadCard;
            continue;
        }
        if (FileSize(path) == entry.Size) {
            done += entry.Size;
            continue;
        }
        const Result result = ExtractFile(image, entry, path, buffer, progress, done, total);
        if (result != Result::Good)
            return result;
    }
    if (sceIoRemove(marker.c_str()) < 0)
        return Result::BadCard;
    return Result::Good;
}

// the second disc: its installer's settings and the title update beside the dlc packages
bool HasExtras(const std::vector<xdvdfs::Entry>& entries)
{
    bool ini = false, update = false;
    for (const xdvdfs::Entry& entry : entries) {
        ini |= !entry.Folder && entry.Path == "ExpansionInstaller.ini";
        update |= !entry.Folder && entry.Path == "title_update.bin";
    }
    return ini && update;
}

std::string ExtrasDoneMark() { return std::string(Root) + "/extras_installed"; }

// "Fallout 3: The Pitt" -> "ThePitt", the folder names the game's content list was made with
std::string PackFolder(const std::string& name)
{
    std::string title = name;
    if (const size_t colon = title.find(": "); colon != std::string::npos && title.compare(0, 9, "Fallout 3") == 0)
        title = title.substr(colon + 2);
    std::string folder;
    for (char c : title)
        if (std::isalnum(static_cast<unsigned char>(c)))
            folder += c;
    return folder.empty() ? "Pack" : folder;
}

// one stfs package out of the disc image into a folder, its files written under .part names and renamed once whole
Result ExtractPackage(xdvdfs::Image& image, const xdvdfs::Entry& entry, stfs::Package& package, const std::string& folder, Progress& progress,
                      unsigned long long& done, unsigned long long total)
{
    sceIoMkdir(folder.c_str(), 0777);
    for (const stfs::File& file : package.Files()) {
        const std::string path = folder + "/" + file.Path;
        if (file.Folder) {
            sceIoMkdir(path.c_str(), 0777);
            continue;
        }
        if (FileSize(path) == file.Size) {
            done += file.Size;
            continue;
        }
        const std::string part = path + ".part";
        const SceUID out = sceIoOpen(part.c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
        if (out < 0)
            return Result::BadCard;
        bool written = true;
        const bool read = package.Extract(file, [&](const void* data, size_t size) {
            written = sceIoWrite(out, data, static_cast<SceSize>(size)) == static_cast<int>(size);
            done += size;
            progress.Set(done, total);
            return written;
        });
        if (sceIoClose(out) < 0)
            written = false;
        if (!read || !written) {
            sceIoRemove(part.c_str());
            Log("install: %s of %s failed (%s)", file.Path.c_str(), entry.Path.c_str(), !read ? "image" : "card");
            return !read ? Result::BadIso : Result::BadCard;
        }
        sceIoRemove(path.c_str());
        if (sceIoRename(part.c_str(), path.c_str()) < 0)
            return Result::BadCard;
    }
    return Result::Good;
}

// the title update into update/, each downloadable content pack into dlc/<its name>/
Result ExtractExtras(xdvdfs::Image& image, const std::vector<xdvdfs::Entry>& entries)
{
    struct Pack {
        const xdvdfs::Entry* Entry;
        std::string Folder;
    };
    std::vector<Pack> packs;
    unsigned long long total = 0;
    for (const xdvdfs::Entry& entry : entries) {
        if (entry.Folder || (entry.Path != "title_update.bin" && entry.Path.compare(0, 8, "content/") != 0))
            continue;
        stfs::Package package([&](uint64_t offset, void* data, size_t size) { return image.ReadFile(entry, offset, data, size); });
        if (!package.Open())
            continue;
        if (package.ContentType() == 0xb0000)
            packs.push_back({&entry, std::string(Root) + "/update"});
        else if (package.ContentType() == 2)
            packs.push_back({&entry, std::string(Root) + "/dlc/" + PackFolder(package.DisplayName())});
        else
            continue;
        Log("install: %s is '%s' -> %s", entry.Path.c_str(), package.DisplayName().c_str(), packs.back().Folder.c_str());
        total += entry.Size;
    }
    SceIoDevInfo card;
    std::memset(&card, 0, sizeof(card));
    if (sceIoDevctl("ux0:", 0x3001, nullptr, 0, &card, sizeof(card)) >= 0 && static_cast<unsigned long long>(card.free_size) < total + Spare) {
        char text[256];
        std::snprintf(text, sizeof(text), "The update and the downloadable content need %.1f GB free on ux0, and there is %.1f GB free. Free some space, then start again.",
                      Gigabytes(total + Spare), Gigabytes(static_cast<unsigned long long>(card.free_size)));
        Fail(text);
    }
    sceIoMkdir((std::string(Root) + "/dlc").c_str(), 0777);
    Progress progress;
    unsigned long long done = 0;
    for (const Pack& pack : packs) {
        const xdvdfs::Entry& entry = *pack.Entry;
        stfs::Package package([&](uint64_t offset, void* data, size_t size) { return image.ReadFile(entry, offset, data, size); });
        if (!package.Open())
            return Result::BadIso;
        const Result result = ExtractPackage(image, entry, package, pack.Folder, progress, done, total);
        if (result != Result::Good)
            return result;
    }
    const SceUID mark = sceIoOpen(ExtrasDoneMark().c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (mark < 0)
        return Result::BadCard;
    sceIoClose(mark);
    return Result::Good;
}

}

void InstallGame()
{
    const std::string root = GameRoot();
    const bool unfinished = FileSize(root + MarkerName) >= 0;
    bool gameDone = !unfinished && FileSize(root + "/default.xex") >= 0 && IsFolder(root + "/Data");
    bool extrasDone = FileSize(ExtrasDoneMark()) >= 0;
    if (gameDone && extrasDone)
        return;

    bool other = false, broken = false, extracted = false;
    for (const std::string& path : FindIsos()) {
        Log("install: trying %s", path.c_str());
        IsoSource source(path);
        xdvdfs::Image image(source);
        std::vector<xdvdfs::Entry> entries;
        if (!source.Good() || !image.Open() || !image.List(entries)) {
            broken = true;
            continue;
        }
        Result result = Result::Good;
        if (HasGame(entries)) {
            if (gameDone)
                continue;
            Log("install: game partition at 0x%llx", static_cast<unsigned long long>(image.Partition()));
            result = Extract(image, entries, root);
            gameDone = result == Result::Good;
        } else if (HasExtras(entries)) {
            if (extrasDone)
                continue;
            Log("install: second disc, partition at 0x%llx", static_cast<unsigned long long>(image.Partition()));
            result = ExtractExtras(image, entries);
            extrasDone = result == Result::Good;
        } else {
            other = true;
            continue;
        }
        if (result == Result::BadCard)
            Fail("The game's files could not be written to the memory card. Check that it has room, then start again to carry on.");
        if (result == Result::BadIso)
            Fail("A disc image could not be read to the end. Copy it again, then start again to carry on.");
        extracted = true;
    }
    if (gameDone && extracted) {
        Log("install: done; starting again");
        FlushLog();
        // the game starts in a fresh process, with no dialog set up left behind
        const int exec = sceAppMgrLoadExec("app0:eboot.bin", nullptr, nullptr);
        Fail("The game's files are in place. Start the game again. (" + std::to_string(exec) + ")");
    }
    if (gameDone) {
        // (without the second disc the game runs without its title update and downloadable content)
        if (!extrasDone)
            Log("install: no second disc image: the title update and the downloadable content are left out");
        return;
    }
    if (broken)
        Fail("A disc image in ux0:data/emergenceday could not be read. It must be a whole Xbox 360 disc image (.iso). Copy it again, then start again.");
    if (other)
        Fail("The disc image in ux0:data/emergenceday is not Fallout 3 for Xbox 360 (disc 1).");
    if (unfinished)
        Fail("Extracting the game was not finished. Put the disc image (.iso) back in ux0:data/emergenceday, then start again to carry on.");
    Fail("Put your Fallout 3 Xbox 360 disc 1 image (.iso) in ux0:data/emergenceday, or its extracted files in "
         "ux0:data/emergenceday/game, then start again. The second disc's image (game of the year edition) adds the "
         "title update and the downloadable content.");
}

}
