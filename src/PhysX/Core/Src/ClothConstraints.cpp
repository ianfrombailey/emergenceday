// the constraints of a cloth: lengths, bending, pressure and touches with other vertices.
#include "Cloth.h"
#include "ClothManager.h"

#include <algorithm>
#include <cmath>

static NxVec3 Cross(const NxVec3& a, const NxVec3& b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static NxReal Dot(const NxVec3& a, const NxVec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// 82a39ba8
void Cloth::MeasurePredicted(NxReal& area, NxReal& volume) const
{
    area = 0.0f;
    volume = 0.0f;
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        const NxVec3& a = Particles[Triangles[i * 3]].Predicted;
        const NxVec3 n = Cross(Particles[Triangles[i * 3 + 1]].Predicted - a, Particles[Triangles[i * 3 + 2]].Predicted - a);
        area += std::sqrt(Dot(n, n));
        volume += Dot(a, n);
    }
    area *= 0.5f;
    volume *= 1.0f / 6.0f;
}

// 82a3b030. the volume goes to that of the start times the pressure.
void Cloth::SolvePressure()
{
    if (Particles.empty() || !TriangleCount)
        return;
    NxReal area, volume;
    MeasurePredicted(area, volume);
    const NxReal error = volume - StartVolume * Pressure;
    NxReal weight = 0.0f;
    for (ClothParticle& particle : Particles)
    {
        particle.ContactNormal = {};
        weight += particle.InverseMass;
    }
    weight /= static_cast<NxReal>(Particles.size());
    // the gradient of the volume.
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        ClothParticle& a = Particles[Triangles[i * 3]];
        ClothParticle& b = Particles[Triangles[i * 3 + 1]];
        ClothParticle& c = Particles[Triangles[i * 3 + 2]];
        c.ContactNormal = c.ContactNormal + Cross(a.Predicted, b.Predicted);
        a.ContactNormal = a.ContactNormal + Cross(b.Predicted, c.Predicted);
        b.ContactNormal = b.ContactNormal + Cross(c.Predicted, a.Predicted);
    }
    NxReal sum = 0.0f;
    for (const ClothParticle& particle : Particles)
        sum += Dot(particle.ContactNormal, particle.ContactNormal);
    const NxReal scale = 1.0f / weight / sum * error * -3.0f;
    for (ClothParticle& particle : Particles)
    {
        const NxVec3 p = particle.Predicted + particle.ContactNormal * particle.InverseMass * scale;
        particle.Predicted = p;
        PredictedBounds.min = {std::min(PredictedBounds.min.x, p.x), std::min(PredictedBounds.min.y, p.y), std::min(PredictedBounds.min.z, p.z)};
        PredictedBounds.max = {std::max(PredictedBounds.max.x, p.x), std::max(PredictedBounds.max.y, p.y), std::max(PredictedBounds.max.z, p.z)};
    }
}

// the part of the error that one iteration takes, so that all of them together reach the stiffness.
static NxReal PerIteration(NxReal stiffness, u32 iterations)
{
    const NxReal exponent = static_cast<s32>(iterations) > 0 ? 1.0f / static_cast<NxReal>(iterations) : 1.0f;
    return 1.0f - std::pow(std::fabs(1.0f - stiffness), exponent);
}

static NxReal GetFreeMass(const ClothParticle& particle)
{
    return particle.Flags & CLOTH_FOLLOWS ? 0.0f : particle.InverseMass;
}

// moves two particles to their distance, returns the distance they had.
static NxReal SolveDistance(ClothParticle& a, ClothParticle& b, NxReal length, NxReal stiffness)
{
    const NxReal wa = GetFreeMass(a), wb = GetFreeMass(b);
    const NxVec3 delta = b.Predicted - a.Predicted;
    const NxReal distance = std::sqrt(Dot(delta, delta));
    const NxReal error = distance - length;
    if (distance == 0.0f || wa + wb == 0.0f || !(std::fabs(error) >= 1.1920929e-7f))
        return distance;
    const NxVec3 push = delta * (error * stiffness / (wa + wb) / distance);
    a.Predicted = a.Predicted + push * wa;
    b.Predicted = b.Predicted - push * wb;
    return distance;
}

// the angle between the triangles a, b, c and a, b, d. wa and wb are the inverse masses of a and b.
static void SolveAngle(ClothParticle& a, ClothParticle& b, ClothParticle& c, ClothParticle& d, NxReal wa, NxReal wb, NxReal angle, NxReal stiffness)
{
    const NxVec3 p2 = b.Predicted - a.Predicted, p3 = c.Predicted - a.Predicted, p4 = d.Predicted - a.Predicted;
    NxVec3 n1 = Cross(p2, p3), n2 = Cross(p2, p4);
    const NxReal size1 = std::sqrt(Dot(n1, n1)), size2 = std::sqrt(Dot(n2, n2));
    const NxReal wc = GetFreeMass(c), wd = GetFreeMass(d);
    const NxReal weight = wa + wb + wc + wd;
    if (size1 == 0.0f || size2 == 0.0f || weight == 0.0f)
        return;
    const NxReal inverse1 = 1.0f / size1, inverse2 = 1.0f / size2;
    n1 = n1 * inverse1;
    n2 = n2 * inverse2;
    const NxReal cosine = std::min(std::max(Dot(n1, n2), -1.0f), 1.0f);
    const NxVec3 q3 = (Cross(p2, n2) + Cross(n1, p2) * cosine) * inverse1;
    const NxVec3 q4 = (Cross(p2, n1) + Cross(n2, p2) * cosine) * inverse2;
    const NxVec3 q2 = -((Cross(p3, n2) + Cross(n1, p3) * cosine) * inverse1) - (Cross(p4, n1) + Cross(n2, p4) * cosine) * inverse2;
    const NxVec3 q1 = -q2 - q3 - q4;
    const NxReal sum = Dot(q1, q1) + Dot(q2, q2) + Dot(q3, q3) + Dot(q4, q4);
    if (!(sum >= 1e-6f))
        return;
    const NxReal scale = std::sqrt(1.0f - cosine * cosine) / sum * (std::acos(cosine) - angle) * stiffness / weight;
    a.Predicted = a.Predicted - q1 * (wa * scale);
    b.Predicted = b.Predicted - q2 * (wb * scale);
    c.Predicted = c.Predicted - q3 * (wc * scale);
    d.Predicted = d.Predicted - q4 * (wd * scale);
}

