// FaceFX's face graph nodes: their links, their user properties, the node base and FaceFX's own node types.
#pragma once

#include "FxBone.h"
#include "FxLinkFn.h"

namespace OC3Ent {
namespace Face {

class FxFaceGraphNode;

// 82055674, 82055cfc and 82055e24: a node value that is not known yet
const float FxInvalidValue = -2147483648.f;

// a named integer, real, string or choice a node carries for the game (0x20 bytes)
class FxFaceGraphNodeUserProperty : public FxNamedObject {
    // 828efaf0, 828efb30, 828ef8d8 (version 0 under FxNamedObject, size 0x20), 828ef898. 82bd257c
    FX_DECLARE_CLASS(FxFaceGraphNodeUserProperty)
public:
    enum { Integer = 0, String = 3 };

    // 828ef5f0: a string property starts with one empty string
    explicit FxFaceGraphNodeUserProperty(u32 type = Integer);
    // 828ef4c8
    FxFaceGraphNodeUserProperty(const FxFaceGraphNodeUserProperty& other) = default;
    // 828ef538 (deleting 828ef688)
    ~FxFaceGraphNodeUserProperty() override {}
    // 828ef6d8
    FxFaceGraphNodeUserProperty& operator=(const FxFaceGraphNodeUserProperty& other) = default;
    // 0x0c 828efb70: the type, the integer, the real and the strings
    void Serialize(FxArchive& archive) override;

    // 828ee680
    void SetIntegerProperty(u32 value)
    {
        if (Type == Integer)
            IntegerProperty = value;
    }
    // 828eefd8 (its end is 828eefec)
    void SetStringProperty(const FxString& value)
    {
        if (Type == String)
            Strings[0] = value;
    }
    // 828ee800 (shared)
    const FxString& GetStringProperty() const { return Strings[0]; }

    u32 Type;                  // 0x08
    u32 IntegerProperty;       // 0x0c
    float RealProperty;        // 0x10
    FxArray<FxString> Strings; // 0x14
};

inline FxArchive& operator<<(FxArchive& archive, FxFaceGraphNodeUserProperty& property)
{
    return FxSerializeObject(archive, property);
}

// an input of a node: the node it comes from and the function its value goes through (0x28 bytes)
class FxFaceGraphNodeLink : public FxObject, public FxDataContainer {
    // 828f9b40, 828f9b80, 828f98e8 (version 0 under FxObject, size 0x28), 828f98b0. 82bd26bc
    FX_DECLARE_CLASS(FxFaceGraphNodeLink)
public:
    // 828f9768
    FxFaceGraphNodeLink() : InputName(FxName::NullName), Node(nullptr), LinkFnName(FxName::NullName), LinkFn(nullptr) {}
    // 828f99b8
    FxFaceGraphNodeLink(const FxFaceGraphNodeLink& other) = default;
    // 828f97d0 (deleting 828f9968)
    ~FxFaceGraphNodeLink() override {}
    // 0x0c 828f9bc0: the two names and the parameters; reading finds the function by its name
    void Serialize(FxArchive& archive) override;

    // 828f9880: the input node, the link named after it (the null name for none)
    void SetNode(FxFaceGraphNode* node);
    // 828f9828: the input's value through the function
    float GetTransformedValue() const;
    // 828f9a58: what the links before corrected (FLT_MAX for nothing) and how far the input is to its end of the
    // range, by the correction factor; at most 1
    float GetCorrection(float correction) const;

    FxName InputName;           // 0x08
    FxFaceGraphNode* Node;      // 0x0c
    FxName LinkFnName;          // 0x10
    const FxLinkFn* LinkFn;     // 0x14
    FxLinkFnParameters Params;  // 0x18
};

inline FxArchive& operator<<(FxArchive& archive, FxFaceGraphNodeLink& link) { return FxSerializeObject(archive, link); }

// a node of the graph (0x50 bytes, abstract)
class FxFaceGraphNode : public FxNamedObject, public FxDataContainer {
    // 828eeec8, 828eef08, 828ee698 (version 2 under FxNamedObject, size 0x50). 82bd2580
    FX_DECLARE_CLASS(FxFaceGraphNode)
public:
    enum { InputSum = 0, InputProduct = 1 };
    enum { UserAdd = 0, UserMultiply = 1, UserReplace = 2 };

