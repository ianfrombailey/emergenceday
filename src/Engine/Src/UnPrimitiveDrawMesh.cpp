// filled shapes that are built for one picture.
#include "UnMatrix.h"
#include "UnParticleRender.h"
#include "UnStaticMeshRender.h"

#include <cmath>
#include <cstring>

constexpr DOUBLE Pi = 3.14159265358979323846;

static BYTE PackUnit(FLOAT value)
{
    const FLOAT scaled = (value + 1.f) * 127.5f;
    if (!(scaled >= 0.f))
        return 0;
    return scaled >= 255.f ? 255 : static_cast<BYTE>(scaled);
}
FPackedNormal::FPackedNormal(const FVector& v) : X(PackUnit(v.X)), Y(PackUnit(v.Y)), Z(PackUnit(v.Z)) {}
FVector FPackedNormal::Unpack() const
{
    constexpr FLOAT scale = 1.f / 127.5f;
    return MakeVector(X * scale - 1.f, Y * scale - 1.f, Z * scale - 1.f);
}

// 8257c660
void FDynamicMeshVertexBuffer::InitRHI()
{
    const DWORD size = Vertices.Num() * sizeof(FDynamicMeshVertex);
    const FBufferRHIRef buffer = RHICreateVertexBuffer(size);
    SetBufferRHI(VertexBufferRHI, buffer.Reference);
    std::memcpy(RHILockVertexBuffer(buffer.Reference, 0, size), Vertices.GetData(), size);
    RHIUnlockBuffer(buffer.Reference);
}
// 8257c448
void FDynamicMeshIndexBuffer::InitRHI()
{
    const DWORD size = Indices.Num() * sizeof(INT);
    const FBufferRHIRef buffer = RHICreateIndexBuffer(sizeof(INT), size);
    SetBufferRHI(IndexBufferRHI, buffer.Reference);
    std::memcpy(RHILockIndexBuffer(buffer.Reference, 0, size), Indices.GetData(), size);
    RHIUnlockBuffer(buffer.Reference);
}
// 8257c788, 825143b0
FDynamicMeshVertexFactory::FDynamicMeshVertexFactory(const FDynamicMeshVertexBuffer* vertices)
{
    constexpr BYTE stride = sizeof(FDynamicMeshVertex);
    Data.Position = {vertices, 0x00, stride, VET_Float3};
    Data.TextureCoordinates[Data.NumTextureCoordinates++] = {vertices, 0x0c, stride, VET_Float2};
    for (BYTE i = 0; i < 3; i++)
        Data.TangentBasis[i] = {vertices, static_cast<BYTE>(0x14 + i * sizeof(FPackedNormal)), stride, VET_PackedNormal};
    UpdateRHI();
}

// 8257c9b8
FDynamicMeshBuilder::FDynamicMeshBuilder()
    : Indices(new TDynamicPrimitiveResource<FDynamicMeshIndexBuffer>), Vertices(new TDynamicPrimitiveResource<FDynamicMeshVertexBuffer>)
{
}
FDynamicMeshBuilder::~FDynamicMeshBuilder()
{
    delete Vertices;
    delete Indices;
}
void FDynamicMeshBuilder::AddTriangle(INT a, INT b, INT c)
{
    TArray<INT>& indices = Indices->Buffer.Indices;
    indices.AddItem(a);
    indices.AddItem(b);
    indices.AddItem(c);
}
static void SetTransform(FMeshElement& mesh, const FMatrix& localToWorld)
{
    mesh.LocalToWorld = localToWorld;
    mesh.WorldToLocal = MatrixInverse(localToWorld);
    mesh.PreviousLocalToWorld = localToWorld;
    mesh.ReverseCulling = MatrixDeterminant(localToWorld) < 0.f;
}
// 8257cad8
void FDynamicMeshBuilder::Draw(FPrimitiveDrawInterface* pdi, const FMatrix& localToWorld, const FMaterialInstance* material, BYTE depthPriority)
{
    if (Vertices->Buffer.Vertices.Num() <= 0 || Indices->Buffer.Indices.Num() <= 0)
        return;
    pdi->RegisterDynamicResource(Vertices);
    pdi->RegisterDynamicResource(Indices);
    auto* factory = new TDynamicPrimitiveResource<FDynamicMeshVertexFactory>(&Vertices->Buffer);
    pdi->RegisterDynamicResource(factory);

    FMeshElement mesh;
    mesh.IndexBuffer = &Indices->Buffer;
    mesh.VertexFactory = &factory->Buffer;
    mesh.MaterialInstance = material;
    SetTransform(mesh, localToWorld);
    mesh.NumPrimitives = Indices->Buffer.Indices.Num() / 3;
    mesh.MaxVertexIndex = Vertices->Buffer.Vertices.Num() - 1;
    mesh.DepthPriorityGroup = depthPriority;
    pdi->DrawMesh(mesh);
    Vertices = nullptr;
    Indices = nullptr;
}

