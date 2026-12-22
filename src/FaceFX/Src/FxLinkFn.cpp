#include "FxLinkFn.h"

#include <cmath>

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_ABSTRACT_CLASS(FxLinkFn, 0, FxNamedObject)
FX_IMPLEMENT_ABSTRACT_CLASS(FxNullLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxLinearLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxQuadraticLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxCubicLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxSqrtLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxNegateLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxInverseLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxOneClampLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxConstantLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxCorrectiveLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxCustomLinkFn, 0, FxLinkFn)
FX_IMPLEMENT_ABSTRACT_CLASS(FxClampedLinearLinkFn, 0, FxLinkFn)

// 82bd2670: every link function
static FxArray<FxLinkFn*>* GFxLinkFnList;

FxArchive& operator<<(FxArchive& archive, FxLinkFnParameters& params)
{
    u16 version = 0;
    archive << version << params.Parameters;
    FxObject* curve = params.CustomCurve;
    SerializeObjectPointer(archive, curve);
    params.CustomCurve = static_cast<FxAnimCurve*>(curve);
    return archive;
}

FxNullLinkFn::FxNullLinkFn(const char* name) : FxLinkFnWithParams(" This link function type has been deprecated. ")
{
    SetName(name);
}

FxLinearLinkFn::FxLinearLinkFn() : FxLinkFnWithParams(" y = m * x + b ")
{
    SetName("linear");
    FnParams.Reserve(2);
    AddParam("m", 1.f);
    AddParam("b", 0.f);
}

FxQuadraticLinkFn::FxQuadraticLinkFn() : FxLinkFnWithParams(" y = a * x^2 ")
{
    SetName("quadratic");
    AddParam("a", 1.f);
}

FxCubicLinkFn::FxCubicLinkFn() : FxLinkFnWithParams(" y = a * x^3 ")
{
    SetName("cubic");
    AddParam("a", 1.f);
}

FxSqrtLinkFn::FxSqrtLinkFn() : FxLinkFnWithParams(" y = a * sqrt(x) ")
{
    SetName("square root");
    AddParam("a", 1.f);
}

FxNegateLinkFn::FxNegateLinkFn() : FxLinkFnWithParams(" y = -x ") { SetName("negate"); }
FxInverseLinkFn::FxInverseLinkFn() : FxLinkFnWithParams(" y = 1 / x ") { SetName("inverse"); }
FxOneClampLinkFn::FxOneClampLinkFn() : FxLinkFnWithParams(" y = [1 if x <= 1] or [1 / x if x > 1) ")
{
    SetName("oneclamp");
}

FxConstantLinkFn::FxConstantLinkFn() : FxLinkFnWithParams(" y = c ")
{
    SetName("constant");
    AddParam("c", 1.f);
}

FxCorrectiveLinkFn::FxCorrectiveLinkFn() : FxLinkFnWithParams(" x corrects for y ")
{
    SetName("corrective");
    AddParam("Correction Factor", 1.f);
    IsCorrective = true;
}

FxCustomLinkFn::FxCustomLinkFn() : FxLinkFnWithParams(" y = custom_function(x) ") { SetName("custom"); }

FxClampedLinearLinkFn::FxClampedLinearLinkFn() : FxLinkFnWithParams(" y = m * x ")
{
    SetName("clamped linear");
    FnParams.Reserve(4);
    AddParam("m", 1.f);
    AddParam("clampx", 0.f);
    AddParam("clampy", 0.f);
    AddParam("clampdir", 1.f);
}

float FxLinearLinkFn::Evaluate(float x, const FxLinkFnParameters& params) const
{
    const FxArray<float>& values = params.Parameters;
    if (values.Size == 2)
        return values[0] * x + values[1];
    if (values.Size == 1)
        return values[0] * x;
    return x;
}

float FxQuadraticLinkFn::Evaluate(float x, const FxLinkFnParameters& params) const
{
    const float sign = x < 0.f ? -1.f : 1.f;
    float square = x * x;
    if (params.Parameters.Size == 1)
        square *= params.Parameters[0];
    return square * sign;
}

