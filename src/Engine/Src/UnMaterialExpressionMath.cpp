// the material expressions that only calculate. the number of a piece of code depends on the order of the
// calls, so each call stands in a line of its own.
#include "UnMaterialCompiler.h"

constexpr FLOAT TWO_PI = 6.28318548f;

#define COMPILE_ONE_INPUT(Class, Input, Function, Message)                     \
    INT Class::Compile(FMaterialCompiler* compiler)                            \
    {                                                                          \
        if (!Input.Expression)                                                 \
            return compiler->Errorf(TEXT(Message));                            \
        return compiler->Function(CompileInput(Input, compiler));              \
    }

COMPILE_ONE_INPUT(UMaterialExpressionAbs, Input, Abs, "Missing Abs input")                       // 824b88b8
COMPILE_ONE_INPUT(UMaterialExpressionCeil, Input, Ceil, "Missing Ceil input")                    // 824b70a8
COMPILE_ONE_INPUT(UMaterialExpressionFloor, Input, Floor, "Missing Floor input")                 // 824b6ff0
COMPILE_ONE_INPUT(UMaterialExpressionFrac, Input, Frac, "Missing Frac input")                    // 824b7160
COMPILE_ONE_INPUT(UMaterialExpressionSquareRoot, Input, SquareRoot, "Missing square root input") // 824b83b0

#define COMPILE_TWO_INPUTS(Class, First, Second, Function, FirstMessage, SecondMessage) \
    INT Class::Compile(FMaterialCompiler* compiler)                            \
    {                                                                          \
        if (!First.Expression)                                                 \
            return compiler->Errorf(TEXT(FirstMessage));                       \
        if (!Second.Expression)                                                \
            return compiler->Errorf(TEXT(SecondMessage));                      \
        const INT first = CompileInput(First, compiler);                       \
        const INT second = CompileInput(Second, compiler);                     \
        return compiler->Function(first, second);                              \
    }

COMPILE_TWO_INPUTS(UMaterialExpressionAdd, A, B, Add, "Missing Add input A", "Missing Add input B")                     // 824b5800
COMPILE_TWO_INPUTS(UMaterialExpressionSubtract, A, B, Sub, "Missing Subtract input A", "Missing Subtract input B")      // 824b5bd0
COMPILE_TWO_INPUTS(UMaterialExpressionMultiply, A, B, Mul, "Missing Multiply input A", "Missing Multiply input B")      // 824b5978
COMPILE_TWO_INPUTS(UMaterialExpressionDivide, A, B, Div, "Missing Divide input A", "Missing Divide input B")            // 824b5af8
COMPILE_TWO_INPUTS(UMaterialExpressionDotProduct, A, B, Dot, "Missing DotProduct input A", "Missing DotProduct input B") // 824b6188
COMPILE_TWO_INPUTS(UMaterialExpressionCrossProduct, A, B, Cross, "Missing CrossProduct input A", "Missing CrossProduct input B") // 824b6260
COMPILE_TWO_INPUTS(UMaterialExpressionPower, Base, Exponent, Power, "Missing Power Base input", "Missing Power Exponent input") // 824b84c0
COMPILE_TWO_INPUTS(UMaterialExpressionAppendVector, A, B, AppendVector, "Missing AppendVector input A", "Missing AppendVector input B") // 824b6f18

INT UMaterialExpressionConstant::Compile(FMaterialCompiler* compiler) { return compiler->Constant(R); }               // 824b5df8
INT UMaterialExpressionConstant2Vector::Compile(FMaterialCompiler* compiler) { return compiler->Constant2(R, G); }    // 824b5e48
INT UMaterialExpressionConstant3Vector::Compile(FMaterialCompiler* compiler) { return compiler->Constant3(R, G, B); } // 824b5ea0
INT UMaterialExpressionConstant4Vector::Compile(FMaterialCompiler* compiler) { return compiler->Constant4(R, G, B, A); } // 824b5f00
INT UMaterialExpressionVectorParameter::Compile(FMaterialCompiler* compiler) { return compiler->VectorParameter(ParameterName, DefaultValue); } // 824b7c00
INT UMaterialExpressionScalarParameter::Compile(FMaterialCompiler* compiler) { return compiler->ScalarParameter(ParameterName, DefaultValue); } // 824b7c20
INT UMaterialExpressionTime::Compile(FMaterialCompiler* compiler) { return bIgnorePause ? compiler->RealTime() : compiler->GameTime(); } // 824b6418

// 824b6b28
INT UMaterialExpressionSine::Compile(FMaterialCompiler* compiler)
{
    if (!Input.Expression)
        return compiler->Errorf(TEXT("Missing Sine input"));
    INT angle;
    if (Period > 0.f) {
        const INT scale = compiler->Constant(TWO_PI / Period);
        const INT input = CompileInput(Input, compiler);
        angle = compiler->Mul(input, scale);
    } else
        angle = CompileInput(Input, compiler);
    return compiler->Sine(angle);
}

