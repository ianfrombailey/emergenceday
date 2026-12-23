// a material with other values for its parameters.
#include "UnMaterial.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnRenderingThread.h"
#include "UnScript.h"
#include "UnWorld.h"

const FMaterial* FMaterialInstanceConstant::GetMaterial() const { return Data.Parent->GetInstance(bSelected)->GetMaterial(); }
UBOOL FMaterialInstanceConstant::GetVectorValue(const FName& name, FLinearColor& value) const
{
    if (const FLinearColor* own = Data.VectorValues.Find(name)) {
        value = *own;
        return 1;
    }
    return Data.Parent ? Data.Parent->GetInstance(bSelected)->GetVectorValue(name, value) : 0;
}
UBOOL FMaterialInstanceConstant::GetScalarValue(const FName& name, FLOAT& value) const
{
    if (const FLOAT* own = Data.ScalarValues.Find(name)) {
        value = *own;
        return 1;
    }
    return Data.Parent ? Data.Parent->GetInstance(bSelected)->GetScalarValue(name, value) : 0;
}
UBOOL FMaterialInstanceConstant::GetTextureValue(const FName& name, const void*& value) const
{
    if (const UTexture* own = Data.TextureValues.FindRef(name)) {
        value = own->Resource;
        return 1;
    }
    return Data.Parent ? Data.Parent->GetInstance(bSelected)->GetTextureValue(name, value) : 0;
}