static FMatrix ScaleRows(const FVector& scale, const FMatrix& m)
{
    FMatrix result = m;
    for (INT row = 0; row < 3; row++)
        for (INT column = 0; column < 4; column++)
            (&(&result.XPlane)[row].X)[column] *= (&scale.X)[row];
    return result;
}

// 823e7fa0
void DrawBox(FPrimitiveDrawInterface* pdi, const FMatrix& boxToWorld, const FVector& radii, const FMaterialInstance* material, BYTE depthPriority)
{
    static const FVector positions[] = {MakeVector(-1.f, -1.f, 1.f), MakeVector(-1.f, 1.f, 1.f), MakeVector(1.f, 1.f, 1.f),
                                        MakeVector(1.f, -1.f, 1.f)};
    static constexpr FLOAT uvs[][2] = {{0.f, 0.f}, {0.f, 1.f}, {1.f, 1.f}, {1.f, 0.f}};
    static const FRotator faces[] = {MakeRotator(0, 0, 0),      MakeRotator(0x4000, 0, 0),  MakeRotator(-0x4000, 0, 0),
                                     MakeRotator(0, 0, 0x4000), MakeRotator(0, 0, -0x4000), MakeRotator(0x8000, 0, 0)};
    FDynamicMeshBuilder builder;
    for (const FRotator& face : faces) {
        const FMatrix turn = MakeRotationMatrix(face);
        INT indices[4];
        for (INT i = 0; i < 4; i++) {
            FDynamicMeshVertex vertex;
            vertex.Position = TransformPoint(turn, positions[i]);
            vertex.U = uvs[i][0];
            vertex.V = uvs[i][1];
            vertex.TangentX = MatrixRow(turn, 0);
            vertex.TangentY = MatrixRow(turn, 1);
            vertex.TangentZ = MatrixRow(turn, 2);
            indices[i] = builder.AddVertex(vertex);
        }
        builder.AddTriangle(indices[0], indices[1], indices[2]);
        builder.AddTriangle(indices[0], indices[2], indices[3]);
    }
    builder.Draw(pdi, ScaleRows(radii, boxToWorld), material, depthPriority);
}

// turns an arc in the plane of y and z around z and joins the copies
static void AddTurnedArc(FDynamicMeshBuilder& builder, const FDynamicMeshVertex* arc, INT count)
{
    constexpr INT numSides = 16;
    for (INT side = 0; side <= numSides; side++) {
        const FLOAT fraction = side * (1.f / numSides);
        const FMatrix turn = MakeRotationMatrix(MakeRotator(0, static_cast<INT>(fraction * 65535.f), 0));
        for (INT i = 0; i < count; i++) {
            FDynamicMeshVertex vertex;
            vertex.Position = TransformPoint(turn, arc[i].Position);
            vertex.TangentX = TransformNormal(turn, arc[i].TangentX.Unpack());
            vertex.TangentY = TransformNormal(turn, arc[i].TangentY.Unpack());
            vertex.TangentZ = TransformNormal(turn, arc[i].TangentZ.Unpack());
            vertex.U = fraction;
            vertex.V = arc[i].V;
            builder.AddVertex(vertex);
        }
    }
    for (INT side = 0; side < numSides; side++) {
        const INT first = side * count, next = first + count;
        for (INT i = 0; i < count - 1; i++) {
            builder.AddTriangle(first + i, next + i, first + i + 1);
            builder.AddTriangle(next + i, next + i + 1, first + i + 1);
        }
    }
}

