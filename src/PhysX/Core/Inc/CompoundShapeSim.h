// the shape around the shapes of an actor that has more than one.
#pragma once

#include "ShapeSim.h"

class CompoundShapeSim final : public ShapeOf<CompoundShape>
{
public:
    CompoundShapeSim(const ShapeCoreDesc& desc, u32 capacity, Scene* scene, u32 broadPhaseGroup);

    Shape* const* GetShapes() const override { return const_cast<CompoundShapeSim*>(this)->Shapes.begin(); }
    NxShape* const* GetNxShapes() const override { return const_cast<CompoundShapeSim*>(this)->ApiShapes.begin(); } // 8298c880
    u32 GetShapeCount() const override { return Children.Size(); }
    void AddShape(Shape* shape) override;
    void AddChild(ShapeSim* shape);
    // false when the shape is not in here. its pairs and the prunable go.
    bool RemoveChild(ShapeSim* shape);
    bool HasSkeletonInside() const;

    u32 GetChildCount() const override { return Children.Size(); }
    ShapeSim* GetChild(u32 index) const override { return index < Children.Size() ? Children[index] : nullptr; }
    void SetActorFlags(u32 flags) override;
    void SetActorGroup(u16 group) override;
    void GetWorldSphere(NxSphere& sphere) const override;
    NxSphere GetLocalSphere() const override;
    void ComputeWorldBounds(NxBounds3& bounds) override;
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    // 828f8798: only the single shapes can answer these.
    bool CheckOverlapSphere(const NxSphere&) const override { return false; }
    bool CheckOverlapOBB(const NxBox&) const override { return false; }
    bool CheckOverlapAABB(const NxBounds3&) const override { return false; }
    bool CheckOverlapCapsule(const NxCapsule&) const override { return false; }
    bool IsInLowLevel() const override;
    void OnBodyMoved() override;
    bool FollowsBodyAtOnce() const override { return true; }
    void OnMassFrameChanged() override;
    void Visualize(NxDebugRenderable& renderable) override;
    void DeleteThis() override 
    {
        Dispose();
        delete this;
    }

    static void* operator new(size_t size) { return GNxAllocator->malloc(size, 0); }
    static void operator delete(void* memory) { GNxAllocator->free(memory); }

private:
    ~CompoundShapeSim() = default;

    CoreArray<ShapeSim*> Children;                      // 14c
    CoreArray<Shape*> Shapes;                           // the same ones as the api classes see them
    CoreArray<NxShape*> ApiShapes;                      // 160
};
