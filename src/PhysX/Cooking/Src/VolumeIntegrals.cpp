#include "VolumeIntegrals.h"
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
    NxVec3 normal = edge1.Cross(edge2);
    normal.Normalize();
    face.Normal[0] = normal.x;
    face.Normal[1] = normal.y;
    face.Normal[2] = normal.z;
    face.w = -(p0[0] * normal.x + p0[1] * normal.y + p0[2] * normal.z);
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
        const f64 a0_2 = a0 * a0, a0_3 = a0_2 * a0, a0_4 = a0_3 * a0;
        const f64 b0_2 = b0 * b0, b0_3 = b0_2 * b0, b0_4 = b0_3 * b0;
        const f64 a1_2 = a1 * a1, a1_3 = a1_2 * a1;
        const f64 b1_2 = b1 * b1, b1_3 = b1_2 * b1;

        const f64 c1 = a1 + a0;
        const f64 ca = a1 * c1 + a0_2;
        const f64 caa = a1 * ca + a0_3;
        const f64 caaa = a1 * caa + a0_4;
        const f64 cb = b1 * (b1 + b0) + b0_2;
        const f64 cbb = b1 * cb + b0_3;
        const f64 cbbb = b1 * cbb + b0_4;
        const f64 cab = 3.0 * a1_2 + 2.0 * a1 * a0 + a0_2;
        const f64 kab = a1_2 + 2.0 * a1 * a0 + 3.0 * a0_2;
        const f64 caab = a0 * cab + 4.0 * a1_3;
        const f64 kaab = a1 * kab + 4.0 * a0_3;
        const f64 cabb = 4.0 * b1_3 + 3.0 * b1_2 * b0 + 2.0 * b1 * b0_2 + b0_3;
        const f64 kabb = b1_3 + 2.0 * b1_2 * b0 + 3.0 * b1 * b0_2 + 4.0 * b0_3;

        P1 += db * c1;
        Pa += db * ca;
        Paa += db * caa;
        Paaa += db * caaa;
        Pb += da * cb;
        Pbb += da * cbb;
        Pbbb += da * cbbb;
        Pab += db * (b1 * cab + b0 * kab);
        Paab += db * (b1 * caab + b0 * kaab);
        Pabb += da * (a1 * cabb + a0 * kabb);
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
    const f64 k4 = k3 * k1;

    Fa = k1 * Pa;
    Fb = k1 * Pb;
    Fc = -k2 * (nA * Pa + nB * Pb + w * P1);
    Faa = k1 * Paa;
    Fbb = k1 * Pbb;
    Fcc = k3 * (nA * nA * Paa + 2.0 * nA * nB * Pab + nB * nB * Pbb + w * (2.0 * (nA * Pa + nB * Pb) + w * P1));
    Faaa = k1 * Paaa;
    Fbbb = k1 * Pbbb;
    Fccc = -k4 * (nA * nA * nA * Paaa + 3.0 * nA * nA * nB * Paab + 3.0 * nA * nB * nB * Pabb + nB * nB * nB * Pbbb +
                  3.0 * w * (nA * nA * Paa + 2.0 * nA * nB * Pab + nB * nB * Pbb) + w * w * (3.0 * (nA * Pa + nB * Pb) + w * P1));
    Faab = k1 * Paab;
    Fbbc = -k2 * (nA * Pabb + nB * Pbbb + w * Pbb);
    Fcca = k3 * (nA * nA * Paaa + 2.0 * nA * nB * Paab + nB * nB * Pabb + w * (2.0 * (nA * Paa + nB * Pab) + w * Pa));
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
    NxVec3 r;
    if (T0 != 0.0)
        r = {static_cast<NxReal>(T1[0] / T0), static_cast<NxReal>(T1[1] / T0), static_cast<NxReal>(T1[2] / T0)};
    GetInertia(tensor);
    tensor[0][0] -= mass * (r.y * r.y + r.z * r.z);
    tensor[1][1] -= mass * (r.z * r.z + r.x * r.x);
    tensor[2][2] -= mass * (r.x * r.x + r.y * r.y);
    tensor[0][1] = tensor[1][0] = tensor[1][0] + mass * (r.x * r.y);
    tensor[1][2] = tensor[2][1] = tensor[2][1] + mass * (r.y * r.z);
    tensor[2][0] = tensor[0][2] = tensor[0][2] + mass * (r.z * r.x);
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

        T0 += face.Normal[0] * (A == 0 ? Fa : B == 0 ? Fb : Fc);
        T1[A] += face.Normal[A] * Faa;
        T1[B] += face.Normal[B] * Fbb;
        T1[C] += face.Normal[C] * Fcc;
        T2[A] += face.Normal[A] * Faaa;
        T2[B] += face.Normal[B] * Fbbb;
        T2[C] += face.Normal[C] * Fccc;
        TP[A] += face.Normal[A] * Faab;
        TP[B] += face.Normal[B] * Fbbc;
        TP[C] += face.Normal[C] * Fcca;
    }
    for (int i = 0; i < 3; ++i)
    {
        T1[i] *= 1.0 / 2.0;
        T2[i] *= 1.0 / 3.0;
        TP[i] *= 1.0 / 2.0;
    }

    integrals.COM = {};
    if (T0 != 0.0)
        integrals.COM = {static_cast<NxReal>(T1[0] / T0), static_cast<NxReal>(T1[1] / T0), static_cast<NxReal>(T1[2] / T0)};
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
