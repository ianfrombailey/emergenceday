// the text of a widget is split into chunks: plain text and tags like <Store:Provider.Field>.
#pragma once
#include "EngineClasses.h"

class FUIStringParser;

class FUITextChunk {
public:
    virtual ~FUITextChunk() = default;

    // takes its text from the start and moves it on. 0 when there is no whole chunk.
    virtual UBOOL ProcessChunk(const TCHAR*& text, UBOOL bIgnoreMarkup);                       // 0x04, 82337358
    virtual UBOOL IsMarkup() const { return 0; }                                              // 0x08, 82790788
    virtual UBOOL GetDataStoreMarkup(FString& dataStoreTag, FString& path) const { return 0; } // 0x0c, 82790788

    FString Text; // 0x04
};

class FUIMarkupChunk : public FUITextChunk {
public:
    UBOOL ProcessChunk(const TCHAR*& text, UBOOL bIgnoreMarkup) override;               // 823375d8
    UBOOL IsMarkup() const override { return 1; }                                      // 823e2388
    UBOOL GetDataStoreMarkup(FString& dataStoreTag, FString& path) const override;      // 82337698

    FString DataStoreTag; // 0x10
    FString DataStorePath; // 0x1c, what follows the first colon

private:
    void SplitMarkup(); // 823374a8
};

class FUIStringParser {
public:
    FUIStringParser(const FString& text, UBOOL bIgnoreMarkup); // 82337828
    ~FUIStringParser();                                        // 82555230
    FUIStringParser(const FUIStringParser&) = delete;
    FUIStringParser& operator=(const FUIStringParser&) = delete;

    const TCHAR* Current;         // 0x00
    TArray<FUITextChunk*> Chunks; // 0x04
    UBOOL IgnoreMarkup;           // 0x10

private:
    FUITextChunk* CreateChunk() const; // 82337728
};
