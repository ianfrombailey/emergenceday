#include "Actor.h"

#include "NpCallbackGuard.h"
#include "NpJoint.h"

#include <algorithm>
#include <cmath>
#include <type_traits>

#define NX_ACTOR_FILE NX_SOURCE_FILE("Physics\\src\\Actor.cpp")

namespace
{
template<class NpT, class ApiDesc, class CoreDesc>
Shape* CreateShapeOfType(Actor& actor, const ApiDesc& desc, CoreDesc& core)
{
    NpT* shape = new NpT;
    core.apiShape = shape;
    core.apiBase = shape;
    using CoreShape = std::remove_const_t<std::remove_pointer_t<decltype(shape->GetCoreShape())>>;
    CoreShape* simulated = static_cast<CoreShape*>(actor.Scene->CreateShape(core));
    if (!simulated)
    {
        delete shape;
        return nullptr;
    }
    shape->SetCore(simulated);
    shape->SetActor(actor.Api);
    if (!shape->LoadFromDesc(desc))
    {
        delete shape;
        simulated->ReleaseShape();
        return nullptr;
    }
    shape->Lock = actor.Scene->GetNpScene()->Lock;
    shape->SecondLock = actor.Scene->GetNpScene()->SecondLock;
    return simulated;
}

template<class CoreDesc>
CoreDesc StartDesc(const ShapeCoreDesc& shared)
{
    CoreDesc desc;
    static_cast<ShapeCoreDesc&>(desc) = shared;
    return desc;
}
}

namespace
{
NxMat34 MakePose(const NxVec3& position, const NxQuat& orientation)
{
    NxMat34 pose;
    pose.M.FromQuat(orientation);
    pose.t = position;
    return pose;
}

// a value the user gave, or the square the sdk has as its default.
NxReal SquaredOrDefault(NxReal value, NxParameter parameter)
{
    return value > 0.0f ? value * value : GNxParameters->getParameter(parameter);
}
}

// 82969a30
Actor::Actor(SceneCore* scene) : Scene(scene), Id(scene->GetNpScene()->TakeActorId())
{
}

// 82969af0
Actor::~Actor()
{
    NpSetObjectName(this, nullptr);
    Scene->GetNpScene()->ReturnActorId(Id);
    if (RootShape)
    {
        if (RootShape->GetType() == NX_SHAPE_COMPOUND)
        {
            const u32 count = GetShapeCount();
            Shape* const* shapes = GetShapes();
            for (u32 i = 0; i < count; ++i)
            {
                delete shapes[i]->GetNpShape();
                shapes[i]->ReleaseShape();
            }
        }
        else
        {
            delete RootShape->GetNpShape();
        }
        RootShape->ReleaseShape();
    }
    if (SimulatedBody)
        SimulatedBody->Release();
}

// 82969c48
u32 Actor::GetShapeCount() const
{
    if (!RootShape)
        return 0;
    return RootShape->GetType() == NX_SHAPE_COMPOUND ? static_cast<CompoundShape*>(RootShape)->GetShapeCount() : 1;
}

// 82969ce0
Shape* const* Actor::GetShapes() const
{
    if (!RootShape)
        return nullptr;
    return RootShape->GetType() == NX_SHAPE_COMPOUND ? static_cast<CompoundShape*>(RootShape)->GetShapes() : &RootShape;
}

// 82969fe8
void Actor::SetFlags(u32 flags)
{
    Flags = flags;
    if (RootShape)
        RootShape->SetActorFlags(flags);
}

// 8296a2a0
void Actor::SetGroup(u16 group)
{
    Group = group;
    if (RootShape)
        RootShape->SetActorGroup(group);
}

// 8296aa08
void Actor::MarkChanged(bool thisFrame)
{
    const u32 frame = Scene->GetNpScene()->FrameStamp;
    ChangeStamp = thisFrame ? frame : frame - 1;
}

