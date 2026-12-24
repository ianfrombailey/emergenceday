// the picture that stays on the screen while the machine is a server.
#include "EngineXdk.h"
#include "LaunchEngineLoop.h"
#include "UnFile.h"
#include "UnFileManager.h"
#include "UnOutputDevices.h"
#include "UnSceneRenderTargets.h"
#include "UnVertexFactory.h"

namespace {

const char SplashVertexShaderText[] = // 820f1110, both shaders are one text
    "struct VS_IN { float2 Pos : POSITION; float2 Tex : TEXCOORD0; };\n"
    "struct VS_OUT { float4 Position : POSITION; float2 TexCoord0 : TEXCOORD0; };\n"
    "VS_OUT main(VS_IN In)\n"
    "{\n"
    "    VS_OUT Out;\n"
    "    Out.Position = float4(In.Pos.x, In.Pos.y, 0.0, 1.0);\n"
    "    Out.TexCoord0 = In.Tex;\n"
    "    return Out;\n"
    "}\n";
const char SplashPixelShaderText[] =
    "sampler Texture : register(s0);\n"
    "struct PS_IN { float2 TexCoord0 : TEXCOORD0; };\n"
    "float4 main(PS_IN In) : COLOR0\n"
    "{\n"
    "    return pow(tex2D(Texture, In.TexCoord0), 2.2);\n"
    "}\n";

FBoundShaderStateRHIRef SplashState; // 82bfa52c to 82bfa534
FVertexDeclarationRHIRef SplashDeclaration;
FVertexShaderRHIRef SplashVertexShader;
FPixelShaderRHIRef SplashPixelShader;

struct FSplashVertex {
    FLOAT X, Y, U, V;
};

}

// 8249aed8: these shaders are there before the ones of the engine
void InitSplashScreen()
{
    const FVertexElement elements[] = {{0, 0, VET_Float2, VEU_Position, 0}, {0, 8, VET_Float2, VEU_TextureCoordinate, 0}};
    SplashDeclaration = RHICreateVertexDeclaration(elements, 2);
    TArray<BYTE> code;
    Xdk::CompileShader(SplashVertexShaderText, "vs.2.0", code);
    SplashVertexShader = new FRHIVertexShader(code);
    code.Empty();
    Xdk::CompileShader(SplashPixelShaderText, "ps.2.0", code);
    SplashPixelShader = new FRHIPixelShader(code);
    const DWORD strides[MaxVertexElementCount] = {sizeof(FSplashVertex)};
    SplashState = RHICreateBoundShaderState(SplashDeclaration, strides, SplashVertexShader, SplashPixelShader);
}

// 8249b038
void ShowServerSplashScreen()
{
    FArchive* const reader = GFileManager->CreateFileReader(TEXT("Splash\\SplashServer.bmp"), 0, GNull);
    if (!reader)
        return;
    TArray<BYTE> file;
    if (!appLoadFileToArray(file, reader))
        return;
    const TRefCountPtr<FRHITexture2D> picture = Xdk::CreatePicture(file.GetData(), file.Num());

    const FSplashVertex vertices[4] = {{-1.f, 1.f, 0.f, 0.f}, {1.f, 1.f, 1.f, 0.f}, {1.f, -1.f, 1.f, 1.f}, {-1.f, -1.f, 0.f, 1.f}};
    RHISetBoundShaderState(GDirect3DDevice, SplashState);
    RHISetSamplerState(GDirect3DDevice, SplashPixelShader, 0, TStaticSamplerState<SF_Bilinear>::GetRHI(), picture.Reference);
    RHISetRasterizerState(GDirect3DDevice, TStaticRasterizerState<>::GetRHI());
    RHISetDepthState(GDirect3DDevice, TStaticDepthState<0, CF_Always>::GetRHI());
    RHISetBlendState(GDirect3DDevice, TStaticBlendState<BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha>::GetRHI());
    RHIDrawPrimitiveUP(GDirect3DDevice, PT_QuadList, 1, vertices, sizeof(FSplashVertex));
    RHIPresent(1);
}
