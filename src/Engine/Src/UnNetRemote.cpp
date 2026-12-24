// calls of script functions that run at the other end of a connection.
#include "UnMisc.h"
#include "UnNetwork.h"
#include "UnOutputDevices.h"
#include "UnProp.h"
#include "UnScript.h"

using FParameterIterator = TFieldIterator<UProperty, CLASS_IsAUProperty>;

static UBOOL IsParameter(const FParameterIterator& it) { return it && (it->PropertyFlags & (CPF_Parm | CPF_ReturnParm)) == CPF_Parm; }

// a child connection sends through its parent
static UNetConnection* GetSender(UNetConnection* connection)
{
    UNetConnection* const child = connection->GetUChildConnection();
    return child ? static_cast<UChildConnection*>(child)->Parent : connection;
}

// 82370440: puts the call in a bunch on the channel of the actor. stack is set when the parameters still have to be evaluated.
static void SendRemoteFunction(AActor* actor, UNetConnection* connection, UFunction* function, void* parms, FFrame* stack, UBOOL bIsServer)
{
    connection = GetSender(connection);
    FClassNetCache* const classCache = connection->PackageMap->GetClassNetCache(actor->Class);
    if (!classCache)
        return;
    const FFieldNetCache* const fieldCache = classCache->GetFromField(function);
    if (!fieldCache)
        return;

    UActorChannel* channel = connection->ActorChannels.FindRef(actor);
    if (!channel) {
        // only the server opens channels for actors
        if (!bIsServer)
            return;
        channel = static_cast<UActorChannel*>(connection->CreateChannel(CHTYPE_Actor, 1));
        if (!channel)
            return;
        channel->SetChannelActor(actor);
    }
    // the other end needs the actor first
    if (channel->OpenPacketId == -1) {
        if (!bIsServer)
            return;
        // the actor is being sent just now. the original makes a warning text here and drops it.
        if (channel->bIsReplicatingActor)
            return;
        channel->ReplicateActor();
    }

    FOutBunch bunch(channel, 0);
    bunch.WriteInt(fieldCache->FieldNetIndex, classCache->GetMaxIndex());

    BYTE* const values = static_cast<BYTE*>(parms);
    if (stack) {
        memset(values, 0, function->ParmsSize);
        for (FParameterIterator it(function); IsParameter(it); ++it) {
            const UBoolProperty* const boolean = it->ArrayDim == 1 ? Cast<UBoolProperty>(*it) : nullptr;
            if (!boolean) {
                stack->Step(stack->Object, values + it->Offset);
                continue;
            }
            DWORD value = 0;
            stack->Step(stack->Object, &value);
            if (value)
                *reinterpret_cast<DWORD*>(values + it->Offset) |= boolean->BitMask;
        }
    }

    for (FParameterIterator it(function); IsParameter(it); ++it) {
        if (!connection->PackageMap->SupportsObject(*it))
            continue;
        // a bit in front tells whether the value is there, a bool is only the bit itself
        if (!Cast<UBoolProperty>(*it)) {
            UBOOL bSend = 0;
            for (INT i = 0; i < it->ArrayDim && !bSend; i++)
                bSend = !it->Identical(values + it->Offset + i * it->ElementSize, nullptr);
            bunch.WriteBit(static_cast<BYTE>(bSend));
            if (!bSend)
                continue;
        }
        for (INT i = 0; i < it->ArrayDim; i++)
            it->NetSerializeItem(bunch, connection->PackageMap, values + it->Offset + i * it->ElementSize);
    }

    if (function->FunctionFlags & UFunction::FUNC_NetReliable)
        bunch.bReliable = 1;
    if (!bunch.ArIsError && !channel->Closing)
        channel->SendBunch(&bunch, 1);
}

// true when the function does not run here.
UBOOL AActor::ProcessRemoteFunction(UFunction* function, void* parms, FFrame* stack)
{
    if (function->FunctionFlags & UFunction::FUNC_Static || bDeleteMe || ObjectFlags & RF_PendingKill || WorldInfo->NetMode == NM_Standalone)
        return 0;

    const UBOOL bAbsorb = Role <= ROLE_SimulatedProxy && !(function->FunctionFlags & (UFunction::FUNC_Simulated | UFunction::FUNC_Native));
    if (!(function->FunctionFlags & UFunction::FUNC_Net) || !GWorld->NetDriver)
        return bAbsorb;

    APlayerController* const owner = GetOwningPlayerController();
    UNetConnection* connection = nullptr;
    if (Role == ROLE_Authority) {
        connection = owner ? Cast<UNetConnection>(owner->Player) : nullptr;
        if (!connection)
            return bAbsorb;
        connection = GetSender(connection);
    }
    const UBOOL bIsServer = WorldInfo->NetMode == NM_DedicatedServer || WorldInfo->NetMode == NM_ListenServer;
    if (!bIsServer)
        connection = GWorld->NetDriver->ServerConnection;
    if (!connection)
        return 1;

    // the first declaration has the flags and the number
    while (function->SuperField)
        function = static_cast<UFunction*>(function->SuperField);
    if (!(function->FunctionFlags & (bIsServer ? UFunction::FUNC_NetClient : UFunction::FUNC_NetServer)))
        return bAbsorb;
    // what is not reliable is lost when the connection is full
    if (function->FunctionFlags & UFunction::FUNC_NetReliable || connection->IsNetReady(0))
        SendRemoteFunction(this, connection, function, parms, stack, bIsServer);
    return 1;
}