// 8296abe8
Shape* Actor::CreateShape(const NxShapeDesc& desc)
{
    ShapeCoreDesc shared;
    shared.type = desc.type;
    shared.body = SimulatedBody;
    shared.compound = RootShape;
    shared.actor = Api;
    const NxMat34 pose = SimulatedBody ? desc.localPose : StaticPose * desc.localPose;
    shared.position = pose.t;
    shared.orientation = pose.M.ToQuat();
    shared.group = desc.group;
    shared.actorGroup = Group;
    shared.material = desc.materialIndex;
    shared.shapeFlags = desc.shapeFlags;
    shared.actorFlags = Flags;
    shared.skinWidth = desc.skinWidth == -1.0f ? GNxParameters->getParameter(NX_SKIN_WIDTH) : desc.skinWidth;
    if (desc.ccdSkeleton)
        shared.ccdSkeleton = desc.ccdSkeleton->Core;
    shared.groupsMask = desc.groupsMask;

    Shape* shape = nullptr;
    switch (desc.type)
    {
    case NX_SHAPE_PLANE:
    {
        const auto& api = static_cast<const NxPlaneShapeDesc&>(desc);
        auto core = StartDesc<PlaneCoreDesc>(shared);
        core.plane.normal = api.normal;
        core.plane.d = -api.d;
        shape = CreateShapeOfType<NpPlaneShape>(*this, api, core);
        break;
    }
    case NX_SHAPE_SPHERE:
    {
        const auto& api = static_cast<const NxSphereShapeDesc&>(desc);
        auto core = StartDesc<SphereCoreDesc>(shared);
        core.radius = api.radius;
        shape = CreateShapeOfType<NpSphereShape>(*this, api, core);
        break;
    }
    case NX_SHAPE_BOX:
    {
        const auto& api = static_cast<const NxBoxShapeDesc&>(desc);
        auto core = StartDesc<BoxCoreDesc>(shared);
        core.dimensions = api.dimensions;
        shape = CreateShapeOfType<NpBoxShape>(*this, api, core);
        break;
    }
    case NX_SHAPE_CAPSULE:
    {
        const auto& api = static_cast<const NxCapsuleShapeDesc&>(desc);
        auto core = StartDesc<CapsuleCoreDesc>(shared);
        core.radius = api.radius;
        core.height = api.height;
        core.flags = api.flags;
        shape = CreateShapeOfType<NpCapsuleShape>(*this, api, core);
        break;
    }
    case NX_SHAPE_CONVEX:
    {
        const auto& api = static_cast<const NxConvexShapeDesc&>(desc);
        NpConvexMesh& mesh = *static_cast<NpConvexMesh*>(api.meshData);
        auto core = StartDesc<ConvexCoreDesc>(shared);
        ++mesh.UseCount;
        core.mesh = mesh.Core;
        core.meshFlags = api.meshFlags;
        shape = CreateShapeOfType<NpConvexShape>(*this, api, core);
        break;
    }
    case NX_SHAPE_MESH:
    {
        const auto& api = static_cast<const NxTriangleMeshShapeDesc&>(desc);
        NpTriangleMesh& mesh = *static_cast<NpTriangleMesh*>(api.meshData);
        auto core = StartDesc<TriangleMeshCoreDesc>(shared);
        ++mesh.UseCount;
        core.mesh = mesh.Core;
        core.meshFlags = api.meshFlags;
        core.pagingMode = api.meshPagingMode;
        shape = CreateShapeOfType<NpTriangleMeshShape>(*this, api, core);
        break;
    }
    case NX_SHAPE_HEIGHTFIELD:
    {
        const auto& api = static_cast<const NxHeightFieldShapeDesc&>(desc);
        NpHeightField& field = *static_cast<NpHeightField*>(api.heightField);
        auto core = StartDesc<HeightFieldCoreDesc>(shared);
        ++field.UseCount;
        core.heightField = field.Core;
        core.heightScale = api.heightScale;
        core.rowScale = api.rowScale;
        core.columnScale = api.columnScale;
        core.materialIndexHighBits = api.materialIndexHighBits;
        core.holeMaterial = api.holeMaterial;
        core.meshFlags = api.meshFlags;
        shape = CreateShapeOfType<NpHeightFieldShape>(*this, api, core);
        break;
    }
    case NX_SHAPE_WHEEL:
    {
        const auto& api = static_cast<const NxWheelShapeDesc&>(desc);
        auto core = StartDesc<WheelCoreDesc>(shared);
        core.radius = api.radius;
        core.suspensionTravel = api.suspensionTravel;
        core.suspension = api.suspension;
        core.longitudalTireForceFunction = api.longitudalTireForceFunction;
        core.lateralTireForceFunction = api.lateralTireForceFunction;
        core.inverseWheelMass = api.inverseWheelMass;
        core.wheelFlags = api.wheelFlags;
        core.motorTorque = api.motorTorque;
        core.brakeTorque = api.brakeTorque;
        core.steerAngle = api.steerAngle;
        shape = CreateShapeOfType<NpWheelShape>(*this, api, core);
        break;
    }
    default:
        break;
    }
    if (shape && desc.ccdSkeleton)
        ++desc.ccdSkeleton->RefCount;
    return shape;
}

