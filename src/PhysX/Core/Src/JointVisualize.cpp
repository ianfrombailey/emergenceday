// debug drawing of the joint types: frames, anchors and limits.
#include "JointRows.h"
#include "NxDebugRenderable.h"

// 82914aa0
void NxNormalToTangents(const NxVec3& normal, NxVec3& tangent1, NxVec3& tangent2);

namespace
{
enum Parameter
{
    VISUALIZATION_SCALE = 0x09,
    VISUALIZE_JOINT_LOCAL_AXES = 0x1b,
    VISUALIZE_JOINT_LIMITS = 0x1d,
};

constexpr NxU32 LimitColor = 0xff0000;
// added to the limit color for a limit that is passed: makes it orange.
constexpr NxU32 PassedLimit = 0xd000;
constexpr NxU32 CurrentColor = 0xff00d0;
constexpr int CircleSegments = 20;

NxReal GetFrameSize() { return GNxSdkParameters[VISUALIZATION_SCALE] * GNxSdkParameters[VISUALIZE_JOINT_LOCAL_AXES]; }
NxReal GetLimitSize() { return GNxSdkParameters[VISUALIZATION_SCALE] * GNxSdkParameters[VISUALIZE_JOINT_LIMITS]; }

void DrawCross(NxDebugRenderable& renderable, const NxVec3& p, NxReal size, NxU32 brightness)
{
    for (int i = 0; i < 3; ++i)
    {
        const NxVec3 offset = GWorldAxes[i] * size;
        renderable.AddLine(p - offset, p + offset, brightness << (16 - i * 8));
    }
}

// 82a027f8: a sector around the center, from one angle to the other.
void DrawArc(NxDebugRenderable& renderable, const NxVec3& center, const NxVec3& x, const NxVec3& y, NxU32 color,
    NxReal from, NxReal to, NxReal radius, int segments)
{
    const NxReal step = segments > 0 ? 3.141592741f / static_cast<NxReal>(segments) : 0.3f;
    const auto pointAt = [&](NxReal angle) { return x * (std::cos(angle) * radius) + center + y * (std::sin(angle) * radius); };
    NxVec3 previous = center;
    for (NxReal angle = from; angle < to; angle += step)
    {
        const NxVec3 point = pointAt(angle);
        renderable.AddLine(previous, point, color);
        previous = point;
    }
    const NxVec3 last = pointAt(to);
    renderable.AddLine(previous, last, color);
    renderable.AddLine(last, center, color);
}

// 82a029f8: a cone with an elliptic opening.
void DrawCone(NxDebugRenderable& renderable, const NxVec3& center, const NxVec3& axis, const NxVec3& y, const NxVec3& z, NxU32 color,
    NxReal angleY, NxReal angleZ, NxReal radius, int segments)
{
    const NxReal step = segments > 0 ? 3.141592741f / static_cast<NxReal>(segments) : 0.3f;
    NxVec3 point = center;
    for (NxReal turn = 0.0f; turn < 6.283185482f; turn += step)
    {
        const NxReal cosine = std::cos(turn);
        const NxReal sine = std::sin(turn);
        const NxReal angle = angleY * angleZ / (sine * sine * angleY + cosine * cosine * angleZ);
        const NxReal side = std::sin(angle);
        const NxVec3 previous = point;
        point = axis * (std::cos(angle) * radius) + (z * (side * sine * radius) + y * (side * cosine * radius)) + center;
        renderable.AddLine(center, point, color);
        renderable.AddLine(previous, point, color);
    }
}

struct Axes
{
    explicit Axes(const NxQuat& q) : x(Column(q, 0)), y(Column(q, 1)), z(Column(q, 2)) {}

    static NxVec3 Column(const NxQuat& q, int column)
    {
        NxMat33 m;
        m.FromQuat(q);
        return {m.m[0][column], m.m[1][column], m.m[2][column]};
    }

    NxVec3 x;
    NxVec3 y;
    NxVec3 z;
};

// the frame whose xy plane holds the circle.
NxMat34 GetCirclePlane(const NxVec3& x, const NxVec3& y, const NxVec3& center)
{
    NxMat34 plane;
    const NxVec3* const columns[3] = {&x, &y, &GWorldAxes[2]};
    for (int i = 0; i < 3; ++i)
    {
        plane.M.m[0][i] = columns[i]->x;
        plane.M.m[1][i] = columns[i]->y;
        plane.M.m[2][i] = columns[i]->z;
    }
    plane.t = center;
    return plane;
}
}

bool JointSim::BeginVisualize()
{
    if (!(Flags & JOINT_VISUALIZATION))
        return false;
    UpdateFrames();
    return true;
}

