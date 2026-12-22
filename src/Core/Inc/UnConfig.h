// the settings files.
#pragma once

#include "UnFile.h"
#include "UnMap.h"

// keys of one [section]. a key can be there more than once.
class FConfigSection : public TMap<FString, FString> {
public:
    // made for the settings of one player, and gone when that player leaves
    WORD ForUser = StaticForUser; // 0x14
    s16 UserIndex = StaticUserIndex; // 0x16

    static INT StaticForUser;     // 82bfa518
    static s16 StaticUserIndex; // 82bb7030
};

// a file by its sections (0x20 bytes)
class FConfigFile : public TMap<FString, FConfigSection> {
public:
    UBOOL Dirty = 0;  // 0x14
    UBOOL NoSave = 0; // 0x18
    UBOOL Quotes = 0; // 0x1c, writes quotes around every value

    FConfigSection& FindOrAddSection(const TCHAR* name);
    // merges a file in: + adds a value once, - takes it away, . adds it again, ! clears the key
    void Combine(const TCHAR* name);
    // adds every line of a text
    void ProcessInputFileContents(const TCHAR* name, const FString& contents);
    void Read(const TCHAR* name);
    // 0 when the file cannot be written
    UBOOL Write(const TCHAR* name);
};

// every file read so far. the offsets are those in the vtable, 82110798.
class FConfigCache {
public:
    virtual ~FConfigCache() { Flush(1); } // 8248cf28

    // these return 0 when the key is not there. lists come back with the last line first turned around: in file order.
    virtual INT GetArray(const TCHAR* section, const TCHAR* key, TArray<FString>& values, const TCHAR* file);   // 0x00
    virtual UBOOL GetBool(const TCHAR* section, const TCHAR* key, UBOOL& value, const TCHAR* file);             // 0x04
    virtual UBOOL GetDouble(const TCHAR* section, const TCHAR* key, DOUBLE& value, const TCHAR* file);          // 0x08
    virtual UBOOL GetFloat(const TCHAR* section, const TCHAR* key, FLOAT& value, const TCHAR* file);            // 0x0c
    virtual UBOOL GetInt(const TCHAR* section, const TCHAR* key, INT& value, const TCHAR* file);                // 0x10
    // the lines of a section as "key=value"
    virtual UBOOL GetSection(const TCHAR* section, TArray<FString>& lines, const TCHAR* file);                  // 0x14
    virtual UBOOL GetString(const TCHAR* section, const TCHAR* key, FString& value, const TCHAR* file);         // 0x18
    virtual FString GetStr(const TCHAR* section, const TCHAR* key, const TCHAR* file);                          // 0x1c
    // force makes the section. the file is written at the next flush unless readOnly is set.
    virtual FConfigSection* GetSectionPrivate(const TCHAR* section, UBOOL force, UBOOL readOnly, const TCHAR* file); // 0x20
    virtual void GetConfigFilenames(TArray<FString>& names);                                                    // 0x24
    // the last section first
    virtual UBOOL GetSectionNames(const TCHAR* file, TArray<FString>& names);                                   // 0x28
    // sections named "object class"
    virtual UBOOL GetPerObjectConfigSections(const TCHAR* file, const FString& className, TArray<FString>& names,
        INT maximum);                                                                                           // 0x2c
    virtual void SetArray(const TCHAR* section, const TCHAR* key, const TArray<FString>& values, const TCHAR* file); // 0x30
    virtual void SetBool(const TCHAR* section, const TCHAR* key, UBOOL value, const TCHAR* file);               // 0x34
    virtual void SetDouble(const TCHAR* section, const TCHAR* key, DOUBLE value, const TCHAR* file);            // 0x38
    virtual void SetFloat(const TCHAR* section, const TCHAR* key, FLOAT value, const TCHAR* file);              // 0x3c
    virtual void SetInt(const TCHAR* section, const TCHAR* key, INT value, const TCHAR* file);                  // 0x40
    virtual void SetString(const TCHAR* section, const TCHAR* key, const TCHAR* value, const TCHAR* file);      // 0x44
    // deletes the file too when nothing is left in it
    virtual void EmptySection(const TCHAR* section, const TCHAR* file);                                         // 0x48
    // writes the changed files. read forgets them, so they are read again when needed.
    virtual void Flush(UBOOL read, const TCHAR* file = nullptr);                                                // 0x4c
    virtual FConfigFile* FindConfigFile(const TCHAR* file);                                                     // 0x50
    virtual void LoadFile(const TCHAR* file, const FConfigFile* fallback = nullptr);                            // 0x54
    virtual void SetFile(const TCHAR* file, const FConfigFile& contents);                                       // 0x58
    virtual void UnloadFile(const TCHAR* file);                                                                 // 0x5c
    // keeps a file from being written
    virtual void Detach(const TCHAR* file);                                                                     // 0x60
    // sections made between these two belong to the player
    virtual void StartUsingLocalUser(INT index);                                                                // 0x64
    virtual void StopUsingLocalUser();                                                                          // 0x68
    virtual void RemoveSectionsOfUser(INT index);                                                               // 0x6c
    virtual void DisableFileOperations() { FileOperationsDisabled = 1; }                                        // 0x70
    virtual void EnableFileOperations() { FileOperationsDisabled = 0; }                                         // 0x74
    virtual UBOOL AreFileOperationsDisabled() { return FileOperationsDisabled; }                                // 0x78
    // reads the one file all others were packed into. without a folder: the localization of the language.
    virtual void LoadCoalescedFile(const TCHAR* folder);                                                        // 0x80
    virtual void Exit() { Flush(1); }                                                                           // 0x84
    virtual void Dump(FOutputDevice& out);                                                                      // 0x88
    virtual void ShowMemoryUsage(FOutputDevice& out);                                                           // 0x8c

private:
    FConfigFile* Find(const TCHAR* file, UBOOL create);

    TMap<FString, FConfigFile> Files; // 0x04
    UBOOL FileOperationsDisabled = 0; // 0x18
};
extern FConfigCache* GConfig; // 82bed1f0

extern TCHAR GGameName[64];    // 82bb8448, "War" once the game has started
extern TCHAR GLanguage[64];    // 82bb84d0
extern TCHAR GEngineIni[1024]; // 82bf5270
extern TCHAR GEditorIni[1024]; // 82bf5a70
extern TCHAR GInputIni[1024];  // 82bf6a70
extern TCHAR GGameIni[1024];   // 82bf7270