// 8296bbb0
NxMat34 Actor::GetGlobalPose() const
{
    if (!SimulatedBody)
        return StaticPose;
    NxMat34 pose;
    pose.M.FromQuat(SimulatedBody->GetOrientation());
    pose.t = SimulatedBody->GetPosition();
    return pose;
}

// 8296a2c8
NxVec3 Actor::LocalToGlobal(const NxVec3& point) const
{
    NxMat33 rotation;
    rotation.FromQuat(SimulatedBody->GetOrientation());
    return rotation.Multiply(point) + SimulatedBody->GetPosition();
}

// 8296a3f8
NxVec3 Actor::RotateToGlobal(const NxVec3& vector) const
{
    NxMat33 rotation;
    rotation.FromQuat(SimulatedBody->GetOrientation());
    return rotation.Multiply(vector);
}

// 8296be58
NxMat33 Actor::GetCMassGlobalOrientation() const
{
    NxMat33 local;
    NxMat33 body;
    local.FromQuat(SimulatedBody->GetCMassLocalOrientation());
    body.FromQuat(SimulatedBody->GetOrientation());
    return body * local;
}

// 8296a920
NxVec3 NxReciprocal(const NxVec3& v)
{
    const NxVec3 result(1.0f / v.x, 1.0f / v.y, 1.0f / v.z);
    if (std::isfinite(result.x) && std::isfinite(result.y) && std::isfinite(result.z))
        return result;
    return {};
}

// 8296bd58: the world space spin is taken against the principal inertia without a rotation, as on the console.
NxReal Actor::ComputeKineticEnergy() const
{
    const NxVec3 velocity = SimulatedBody->GetLinearVelocity();
    const NxVec3 spin = SimulatedBody->GetAngularVelocity();
    const NxReal linear = velocity.Dot(velocity) / SimulatedBody->GetInverseMass();
    const NxVec3 inertia = NxReciprocal(SimulatedBody->GetInverseInertia());
    return (linear + inertia.x * spin.x * spin.x + inertia.y * spin.y * spin.y + inertia.z * spin.z * spin.z) * 0.5f;
}

// 8296cae8: not in the frame the actor was changed in.
void Actor::WakeUp()
{
    constexpr NxReal wakeCounter = 0.39999998f;
    if (Scene->GetNpScene()->FrameStamp == ChangeStamp)
        return;
    if (SimulatedBody->GetWakeCounter() < wakeCounter)
        SimulatedBody->WakeUp(wakeCounter);
}

// 829694a0: separating axis test on doubled values.
bool NxSegmentBoundsOverlap(const NxVec3& start, const NxVec3& end, const NxVec3& min, const NxVec3& max)
{
    const NxVec3 d = end - start;
    const NxVec3 e = max - min;
    const NxVec3 c = start + end - (min + max);
    const NxVec3 a(std::fabs(d.x), std::fabs(d.y), std::fabs(d.z));
    if (std::fabs(c.x) > a.x + e.x || std::fabs(c.y) > a.y + e.y || std::fabs(c.z) > a.z + e.z)
        return false;
    if (std::fabs(c.z * d.y - c.y * d.z) > e.z * a.y + e.y * a.z)
        return false;
    if (std::fabs(c.x * d.z - c.z * d.x) > e.z * a.x + e.x * a.z)
        return false;
    return !(std::fabs(c.y * d.x - c.x * d.y) > e.y * a.x + e.x * a.y);
}

// 82969d78
NxShape* const* Actor::GetNxShapes() const
{
    return RootShape ? RootShape->GetNxShapes() : nullptr;
}

Shape* Actor::CreateCompound(u32 capacity) const
{
    CompoundCoreDesc desc;
    desc.type = NX_SHAPE_COMPOUND;
    desc.body = SimulatedBody;
    desc.actor = Api;
    desc.actorGroup = Group;
    desc.actorFlags = Flags;
    desc.shapeFlags = 8;
    desc.capacity = capacity;
    return Scene->CreateShape(desc);
}