// 829f54c8: one function for the cylindrical and the prismatic joint.
template<int Count>
void SlidingJoint<Count>::Visualize(NxDebugRenderable& renderable)
{
    if (!BeginVisualize() || GNxSdkParameters[VISUALIZE_JOINT_LOCAL_AXES] == 0.0f)
        return;
    const NxReal size = GetFrameSize();
    renderable.AddArrow(ToWorld(Bodies[0], Anchor[0]), ToWorldAxis(Bodies[0], Axis[0]), 1.0f, size, 0x202090);
    renderable.AddArrow(ToWorld(Bodies[1], Anchor[1]), ToWorldAxis(Bodies[1], Axis[1]), 1.0f, size, 0x5050e0);
}

template void SlidingJoint<4>::Visualize(NxDebugRenderable&);
template void SlidingJoint<7>::Visualize(NxDebugRenderable&);

// 829f96e0
void PointOnLineJoint::Visualize(NxDebugRenderable& renderable)
{
    if (!BeginVisualize() || GNxSdkParameters[VISUALIZE_JOINT_LOCAL_AXES] == 0.0f)
        return;
    const NxReal size = GetFrameSize();
    NxVec3 anchor;
    NxVec3 axis;
    GetWorldAnchor(anchor);
    GetWorldAxis(axis);
    DrawCross(renderable, anchor, size, 0xff);
    renderable.AddLine(anchor - axis * size, anchor + axis * size, 0xffffff);
    DrawCross(renderable, ToWorld(Bodies[1], Anchor[1]), size, 0xcf);
}

// 829fa1e0
void PointInPlaneJoint::Visualize(NxDebugRenderable& renderable)
{
    if (!BeginVisualize() || GNxSdkParameters[VISUALIZE_JOINT_LOCAL_AXES] == 0.0f)
        return;
    const NxReal size = GetFrameSize();
    NxVec3 anchor;
    NxVec3 normal;
    GetWorldAnchor(anchor);
    GetWorldAxis(normal);
    DrawCross(renderable, anchor, size, 0xff);
    renderable.AddLine(anchor, anchor + normal * size, 0xffffff);
    DrawCross(renderable, ToWorld(Bodies[1], Anchor[1]), size, 0xcf);
}

// 829fe880
void SphericalJoint::Visualize(NxDebugRenderable& renderable)
{
    if (!BeginVisualize())
        return;
    if (GNxSdkParameters[VISUALIZE_JOINT_LOCAL_AXES] != 0.0f)
    {
        const NxReal size = GetFrameSize();
        const NxVec3 anchor0 = ToWorld(Bodies[0], Anchor[0]);
        const NxVec3 anchor1 = ToWorld(Bodies[1], Anchor[1]);
        renderable.AddArrow(anchor0, ToWorldAxis(Bodies[0], Normal[0]), 1.0f, size, 0x902020);
        renderable.AddArrow(anchor0, ToWorldAxis(Bodies[0], Binormal[0]), 1.0f, size, 0x209020);
        renderable.AddArrow(anchor0, ToWorldAxis(Bodies[0], Axis[0]), 1.0f, size, 0x202090);
        renderable.AddArrow(anchor1, ToWorldAxis(Bodies[1], Normal[1]), 1.0f, size, 0xe05050);
        renderable.AddArrow(anchor1, ToWorldAxis(Bodies[1], Binormal[1]), 1.0f, size, 0x50e050);
        renderable.AddArrow(anchor1, ToWorldAxis(Bodies[1], Axis[1]), 1.0f, size, 0x5050e0);
        renderable.AddLine(anchor0, anchor1, 0xffff00);
    }
    if (GNxSdkParameters[VISUALIZE_JOINT_LIMITS] == 0.0f)
        return;
    if (Spherical.flags & NX_SJF_TWIST_LIMIT_ENABLED)
        VisualizeTwistLimit(renderable, GetLimitSize());
    if (Spherical.flags & NX_SJF_SWING_LIMIT_ENABLED)
        VisualizeSwingLimit(renderable, GetLimitSize());
}

