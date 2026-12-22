// FaceFX's link functions: how a face graph link turns its input's value into its output.
#pragma once

#include "FxAnimCurve.h"

namespace OC3Ent {
namespace Face {

// a parameter a link function takes, with its default (0x08 bytes; 828f4f78 is the array's copy)
struct FxLinkFnParameterDesc {
    FxLinkFnParameterDesc(const char* name, float defaultValue) : Name(name), DefaultValue(defaultValue) {}

    FxName Name;         // 0x00
    float DefaultValue;  // 0x04
};

// the parameters a link carries (0x10 bytes)
struct FxLinkFnParameters {
    // 828f5b60
    FxLinkFnParameters() : CustomCurve(nullptr) {}
    // 828f5758: the curve is copied too
    FxLinkFnParameters(const FxLinkFnParameters& other)
        : Parameters(other.Parameters), CustomCurve(other.CustomCurve ? FxNew<FxAnimCurve>(*other.CustomCurve) : nullptr)
    {
    }
    // 828f57d0
    ~FxLinkFnParameters() { delete CustomCurve; }
    FxLinkFnParameters& operator=(const FxLinkFnParameters&) = delete;

    FxArray<float> Parameters; // 0x00
    FxAnimCurve* CustomCurve;  // 0x0c: what the custom function follows
};

// 828f6ac0: a version word (0), the values and the curve
FxArchive& operator<<(FxArchive& archive, FxLinkFnParameters& params);

// the base of the link functions (0x24 bytes, abstract)
class FxLinkFn : public FxNamedObject {
    // 828f5be8, 828f5c28, 828f4ef8 (version 0 under FxNamedObject, size 0x24). 82bd266c
    FX_DECLARE_CLASS(FxLinkFn)
public:
    // 828f6b20
    FxLinkFn() : Desc(0u), IsCorrective(false) {}
    // 828f5b78 (deleting 828f6b80)
    ~FxLinkFn() override {}
    // 0x0c 829b9ab0 (shared empty function)
    void Serialize(FxArchive&) override {}
    // 0x10 82aa0198 and 0x14 82971280 (shared): the description and the parameter count
    virtual const FxString& GetFnDesc() const { return Desc; }
    virtual u32 GetNumParams() const { return Params.Size; }
    // 0x18 828f5c68 and 0x1c 828f5c78: a parameter's name and default
    virtual const FxString& GetParamName(u32 index) const { return Params[index].Name.GetAsString(); }
    virtual float GetParamDefaultValue(u32 index) const { return Params[index].DefaultValue; }
    // 0x20: the output for an input
    virtual float Evaluate(float x, const FxLinkFnParameters& params) const = 0;

    // 828f4fc0: a link function by name, null for none
    static const FxLinkFn* FindLinkFn(const FxName& name);
    // 828f78b8: the list made and every link function in it; 828f7d20: all of them deleted, then the list
    static void Startup();
    static void Shutdown();

    FxString Desc;                           // 0x08
    FxArray<FxLinkFnParameterDesc> Params;   // 0x14
    bool IsCorrective;                       // 0x20: takes from its output what its input corrects

private:
    // inlined: a link function listed
    static void AddLinkFn(FxLinkFn* fn);
};

// what every link function holds: its curve's text and its parameters, in place of the base's (inlined in each
// one's constructor and destructor; the slots are shared by all of them)
class FxLinkFnWithParams : public FxLinkFn {
public:
    explicit FxLinkFnWithParams(const char* fnDesc) : FnDesc(fnDesc) {}
    // 0x10 828f69a0, 0x14 828f69a8, 0x18 828f6088, 0x1c 828f6448
    const FxString& GetFnDesc() const override { return FnDesc; }
    u32 GetNumParams() const override { return FnParams.Size; }
    const FxString& GetParamName(u32 index) const override { return FnParams[index].Name.GetAsString(); }
    float GetParamDefaultValue(u32 index) const override { return FnParams[index].DefaultValue; }

protected:
    void AddParam(const char* name, float defaultValue) { FnParams.PushBack(FxLinkFnParameterDesc(name, defaultValue)); }