// 8296de08: the second shape puts a compound around the first.
Shape* Actor::AddShape(const NxShapeDesc& desc)
{
    const NpCallbackGuard scope(NX_ACTOR_FILE, 602);
    if (!scope.Entered)
        return nullptr;
    Shape* shape;
    if (!RootShape)
    {
        shape = CreateShape(desc);
        RootShape = shape;
    }
    else
    {
        if (RootShape->GetType() != NX_SHAPE_COMPOUND)
        {
            Shape* first = RootShape;
            RootShape = CreateCompound(2);
            static_cast<CompoundShape*>(RootShape)->AddShape(first);
        }
        shape = CreateShape(desc);
    }
    if (RootShape)
        RootShape->SetActorFlags(Flags);
    return shape;
}

// 82969da8
void Actor::RemoveShape(Shape* shape)
{
    const NpCallbackGuard scope(NX_ACTOR_FILE, 667);
    if (!scope.Entered)
        return;
    const auto report = [](int line, const char* message) {
        NxReportError(NXE_INVALID_PARAMETER, NX_ACTOR_FILE, line, nullptr, message);
    };
    const char* const lastShape =
        "Actor::releaseShape: Can't release shape: A static actor can't be left with no shapes!";
    const char* const notFound = "Actor::releaseShape: shape not found!";
    if (!RootShape)
    {
        report(704, notFound);
        return;
    }
    if (RootShape->GetType() == NX_SHAPE_COMPOUND)
    {
        CompoundShape* compound = static_cast<CompoundShape*>(RootShape);
        if (compound->GetShapeCount() == 1 && !SimulatedBody)
        {
            report(677, lastShape);
            return;
        }
        delete shape->GetNpShape();
        shape->ReleaseShape();
        if (compound->GetShapeCount() == 0)
        {
            RootShape->ReleaseShape();
            RootShape = nullptr;
        }
        return;
    }
    if (!SimulatedBody)
    {
        report(691, lastShape);
        return;
    }
    if (RootShape != shape)
    {
        report(692, notFound);
        return;
    }
    delete shape->GetNpShape();
    shape->ReleaseShape();
    RootShape = nullptr;
}

// 8296a018
ActorMassResult Actor::ComputeMass(NxReal density, NxReal& mass, NxMat34& pose, NxVec3& inertia, bool keepCenter) const
{
    NxInertiaTensor total;
    total.SetZero();
    Shape* const* shapes = GetShapes();
    const u32 count = GetShapeCount();
    for (u32 i = 0; i < count; ++i)
    {
        // trigger shapes weigh nothing.
        if (shapes[i]->GetFlags() & 7)
            continue;
        const NpShape& shape = *shapes[i]->GetNpShape();
        NxInertiaTensor part;
        part.SetZero();
        if (!shape.AddInertia(part))
            return ActorMassResult::NoInertia;
        part.Scale(shape.Mass > 0.0f ? shape.Mass / part.Mass : shape.Density);
        total.Add(part);
    }
    if (!(total.Mass > 0.0f))
        return ActorMassResult::NoSolidShape;

    if (keepCenter)
    {
        total.Translate(-pose.t);
    }
    else
    {
        pose.t = total.CenterOfMass;
        total.Center();
    }
    NxReal scale = density;
    if (!(density > 0.0f))
        scale = mass / total.Mass;
    else if (!(mass > 0.0f))
        mass = total.Mass * density;
    NxDiagonalizeInertiaTensor(total.Tensor * scale, inertia, pose.M);
    return ActorMassResult::Done;
}

// 8296c040
NxMat34 Actor::GetCMassGlobalPose() const
{
    return MakePose(SimulatedBody->GetPosition(), SimulatedBody->GetOrientation()) *
           MakePose(SimulatedBody->GetCMassLocalPosition(), SimulatedBody->GetCMassLocalOrientation());
}

// 8296a4f8
void Actor::SetCMassGlobalPose(const NxMat34& pose)
{
    const NxMat34 local = MakePose(SimulatedBody->GetCMassLocalPosition(), SimulatedBody->GetCMassLocalOrientation());
    const NxMat33 rotation = pose.M * local.M.Transposed();
    NxQuat orientation = rotation.ToQuat();
    orientation.Normalize();
    SimulatedBody->SetPose(pose.t - rotation.Multiply(local.t), orientation);
}

// 8296c290
void Actor::MoveStaticShapes(const NxMat34& pose)
{
    Shape* const* shapes = GetShapes();
    const u32 count = GetShapeCount();
    for (u32 i = 0; i < count; ++i)
    {
        const NxMat34 old = MakePose(shapes[i]->GetLocalPosition(), shapes[i]->GetLocalOrientation());
        const NxMat34 moved = pose * StaticPose.InverseTimes(old);
        shapes[i]->SetLocalPose(moved.t, moved.M.ToQuat());
    }
}

