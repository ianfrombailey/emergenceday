// what plays the sounds: sources that the platform makes, and the waves that are given to them.
#pragma once

#include "EngineClasses.h"
#include "EngineTypes.h"

inline DWORD GetTypeHash(const FWaveInstance* wave) { return wave ? wave->TypeHash : 0; }

// one voice of the hardware
class FSoundSource {
public:
    explicit FSoundSource(UAudioDevice* device) : AudioDevice(device) {}
    virtual ~FSoundSource() = default;               // 0x00
    virtual UBOOL Init(FWaveInstance* wave) = 0;     // 0x04
    virtual void Update() = 0;                       // 0x08
    virtual void Play() = 0;                         // 0x0c
    virtual void Stop();                             // 0x10, 822e4ae0
    virtual void Pause() = 0;                        // 0x14
    virtual UBOOL IsFinished() = 0;                  // 0x18
    virtual UBOOL IsGameOnly() const;                // 0x1c, 822e4c70, false for the sounds of menus
    virtual FLOAT GetPlayedSeconds() const { return 0.f; } // port: how much of its wave was played

    UAudioDevice* AudioDevice;             // 0x04
    FWaveInstance* WaveInstance = nullptr; // 0x08
    INT LastUpdate = 0;                    // 0x0c, tick of the device
};

// port: a line of speech (the dialogue groups are the ones with a share in the center voice)
UBOOL IsSpeechWave(const FWaveInstance& wave);
// port: how much of a cue's speech is still to be heard, 0 when none of it plays
FLOAT GetSpeechSecondsLeft(const USoundCue* cue);
UBOOL IsSpeechOver(const USoundCue* cue, FLOAT durationLeft, FLOAT extraDelay); // for the actions that wait for a line
// port: the line a component speaks: how much of it was heard and how much is left. a line whose voice has not begun yet has all of it left
struct FSpokenLine {
    UBOOL bSpeaks = 0;
    FLOAT Played = 0.f, Left = 0.f;
};
FSpokenLine GetSpokenLine(const UAudioComponent* component); // (the component may be gone, only its address is looked at)
// port: a line of speech whose voice ends before its wave does is named in the log, with what ended it (FSoundStopReason)
void NoteSpeechEnd(const FWaveInstance& wave, FLOAT played, UBOOL bPlaysOn);
struct FSoundStopReason {
    // (the outermost one counts)
    explicit FSoundStopReason(const TCHAR* reason) : Before(Current) { Current = Before ? Before : reason; }
    ~FSoundStopReason() { Current = Before; }
    FSoundStopReason(const FSoundStopReason&) = delete;
    FSoundStopReason& operator=(const FSoundStopReason&) = delete;
    static const TCHAR* Current;

private:
    const TCHAR* Before;
};

// the highest value of a distribution, a baked table starts with the lowest and the highest one
FLOAT GetMaxValue(const FRawDistributionFloat& raw);

// pixels of the screen
struct FSubtitleRegion {
    INT MinX, MinY, MaxX, MaxY;
};

// what the player reads of the sounds that are on
struct FActiveSubtitle {
    INT Index;                     // 0x00, the line that is shown
    FLOAT Priority;                // 0x04
    UBOOL bSplit;                  // 0x08, the lines fit on the screen
    TArray<FSubtitleCue> Subtitles; // 0x0c
};

class FSubtitleManager {
public:
    static FSubtitleManager& Get(); // 824a6550

    void QueueSubtitles(const FWaveInstance* wave, FLOAT priority, UBOOL bManualWordWrap, FLOAT duration, const TArray<FSubtitleCue>& subtitles); // 824a58f8
    void KillSubtitles(const FWaveInstance* wave);
    void DisplaySubtitles(class FCanvas* canvas, FSubtitleRegion& region); // 824a6420
    static void DisplayLine(class FCanvas* canvas, const TCHAR* text, FSubtitleRegion& region); // 824a5b28

    TMap<const FWaveInstance*, FActiveSubtitle> ActiveSubtitles; // 0x00

private:
    void SplitLinesToSafeZone(const FSubtitleRegion& region);  // 824a5d48
    const FWaveInstance* FindHighestPriority(FLOAT time);      // 824a62f0
};