    FxString FnDesc;                           // 0x24
    FxArray<FxLinkFnParameterDesc> FnParams;   // 0x30
};

// deprecated, named by the caller: always 0
class FxNullLinkFn : public FxLinkFnWithParams {
    // 828f5d00, 828f5d40, 828f5070. 82bd2674
    FX_DECLARE_CLASS(FxNullLinkFn)
public:
    // 828f6bd0; the destructor is 828f5c90 (deleting 828f6c60)
    explicit FxNullLinkFn(const char* name);
    // 829bd538 (shared)
    float Evaluate(float, const FxLinkFnParameters&) const override { return 0.f; }
};

// y = m * x + b
class FxLinearLinkFn : public FxLinkFnWithParams {
    // 828f5e38, 828f5e78, 828f50f0. 82bd2678
    FX_DECLARE_CLASS(FxLinearLinkFn)
public:
    // 828f6cb0; the destructor is 828f5d80 (deleting 828f6db0)
    FxLinearLinkFn();
    // 828f5df0
    float Evaluate(float x, const FxLinkFnParameters& params) const override;
};

// y = a * x^2, with the sign of x
class FxQuadraticLinkFn : public FxLinkFnWithParams {
    // 828f5f98, 828f5fd8, 828f5170. 82bd267c
    FX_DECLARE_CLASS(FxQuadraticLinkFn)
public:
    // 828f6e00; the destructor is 828f5eb8 (deleting 828f6ec0)
    FxQuadraticLinkFn();
    // 828f5f28
    float Evaluate(float x, const FxLinkFnParameters& params) const override;
};

// y = a * x^3
class FxCubicLinkFn : public FxLinkFnWithParams {
    // 828f60c8, 828f6108, 828f51f0. 82bd2680
    FX_DECLARE_CLASS(FxCubicLinkFn)
public:
    // 828f6f10; the destructor is 828f6018 (deleting 828f6fd0)
    FxCubicLinkFn();
    // 828f6098
    float Evaluate(float x, const FxLinkFnParameters& params) const override;
};

// y = a * sqrt(|x|), with the sign of x
class FxSqrtLinkFn : public FxLinkFnWithParams {
    // 828f6238, 828f6278, 828f5270. 82bd2684
    FX_DECLARE_CLASS(FxSqrtLinkFn)
public:
    // 828f7020; the destructor is 828f6148 (deleting 828f70e0)
    FxSqrtLinkFn();
    // 828f61b8
    float Evaluate(float x, const FxLinkFnParameters& params) const override;
};

// y = -x
class FxNegateLinkFn : public FxLinkFnWithParams {
    // 828f6330, 828f6370, 828f52f0. 82bd2688
    FX_DECLARE_CLASS(FxNegateLinkFn)
public:
    // 828f7130; the destructor is 828f62b8 (deleting 828f71b8)
    FxNegateLinkFn();
    // 828f6328
    float Evaluate(float x, const FxLinkFnParameters&) const override { return -x; }
};

// y = 1 / x, 0 at 0
class FxInverseLinkFn : public FxLinkFnWithParams {
    // 828f6460, 828f64a0, 828f5370. 82bd268c
    FX_DECLARE_CLASS(FxInverseLinkFn)
public:
    // 828f7208; the destructor is 828f63b0 (deleting 828f7290)
    FxInverseLinkFn();
    // 828f6420
    float Evaluate(float x, const FxLinkFnParameters&) const override { return x == 0.f ? 0.f : 1.f / x; }
};

// y = 1 up to x = 1, then 1 / x
class FxOneClampLinkFn : public FxLinkFnWithParams {
    // 828f6570, 828f65b0, 828f53f0. 82bd2690
    FX_DECLARE_CLASS(FxOneClampLinkFn)
public:
    // 828f72e0; the destructor is 828f64e0 (deleting 828f7368)
    FxOneClampLinkFn();
    // 828f6550
    float Evaluate(float x, const FxLinkFnParameters&) const override { return x > 1.f ? 1.f / x : 1.f; }
};

// y = c
class FxConstantLinkFn : public FxLinkFnWithParams {
    // 828f6688, 828f66c8, 828f5470. 82bd2694
    FX_DECLARE_CLASS(FxConstantLinkFn)
public:
    // 828f73b8; the destructor is 828f65f0 (deleting 828f7478)
    FxConstantLinkFn();
    // 828f6660
    float Evaluate(float, const FxLinkFnParameters& params) const override
    {
        return params.Parameters.Size ? params.Parameters[0] : 1.f;
    }
};

// x corrects for y: evaluated by the link, see FxFaceGraphNodeLink::GetCorrection
class FxCorrectiveLinkFn : public FxLinkFnWithParams {
    // 828f67a0, 828f67e0, 828f54f0. 82bd2698
    FX_DECLARE_CLASS(FxCorrectiveLinkFn)
public:
    // 828f74c8; the destructor is 828f6708 (deleting 828f7590)
    FxCorrectiveLinkFn();
    // 828f6778
    float Evaluate(float, const FxLinkFnParameters& params) const override
    {
        return params.Parameters.Size ? params.Parameters[0] : 0.f;
    }
};

// y follows the link's own curve
class FxCustomLinkFn : public FxLinkFnWithParams {
    // 828f68b0, 828f68f0, 828f5570. 82bd269c
    FX_DECLARE_CLASS(FxCustomLinkFn)
public:
    // 828f75e0; the destructor is 828f6820 (deleting 828f7668)
    FxCustomLinkFn();
    // 828f6890
    float Evaluate(float x, const FxLinkFnParameters& params) const override
    {
        return params.CustomCurve ? params.CustomCurve->Evaluate(x) : 0.f;
    }
};

// a line on one side of a point, the point's height on the other
class FxClampedLinearLinkFn : public FxLinkFnWithParams {
    // 828f6a40, 828f6a80, 828f55f0. 82bd26a0
    FX_DECLARE_CLASS(FxClampedLinearLinkFn)
public:
    // 828f76b8; the destructor is 828f6930 (deleting 828f7818)
    FxClampedLinearLinkFn();
    // 828f69b0
    float Evaluate(float x, const FxLinkFnParameters& params) const override;
};

} // namespace Face
} // namespace OC3Ent