    // 828eeff0
    FxFaceGraphNode() {}
    // 828eee50
    ~FxFaceGraphNode() override {}
    // 0x0c 828efbf8: the range, input operation and links, the user properties (version 1) and how many outputs
    // there are (version 2)
    void Serialize(FxArchive& archive) override;
    // 0x10: a copy of the node, made with CopyData
    virtual FxFaceGraphNode* Clone() = 0;
    // 0x14 828ee910: the name, range, input operation and the user properties given to another node
    virtual void CopyData(FxFaceGraphNode* other);
    // 0x18 828ee990: the value, worked out once until ClearValues
    virtual float GetValue();
    // 0x1c 828eef48
    virtual bool AddInputLink(const FxFaceGraphNodeLink& link)
    {
        Inputs.PushBack(link);
        return true;
    }
    // 0x20 828ef740: the user property of the same name replaced
    virtual void ReplaceUserProperty(const FxFaceGraphNodeUserProperty& property);

    // 828ee718 and 829b20a8 (shared)
    void SetMax(float max) { Max = max; }
    void SetMin(float min) { Min = min; }
    // 828ee720
    void SetUserValue(float value, u32 operation)
    {
        UserValue = value;
        UserOperation = operation;
    }
    // 829b2098
    void SetTrackValue(float value) { TrackValue = value; }
    // 828ee808: a user property's index by name, -1 for none; 828ee898: the property
    u32 FindUserProperty(const FxName& name) const;
    FxFaceGraphNodeUserProperty& GetUserProperty(u32 index) { return UserProperties[index]; }
    // 828ef958: a user property added when its name is new
    void AddUserProperty(const FxFaceGraphNodeUserProperty& property);

    float Value = FxInvalidValue;                         // 0x0c
    float TrackValue = FxInvalidValue;                    // 0x10: from the animation
    float Min = 0.f;                                      // 0x14
    float Max = 1.f;                                      // 0x18
    float UserValue = FxInvalidValue;                     // 0x1c: from the game
    u32 UserOperation = UserAdd;                          // 0x20
    u32 InputOperation = InputSum;                        // 0x24
    FxArray<FxFaceGraphNodeLink> Inputs;                  // 0x28
    FxArray<FxFaceGraphNode*> Outputs;                    // 0x34
    bool IsPlaceable = true;                              // 0x40
    FxArray<FxFaceGraphNodeUserProperty> UserProperties;  // 0x44
};

// 828f0338, 828f0180, 828ea900 and more: an object as one of a class, null when it is not one
template <class T>
T* FxCast(FxObject* object)
{
    return object && object->IsKindOf(T::StaticClass()) ? static_cast<T*>(object) : nullptr;
}

// what a node type adds to the base: its class word when saved, and a copy of itself
#define FX_DECLARE_NODE(Class)                                                                                    \
    FX_DECLARE_CLASS(Class)                                                                                      \
public:                                                                                                          \
    void Serialize(FxArchive& archive) override;                                                                 \
    FxFaceGraphNode* Clone() override;

#define FX_IMPLEMENT_NODE(Class, Base)                                                                            \
    FX_IMPLEMENT_CLASS(Class, 0, Base)                                                                           \
    FX_IMPLEMENT_NODE_CLONE(Class)                                                                               \
    void Class::Serialize(FxArchive& archive)                                                                    \
    {                                                                                                            \
        Base::Serialize(archive);                                                                                \
        FxSerializeVersion(archive, StaticClass());                                                              \
    }

#define FX_IMPLEMENT_NODE_CLONE(Class)                                                                            \
    FxFaceGraphNode* Class::Clone()                                                                              \
    {                                                                                                            \
        Class* node = FxNew<Class>();                                                                            \
        CopyData(node);                                                                                          \
        return node;                                                                                             \
    }

// combines its inputs (0x50 bytes)
class FxCombinerNode : public FxFaceGraphNode {
    // 828fa978, 828fa9b8, 828fa898 (version 0, size 0x50), 828fa840, Serialize 828fa9f8, Clone 828fa7b8. 82bd26c4
    FX_DECLARE_NODE(FxCombinerNode)
    // (deleting 828fa918)
    ~FxCombinerNode() override {}
    // 0x14 828fa830 (its end is 828fa83c; shared with the next two)
    void CopyData(FxFaceGraphNode* other) override
    {
        if (other)
            FxFaceGraphNode::CopyData(other);
    }
};

// the animation's time (0x50 bytes)
class FxCurrentTimeNode : public FxFaceGraphNode {
    // 828f9688, 828f96c8, 828f95a8 (version 0, size 0x50), 828f9550, Serialize 828f9708, Clone 828f9460. 82bd26b8
    FX_DECLARE_NODE(FxCurrentTimeNode)
    // (deleting 828f9628)
    ~FxCurrentTimeNode() override {}
    void CopyData(FxFaceGraphNode* other) override
    {
        if (other)
            FxFaceGraphNode::CopyData(other);
    }
    // 0x18 828f94d8: the track and user values only, not held to the range
    float GetValue() override;
    // 0x1c 828f8798 (shared): takes no inputs
    bool AddInputLink(const FxFaceGraphNodeLink&) override { return false; }
};

// how much its one input changed since the last value (0x54 bytes)
class FxDeltaNode : public FxFaceGraphNode {
    // 828f83b8, 828f83f8, 828f81b8 (version 0, size 0x54), 828f8180, Serialize 828f8438, Clone 828f8110. 82bd26a8
    FX_DECLARE_NODE(FxDeltaNode)
    // 828f80c8
    FxDeltaNode() {}
    // (deleting 828f8238)
    ~FxDeltaNode() override {}
    void CopyData(FxFaceGraphNode* other) override
    {
        if (other)
            FxFaceGraphNode::CopyData(other);
    }
    // 0x18 828f8298
    float GetValue() override;
    // 0x1c 828f8338: only a first input, the range then minus to plus its node's span
    bool AddInputLink(const FxFaceGraphNodeLink& link) override;

