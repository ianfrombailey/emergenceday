#include "NxInertia.h"

namespace
{
constexpr NxReal Pi = 3.14159265f;
constexpr NxReal SphereVolume = 4.1887903f;     // 4/3 pi
constexpr NxReal ConeVolume = 1.0471976f;       // 1/3 pi

NxMat33 Skew(const NxVec3& v)
{
    NxMat33 result;
    result.SetColumn(0, {0.0f, v.z, -v.y});
    result.SetColumn(1, {-v.z, 0.0f, v.x});
    result.SetColumn(2, {v.y, -v.x, 0.0f});
    return result;
}

void Accumulate(NxMat33& target, const NxMat33& value)
{
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column)
            target.m[row][column] += value.m[row][column];
}
}

// 82957108
void NxInertiaTensor::SetZero()
{
    SetDiagonal(0.0f, 0.0f, 0.0f, 0.0f);
}

void NxInertiaTensor::SetDiagonal(NxReal mass, NxReal xx, NxReal yy, NxReal zz)
{
    Tensor = Tensor * 0.0f;
    Tensor.SetColumn(0, {xx, 0.0f, 0.0f});
    Tensor.SetColumn(1, {0.0f, yy, 0.0f});
    Tensor.SetColumn(2, {0.0f, 0.0f, zz});
    CenterOfMass = {};
    Mass = mass;
}

// 82956880: a flat side counts as one unit in the mass.
void NxInertiaTensor::SetBox(const NxVec3& halfExtents)
{
    NxReal volume = 1.0f;
    if (halfExtents.x != 0.0f)
        volume = halfExtents.x;
    if (halfExtents.y != 0.0f)
        volume *= halfExtents.y;
    if (halfExtents.z != 0.0f)
        volume *= halfExtents.z;
    const NxReal mass = volume * 8.0f;
    const NxReal third = mass * 0.333333343f;
    const NxReal xx = halfExtents.x * halfExtents.x;
    const NxReal yy = halfExtents.y * halfExtents.y;
    const NxReal zz = halfExtents.z * halfExtents.z;
    SetDiagonal(mass, (zz + yy) * third, (zz + xx) * third, (yy + xx) * third);
}

// 82956d40
void NxInertiaTensor::SetBox(const NxVec3& halfExtents, const NxMat34* pose)
{
    SetBox(halfExtents);
    if (pose)
        Transform(*pose);
}

// 82956f68
void NxInertiaTensor::SetSphere(NxReal radius, const NxMat34* pose)
{
    const NxReal mass = radius * radius * radius * SphereVolume;
    const NxReal moment = mass * radius * radius * 0.4f;
    SetDiagonal(mass, moment, moment, moment);
    if (pose)
        Transform(*pose);
}

// 82957020
void NxInertiaTensor::SetCylinder(int axis, NxReal radius, NxReal halfLength)
{
    const NxReal mass = halfLength * 2.0f * radius * radius * Pi;
    const NxReal along = mass * radius * radius * 0.5f;
    const NxReal across = (radius * radius * 3.0f + halfLength * halfLength * 4.0f) * mass * 0.083333336f;
    if (axis < 1)
        SetDiagonal(mass, along, across, across);
    else if (axis == 1)
        SetDiagonal(mass, across, along, across);
    else
        SetDiagonal(mass, across, across, along);
}

// 82956948
void NxInertiaTensor::Rotate(const NxMat33& rotation)
{
    Tensor = rotation * Tensor * rotation.Transposed();
    CenterOfMass = rotation.Multiply(CenterOfMass);
}

// 82956ad0
void NxInertiaTensor::Translate(const NxVec3& offset)
{
    if (!(offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f))
        return;
    const NxMat33 before = Skew(CenterOfMass);
    const NxVec3 moved = CenterOfMass + offset;
    NxMat33 change = before * before;
    if (moved.x != 0.0f || moved.y != 0.0f || moved.z != 0.0f)
    {
        const NxMat33 after = Skew(moved);
        change = change - after * after;
    }
    Accumulate(Tensor, change * Mass);
    CenterOfMass += offset;
}