// a fan between both limits, a little behind the anchor.
void SphericalJoint::VisualizeTwistLimit(NxDebugRenderable& renderable, NxReal scale)
{
    NxVec3 center;
    NxVec3 halfAxis;
    NxReal swing;
    GetWorldAnchor(center);
    const NxReal current = GetTwistAngle(halfAxis, swing);
    const NxReal low = Spherical.twistLimit.low.value;
    const NxReal high = Spherical.twistLimit.high.value;
    const NxVec3 normal = ToWorldAxis(Bodies[0], Normal[0]);
    const NxVec3 binormal = ToWorldAxis(Bodies[0], Binormal[0]);
    center += ToWorldAxis(Bodies[0], MassSwingAxis) * (-0.1f * scale);

    constexpr int Steps = 12;
    NxVec3 previous;
    for (int i = 0; i <= Steps; ++i)
    {
        const NxReal t = static_cast<NxReal>(i) * (1.0f / Steps);
        const NxReal angle = (1.0f - t) * low + high * t;
        const NxVec3 point = (normal * std::cos(angle) + binormal * std::sin(angle)) * scale + center;
        if (i == 0)
            renderable.AddLine(center, point, LimitColor + (current < low ? PassedLimit : 0));
        else if (i == Steps)
            renderable.AddLine(center, point, LimitColor + (current > high ? PassedLimit : 0));
        if (i > 0)
            renderable.AddLine(previous, point, LimitColor);
        previous = point;
    }
    renderable.AddArrow(center, normal * std::cos(current) + binormal * std::sin(current), 1.0f, scale, CurrentColor);
}

// a cone about the swing axis.
void SphericalJoint::VisualizeSwingLimit(NxDebugRenderable& renderable, NxReal scale)
{
    NxVec3 center;
    GetWorldAnchor(center);
    const NxVec3 current = ToWorldAxis(Bodies[1], Axis[1]);
    const NxVec3 axis = ToWorldAxis(Bodies[0], MassSwingAxis);
    NxVec3 tangent1;
    NxVec3 tangent2;
    NxNormalToTangents(axis, tangent1, tangent2);
    const NxU32 color = LimitColor + (axis.Dot(current) < SwingCos ? PassedLimit : 0);
    renderable.AddArrow(center, current, 1.0f, scale, CurrentColor);

    NxReal radius = 1000.0f;
    if (SwingCos > 0.01f || SwingCos < -0.01f)
    {
        NxReal angle = 0.0f;
        if (SwingCos < 1.0f)
            angle = SwingCos > -1.0f ? std::acos(SwingCos) : 3.141592741f;
        radius = std::tan(angle);
    }
    const NxReal height = SwingCos > 0.0f ? 1.0f : -1.0f;

    constexpr int Steps = 24;
    NxVec3 previous;
    for (int i = 0; i < Steps; ++i)
    {
        // a little more than a full turn.
        const NxReal angle = static_cast<NxReal>(i) * 0.273181975f;
        NxVec3 direction(std::cos(angle) * radius, std::sin(angle) * radius, height);
        direction.Normalize();
        const NxVec3 point = (tangent1 * direction.x + tangent2 * direction.y + axis * direction.z) * scale + center;
        if (i > 0)
        {
            renderable.AddLine(previous, point, LimitColor);
            renderable.AddLine(center, point, color);
        }
        previous = point;
    }
}

// 82a04c60
void D6Joint::Visualize(NxDebugRenderable& renderable)
{
    if (!BeginVisualize())
        return;
    if (GNxSdkParameters[VISUALIZE_JOINT_LOCAL_AXES] != 0.0f)
    {
        const NxReal size = GetFrameSize();
        const NxVec3 anchor[2] = {ToWorld(Bodies[0], Anchor[0]), ToWorld(Bodies[1], Anchor[1])};
        NxVec3 axes[2][3];
        for (int i = 0; i < 2; ++i)
        {
            axes[i][0] = ToWorldAxis(Bodies[i], Axis[i]);
            axes[i][1] = ToWorldAxis(Bodies[i], Normal[i]);
            axes[i][2] = axes[i][0].Cross(axes[i][1]);
        }
        static constexpr NxU32 Colors[2][3] = {{0x902020, 0x209020, 0x202090}, {0xe05050, 0x50e050, 0x5050e0}};
        for (int i = 0; i < 2; ++i)
            for (int axis = 0; axis < 3; ++axis)
                renderable.AddArrow(anchor[i], axes[i][axis], 1.0f, size, Colors[i][axis]);
        if (!(D6.flags & NX_D6JOINT_GEAR_ENABLED))
            renderable.AddLine(anchor[0], anchor[1], 0xffff00);

        // the goal of a position drive.
        const bool hasGoal = D6.flags & NX_D6JOINT_SLERP_DRIVE
            ? D6.slerpDrive.driveType & NX_D6JOINT_DRIVE_POSITION
            : (D6.swingDrive.driveType | D6.twistDrive.driveType) & NX_D6JOINT_DRIVE_POSITION;
        if (hasGoal)
        {
            static constexpr NxU32 GoalColors[3] = {0xf06060, 0x60f060, 0x6060f0};
            for (int axis = 0; axis < 3; ++axis)
                renderable.AddArrow(anchor[0], Rotate(D6.driveOrientation, axes[0][axis]), 1.0f, size * 0.666666687f, GoalColors[axis]);
        }
    }
    if (GNxSdkParameters[VISUALIZE_JOINT_LIMITS] == 0.0f)
        return;
    Pose frame[2];
    for (int i = 0; i < 2; ++i)
        frame[i] = {MultiplyQuat(GetBodyRotation(Bodies[i]), GetAxesRotation(Axis[i], Normal[i])), ToWorld(Bodies[i], Anchor[i])};
    if (HasLinearLimit)
        VisualizeLinearLimit(renderable, frame[0]);
    if (HasAngularLimit)
        VisualizeAngularLimits(renderable, frame[0], frame[1], GetLimitSize());
}