// 823e89b8
void DrawSphere(FPrimitiveDrawInterface* pdi, const FVector& center, const FVector& radii, const FMaterialInstance* material, BYTE depthPriority)
{
    constexpr INT numRings = 8;
    FDynamicMeshVertex arc[numRings + 1];
    for (INT i = 0; i <= numRings; i++) {
        const FLOAT fraction = i * (1.f / numRings);
        const DOUBLE angle = fraction * Pi;
        const FLOAT sine = static_cast<FLOAT>(std::sin(angle)), cosine = static_cast<FLOAT>(std::cos(angle));
        arc[i].Position = MakeVector(0.f, sine, cosine);
        arc[i].TangentX = MakeVector(1.f, 0.f, 0.f);
        arc[i].TangentY = MakeVector(0.f, -cosine, sine);
        arc[i].TangentZ = arc[i].Position;
        arc[i].V = fraction;
    }
    FDynamicMeshBuilder builder;
    AddTurnedArc(builder, arc, numRings + 1);
    FMatrix toWorld = ScaleRows(radii, MatrixIdentity);
    MatrixRow(toWorld, 3) = center;
    builder.Draw(pdi, toWorld, material, depthPriority);
}

// 8259d640: the vectors at the vertices are as long as the radius before they are packed, as in the original
void DrawSphyl(const FKSphylElem& shape, FPrimitiveDrawInterface* pdi, const FMatrix& toWorld, FLOAT scale, const FMaterialInstance* material)
{
    constexpr INT numRings = 8;
    constexpr INT count = numRings + 2; // the ring in the middle is there for both ends
    FDynamicMeshVertex arc[count];
    for (INT i = 0; i < count; i++) {
        const UBOOL top = i <= numRings / 2;
        const FLOAT offset = static_cast<FLOAT>(shape.Length * scale * (top ? 0.5 : -0.5));
        const DOUBLE angle = (top ? i : i - 1) * (1.f / numRings) * Pi;
        const FLOAT y = static_cast<FLOAT>(std::sin(angle)) * shape.Radius * scale;
        const FLOAT z = static_cast<FLOAT>(std::cos(angle)) * shape.Radius * scale;
        arc[i].Position = MakeVector(0.f, y, z + offset);
        arc[i].TangentX = MakeVector(1.f, 0.f, 0.f);
        arc[i].TangentY = MakeVector(0.f, -z, y);
        arc[i].TangentZ = MakeVector(0.f, y, z);
        arc[i].V = i * (1.f / 9.f);
    }
    FDynamicMeshBuilder builder;
    AddTurnedArc(builder, arc, count);
    builder.Draw(pdi, toWorld, material, 1);
}

static FLOAT ClampAngle(FLOAT angle)
{
    constexpr FLOAT smallest = 0.01f, largest = static_cast<FLOAT>(Pi - 0.01);
    if (!(angle >= smallest))
        return smallest;
    return angle < largest ? angle : largest;
}
// 823e9570
void DrawCone(FPrimitiveDrawInterface* pdi, const FMatrix& coneToWorld, FLOAT angle1, FLOAT angle2, const FColor& sideLineColor,
              const FMaterialInstance* material, BYTE depthPriority)
{
    constexpr INT numSides = 40;
    const FLOAT sinX = static_cast<FLOAT>(std::sin(ClampAngle(angle1) * 0.5f));
    const FLOAT sinY = static_cast<FLOAT>(std::sin(ClampAngle(angle2) * 0.5f));
    const FLOAT sinSquaredX = sinX * sinX, sinSquaredY = sinY * sinY;
    FVector rim[numSides]; // on a unit sphere around the tip
    for (INT i = 0; i < numSides; i++) {
        const DOUBLE angle = i * 0.025f * (2.0 * Pi);
        const FLOAT phi = static_cast<FLOAT>(std::atan2(std::sin(angle) * sinY, std::cos(angle) * sinX));
        const FLOAT sine = static_cast<FLOAT>(std::sin(phi)), cosine = static_cast<FLOAT>(std::cos(phi));
        const FLOAT rSquared = sinSquaredY * sinSquaredX / (cosine * cosine * sinSquaredY + sine * sine * sinSquaredX);
        const FLOAT r = std::sqrt(rSquared), s = std::sqrt(1.f - rSquared);
        rim[i] = MakeVector(1.f - 2.f * rSquared, r * cosine * s * 2.f, r * sine * s * 2.f);
    }

    FDynamicMeshBuilder builder;
    for (INT i = 0; i < numSides; i++) {
        const INT next = (i + 1) % numSides;
        const FVector normal = Cross(rim[next], rim[i]);
        FDynamicMeshVertex vertex; // the tip, then the two on the rim
        vertex.TangentX = Cross(normal, rim[i]);
        vertex.TangentY = rim[i];
        vertex.TangentZ = normal;
        vertex.V = i * 0.025f;
        const INT first = builder.AddVertex(vertex);
        vertex.Position = rim[i];
        vertex.U = 1.f;
        builder.AddVertex(vertex);
        vertex.Position = rim[next];
        vertex.V = next * 0.025f;
        builder.AddVertex(vertex);
        builder.AddTriangle(first, first + 1, first + 2);
    }
    builder.Draw(pdi, coneToWorld, material, depthPriority);

    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(coneToWorld.WPlane, TransformPoint(coneToWorld, rim[i * numSides / 4]), MakeLinearColor(sideLineColor), depthPriority);
}

