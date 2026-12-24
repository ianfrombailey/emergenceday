// the event of a mover makes the matinee that opens and closes it.
#include "UnClass.h"
#include "UnMisc.h"
#include "UnParticle.h"

template <class T>
static T* NewObjectInside(UObject* outer)
{
    return static_cast<T*>(UObject::StaticConstructObject(T::StaticClass(), outer, NAME_None, RF_Transactional));
}

// 82357340
void USeqEvent_Mover::OnCreated()
{
    constexpr INT MatineeDistance = 250;
    constexpr INT VariableDistance = 200;
    constexpr INT VariableSpacing = 50;
    // an output of the event and the input of the matinee that it starts
    struct FStart {
        INT Output;
        INT Input;
    };
    constexpr FStart Starts[] = {{0, 0}, {2, 1}, {3, 4}};

    Super::OnCreated();
    if (OutputLinks.Num() < 4)
        return;

    USequence* const sequence = static_cast<USequence*>(Outer);
    USeqAct_Interp* const matinee = NewObjectInside<USeqAct_Interp>(sequence);
    matinee->ParentSequence = sequence;
    matinee->ObjPosX = ObjPosX + MatineeDistance;
    matinee->ObjPosY = ObjPosY;
    sequence->SequenceObjects.AddItem(matinee);
    matinee->OnCreated();
    matinee->Modify(0);
    if (matinee->InputLinks.Num() < 5)
        return;
    for (const FStart& start : Starts)
        OutputLinks(start.Output).Links.AddItem({matinee, start.Input});

    UInterpData* const data = Originator ? matinee->FindInterpDataFromVariable() : nullptr;
    if (!data)
        return;
    UInterpGroup* const group = NewObjectInside<UInterpGroup>(data);
    group->GroupName = FName(TEXT("MoverGroup"));
    group->GroupColor = MakeRandomColor();
    group->Modify(0);
    data->InterpGroups.AddItem(group);
    UInterpTrackMove* const track = NewObjectInside<UInterpTrackMove>(group);
    track->Modify(0);
    group->InterpTracks.AddItem(track);
    matinee->UpdateConnectorsFromData();

    USeqVar_Object* const variable = NewObjectInside<USeqVar_Object>(sequence);
    variable->ObjPosX = matinee->ObjPosX + VariableSpacing * matinee->VariableLinks.Num();
    variable->ObjPosY = matinee->ObjPosY + VariableDistance;
    variable->ObjValue = Originator;
    variable->Modify(0);
    sequence->AddSequenceObject(variable, 0);
    for (INT i = 0; i < matinee->VariableLinks.Num(); i++)
        if (matinee->VariableLinks(i).LinkDesc == TEXT("MoverGroup")) {
            matinee->VariableLinks(i).LinkedVariables.AddItem(variable);
            break;
        }
}
