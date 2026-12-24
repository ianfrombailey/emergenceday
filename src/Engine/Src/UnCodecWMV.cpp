// movies in the format of windows media, decoded by the system.
#include "EngineXdk.h"
#include "UnClient.h"
#include "UnFileManager.h"
#include "UnMemory.h"

void UCodecMovieWMV::FinishDestroy()
{
    Close();
    Super::FinishDestroy();
}
UBOOL UCodecMovieWMV::Open(void* source, DWORD size)
{
    MovieData = source;
    MovieBytes = size;
    File = nullptr;
    FileOffset = 0;
    return CreateDecoder();
}
UBOOL UCodecMovieWMV::Open(const FString& file, DWORD offset, DWORD size)
{
    File = SystemFiles::OpenRead(*FFileManagerXenon::ConvertToXenonPath(*file));
    if (!File)
        return 0;
    FileOffset = offset;
    MovieBytes = size;
    MovieData = nullptr;
    return CreateDecoder();
}
void UCodecMovieWMV::Close()
{
    if (!bIsOpen)
        return;
    bIsOpen = 0;
    if (File) {
        SystemFiles::Close(File);
        File = nullptr;
    }
    // the console keeps the pointer to the decoder it gave back
    Xdk::ReleaseMovie(Movie);
    Movie = nullptr;
    appFree(MovieData);
    MovieData = nullptr;
}
UBOOL UCodecMovieWMV::CreateDecoder()
{
    if (Movie)
        Xdk::ReleaseMovie(Movie);
    if (MovieData)
        Movie = Xdk::CreateMovieFromMemory(MovieData, MovieBytes);
    else if (File)
        Movie = Xdk::CreateMovieFromFile(File, FileOffset, MovieBytes);
    else
        Movie = nullptr;
    if (!Movie)
        return 0;

    Xdk::FMovieInfo info;
    Xdk::GetMovieInfo(Movie, info);
    MovieSizeX = info.SizeX;
    MovieSizeY = info.SizeY;
    FrameRate = info.FramesPerSecond;
    Milliseconds = info.Milliseconds;
    bIsOpen = 1;
    PlaybackDuration = static_cast<FLOAT>(Milliseconds) * 0.001f;
    return 1;
}
FLOAT UCodecMovieWMV::GetMovieTime()
{
    Xdk::FMovieStatus status;
    do
        Xdk::GetMovieStatus(Movie, status);
    while (status.State == Xdk::FMovieStatus::Busy);
    return static_cast<FLOAT>(status.Milliseconds) * 0.001f;
}
// the picture is never handed out, movies are only played whole on the screen
UBOOL UCodecMovieWMV::GetFrameData(void*, DWORD)
{
    Xdk::FMovieStatus status;
    Xdk::GetMovieStatus(Movie, status);
    return 0;
}