// 824b6c28: without a period it takes piece 0 as the scale, whatever that is
INT UMaterialExpressionCosine::Compile(FMaterialCompiler* compiler)
{
    if (!Input.Expression)
        return compiler->Errorf(TEXT("Missing Cosine input"));
    const INT scale = Period > 0.f ? compiler->Constant(TWO_PI / Period) : 0;
    const INT input = CompileInput(Input, compiler);
    const INT angle = compiler->Mul(input, scale);
    return compiler->Cosine(angle);
}

// 824b87e8
INT UMaterialExpressionOneMinus::Compile(FMaterialCompiler* compiler)
{
    if (!Input.Expression)
        return compiler->Errorf(TEXT("Missing 1-x input"));
    const INT input = CompileInput(Input, compiler);
    const INT one = compiler->Constant(1.f);
    return compiler->Sub(one, input);
}

// 824b7c40
INT UMaterialExpressionNormalize::Compile(FMaterialCompiler* compiler)
{
    if (!VectorInput.Expression)
        return compiler->Errorf(TEXT("Missing Normalize input"));
    const INT vector = CompileInput(VectorInput, compiler);
    const INT squared = compiler->Dot(vector, vector);
    const INT length = compiler->SquareRoot(squared);
    return compiler->Div(vector, length);
}

// 824b7b28
INT UMaterialExpressionDesaturation::Compile(FMaterialCompiler* compiler)
{
    if (!Input.Expression)
        return compiler->Errorf(TEXT("Missing Desaturation input"));
    const INT color = CompileInput(Input, compiler);
    const INT factors = compiler->Constant3(LuminanceFactors.R, LuminanceFactors.G, LuminanceFactors.B);
    const INT grey = compiler->Dot(color, factors);
    if (!Percent.Expression)
        return grey;
    const INT percent = CompileInput(Percent, compiler);
    return compiler->Lerp(color, grey, percent);
}

// 824b5f60
INT UMaterialExpressionClamp::Compile(FMaterialCompiler* compiler)
{
    if (!Input.Expression)
        return compiler->Errorf(TEXT("Missing Clamp input"));
    const INT input = CompileInput(Input, compiler);
    if (!Min.Expression && !Max.Expression)
        return input;
    if (!Min.Expression)
        return compiler->Min(input, CompileInput(Max, compiler));
    const INT min = CompileInput(Min, compiler);
    if (!Max.Expression)
        return compiler->Max(input, min);
    const INT max = CompileInput(Max, compiler);
    return compiler->Clamp(input, min, max);
}

// 824b5ca8
INT UMaterialExpressionLinearInterpolate::Compile(FMaterialCompiler* compiler)
{
    if (!A.Expression)
        return compiler->Errorf(TEXT("Missing LinearInterpolate input A"));
    if (!B.Expression)
        return compiler->Errorf(TEXT("Missing LinearInterpolate input B"));
    if (!Alpha.Expression)
        return compiler->Errorf(TEXT("Missing LinearInterpolate input Alpha"));
    const INT a = CompileInput(A, compiler);
    const INT b = CompileInput(B, compiler);
    const INT alpha = CompileInput(Alpha, compiler);
    return compiler->Lerp(a, b, alpha);
}

// 824b8598
INT UMaterialExpressionIf::Compile(FMaterialCompiler* compiler)
{
    if (!A.Expression)
        return compiler->Errorf(TEXT("Missing If A input"));
    if (!B.Expression)
        return compiler->Errorf(TEXT("Missing If B input"));
    if (!AGreaterThanB.Expression)
        return compiler->Errorf(TEXT("Missing If AGreaterThanB input"));
    if (!AEqualsB.Expression)
        return compiler->Errorf(TEXT("Missing If AEqualsB input"));
    if (!ALessThanB.Expression)
        return compiler->Errorf(TEXT("Missing If ALessThanB input"));
    const INT a = CompileInput(A, compiler);
    const INT b = CompileInput(B, compiler);
    if (compiler->GetType(a) != MCT_Float)
        return compiler->Errorf(TEXT("If input A must be of type float."));
    if (compiler->GetType(b) != MCT_Float)
        return compiler->Errorf(TEXT("If input B must be of type float."));
    const INT greater = CompileInput(AGreaterThanB, compiler);
    const INT equal = CompileInput(AEqualsB, compiler);
    const INT less = CompileInput(ALessThanB, compiler);
    return compiler->If(a, b, greater, equal, less);
}

// 824b6338
INT UMaterialExpressionComponentMask::Compile(FMaterialCompiler* compiler)
{
    if (!Input.Expression)
        return compiler->Errorf(TEXT("Missing ComponentMask input"));
    const INT input = CompileInput(Input, compiler);
    return compiler->ComponentMask(input, R, G, B, A);
}

// 824b8cc0
INT UMaterialExpressionTransform::Compile(FMaterialCompiler* compiler)
{
    if (!Input.Expression)
        return compiler->Errorf(TEXT("Missing Transform input vector"));
    const INT vector = CompileInput(Input, compiler);
    return compiler->TransformVector(TransformType, vector);
}
