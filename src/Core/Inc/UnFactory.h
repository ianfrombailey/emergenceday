// makes objects from files and text, and turns them into text again.
#pragma once

#include "UnClass.h"
#include "UnOutputDevice.h"
#include "UnTemplate.h"

// makes objects of one class, new or from a file
class UFactory : public UObject {
    DECLARE_CLASS(UFactory, UObject, UObject, 0x10000001, "Core", "Engine")

    UClass* SupportedClass;          // 0x3c
    UClass* ContextClass;            // 0x40
    FString Description{NoInit};     // 0x44
    TArray<FString> Formats{NoInit}; // 0x50, each an extension and its meaning with a semicolon between
    DWORD bCreateNew : 1;            // 0x5c, makes them without a file
    DWORD bEditAfterNew : 1;
    DWORD bText : 1;                 // reads text files
    INT AutoPriority;                // 0x60, below 0 it is not used for imports
    TArray<FString> ValidGameNames{NoInit}; // 0x64

    static FString CurrentFilename; // 82c0d9f4, the file of the import that runs

    UFactory();                            // 8256d9f8
    void StaticConstructor();              // 8256ce98
    void Serialize(FArchive& ar) override; // 8256d028

    virtual UClass* GetSupportedClass() { return SupportedClass; } // 0xc8, 8252b550
    // buffer is moved past what was read
    virtual UObject* FactoryCreateText(UClass* c, UObject* outer, FName name, QWORD flags, UObject* context, const TCHAR* type,
        const TCHAR*& buffer, const TCHAR* bufferEnd, FOutputDevice* warn) { return nullptr; } // 0xcc
    virtual UObject* FactoryCreateBinary(UClass* c, UObject* outer, FName name, QWORD flags, UObject* context, const TCHAR* type,
        const BYTE*& buffer, const BYTE* bufferEnd, FOutputDevice* warn) { return nullptr; } // 0xd0
    virtual UObject* FactoryCreateNew(UClass* c, UObject* outer, FName name, QWORD flags, UObject* context, FOutputDevice* warn)
    {
        return nullptr;
    } // 0xd4

    // tries the factories of the class one after the other. an empty filename asks for a new object.
    static UObject* StaticImportObject(UClass* c, UObject* outer, FName name, QWORD flags, const TCHAR* filename, UObject* context,
        FOutputDevice* warn); // 8256d0a8
};

// writes objects of one class as text
class UExporter : public UObject {
    DECLARE_CLASS(UExporter, UObject, UObject, 0x10000001, "Core", "Engine")

    UClass* SupportedClass;                    // 0x3c
    TArray<FString> FormatExtension{NoInit};   // 0x40
    TArray<FString> FormatDescription{NoInit}; // 0x4c
    INT TextIndent;                            // 0x58
    DWORD bText : 1;                           // 0x5c
    DWORD bSelectedOnly : 1;

    UExporter() : bSelectedOnly(0) {}      // 8254af98
    void StaticConstructor();              // 8254a920
    void Serialize(FArchive& ar) override; // 8254aaf8

    virtual UBOOL ExportText(UObject* object, const TCHAR* type, FOutputDevice& ar, FOutputDevice* warn, DWORD portFlags)
    {
        return 0;
    } // 0xc8

    // an exporter for the object or the nearest super class that has one
    static UExporter* FindExporter(UObject* object, const TCHAR* fileType); // 8254ab58
    static void ExportToOutputDevice(UObject* object, UExporter* exporter, FOutputDevice& out, const TCHAR* fileType, INT indent,
        DWORD portFlags); // 8254aef0
};

// a text that lines can be logged to
class UTextBuffer : public UObject, public FOutputDevice {
    DECLARE_CLASS(UTextBuffer, UObject, UObject, 0x10000000, "Core", "Engine")

    using UObject::operator delete;
    using UObject::Serialize;

    INT Pos; // 0x40
    INT Top; // 0x44
    FString Text{NoInit}; // 0x48

    explicit UTextBuffer(const TCHAR* text = TEXT("")) { ::new (&Text) FString(text); } // 824104c8
    void Serialize(FArchive& ar) override;                                             // 82410530
    void Serialize(const TCHAR* text, DWORD event) override { Text += text; }          // 82410528
};

class UTextBufferFactory : public UFactory {
    DECLARE_CLASS(UTextBufferFactory, UFactory, UObject, 0x10000000, "Core", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82410370
    UObject* FactoryCreateText(UClass* c, UObject* outer, FName name, QWORD flags, UObject* context, const TCHAR* type,
        const TCHAR*& buffer, const TCHAR* bufferEnd, FOutputDevice* warn) override; // 82410400
};