    float PreviousValue = FxInvalidValue; // 0x50
};

// moves bones (0x5c bytes)
class FxBonePoseNode : public FxFaceGraphNode {
    // 828f09c8, 828f0a08, 828f0948 (version 0, size 0x5c), 828f0910, Serialize 828f0a48, Clone 828f08a0. 82bd258c
    FX_DECLARE_NODE(FxBonePoseNode)
    // 828f0800
    FxBonePoseNode() { IsPlaceable = false; }
    // 828f0748 (deleting 828f0850)
    ~FxBonePoseNode() override {}
    // 0x14 828f0aa0: the base's, then the bones
    void CopyData(FxFaceGraphNode* other) override;

    FxArray<FxBone> Bones; // 0x50
};

class FxGenericTargetNode;

// what carries a target node's value into the game (0x08 bytes, abstract)
class FxGenericTargetProxy : public FxObject {
    // 828efef8, 828eff38, 828efce8 (version 0 under FxObject, size 8, no create function). 82bd2584
    FX_DECLARE_CLASS(FxGenericTargetProxy)
public:
    // 828efd68
    FxGenericTargetProxy() : Node(nullptr) {}
    // 828efdb0 (deleting 828effb0)
    ~FxGenericTargetProxy() override {}
    // 0x0c 829b9ab0 (shared empty function)
    void Serialize(FxArchive&) override {}
    // 0x10: another proxy's data taken
    virtual void Copy(FxGenericTargetProxy* other) = 0;
    // 0x14: the node's value given to the game
    virtual void Update(float value) = 0;
    // 0x18: destroyed without being freed
    virtual void Destroy() = 0;

    FxGenericTargetNode* Node; // 0x04
};

// drives something of the game through a proxy (0x58 bytes)
class FxGenericTargetNode : public FxFaceGraphNode {
    // 828f01f0, 828f0230, 828f0010 (version 0, size 0x58), 828eff78, Serialize 828f0270, Clone 828f0090. 82bd2588
    FX_DECLARE_NODE(FxGenericTargetNode)
    // 828efe28
    FxGenericTargetNode() : Proxy(nullptr), Relink(true) { IsPlaceable = false; }
    // 828f0140 (deleting 828f02d0)
    ~FxGenericTargetNode() override { DeleteProxy(); }
    // 0x14 828f03a8: the base's, then a copy of the proxy
    void CopyData(FxFaceGraphNode* other) override;
    // 0x24 828f0100: the old proxy goes
    virtual void SetProxy(FxGenericTargetProxy* proxy);
    // 0x28 828efdc8 and 0x2c 828efdd0: whether the game has to find the target again
    virtual bool ShouldRelink() const { return Relink; }
    virtual void SetShouldRelink(bool relink) { Relink = relink; }

    // 828efdc0
    FxGenericTargetProxy* GetProxy() const { return Proxy; }
    // 828efdd8: the proxy given the value
    void UpdateTarget();

    FxGenericTargetProxy* Proxy; // 0x50
    bool Relink;                 // 0x54

private:
    // 828efe78
    void DeleteProxy();
};

// a morph target by the name in its "Morph Target Name" property (0x58 bytes)
class FxMorphTargetNode : public FxGenericTargetNode {
    // 828faed8, 828faf18, 828fae58 (version 0 under FxGenericTargetNode, size 0x58), 828fae20, Serialize 828faf58,
    // Clone 828fadb0. 82bd26cc
    FX_DECLARE_NODE(FxMorphTargetNode)
    // 828face8
    FxMorphTargetNode();
    // (deleting 828fac88)
    ~FxMorphTargetNode() override {}
    // 0x14 828fac48: the base's
    // 0x20 828fac50: the target is looked for again
    void ReplaceUserProperty(const FxFaceGraphNodeUserProperty& property) override
    {
        FxGenericTargetNode::ReplaceUserProperty(property);
        Relink = true;
    }
};

} // namespace Face
} // namespace OC3Ent
