// natives of UObject that find, make and save objects and read their properties as text.
#include "UnParse.h"
#include "CoreClasses.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"
#include "UnClass.h"

constexpr DWORD EVENT_ScriptWarning = 0x2ff;

// 82316a60
void UObject::execClone(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(UObject*, outer, nullptr);
    P_GET_NAME_OPTX(name, NAME_None);
    P_FINISH;
    *static_cast<UObject**>(Result) = StaticConstructObject(Class, outer ? outer : GObjTransientPkg, name, 0, this, &Stack);
}

// 82412eb8
void UObject::execIsPendingKill(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsPendingKill();
}

// 82315958: the sections "name class" of a class whose objects each have their own section
void UObject::execGetPerObjectConfigSections(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, searchClass);
    P_GET_REF(TArray<FString>, sectionNames, TArray<FString>());
    P_GET_OPTX(UObject*, objectOuter, GObjTransientPkg);
    P_GET_INT_OPTX(maxResults, 0x400);
    P_FINISH;

    UBOOL& found = *static_cast<UBOOL*>(Result);
    found = 0;
    if (!searchClass) {
        Stack.Logf(EVENT_ScriptWarning, TEXT("GetPerObjectConfigSections called with NULL SearchClass!"));
        return;
    }
    if (!searchClass->HasAnyClassFlags(CLASS_PerObjectConfig)) {
        Stack.Logf(EVENT_ScriptWarning, TEXT("GetPerObjectConfigSections: class '%s' is not a PerObjectConfig class!"), *searchClass->GetPathName());
        return;
    }
    FString file;
    if (objectOuter == GObjTransientPkg || searchClass->GetDefaultObject()->Slot00())
        file = searchClass->GetConfigName();
    else
        file = appGameConfigDir() + GGameName + (objectOuter ? objectOuter->GetName() : FString(TEXT("None"))) + TEXT(".ini");
    found = GConfig->GetPerObjectConfigSections(*file, searchClass->GetName(), *sectionNames, maxResults);
}

// 823158d8
void UObject::execStaticSaveConfig(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Class->GetDefaultObject()->SaveConfig();
}

// 82315860
void UObject::execSaveConfig(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SaveConfig();
}

// 82316140
void UObject::execFindObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(name);
    P_GET_OBJECT(UClass, c);
    P_FINISH;
    *static_cast<UObject**>(Result) = StaticFindObject(c, nullptr, *name);
}

// 82315f28: this build only finds what is loaded already
void UObject::execDynamicLoadObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(name);
    P_GET_OBJECT(UClass, c);
    P_GET_UBOOL_OPTX(mayFail, 0);
    P_FINISH;
    UObject* package = nullptr;
    FString text(*name);
    ResolveName(package, text, 1, 1);
    const FName objectName(*text);
    *static_cast<UObject**>(Result) =
        package ? StaticFindObjectFast(c, package, objectName, 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading) : nullptr;
}

// 82315e00
void UObject::execGetEnum(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UObject, object);
    P_GET_INT(index);
    P_FINISH;
    const UEnum* e = Cast<UEnum>(object);
    *static_cast<FName*>(Result) = e && index >= 0 && index < e->Names.Num() ? e->Names(index) : FName(NAME_None);
}

// 823156a8
void UObject::execSetPropertyText(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(name);
    P_GET_STR(value);
    P_FINISH;
    const UProperty* property = Class->FindField<UProperty, CLASS_IsAUProperty>(*name);
    if (property && property->HasAnyFlags(RF_Public) && !(property->PropertyFlags & CPF_Const))
        property->ImportText(*value, reinterpret_cast<BYTE*>(this) + property->Offset, 1, this, nullptr);
}

// 82315550
void UObject::execGetPropertyText(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(name);
    P_FINISH;
    FString text;
    const UProperty* property = Class->FindField<UProperty, CLASS_IsAUProperty>(*name);
    if (property && property->HasAnyFlags(RF_Public)) {
        const BYTE* data = reinterpret_cast<const BYTE*>(this);
        property->ExportElement(0, text, data, data, this, 1);
    }
    *static_cast<FString*>(Result) = text;
}

// 82313d90
void UObject::execLocalize(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(section);
    P_GET_STR(key);
    P_GET_STR(package);
    P_FINISH;
    *static_cast<FString*>(Result) = Localize(*section, *key, *package);
}

// 824105f8: runs the script's Main
INT UCommandlet::Main(const FString& params)
{
    struct {
        FString Params;
        INT ReturnValue;
    } parms = { params, 0 };
    ProcessEvent(FindFunctionChecked(FName(TEXT("Main"))), &parms);
    return parms.ReturnValue;
}

// 82586c68: words with a dash or a slash in front are switches, without it
static void ParseCommandLine(const TCHAR* line, TArray<FString>& tokens, TArray<FString>& switches)
{
    FString token;
    while (ParseToken(&line, token, 0)) {
        if (**token == '-' || **token == '/')
            switches.AddItem(FString(*token + 1));
        else
            tokens.AddItem(token);
    }
}
// 82586860
static void LoadEditPackages()
{
    const FConfigSection* const section = GConfig->GetSectionPrivate(TEXT("Editor.EditorEngine"), 0, 1, GEngineIni);
    if (!section)
        return;
    constexpr DWORD LOAD_NoWarn = 0x2, LOAD_Quiet = 0x2000;
    for (INT i = 0; i < section->Pairs.Num(); i++)
        if (section->Pairs(i).Key == TEXT("EditPackages"))
            UObject::LoadPackage(nullptr, *section->Pairs(i).Value, LOAD_NoWarn | LOAD_Quiet);
}
// 82586788
static UClass* FindCommandletClass(const TCHAR* name)
{
    if (UObject* const found = UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, name))
        return static_cast<UClass*>(found);
    return static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, *(FString(name) + TEXT("Commandlet"))));
}

// the texts of the help are left out of this build, only the question for the web page is there.
// the list of all commandlets (82586988, 82586558) only makes names nobody prints.
INT UHelpCommandlet::Main(const FString& params)
{
    TArray<FString> tokens, switches;
    ParseCommandLine(*params, tokens, switches);
    if (!tokens.Num())
        return 0;
    LoadEditPackages();
    if (tokens.Num() == 1 && appStricmp(TEXT("list"), *tokens(0))) {
        if (UClass* const c = FindCommandletClass(*tokens(0))) {
            const UCommandlet* const commandlet = static_cast<UCommandlet*>(c->GetDefaultObject());
            if (commandlet->HelpWebLink.Len())
                appMsgf(1, TEXT("This commandlet has help information online. Do you wish to view it?"));
        }
    }
    return 0;
}

// 82412f48
void UCommandlet::execMain(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(params);
    P_FINISH;
    *static_cast<INT*>(Result) = Main(params);
}

// 82412f48
void UHelpCommandlet::execMain(FFrame& Stack, RESULT_DECL) { UCommandlet::execMain(Stack, Result); }