// 82956cf8
void NxInertiaTensor::Transform(const NxMat34& pose)
{
    Rotate(pose.M);
    Translate(pose.t);
}

// 82956f20
void NxInertiaTensor::Center()
{
    Translate(-CenterOfMass);
}

// 82956d98
void NxInertiaTensor::Scale(NxReal scale)
{
    Tensor = Tensor * scale;
    Mass *= scale;
}

// 82956e18
void NxInertiaTensor::Add(const NxInertiaTensor& other)
{
    const NxReal mass = Mass + other.Mass;
    CenterOfMass = (CenterOfMass * Mass + other.CenterOfMass * other.Mass) * (1.0f / mass);
    Mass = mass;
    Accumulate(Tensor, other.Tensor);
}

// 82957158
void NxInertiaTensor::AddBox(NxReal density, const NxVec3& halfExtents, const NxMat34* pose)
{
    NxInertiaTensor part;
    part.SetBox(halfExtents, pose);
    if (density != 1.0f)
        part.Scale(density);
    Add(part);
}

// 82957258
void NxInertiaTensor::AddSphere(NxReal density, NxReal radius, const NxMat34* pose)
{
    NxInertiaTensor part;
    part.SetSphere(radius, pose);
    if (density != 1.0f)
        part.Scale(density);
    Add(part);
}

// 82957330
void NxInertiaTensor::AddCylinder(NxReal density, int axis, NxReal radius, NxReal halfLength, const NxMat34* pose)
{
    NxInertiaTensor part;
    part.SetCylinder(axis, radius, halfLength);
    if (pose)
        part.Transform(*pose);
    if (density != 1.0f)
        part.Scale(density);
    Add(part);
}

// 829565a8
NxReal NxComputeSphereMass(NxReal radius, NxReal density)
{
    return radius * radius * radius * density * SphereVolume;
}

// 829565c8
NxReal NxComputeSphereDensity(NxReal radius, NxReal mass)
{
    return mass / (radius * radius * radius * SphereVolume);
}

// 82956728
NxReal NxComputeCylinderMass(NxReal radius, NxReal length, NxReal density)
{
    return length * 2.0f * radius * radius * density * Pi;
}

// 82956750
NxReal NxComputeCylinderDensity(NxReal radius, NxReal length, NxReal mass)
{
    return mass / (length * 2.0f * radius * radius * Pi);
}

// 82956778
NxReal NxComputeConeMass(NxReal radius, NxReal length, NxReal density)
{
    return std::fabs(length) * radius * radius * density * ConeVolume;
}

// 82956798
NxReal NxComputeConeDensity(NxReal radius, NxReal length, NxReal mass)
{
    return mass / (std::fabs(length) * radius * radius * ConeVolume);
}

// 829131c0
NxMat33 NxRotateDiagonal(const NxMat33& rotation, const NxVec3& diagonal)
{
    NxMat33 scaled;
    scaled.SetColumn(0, rotation.GetColumn(0) * diagonal.x);
    scaled.SetColumn(1, rotation.GetColumn(1) * diagonal.y);
    scaled.SetColumn(2, rotation.GetColumn(2) * diagonal.z);
    return scaled * rotation.Transposed();
}

