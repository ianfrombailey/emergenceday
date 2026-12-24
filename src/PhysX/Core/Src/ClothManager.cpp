#include "ClothManager.h"
#include "Cloth.h"
#include "NxFoundation.h"

#include <algorithm>

static constexpr u32 NO_PLACE = 0xffffffff;

// 829b5850
ClothManager::ClothManager(Scene* scene) : OwnerScene(scene) {}

// 829b5648
ClothManager::~ClothManager()
{
    for (Cloth* cloth : Cloths)
        delete cloth;
}

// 829b5b58
ClothCore* ClothManager::CreateCloth(const NxClothDesc& desc)
{
    u32 handle;
    if (!FreeHandles.empty())
    {
        handle = FreeHandles.back();
        FreeHandles.pop_back();
    }
    else
    {
        handle = static_cast<u32>(Places.size());
        Places.push_back(NO_PLACE);
    }
    auto* cloth = new Cloth(this, handle);
    Places[handle] = static_cast<u32>(Cloths.size());
    Cloths.push_back(cloth);
    if (cloth->LoadFromDesc(desc))
        return cloth;

    FreeHandles.push_back(handle);
    Places[handle] = NO_PLACE;
    Cloths.pop_back();
    delete cloth;
    NxReportError(NXE_INVALID_PARAMETER, "\\SDKs\\Core\\Common\\src\\cloth\\ClothManager.cpp", 0x33, nullptr,
                  "Cloth initialisation failed: returned NULL.");
    return nullptr;
}

// 829b5980
void ClothManager::ReleaseCloth(ClothCore* core)
{
    const u32 handle = static_cast<Cloth*>(core)->GetHandle();
    FreeHandles.push_back(handle);
    const u32 place = Places[handle];
    Places[handle] = NO_PLACE;
    delete Cloths[place];
    Cloths[place] = Cloths.back();
    Cloths.pop_back();
    if (place < Cloths.size())
        Places[Cloths[place]->GetHandle()] = place;
}

// 829b55d8
void ClothManager::OnShapeDeleted(ShapeSim* shape)
{
    for (Cloth* cloth : Cloths)
        cloth->DetachFromShape(shape);
}

// 829b5588
void ClothManager::FetchResults()
{
    for (Cloth* cloth : Cloths)
        cloth->WriteMeshData();
}

// 829b5520
void ClothManager::Visualize(NxDebugRenderable& renderable)
{
    for (Cloth* cloth : Cloths)
        cloth->Visualize(renderable);
}

// 829b5198
void ClothManager::Step(NxReal timeStep)
{
    const auto isStatic = [](const Cloth& cloth) { return (cloth.GetFlags() & NX_CLF_STATIC) != 0; };
    const auto isMoving = [&](const Cloth& cloth) { return !cloth.IsSleeping() && !isStatic(cloth); };

    for (Cloth* cloth : Cloths)
        if (!isStatic(*cloth))
            cloth->FindShapes();

    Hash.Reset();
    u32 iterations = 0;
    for (Cloth* cloth : Cloths)
    {
        if (isMoving(*cloth))
            cloth->Predict(timeStep);
        if (!isStatic(*cloth))
            cloth->AddToHash(Hash);
        iterations = std::max(iterations, cloth->GetSolverIterations());
    }
    for (Cloth* cloth : Cloths)
        if (isMoving(*cloth))
            cloth->FindContacts(Hash);
    for (u32 i = 0; i < iterations; ++i)
        for (Cloth* cloth : Cloths)
            if (!cloth->IsSleeping() && i < cloth->GetSolverIterations() && !isStatic(*cloth))
                cloth->Iterate(timeStep);
    for (Cloth* cloth : Cloths)
        if (isMoving(*cloth))
            cloth->FinishStep(timeStep);
}

// 829b5480
ClothSegment ClothManager::GetPath(u32 cloth, u32 vertex) const { return Get(cloth).GetPath(vertex); }
// 829b54a8
NxVec3 ClothManager::GetPredicted(u32 cloth, u32 vertex) const { return Get(cloth).GetPredicted(vertex); }
// 829b54d0
void ClothManager::Push(u32 cloth, u32 vertex, const NxVec3& predicted) { Get(cloth).Push(vertex, predicted); }
// 829b54f8
NxReal ClothManager::GetInverseMass(u32 cloth, u32 vertex) const { return Get(cloth).GetInverseMass(vertex); }
