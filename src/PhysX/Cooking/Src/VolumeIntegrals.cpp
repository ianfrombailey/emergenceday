#include "VolumeIntegrals.h"
#include "FusedMath.h"
#include "NxFoundation.h"

namespace
{
class VolumeIntegrator
{
public:
    VolumeIntegrator(const NxSimpleTriangleMesh& mesh, f64 density) : Mesh(mesh), Density(density) {}
    void Compute(NxIntegrals& integrals);

private:
    struct Face
    {
        f64 Normal[3];
        f64 w;
        u32 Vertices[3];
    };

    const NxReal* GetPoint(u32 vertex) const
    {
        return reinterpret_cast<const NxReal*>(static_cast<const u8*>(Mesh.points) + vertex * Mesh.pointStrideBytes);
    }
    Face GetFace(u32 index) const;
    void ComputeProjectionIntegrals(const Face& face);
    void ComputeFaceIntegrals(const Face& face);
    void GetCOMInertia(f64 mass, f64 (&tensor)[3][3]) const;
    NxVec3 GetCenter() const;
    void GetInertia(f64 (&tensor)[3][3]) const;

    NxSimpleTriangleMesh Mesh;
    f64 Density;
    // the axes of the projection, c is the longest of the normal.
    int A = 0, B = 0, C = 0;
    f64 P1, Pa, Pb, Paa, Pab, Pbb, Paaa, Paab, Pabb, Pbbb;
    f64 Fa, Fb, Fc, Faa, Fbb, Fcc, Faaa, Fbbb, Fccc, Faab, Fbbc, Fcca;
    f64 T0 = 0.0;
    f64 T1[3] = {};
    f64 T2[3] = {};
    f64 TP[3] = {};
};

// 829159c8
VolumeIntegrator::Face VolumeIntegrator::GetFace(u32 index) const
{
    Face face;
    const u8* triangle = static_cast<const u8*>(Mesh.triangles) + index * Mesh.triangleStrideBytes;
    const bool flip = Mesh.flags & NX_MF_FLIPNORMALS;
    for (u32 i = 0; i < 3; ++i)
    {
        const u32 from = flip && i ? 3 - i : i;
        face.Vertices[i] = Mesh.flags & NX_MF_16_BIT_INDICES ? reinterpret_cast<const u16*>(triangle)[from]
                                                             : reinterpret_cast<const u32*>(triangle)[from];
    }
    const NxReal* p0 = GetPoint(face.Vertices[0]);
    const NxReal* p1 = GetPoint(face.Vertices[1]);
    const NxReal* p2 = GetPoint(face.Vertices[2]);
    const NxVec3 edge1(p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]);
    const NxVec3 edge2(p2[0] - p1[0], p2[1] - p1[1], p2[2] - p1[2]);
    NxVec3 normal = FusedCross(edge1, edge2);
    const NxReal length = std::sqrt(FusedDot(normal.x, normal.x, normal.z, normal.z, normal.y, normal.y));
    if (length != 0.0f)
        normal *= 1.0f / length;
    face.Normal[0] = normal.x;
    face.Normal[1] = normal.y;
    face.Normal[2] = normal.z;
    face.w = -FusedDot(p0[0], normal.x, p0[2], normal.z, p0[1], normal.y);
    return face;
}