bool Actor::LoadShapes(const NxActorDesc& desc)
{
    if (desc.type != NX_ADT_DEFAULT && desc.type != NX_ADT_ALLOCATOR)
        return true;
    const u32 count = desc.shapes.Size();
    if (count > 1)
    {
        RootShape = CreateCompound(count);
        for (u32 i = 0; i < count; ++i)
            if (!CreateShape(*desc.shapes[i]))
                return false;
    }
    else if (count == 1)
    {
        RootShape = CreateShape(*desc.shapes[0]);
        return RootShape != nullptr;
    }
    return true;
}

bool Actor::ComputeBodyMass(const NxActorDesc& desc)
{
    NxReal mass = desc.body->mass;
    NxMat34 pose;
    NxVec3 inertia;
    pose.t = SimulatedBody->GetCMassLocalPosition();
    const ActorMassResult result = ComputeMass(Density, mass, pose, inertia, (desc.flags & NX_AF_LOCK_COM) != 0);
    if (result == ActorMassResult::NoInertia)
    {
        NxReportError(NXE_INVALID_PARAMETER, NX_ACTOR_FILE, 385, nullptr,
                      "Actor::loadFromDescInternal: Compute mesh inertia tensor failed for one of the actor's mesh "
                      "shapes! Please change mesh geometry or supply a tensor manually!");
        return false;
    }
    if (result == ActorMassResult::NoSolidShape)
    {
        NxReportError(NXE_INVALID_PARAMETER, NX_ACTOR_FILE, 386, nullptr,
                      "Actor::loadFromDescInternal: Can't compute mass from shapes: must have at least one non-trigger "
                      "shape!");
        return false;
    }
    SimulatedBody->SetInverseMass(1.0f / mass);
    SimulatedBody->SetInverseInertia(NxReciprocal(inertia));
    SimulatedBody->SetCMassLocalPose(pose.t, pose.M.ToQuat());
    return true;
}

// 8296cb80
bool Actor::Load(const NxActorDesc& desc)
{
    StaticPose = desc.globalPose;
    Density = desc.density;
    Group = desc.group;
    Compartment = desc.compartment;
    SetFlags(desc.flags);
    Api->userData = desc.userData;
    NpSetObjectName(this, desc.name);

    bool massFromShapes = false;
    if (const NxBodyDesc* body = desc.body)
    {
        BodyCoreDesc core;
        const NxMat34 pose = GetGlobalPose();
        core.orientation = pose.M.ToQuat();
        core.position = pose.t;
        core.linearVelocity = body->linearVelocity;
        core.angularVelocity = body->angularVelocity;
        core.wakeUpCounter = body->wakeUpCounter;
        core.linearDamping = body->linearDamping;
        core.angularDamping = body->angularDamping;
        core.CCDMotionThreshold = body->CCDMotionThreshold;
        core.sleepEnergyThreshold = body->sleepEnergyThreshold;
        core.sleepDamping = body->sleepDamping;
        core.sleepLinearVelocitySquared = SquaredOrDefault(body->sleepLinearVelocity, NX_DEFAULT_SLEEP_LIN_VEL_SQUARED);
        core.sleepAngularVelocitySquared = SquaredOrDefault(body->sleepAngularVelocity, NX_DEFAULT_SLEEP_ANG_VEL_SQUARED);
        const NxReal maxAngularVelocity = body->maxAngularVelocity > 0.0f
                                              ? body->maxAngularVelocity
                                              : GNxParameters->getParameter(NX_MAX_ANGULAR_VELOCITY);
        core.maxAngularVelocitySquared = maxAngularVelocity * maxAngularVelocity;
        core.solverIterationCount = std::min(body->solverIterationCount, 255u);
        core.flags = body->flags;
        const NxVec3& inertia = body->massSpaceInertia;
        massFromShapes = inertia.x == 0.0f && inertia.y == 0.0f && inertia.z == 0.0f;
        if (massFromShapes)
        {
            core.inverseInertia = {1.0f, 1.0f, 1.0f};
        }
        else
        {
            core.massLocalPosition = body->massLocalPose.t;
            core.massLocalOrientation = body->massLocalPose.M.ToQuat();
            core.inverseMass = 1.0f / body->mass;
            core.inverseInertia = NxReciprocal(inertia);
        }
        core.actor = Api;
        SimulatedBody = Scene->CreateBody(core);
        if (!SimulatedBody)
            return false;
    }
    if (!LoadShapes(desc))
        return false;
    if (massFromShapes && !ComputeBodyMass(desc))
        return false;
    if (RootShape)
        RootShape->SetActorFlags(Flags);
    return true;
}