// a line for one limited axis, circles for more.
void D6Joint::VisualizeLinearLimit(NxDebugRenderable& renderable, const Pose& frame) const
{
    const NxReal limit = D6.linearLimit.value;
    const Axes axes(frame.q);
    const bool x = D6.linearMotion[0] == NX_D6JOINT_MOTION_LIMITED;
    const bool y = D6.linearMotion[1] == NX_D6JOINT_MOTION_LIMITED;
    const bool z = D6.linearMotion[2] == NX_D6JOINT_MOTION_LIMITED;
    if (x + y + z == 1)
    {
        const NxVec3 offset = (x ? axes.x : y ? axes.y : axes.z) * limit;
        renderable.AddLine(frame.p - offset, frame.p + offset, LimitColor);
        return;
    }
    if (x && y)
        renderable.AddCircle(CircleSegments, GetCirclePlane(axes.x, axes.y, frame.p), LimitColor, limit, false);
    if (y && z)
        renderable.AddCircle(CircleSegments, GetCirclePlane(axes.y, axes.z, frame.p), LimitColor, limit, false);
    if (x && z)
        renderable.AddCircle(CircleSegments, GetCirclePlane(axes.x, axes.z, frame.p), LimitColor, limit, false);
}

void D6Joint::VisualizeAngularLimits(NxDebugRenderable& renderable, const Pose& frame0, const Pose& frame1, NxReal scale) const
{
    constexpr NxReal RightAngle = 1.570796371f;
    const NxVec3& center = frame1.p;
    if (D6.angularMotion[0] == NX_D6JOINT_MOTION_LIMITED)
    {
        NxQuat swing;
        NxQuat twist;
        SplitSwingTwist(MultiplyQuat(Conjugate(frame0.q), frame1.q), swing, twist);
        const Axes axes(MultiplyQuat(frame0.q, swing));
        DrawArc(renderable, center, axes.y, axes.z, LimitColor, D6.twistLimit.low.value, D6.twistLimit.high.value, scale, CircleSegments);
    }

    const Axes axes(frame0.q);
    const NxD6JointMotion swing1 = D6.angularMotion[1];
    const NxD6JointMotion swing2 = D6.angularMotion[2];
    const NxReal limit1 = D6.swing1Limit.value;
    const NxReal limit2 = D6.swing2Limit.value;
    if (swing1 == NX_D6JOINT_MOTION_LIMITED && swing2 == NX_D6JOINT_MOTION_LIMITED)
        DrawCone(renderable, center, axes.x, axes.y, axes.z, LimitColor, std::fabs(limit2), std::fabs(limit1), scale, CircleSegments);
    else if (swing1 == NX_D6JOINT_MOTION_LIMITED && swing2 == NX_D6JOINT_MOTION_LOCKED)
        DrawArc(renderable, center, axes.x, axes.z, LimitColor, -limit1, limit1, scale, CircleSegments);
    else if (swing1 == NX_D6JOINT_MOTION_LOCKED && swing2 == NX_D6JOINT_MOTION_LIMITED)
        DrawArc(renderable, center, axes.x, axes.y, LimitColor, -limit2, limit2, scale, CircleSegments);
    else if (swing1 == NX_D6JOINT_MOTION_LIMITED)
    {
        // the other swing is free: two cones that the axis has to stay out of.
        const NxReal angle = RightAngle - std::fabs(limit1);
        DrawCone(renderable, center, axes.z, axes.x, axes.y, LimitColor, angle, angle, scale, CircleSegments);
        DrawCone(renderable, center, axes.z * -1.0f, axes.x, axes.y, LimitColor, angle, angle, scale, CircleSegments);
    }
    else if (swing2 == NX_D6JOINT_MOTION_LIMITED)
    {
        const NxReal angle = RightAngle - std::fabs(limit2);
        DrawCone(renderable, center, axes.y, axes.z, axes.x, LimitColor, angle, angle, scale, CircleSegments);
        DrawCone(renderable, center, axes.y * -1.0f, axes.z, axes.x, LimitColor, angle, angle, scale, CircleSegments);
    }
}
