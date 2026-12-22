#include "UnClient.h"
#include "UnClass.h"
#include "UnProp.h"

IMPLEMENT_CLASS(UClient)
IMPLEMENT_CLASS(UCodecMovieTheora)
IMPLEMENT_CLASS(UCodecMovieWMV)
IMPLEMENT_CLASS(UServerCommandlet)
IMPLEMENT_CLASS(USmokeTestCommandlet)

void UClient::StaticConstructor()
{
    UProperty::NewNative<UFloatProperty>(Class, TEXT("DisplayGamma"), OffsetIn(this, &DisplayGamma), CPF_Config, TEXT("Display"));
    UProperty::NewNative<UFloatProperty>(Class, TEXT("MinDesiredFrameRate"), OffsetIn(this, &MinDesiredFrameRate), CPF_Config, TEXT("Display"));
    UProperty::NewNative<UFloatProperty>(Class, TEXT("InitialButtonRepeatDelay"), OffsetIn(this, &InitialButtonRepeatDelay), CPF_Config, TEXT("Input"));
    UProperty::NewNative<UFloatProperty>(Class, TEXT("ButtonRepeatDelay"), OffsetIn(this, &ButtonRepeatDelay), CPF_Config, TEXT("Input"));
}
void UClient::InitializeIntrinsicPropertyValues()
{
    InitialButtonRepeatDelay = 0.2f;
    ButtonRepeatDelay = 0.1f;
    StartupFullscreen = 1;
    StartupResolutionX = 1280; // 82bb6fec
    StartupResolutionY = 720;  // 82bb6ff0
}

static void SetServerAndClient(UCommandlet* commandlet) // 82288698
{
    commandlet->IsServer = 1;
    commandlet->IsClient = 0;
    commandlet->IsEditor = 0;
    commandlet->LogToConsole = 1;
    commandlet->ShowErrorCount = 1;
}
void UServerCommandlet::InitializeIntrinsicPropertyValues() { SetServerAndClient(this); }
void USmokeTestCommandlet::InitializeIntrinsicPropertyValues() { SetServerAndClient(this); }