// 8296d7b0
void Actor::Visualize(NxDebugRenderable& renderable) const
{
    static constexpr NxU32 axisColors[3] = {0xffff0000, 0xff00ff00, 0xff0000ff};
    constexpr NxU32 LINEAR_VELOCITY_COLOR = 0xffffff, ANGULAR_VELOCITY_COLOR = 0;
    const NxReal worldScale = GNxParameters->getParameter(NX_VISUALIZATION_SCALE);
    const auto getScale = [&](NxParameter parameter) { return GNxParameters->getParameter(parameter) * worldScale; };

    if (GNxParameters->getParameter(NX_VISUALIZE_ACTOR_AXES) != 0.0f)
    {
        const NxMat34 pose = GetGlobalPose();
        renderable.AddBasis(pose.t, pose.M, {1.0f, 1.0f, 1.0f}, getScale(NX_VISUALIZE_ACTOR_AXES), axisColors);
    }
    if (SimulatedBody)
    {
        // a body that is not drawn hides its shapes too.
        if (!(SimulatedBody->GetFlags() & NX_BF_VISUALIZATION))
            return;
        const NxMat34 frame = GetCMassGlobalPose();
        const NxReal axisScale = getScale(NX_VISUALIZE_BODY_AXES);
        if (axisScale > 0.0f)
        {
            static constexpr NxU32 lineColors[3] = {0xff0000, 0xff00, 0xff};
            for (int i = 0; i < 3; ++i)
            {
                const NxVec3 axis(frame.M.m[0][i], frame.M.m[1][i], frame.M.m[2][i]);
                renderable.AddLine(frame.t, frame.t + axis * axisScale, lineColors[i]);
            }
        }
        const auto drawVelocity = [&](NxParameter parameter, const NxVec3& velocity, NxU32 color)
        {
            const NxReal speed = std::sqrt(velocity.Dot(velocity));
            if (speed != 0.0f)
                renderable.AddArrow(frame.t, velocity * (1.0f / speed), speed, getScale(parameter), color);
        };
        if (GNxParameters->getParameter(NX_VISUALIZE_BODY_LIN_VELOCITY) != 0.0f)
            drawVelocity(NX_VISUALIZE_BODY_LIN_VELOCITY, SimulatedBody->GetLinearVelocity(), LINEAR_VELOCITY_COLOR);
        if (GNxParameters->getParameter(NX_VISUALIZE_BODY_ANG_VELOCITY) != 0.0f)
            drawVelocity(NX_VISUALIZE_BODY_ANG_VELOCITY, SimulatedBody->GetAngularVelocity(), ANGULAR_VELOCITY_COLOR);
        if (GNxParameters->getParameter(NX_VISUALIZE_BODY_MASS_AXES) != 0.0f)
        {
            // a solid box with the same mass and inertia.
            const NxVec3 inertia = NxReciprocal(SimulatedBody->GetInverseInertia());
            const NxReal factor = 6.0f / (1.0f / SimulatedBody->GetInverseMass());
            const NxReal scale = getScale(NX_VISUALIZE_BODY_MASS_AXES) * 0.5f;
            NxBox box;
            box.center = frame.t;
            box.extents.x = std::sqrt(std::fabs((inertia.y + inertia.z - inertia.x) * factor)) * scale;
            box.extents.y = std::sqrt(std::fabs((inertia.x - inertia.y + inertia.z) * factor)) * scale;
            box.extents.z = std::sqrt(std::fabs((inertia.x + inertia.y - inertia.z) * factor)) * scale;
            box.rot = frame.M;
            // darker the closer the body is to its sleep.
            const NxU32 brightness = static_cast<NxU32>(SimulatedBody->GetWakeCounter() * 2.5f * 255.0f) & 0xff;
            const bool sleeps = SimulatedBody->IsSleeping();
            renderable.AddBox(box, sleeps ? 0xffff0000 : 0xff000000 | brightness * 0x010101, false);
        }
    }
    Shape* const* shapes = GetShapes();
    for (u32 count = GetShapeCount(); count; --count, ++shapes)
        if ((*shapes)->GetFlags() & NX_SF_VISUALIZATION)
            (*shapes)->GetNpShape()->Visualize(renderable);
}
