// mass, centre of mass and inertia of solid shapes, added up over the shapes of an actor.
#pragma once

#include "NxMath.h"

struct NxInertiaTensor
{
    NxMat33 Tensor;         // 00: about the centre of mass
    NxVec3 CenterOfMass;    // 24
    NxReal Mass = 0.0f;     // 30

    NxInertiaTensor() = default;
    NxInertiaTensor(NxReal mass, const NxMat33& tensor, const NxVec3& centerOfMass)
        : Tensor(tensor), CenterOfMass(centerOfMass), Mass(mass)
    {
    }

    void SetZero();
    void SetDiagonal(NxReal mass, NxReal xx, NxReal yy, NxReal zz);
    // unit density, about the origin.
    void SetBox(const NxVec3& halfExtents);
    void SetBox(const NxVec3& halfExtents, const NxMat34* pose);
    void SetSphere(NxReal radius, const NxMat34* pose);
    // axis 0 to 2.
    void SetCylinder(int axis, NxReal radius, NxReal halfLength);

    void Rotate(const NxMat33& rotation);
    void Translate(const NxVec3& offset);
    void Transform(const NxMat34& pose);
    void Center();
    void Scale(NxReal scale);

    void Add(const NxInertiaTensor& other);
    void AddBox(NxReal density, const NxVec3& halfExtents, const NxMat34* pose);
    void AddSphere(NxReal density, NxReal radius, const NxMat34* pose);
    void AddCylinder(NxReal density, int axis, NxReal radius, NxReal halfLength, const NxMat34* pose);
};

// rotation * diagonal * transposed rotation.
NxMat33 NxRotateDiagonal(const NxMat33& rotation, const NxVec3& diagonal);
// eigenvalues and eigenvectors of a symmetric n by n matrix. false when it does not settle in 100 rounds.
// the eigenvalues replace the diagonal of matrix, vector i starts at vectors[i * n].
bool NxSolveEigen(int n, f64* matrix, f64* vectors);
// the principal inertia and axes of a tensor. without a solution the inertia is 1 and rotation is left alone.
bool NxDiagonalizeInertiaTensor(const NxMat33& tensor, NxVec3& diagonal, NxMat33& rotation);

NxReal NxComputeSphereMass(NxReal radius, NxReal density);
NxReal NxComputeSphereDensity(NxReal radius, NxReal mass);
NxReal NxComputeCylinderMass(NxReal radius, NxReal length, NxReal density);
NxReal NxComputeCylinderDensity(NxReal radius, NxReal length, NxReal mass);
NxReal NxComputeConeMass(NxReal radius, NxReal length, NxReal density);
NxReal NxComputeConeDensity(NxReal radius, NxReal length, NxReal mass);
// whole sizes for a box, half sizes for an ellipsoid. a flat side counts as one unit.
NxReal NxComputeBoxMass(const NxVec3& size, NxReal density);
NxReal NxComputeBoxDensity(const NxVec3& size, NxReal mass);
NxReal NxComputeEllipsoidMass(const NxVec3& size, NxReal density);
NxReal NxComputeEllipsoidDensity(const NxVec3& size, NxReal mass);
void NxComputeBoxInertiaTensor(NxVec3& inertia, NxReal mass, NxReal x, NxReal y, NxReal z);
void NxComputeSphereInertiaTensor(NxVec3& inertia, NxReal mass, NxReal radius, bool hollow);