// 82915510
void VolumeIntegrator::ComputeProjectionIntegrals(const Face& face)
{
    P1 = Pa = Pb = Paa = Pab = Pbb = Paaa = Paab = Pabb = Pbbb = 0.0;
    for (int i = 0; i < 3; ++i)
    {
        const NxReal* p0 = GetPoint(face.Vertices[i]);
        const NxReal* p1 = GetPoint(face.Vertices[(i + 1) % 3]);
        const f64 a0 = p0[A], b0 = p0[B], a1 = p1[A], b1 = p1[B];
        const f64 da = a1 - a0, db = b1 - b0;
        const f64 a0_2 = a0 * a0, a0_3 = a0_2 * a0;
        const f64 b0_2 = b0 * b0, b0_3 = b0_2 * b0;
        const f64 a1_2 = a1 * a1, b1_2 = b1 * b1, b1_3 = b1_2 * b1;
        const f64 a2 = a1 * a0 * 2.0;

        const f64 c1 = a1 + a0;
        const f64 ca = std::fma(c1, a1, a0_2);
        const f64 caa = std::fma(ca, a1, a0_3);
        const f64 caaa = std::fma(a0_3, a0, caa * a1);
        const f64 cb = std::fma(b1 + b0, b1, b0_2);
        const f64 cbb = std::fma(cb, b1, b0_3);
        const f64 cbbb = std::fma(b0_3, b0, cbb * b1);
        const f64 cab = std::fma(a1_2, 3.0, a2) + a0_2;
        const f64 kab = std::fma(a0_2, 3.0, a2) + a1_2;
        const f64 caab = std::fma(a1_2 * a1, 4.0, cab * a0);
        const f64 kaab = std::fma(kab, a1, a0_3 * 4.0);
        const f64 cabb = std::fma(b1_3, 4.0, std::fma(b1_2 * b0, 3.0, b0_2 * b1 * 2.0)) + b0_3;
        const f64 kabb = std::fma(b0_3, 4.0, std::fma(b0_2 * b1, 3.0, b1_2 * b0 * 2.0)) + b1_3;

        P1 = std::fma(c1, db, P1);
        Pa = std::fma(ca, db, Pa);
        Paa = std::fma(caa, db, Paa);
        Paaa = std::fma(caaa, db, Paaa);
        Pb = std::fma(cb, da, Pb);
        Pbb = std::fma(cbb, da, Pbb);
        Pbbb = std::fma(cbbb, da, Pbbb);
        Pab = std::fma(std::fma(cab, b1, kab * b0), db, Pab);
        Paab = std::fma(std::fma(caab, b1, kaab * b0), db, Paab);
        Pabb = std::fma(std::fma(kabb, a0, cabb * a1), da, Pabb);
    }
    P1 *= 1.0 / 2.0;
    Pa *= 1.0 / 6.0;
    Paa *= 1.0 / 12.0;
    Paaa *= 1.0 / 20.0;
    Pb *= -1.0 / 6.0;
    Pbb *= -1.0 / 12.0;
    Pbbb *= -1.0 / 20.0;
    Pab *= 1.0 / 24.0;
    Paab *= 1.0 / 60.0;
    Pabb *= -1.0 / 60.0;
}

// 829157c0
void VolumeIntegrator::ComputeFaceIntegrals(const Face& face)
{
    ComputeProjectionIntegrals(face);
    const f64 w = face.w;
    const f64 nA = face.Normal[A];
    const f64 nB = face.Normal[B];
    const f64 k1 = 1.0 / face.Normal[C];
    const f64 k2 = k1 * k1;
    const f64 k3 = k2 * k1;

    const f64 nA2 = nA * nA, nB2 = nB * nB, nAB = nA * nB;
    const f64 linear = std::fma(nB, Pb, nA * Pa);
    const f64 square = std::fma(nA2, Paa, std::fma(nAB * Pab, 2.0, nB2 * Pbb));

    Fa = k1 * Pa;
    Fb = k1 * Pb;
    Fc = -((linear + P1 * w) * k2);
    Faa = k1 * Paa;
    Fbb = k1 * Pbb;
    Fcc = std::fma(nAB * Pab, 2.0, std::fma(nB2, Pbb, std::fma(std::fma(linear, 2.0, P1 * w), w, nA2 * Paa))) * k3;
    Faaa = k1 * Paaa;
    Fbbb = k1 * Pbbb;
    const f64 mixed = std::fma(nA2 * nB, Paab, nB2 * nA * Pabb);
    const f64 cubic = std::fma(std::fma(std::fma(linear, 3.0, P1 * w), w, square * 3.0), w, mixed * 3.0);
    Fccc = -(std::fma(nB2 * nB, Pbbb, std::fma(nA2 * nA, Paaa, cubic)) * (k3 * k1));
    Faab = k1 * Paab;
    Fbbc = -(std::fma(nB, Pbbb, std::fma(Pabb, nA, Pbb * w)) * k2);
    Fcca = std::fma(nAB * Paab, 2.0, std::fma(nA2, Paaa, std::fma(std::fma(std::fma(nB, Pab, nA * Paa), 2.0, Pa * w), w, nB2 * Pabb))) * k3;
}