// 82a6c758. the console takes refined estimates for the roots and quotients.
void Cloth::SolveConstraints()
{
    const NxReal stretching = PerIteration(StretchingStiffness, SolverIterations);
    const NxReal bending = PerIteration(BendingStiffness, SolverIterations);
    for (const ClothEdge& edge : Edges)
    {
        ClothParticle& a = Particles[edge.V0];
        ClothParticle& b = Particles[edge.V1];
        // the angle below still takes an attachment that tears here as fixed.
        const NxReal wa = GetFreeMass(a), wb = GetFreeMass(b);
        const NxReal distance = SolveDistance(a, b, edge.Length, stretching);
        const auto tear = [&](ClothParticle& particle) {
            constexpr u32 tearing = CLOTH_ATTACHED | CLOTH_ATTACHMENT_TEARS;
            if ((particle.Flags & tearing) == tearing && distance != 0.0f && distance > AttachmentTearFactor * edge.Length)
            {
                particle.Flags &= ~(CLOTH_ATTACHED | CLOTH_FOLLOWS);
                particle.Shape = nullptr;
            }
        };
        tear(a);
        tear(b);
        // the triangles of a torn edge do not bend against each other any more.
        if (static_cast<s32>(edge.Twin0) >= 0)
        {
            SolveDistance(Particles[edge.Twin0], Particles[edge.Twin1], edge.Length, stretching);
            continue;
        }
        if (!(Flags & NX_CLF_BENDING) || static_cast<s32>(edge.Opposite1) < 0)
            continue;
        ClothParticle& c = Particles[edge.Opposite0];
        ClothParticle& d = Particles[edge.Opposite1];
        if (Flags & NX_CLF_BENDING_ORTHO)
            SolveAngle(a, b, c, d, wa, wb, edge.Angle, bending);
        else
            SolveDistance(c, d, edge.BendLength, bending);
    }
}

// 82a38de0. a vertex stays on its side of the triangle, one thickness away.
void Cloth::SolveTouches()
{
    for (const ClothTouch& touch : Touches)
    {
        const bool own = touch.Cloth == Handle;
        const NxVec3 vertex = own ? Particles[touch.Vertex].Predicted : Manager->GetPredicted(touch.Cloth, touch.Vertex);
        const NxReal wv = own ? Particles[touch.Vertex].InverseMass : Manager->GetInverseMass(touch.Cloth, touch.Vertex);
        ClothParticle& a = Particles[touch.Corners[0]];
        ClothParticle& b = Particles[touch.Corners[1]];
        ClothParticle& c = Particles[touch.Corners[2]];
        const NxReal weight = c.InverseMass + b.InverseMass + a.InverseMass + wv;
        if (weight == 0.0f)
            continue;
        const NxVec3 p = vertex - a.Predicted, p1 = b.Predicted - a.Predicted, p2 = c.Predicted - a.Predicted;
        NxVec3 n = Cross(p1, p2);
        const NxReal size = std::sqrt(Dot(n, n));
        // the console leaves the whole list at a triangle without an area.
        if (size == 0.0f)
            return;
        const NxReal inverseSize = 1.0f / size;
        n = n * inverseSize;
        const NxReal height = Dot(n, p);
        const NxReal error = height - Radius * touch.Side * 2.0f;
        if (touch.Side * error >= 0.0f)
            continue;
        const NxVec3 qb = (Cross(p2, p) + Cross(n, p2) * height) * inverseSize;
        const NxVec3 qc = -((Cross(p1, p) + Cross(n, p1) * height) * inverseSize);
        const NxVec3 qa = -n - qb - qc;
        const NxReal sum = Dot(n, n) + Dot(qa, qa) + Dot(qb, qb) + Dot(qc, qc);
        if (sum == 0.0f)
            continue;
        const NxReal scale = error / sum * (1.0f / weight) * 2.0f;
        a.Predicted = a.Predicted - qa * a.InverseMass * scale;
        b.Predicted = b.Predicted - qb * b.InverseMass * scale;
        c.Predicted = c.Predicted - qc * c.InverseMass * scale;
        const NxVec3 push = n * (scale * wv);
        if (own)
            Particles[touch.Vertex].Predicted = Particles[touch.Vertex].Predicted - push;
        else
            Manager->Push(touch.Cloth, touch.Vertex, vertex - push);
    }
}