// 82912480: jacobi rotations over the part right of the diagonal.
bool NxSolveEigen(int n, f64* matrix, f64* vectors)
{
    constexpr int maxRounds = 100;
    constexpr f64 smallest = 1e-20f;
    constexpr f64 tolerance = 9.999999949504854e-13;
    const auto a = [&](int row, int column) -> f64& { return matrix[row * n + column]; };
    const auto offDiagonal = [&] {
        f64 sum = 0.0;
        for (int row = 0; row < n; ++row)
            for (int column = row + 1; column < n; ++column)
                sum += a(row, column) * a(row, column);
        return sum;
    };
    f64 diagonal = 0.0;
    for (int row = 0; row < n; ++row)
    {
        for (int column = 0; column < n; ++column)
            vectors[row * n + column] = row == column ? 1.0 : 0.0;
        diagonal += a(row, row) * a(row, row);
    }
    const f64 limit = (diagonal * 0.5 + offDiagonal()) * tolerance;

    for (int round = 0; round < maxRounds; ++round)
    {
        if (offDiagonal() < limit)
            return true;
        for (int p = 0; p < n - 1; ++p)
        {
            for (int q = p + 1; q < n; ++q)
            {
                const f64 off = a(p, q);
                if (std::fabs(off) < smallest)
                    continue;
                const f64 theta = (a(q, q) - a(p, p)) / (off * 2.0);
                const f64 root = std::sqrt(theta * theta + 1.0);
                const f64 t = 1.0 / (theta < 0.0 ? theta - root : theta + root);
                const f64 c = 1.0 / std::sqrt(t * t + 1.0);
                const f64 s = c * t;
                a(p, p) -= off * t;
                a(q, q) += off * t;
                a(p, q) = 0.0;
                const auto rotate = [c, s](f64& x, f64& y) {
                    const f64 oldX = x;
                    x = oldX * c - y * s;
                    y = y * c + oldX * s;
                };
                for (int i = 0; i < p; ++i)
                    rotate(a(i, p), a(i, q));
                for (int i = p + 1; i < q; ++i)
                    rotate(a(p, i), a(i, q));
                for (int i = q + 1; i < n; ++i)
                    rotate(a(p, i), a(q, i));
                for (int i = 0; i < n; ++i)
                    rotate(vectors[p * n + i], vectors[q * n + i]);
            }
        }
    }
    return false;
}

// 82912d80
bool NxDiagonalizeInertiaTensor(const NxMat33& tensor, NxVec3& diagonal, NxMat33& rotation)
{
    f64 matrix[9];
    f64 vectors[9];
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column)
            matrix[row * 3 + column] = tensor.m[column][row];
    if (!NxSolveEigen(3, matrix, vectors))
    {
        diagonal = {1.0f, 1.0f, 1.0f};
        return false;
    }
    diagonal = {static_cast<NxReal>(matrix[0]), static_cast<NxReal>(matrix[4]), static_cast<NxReal>(matrix[8])};
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column)
            rotation.m[row][column] = static_cast<NxReal>(vectors[column * 3 + row]);
    return true;
}

namespace
{
NxReal SizeProduct(const NxVec3& size)
{
    NxReal product = size.x != 0.0f ? size.x : 1.0f;
    if (size.y != 0.0f)
        product *= size.y;
    if (size.z != 0.0f)
        product *= size.z;
    return product;
}
}

// 829565e8
NxReal NxComputeBoxMass(const NxVec3& size, NxReal density) { return SizeProduct(size) * density; }
// 82956630
NxReal NxComputeBoxDensity(const NxVec3& size, NxReal mass) { return mass / SizeProduct(size); }
// 82956678
NxReal NxComputeEllipsoidMass(const NxVec3& size, NxReal density) { return SizeProduct(size) * density * SphereVolume; }
// 829566d0
NxReal NxComputeEllipsoidDensity(const NxVec3& size, NxReal mass) { return mass / (SizeProduct(size) * SphereVolume); }

// 829567b8
void NxComputeBoxInertiaTensor(NxVec3& inertia, NxReal mass, NxReal x, NxReal y, NxReal z)
{
    const NxReal scale = mass * 0.0833333358f;
    inertia = {(z * z + y * y) * scale, (x * x + z * z) * scale, (x * x + y * y) * scale};
}

// 829567f8
void NxComputeSphereInertiaTensor(NxVec3& inertia, NxReal mass, NxReal radius, bool hollow)
{
    const NxReal moment = mass * radius * radius * (hollow ? 0.666666687f : 0.4f);
    inertia = {moment, moment, moment};
}