NxVec3 VolumeIntegrator::GetCenter() const
{
    if (T0 == 0.0)
        return {};
    const f64 inverse = 1.0 / T0;
    return {static_cast<NxReal>(T1[0] * inverse), static_cast<NxReal>(T1[1] * inverse), static_cast<NxReal>(T1[2] * inverse)};
}

void VolumeIntegrator::GetInertia(f64 (&tensor)[3][3]) const
{
    tensor[0][0] = (T2[1] + T2[2]) * Density;
    tensor[1][1] = (T2[2] + T2[0]) * Density;
    tensor[2][2] = (T2[0] + T2[1]) * Density;
    tensor[0][1] = tensor[1][0] = -(TP[0] * Density);
    tensor[1][2] = tensor[2][1] = -(TP[1] * Density);
    tensor[2][0] = tensor[0][2] = -(TP[2] * Density);
}

// 82915380
void VolumeIntegrator::GetCOMInertia(f64 mass, f64 (&tensor)[3][3]) const
{
    const NxVec3 r = GetCenter();
    const NxReal xx = r.x * r.x, yy = r.y * r.y, zz = r.z * r.z;
    GetInertia(tensor);
    tensor[0][0] = std::fma(-static_cast<f64>(yy + zz), mass, tensor[0][0]);
    tensor[1][1] = std::fma(-static_cast<f64>(xx + zz), mass, tensor[1][1]);
    tensor[2][2] = std::fma(-static_cast<f64>(xx + yy), mass, tensor[2][2]);
    tensor[0][1] = tensor[1][0] = std::fma(static_cast<f64>(r.x) * r.y, mass, tensor[1][0]);
    tensor[1][2] = tensor[2][1] = std::fma(static_cast<f64>(r.y) * r.z, mass, tensor[2][1]);
    tensor[2][0] = tensor[0][2] = std::fma(static_cast<f64>(r.z) * r.x, mass, tensor[0][2]);
}

// 82915ac8
void VolumeIntegrator::Compute(NxIntegrals& integrals)
{
    for (u32 i = 0; i < Mesh.numTriangles; ++i)
    {
        const Face face = GetFace(i);
        const f64 x = std::fabs(face.Normal[0]);
        const f64 y = std::fabs(face.Normal[1]);
        const f64 z = std::fabs(face.Normal[2]);
        C = x > y && x > z ? 0 : y > z ? 1 : 2;
        A = (C + 1) % 3;
        B = (A + 1) % 3;
        ComputeFaceIntegrals(face);

        T0 = std::fma(A == 0 ? Fa : B == 0 ? Fb : Fc, face.Normal[0], T0);
        T1[A] = std::fma(face.Normal[A], Faa, T1[A]);
        T1[B] = std::fma(face.Normal[B], Fbb, T1[B]);
        T1[C] = std::fma(face.Normal[C], Fcc, T1[C]);
        T2[A] = std::fma(face.Normal[A], Faaa, T2[A]);
        T2[B] = std::fma(face.Normal[B], Fbbb, T2[B]);
        T2[C] = std::fma(face.Normal[C], Fccc, T2[C]);
        TP[A] = std::fma(face.Normal[A], Faab, TP[A]);
        TP[B] = std::fma(face.Normal[B], Fbbc, TP[B]);
        TP[C] = std::fma(face.Normal[C], Fcca, TP[C]);
    }
    for (int i = 0; i < 3; ++i)
    {
        T1[i] *= 1.0 / 2.0;
        T2[i] *= 1.0 / 3.0;
        TP[i] *= 1.0 / 2.0;
    }

    integrals.COM = GetCenter();
    integrals.mass = T0 * Density;
    GetInertia(integrals.inertiaTensor);
    GetCOMInertia(integrals.mass, integrals.COMInertiaTensor);
}
}

// 82915f70
bool NxComputeVolumeIntegrals(const NxSimpleTriangleMesh& mesh, NxReal density, NxIntegrals& integrals)
{
    if (!GNxAllocator)
        return false;
    VolumeIntegrator(mesh, density).Compute(integrals);
    return true;
}