// the other lengths give the vector back as it is or a null vector
static FVector SafeUnit(const FVector& v)
{
    const FLOAT lengthSquared = v.X * v.X + v.Y * v.Y + v.Z * v.Z;
    if (lengthSquared == 1.f)
        return v;
    if (!(lengthSquared >= 1.e-8f))
        return MakeVector(0.f, 0.f, 0.f);
    return v * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(lengthSquared)));
}

// 8259cc48
static void DrawWireSphere(const FKSphereElem& shape, FPrimitiveDrawInterface* pdi, const FMatrix& toWorld, FLOAT scale, const FColor& color)
{
    const FVector center = toWorld.WPlane, x = toWorld.XPlane, y = toWorld.YPlane, z = toWorld.ZPlane;
    const FLOAT radius = shape.Radius * scale;
    DrawWireCircle(pdi, center, x, y, color, radius, 16, 1);
    DrawWireCircle(pdi, center, x, z, color, radius, 16, 1);
    DrawWireCircle(pdi, center, y, z, color, radius, 16, 1);
}
// 8259cd50
static void DrawWireBox(const FKBoxElem& shape, FPrimitiveDrawInterface* pdi, const FMatrix& toWorld, FLOAT scale, const FColor& color)
{
    const FVector high = MakeVector(shape.X * scale * 0.5f, shape.Y * scale * 0.5f, shape.Z * scale * 0.5f);
    const FVector sides[] = {high, high * -1.f};
    const auto line = [&](const FVector& start, const FVector& end) {
        pdi->DrawLine(TransformPoint(toWorld, start), TransformPoint(toWorld, end), MakeLinearColor(color), 1);
    };
    for (const FVector& a : sides)
        for (const FVector& b : sides) {
            line(MakeVector(a.X, b.Y, high.Z), MakeVector(a.X, b.Y, -high.Z));
            line(MakeVector(high.X, a.Y, b.Z), MakeVector(-high.X, a.Y, b.Z));
            line(MakeVector(b.X, high.Y, a.Z), MakeVector(b.X, -high.Y, a.Z));
        }
}
// 8259d0d8
static void DrawHalfCircle(FPrimitiveDrawInterface* pdi, const FVector& base, const FVector& x, const FVector& y, const FColor& color, FLOAT radius)
{
    constexpr INT numSides = 8;
    FVector last = base + x * radius;
    for (INT i = 1; i <= numSides; i++) {
        const DOUBLE angle = i * static_cast<FLOAT>(Pi / numSides);
        const FVector next = base + (x * static_cast<FLOAT>(std::cos(angle)) + y * static_cast<FLOAT>(std::sin(angle))) * radius;
        pdi->DrawLine(last, next, MakeLinearColor(color), 1);
        last = next;
    }
}
// 8259d258
static void DrawWireSphyl(const FKSphylElem& shape, FPrimitiveDrawInterface* pdi, const FMatrix& toWorld, FLOAT scale, const FColor& color)
{
    const FVector center = toWorld.WPlane, x = toWorld.XPlane, y = toWorld.YPlane, z = toWorld.ZPlane;
    const FLOAT half = shape.Length * scale * 0.5f, radius = shape.Radius * scale;
    const FVector top = center + z * half, bottom = center - z * half;
    DrawWireCircle(pdi, top, x, y, color, radius, 16, 1);
    DrawWireCircle(pdi, bottom, x, y, color, radius, 16, 1);
    DrawHalfCircle(pdi, top, y, z, color, radius);
    DrawHalfCircle(pdi, top, x, z, color, radius);
    DrawHalfCircle(pdi, bottom, y, z * -1.f, color, radius);
    DrawHalfCircle(pdi, bottom, x, z * -1.f, color, radius);
    for (const FVector& side : {x * radius, x * -radius, y * radius, y * -radius})
        pdi->DrawLine(top + side, bottom + side, MakeLinearColor(color), 1);
}