float FxCubicLinkFn::Evaluate(float x, const FxLinkFnParameters& params) const
{
    float cube = x * x * x;
    if (params.Parameters.Size == 1)
        cube *= params.Parameters[0];
    return cube;
}

float FxSqrtLinkFn::Evaluate(float x, const FxLinkFnParameters& params) const
{
    if (x == 0.f)
        return 0.f;
    const float sign = x < 0.f ? -1.f : 1.f;
    float root = std::sqrt(std::fabs(x));
    if (params.Parameters.Size == 1)
        root *= params.Parameters[0];
    return root * sign;
}

float FxClampedLinearLinkFn::Evaluate(float x, const FxLinkFnParameters& params) const
{
    const FxArray<float>& values = params.Parameters;
    if (values.Size == 4) {
        const float slope = values[0];
        const float clampX = values[1];
        const float clampY = values[2];
        const bool above = values[3] > 0.f;
        if (above ? x > clampX : x < clampX)
            return slope * x - (slope * clampX - clampY);
        return clampY;
    }
    if (values.Size == 1)
        return x > 0.f ? values[0] * x : 0.f;
    return x;
}

const FxLinkFn* FxLinkFn::FindLinkFn(const FxName& name)
{
    if (!GFxLinkFnList)
        return nullptr;
    for (u32 i = 0; i < GFxLinkFnList->Size; i++) {
        if ((*GFxLinkFnList)[i]->GetName() == name)
            return (*GFxLinkFnList)[i];
    }
    return nullptr;
}

void FxLinkFn::AddLinkFn(FxLinkFn* fn)
{
    if (!fn)
        return;
    FindLinkFn(fn->GetName()); // the result is not used
    GFxLinkFnList->PushBack(fn);
}

void FxLinkFn::Startup()
{
    if (GFxLinkFnList)
        return;
    StaticClass();
    GFxLinkFnList = FxNew<FxArray<FxLinkFn*>>();
    GFxLinkFnList->Reserve(12);
    FxNullLinkFn::StaticClass();
    FxLinearLinkFn::StaticClass();
    AddLinkFn(FxNew<FxLinearLinkFn>());
    FxQuadraticLinkFn::StaticClass();
    AddLinkFn(FxNew<FxQuadraticLinkFn>());
    FxCubicLinkFn::StaticClass();
    AddLinkFn(FxNew<FxCubicLinkFn>());
    FxSqrtLinkFn::StaticClass();
    AddLinkFn(FxNew<FxSqrtLinkFn>());
    FxNegateLinkFn::StaticClass();
    AddLinkFn(FxNew<FxNegateLinkFn>());
    FxInverseLinkFn::StaticClass();
    AddLinkFn(FxNew<FxInverseLinkFn>());
    FxOneClampLinkFn::StaticClass();
    AddLinkFn(FxNew<FxOneClampLinkFn>());
    FxConstantLinkFn::StaticClass();
    AddLinkFn(FxNew<FxConstantLinkFn>());
    FxCorrectiveLinkFn::StaticClass();
    AddLinkFn(FxNew<FxCorrectiveLinkFn>());
    FxCustomLinkFn::StaticClass();
    AddLinkFn(FxNew<FxCustomLinkFn>());
    AddLinkFn(FxNew<FxNullLinkFn>("perlin noise"));
    FxClampedLinearLinkFn::StaticClass();
    AddLinkFn(FxNew<FxClampedLinearLinkFn>());
}

void FxLinkFn::Shutdown()
{
    if (!GFxLinkFnList)
        return;
    for (u32 i = 0; i < GFxLinkFnList->Size; i++)
        delete (*GFxLinkFnList)[i];
    GFxLinkFnList->Clear();
    FxDeleteContainer(GFxLinkFnList);
}

} // namespace Face
} // namespace OC3Ent