class FSetDataCommand final : public FRenderCommand {
public:
    FSetDataCommand(FMaterialInstanceConstant* resource, const FMaterialInstanceData& data) : Resource(resource), Data(data) {}
    DWORD Execute() override
    {
        Resource->SetData(Data);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FSetDataCommand"); }

private:
    FMaterialInstanceConstant* Resource; // 0x04
    FMaterialInstanceData Data;          // 0x08
};

FMaterialInstance* UMaterialInstanceConstant::GetInstance(UBOOL bSelected) const { return Resources[bSelected]; }

UMaterialInstanceConstant::UMaterialInstanceConstant()
{
    if (ObjectFlags & RF_ClassDefaultObject)
        return;
    Resources[0] = new FMaterialInstanceConstant(this, 0);
    InitResources();
}

// the default material before there is an engine that holds it
static UMaterialInstance* FindDefaultMaterial()
{
    UObject* package = nullptr;
    FString text(TEXT("engine-ini:Engine.Engine.DefaultMaterialName"));
    UObject::ResolveName(package, text, 1, 1);
    const FName name(*text);
    if (!package)
        return nullptr;
    return static_cast<UMaterialInstance*>(
        UObject::StaticFindObjectFast(UMaterialInstance::StaticClass(), package, name, 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading));
}

void UMaterialInstanceConstant::InitResources()
{
    for (FMaterialInstanceConstant* resource : Resources) {
        if (!resource)
            continue;
        UMaterialInstance* parent = Parent;
        if (!parent || parent->IsDependent(this))
            parent = GEngine && GEngine->DefaultMaterial ? GEngine->DefaultMaterial : FindDefaultMaterial();
        resource->GameThreadParent = parent;

        FMaterialInstanceData data;
        data.Parent = parent;
        for (INT i = 0; i < VectorParameterValues.Num(); i++)
            data.VectorValues.Set(VectorParameterValues(i).ParameterName, VectorParameterValues(i).ParameterValue);
        for (INT i = 0; i < ScalarParameterValues.Num(); i++)
            data.ScalarValues.Set(ScalarParameterValues(i).ParameterName, ScalarParameterValues(i).ParameterValue);
        for (INT i = 0; i < TextureParameterValues.Num(); i++)
            if (TextureParameterValues(i).ParameterValue)
                data.TextureValues.Set(TextureParameterValues(i).ParameterName, TextureParameterValues(i).ParameterValue);
        if (GIsThreadedRendering)
            EnqueueRenderCommand<FSetDataCommand>(resource, data);
        else
            resource->SetData(data);
    }
}

// a parent may lead back to the instance, so each one is asked only once
UBOOL UMaterialInstanceConstant::IsDependent(UMaterialInstance* testDependency)
{
    if (testDependency == this)
        return 1;
    if (!Parent)
        return 0;
    if (ReentrantFlag)
        return 1;
    ReentrantFlag = 1;
    const UBOOL dependent = Parent->IsDependent(testDependency);
    ReentrantFlag = 0;
    return dependent;
}

template <class T, class V>
static void SetParameter(TArray<T>& parameters, const FName& name, const V& value)
{
    for (INT i = 0; i < parameters.Num(); i++)
        if (parameters(i).ParameterName == name) {
            parameters(i).ParameterValue = value;
            return;
        }
    T parameter;
    parameter.ParameterName = name;
    parameter.ParameterValue = value;
    parameters.AddItem(parameter);
}
void UMaterialInstanceConstant::SetVectorParameterValue(FName parameterName, FLinearColor value)
{
    SetParameter(VectorParameterValues, parameterName, value);
    InitResources();
}
void UMaterialInstanceConstant::SetScalarParameterValue(FName parameterName, FLOAT value)
{
    SetParameter(ScalarParameterValues, parameterName, value);
    InitResources();
}
void UMaterialInstanceConstant::SetTextureParameterValue(FName parameterName, UTexture* value)
{
    SetParameter(TextureParameterValues, parameterName, value);
    InitResources();
}

template <class T>
static const T* FindParameter(const TArray<T>& parameters, const FName& name)
{
    for (INT i = 0; i < parameters.Num(); i++)
        if (parameters(i).ParameterName == name)
            return &parameters(i);
    return nullptr;
}
UBOOL UMaterialInstanceConstant::GetVectorParameterValue(FName parameterName, FLinearColor& value)
{
    if (ReentrantFlag)
        return 0;
    if (const FVectorParameterValue* own = FindParameter(VectorParameterValues, parameterName)) {
        value = own->ParameterValue;
        return 1;
    }
    if (!Parent)
        return 0;
    ReentrantFlag = 1;
    const UBOOL found = Parent->GetVectorParameterValue(parameterName, value);
    ReentrantFlag = 0;
    return found;
}
UBOOL UMaterialInstanceConstant::GetScalarParameterValue(FName parameterName, FLOAT& value)
{
    if (ReentrantFlag)
        return 0;
    if (const FScalarParameterValue* own = FindParameter(ScalarParameterValues, parameterName)) {
        value = own->ParameterValue;
        return 1;
    }
    if (!Parent)
        return 0;
    ReentrantFlag = 1;
    const UBOOL found = Parent->GetScalarParameterValue(parameterName, value);
    ReentrantFlag = 0;
    return found;
}
UBOOL UMaterialInstanceConstant::GetTextureParameterValue(FName parameterName, UTexture*& value)
{
    if (ReentrantFlag)
        return 0;
    const FTextureParameterValue* own = FindParameter(TextureParameterValues, parameterName);
    if (own && own->ParameterValue) {
        value = own->ParameterValue;
        return 1;
    }
    if (!Parent)
        return 0;
    ReentrantFlag = 1;
    const UBOOL found = Parent->GetTextureParameterValue(parameterName, value);
    ReentrantFlag = 0;
    return found;
}

void UMaterialInstanceConstant::PostLoad()
{
    if (Parent)
        Parent->ConditionalPostLoad();
    for (INT i = 0; i < TextureParameterValues.Num(); i++)
        if (TextureParameterValues(i).ParameterValue)
            TextureParameterValues(i).ParameterValue->ConditionalPostLoad();
    Super::PostLoad();
    InitResources();
}
void UMaterialInstanceConstant::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    InitResources();
}
void UMaterialInstanceConstant::FinishDestroy()
{
    if (!(ObjectFlags & RF_ClassDefaultObject))
        BeginCleanup(Resources[0]);
    Super::FinishDestroy();
}

// 82243a50
void UMaterialInstanceConstant::execSetParent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UMaterialInstance, newParent);
    P_FINISH;
    Parent = newParent;
    InitResources();
}
// 82243af0
void UMaterialInstanceConstant::execSetVectorParameterValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_STRUCT(FLinearColor, value);
    P_FINISH;
    SetVectorParameterValue(parameterName, value);
}
// 82243bc8
void UMaterialInstanceConstant::execSetScalarParameterValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_FLOAT(value);
    P_FINISH;
    SetScalarParameterValue(parameterName, value);
}
// 82243ca8
void UMaterialInstanceConstant::execSetTextureParameterValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_OBJECT(UTexture, value);
    P_FINISH;
    SetTextureParameterValue(parameterName, value);
}
// 82243d80
void UMaterialInstanceConstant::execClearParameterValues(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    VectorParameterValues.Empty();
    ScalarParameterValues.Empty();
    TextureParameterValues.Empty();
    InitResources();
}