// 8259e108: the other sides of the triangles lie inside of a face
static UBOOL IsHullEdge(const FVector& side, const FKConvexElem& hull)
{
    const FVector direction = SafeUnit(side);
    for (INT i = 0; i < hull.EdgeDirections.Num(); i++) {
        const FVector& edge = hull.EdgeDirections(i);
        const FLOAT along = direction.X * edge.X + direction.Y * edge.Y + direction.Z * edge.Z;
        if (std::fabs(1.f - std::fabs(along)) < 0.01f)
            return 1;
    }
    return 0;
}
// 8259e210
static void DrawWireConvex(const FKConvexElem& hull, FPrimitiveDrawInterface* pdi, const FMatrix& parentToWorld, const FVector& scale,
                           const FColor& color)
{
    const FMatrix toWorld = ScaleRows(scale, parentToWorld);
    TArray<FVector> points;
    for (INT i = 0; i < hull.VertexData.Num(); i++)
        points.AddItem(TransformPoint(toWorld, hull.VertexData(i)));
    for (INT i = 0; i < hull.FaceTriData.Num() / 3; i++)
        for (INT k = 0; k < 3; k++) {
            const INT a = hull.FaceTriData(i * 3 + k), b = hull.FaceTriData(i * 3 + (k + 1) % 3);
            if (IsHullEdge(hull.VertexData(a) - hull.VertexData(b), hull))
                pdi->DrawLine(points(a), points(b), MakeLinearColor(color), 1);
        }
}
// 8259e6e0
void AddSolidConvex(const FKConvexElem& hull, TArray<FDynamicMeshVertex>& vertices, TArray<INT>& indices)
{
    for (INT i = 0; i < hull.FaceTriData.Num() / 3; i++) {
        const INT* corners = &hull.FaceTriData(i * 3);
        const FVector& v1 = hull.VertexData(corners[1]);
        const FVector side = v1 - hull.VertexData(corners[0]);
        const FVector normal = Cross(hull.VertexData(corners[2]) - v1, side);
        FDynamicMeshVertex vertex;
        vertex.TangentX = SafeUnit(side);
        vertex.TangentY = SafeUnit(Cross(normal, side));
        vertex.TangentZ = SafeUnit(normal);
        for (INT k = 0; k < 3; k++) {
            vertex.Position = hull.VertexData(corners[k]);
            indices.AddItem(vertices.AddItem(vertex));
        }
    }
}

// 82bc1bf0
static const DWORD HullColors[32] = {0xff14e240, 0xffd21500, 0xff4864e0, 0xff0e9900, 0xffba00ba, 0xff3600af, 0xff19cc00, 0xff0fbd93, 0xff17a500, 0xff1ace78, 0xff1ca3b0, 0xff1d00bc, 0xff820032, 0xff1f00a3, 0xff9300be, 0xff01006d, 0xff027ecb, 0xff03003a, 0xff045cda, 0xff059700, 0xff12dd00, 0xff060083, 0xff07a3b0, 0xff080097, 0xff6600d8, 0xff0a00ab, 0xff0b7000, 0xff0ca7ac, 0xff0dbd00, 0xff109b00, 0xffb2a100, 0xff13197e};

static FKConvexGeomRenderInfo* CreateConvexRenderInfo(const FKAggregateGeom& shapes)
{
    auto* info = new FKConvexGeomRenderInfo{new FDynamicMeshVertexBuffer, new FDynamicMeshIndexBuffer, nullptr};
    for (INT i = 0; i < shapes.ConvexElems.Num(); i++)
        AddSolidConvex(shapes.ConvexElems(i), info->Vertices->Vertices, info->Indices->Indices);
    info->Vertices->Init();
    info->Indices->Init();
    info->VertexFactory = new FDynamicMeshVertexFactory(info->Vertices);
    info->VertexFactory->Init();
    return info;
}
// only the place of a shape is scaled by all three factors
static FMatrix ShapeToWorld(const FMatrix& shape, const FVector& scale, const FMatrix& parentToWorld)
{
    FMatrix m = shape;
    m.WPlane.X *= scale.X;
    m.WPlane.Y *= scale.Y;
    m.WPlane.Z *= scale.Z;
    return m * parentToWorld;
}
// 8259ecd0: the filled spheres and boxes leave the scale of their size out, as in the original
void DrawAggregateGeom(FKAggregateGeom& shapes, FPrimitiveDrawInterface* pdi, const FMatrix& parentToWorld, const FVector& scale,
                       const FColor& color, const FMaterialInstance* material, UBOOL colorHulls, UBOOL solid)
{
    if (std::fabs(scale.X - scale.Y) < KINDA_SMALL_NUMBER && std::fabs(scale.Y - scale.Z) < KINDA_SMALL_NUMBER) {
        for (INT i = 0; i < shapes.SphereElems.Num(); i++) {
            const FKSphereElem& shape = shapes.SphereElems(i);
            const FMatrix toWorld = ShapeToWorld(shape.TM, scale, parentToWorld);
            if (solid)
                DrawSphere(pdi, toWorld.WPlane, MakeVector(shape.Radius, shape.Radius, shape.Radius), material, 1);
            else
                DrawWireSphere(shape, pdi, toWorld, scale.X, color);
        }
        for (INT i = 0; i < shapes.BoxElems.Num(); i++) {
            const FKBoxElem& shape = shapes.BoxElems(i);
            const FMatrix toWorld = ShapeToWorld(shape.TM, scale, parentToWorld);
            if (solid)
                DrawBox(pdi, toWorld, MakeVector(shape.X * 0.5f, shape.Y * 0.5f, shape.Z * 0.5f), material, 1);
            else
                DrawWireBox(shape, pdi, toWorld, scale.X, color);
        }
        for (INT i = 0; i < shapes.SphylElems.Num(); i++) {
            const FKSphylElem& shape = shapes.SphylElems(i);
            const FMatrix toWorld = ShapeToWorld(shape.TM, scale, parentToWorld);
            if (solid)
                DrawSphyl(shape, pdi, toWorld, scale.X, material);
            else
                DrawWireSphyl(shape, pdi, toWorld, scale.X, color);
        }
    }
    if (shapes.ConvexElems.Num() <= 0)
        return;
    if (!solid) {
        for (INT i = 0; i < shapes.ConvexElems.Num(); i++) {
            FColor hullColor = color;
            if (colorHulls) {
                const DWORD argb = HullColors[i % 32];
                hullColor.R = static_cast<BYTE>(argb >> 16);
                hullColor.G = static_cast<BYTE>(argb >> 8);
                hullColor.B = static_cast<BYTE>(argb);
                hullColor.A = static_cast<BYTE>(argb >> 24);
            }
            DrawWireConvex(shapes.ConvexElems(i), pdi, parentToWorld, scale, hullColor);
        }
        return;
    }
    if (!shapes.RenderInfo)
        shapes.RenderInfo = CreateConvexRenderInfo(shapes);
    const auto* info = static_cast<const FKConvexGeomRenderInfo*>(shapes.RenderInfo);
    FMeshElement mesh;
    mesh.IndexBuffer = info->Indices;
    mesh.VertexFactory = info->VertexFactory;
    mesh.MaterialInstance = material;
    SetTransform(mesh, ScaleRows(scale, parentToWorld));
    mesh.NumPrimitives = info->Indices->Indices.Num() / 3;
    mesh.MaxVertexIndex = info->Vertices->Vertices.Num() - 1;
    mesh.DepthPriorityGroup = 1;
    pdi->DrawMesh(mesh);
}
