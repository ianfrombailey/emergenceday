// channels: what goes over a connection for one actor, one file or the control of the connection.
#include "UnFile.h"
#include "UnInit.h"
#include "UnLinker.h"
#include "UnMemStack.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnOutputDevices.h"
#include "UnProp.h"
#include "UnScript.h"
#include <algorithm>
#include <cmath>

static INT Round(FLOAT value) { return static_cast<INT>(std::floor(value + 0.5f)); }

// 824fa990: whole numbers, as many bits as the largest of the three needs
void SerializeCompressed(FArchive& ar, FVector& v)
{
    INT x = Round(v.X);
    INT y = Round(v.Y);
    INT z = Round(v.Z);
    const DWORD largest = std::max({ std::abs(x), std::abs(y), std::abs(z) });
    DWORD bits = std::clamp<DWORD>(32 - (largest ? __builtin_clz(largest) : 32), 1, 20);
    ar.SerializeInt(bits, 20);

    const INT bias = 1 << bits;
    const DWORD max = 1 << (bits + 1);
    DWORD dx = x + bias;
    DWORD dy = y + bias;
    DWORD dz = z + bias;
    ar.SerializeInt(dx, max);
    ar.SerializeInt(dy, max);
    ar.SerializeInt(dz, max);
    if (ar.ArIsLoading)
        v = FVector{ FLOAT(INT(dx) - bias), FLOAT(INT(dy) - bias), FLOAT(INT(dz) - bias) };
}

// 824fa7e8: one byte for each angle, a bit says whether it is there
void SerializeCompressed(FArchive& ar, FRotator& r)
{
    BYTE angles[3] = { BYTE(r.Pitch >> 8), BYTE(r.Yaw >> 8), BYTE(r.Roll >> 8) };
    for (BYTE& angle : angles) {
        BYTE bUsed = angle != 0;
        ar.SerializeBits(&bUsed, 1);
        if (bUsed)
            ar << angle;
        else
            angle = 0;
    }
    if (ar.ArIsLoading)
        r = FRotator{ angles[0] << 8, angles[1] << 8, angles[2] << 8 };
}

// 824fabd8: what the other end gets this way need not be sent as a property again
static void SerializeSpawnPlace(FArchive& ar, FVector& location, FRotator& rotation, UBOOL bRotation, UActorChannel* channel)
{
    AActor* const recent = channel && channel->Recent.Num() ? reinterpret_cast<AActor*>(&channel->Recent(0)) : nullptr;
    SerializeCompressed(ar, location);
    if (recent)
        recent->Location = location;
    if (!bRotation)
        return;
    SerializeCompressed(ar, rotation);
    if (recent)
        recent->Rotation = rotation;
}

void UChannel::Close()
{
    if (Closing || (Connection->State != USOCK_Open && Connection->State != USOCK_Pending))
        return;
    FOutBunch bunch(this, 1);
    bunch.bReliable = 1;
    SendBunch(&bunch, 0);
}

void UChannel::CleanUp()
{
    // the next channel with this index goes on after the bunches that were never acknowledged
    if (OutRec)
        Connection->PendingOutRec[ChIndex] = OutRec->ChSequence;
    for (FOutBunch* bunch = OutRec; bunch;) {
        FOutBunch* const next = bunch->Next;
        delete bunch;
        bunch = next;
    }
    for (FInBunch* bunch = InRec; bunch;) {
        FInBunch* const next = bunch->Next;
        delete bunch;
        bunch = next;
    }
    RemoveItem(Connection->OpenChannels, static_cast<UChannel*>(this));
    Connection->Channels[ChIndex] = nullptr;
    Connection = nullptr;
}

void UChannel::FinishDestroy()
{
    if (!(ObjectFlags & RF_ClassDefaultObject))
        ConditionalCleanUp();
    Super::FinishDestroy();
}

void UChannel::ReceivedAcks()
{
    UBOOL bClose = 0;
    while (OutRec && OutRec->ReceivedAck) {
        FOutBunch* const bunch = OutRec;
        bClose |= bunch->bClose;
        OutRec = bunch->Next;
        delete bunch;
        NumOutRec--;
    }
    if (bClose || (OpenTemporary && OpenAcked))
        ConditionalCleanUp();
}

INT UChannel::MaxSendBytes() const
{
    const INT queued = Connection->Out.GetNumBits();
    const INT bits = Connection->MaxPacket * 8 - (queued ? 0 : 16) - queued - 65;
    return std::max(bits / 8, 0);
}

// the control channel sends again until the other end answers for the first time
void UChannel::Tick()
{
    if (ChIndex != 0 || OpenAcked)
        return;
    INT waiting = 0;
    for (const FOutBunch* out = OutRec; out; out = out->Next)
        if (!out->ReceivedAck)
            waiting++;
    if (waiting > 8)
        return;
    for (FOutBunch* out = OutRec; out; out = out->Next)
        if (!out->ReceivedAck && FLOAT(Connection->Driver->Time - out->Time) > 1.f)
            Connection->SendRawBunch(*out, 0);
}

UBOOL UChannel::ReceivedSequencedBunch(FInBunch& bunch)
{
    if (bunch.bReliable)
        Connection->InReliable[ChIndex] = bunch.ChSequence;
    if (!Closing)
        ReceivedBunch(bunch);
    if (!bunch.bClose)
        return 0;
    ConditionalCleanUp();
    return 1;
}

// reliable bunches that come too early wait in the order of their numbers
void UChannel::ReceivedRawBunch(FInBunch& bunch)
{
    if (bunch.bReliable && bunch.ChSequence != Connection->InReliable[ChIndex] + 1) {
        FInBunch** link = &InRec;
        for (; *link; link = &(*link)->Next) {
            if (bunch.ChSequence == (*link)->ChSequence)
                return;
            if (bunch.ChSequence < (*link)->ChSequence)
                break;
        }
        FInBunch* const copy = new FInBunch(bunch);
        copy->Next = *link;
        *link = copy;
        NumInRec++;
        return;
    }

    if (ReceivedSequencedBunch(bunch))
        return;
    while (InRec && InRec->ChSequence == Connection->InReliable[ChIndex] + 1) {
        FInBunch* const next = InRec;
        InRec = next->Next;
        NumInRec--;
        const UBOOL bCleanedUp = ReceivedSequencedBunch(*next);
        delete next;
        if (bCleanedUp)
            return;
    }
}

INT UChannel::SendBunch(FOutBunch* bunch, UBOOL bMerge)
{
    if (OpenPacketId == -1 && OpenedLocally) {
        bunch->bOpen = 1;
        OpenTemporary = !bunch->bReliable;
    }

    // goes on in the last bunch when that is of this channel and nothing was written after it
    FOutBunch* merged = nullptr;
    FBitWriter& out = Connection->Out;
    if (bMerge && Connection->LastOut.ChIndex == bunch->ChIndex && Connection->AllowMerge && Connection->LastEnd.Num
        && Connection->LastEnd.Num == out.GetNumBits()
        && bunch->GetNumBytes() + out.GetNumBytes() + 9 <= Connection->MaxPacket) {
        FOutBunch& last = Connection->LastOut;
        last.SerializeBits(bunch->GetData(), bunch->GetNumBits());
        last.bReliable |= bunch->bReliable;
        last.bOpen |= bunch->bOpen;
        last.bClose |= bunch->bClose;
        merged = Connection->LastOutBunch;
        bunch = &last;
        Connection->LastStart.Pop(out);
        Connection->Driver->OutBunches--;
    }

    // reliable ones are kept until they are acknowledged
    if (!bunch->bReliable) {
        Connection->LastOutBunch = nullptr;
    } else if (merged) {
        bunch->Next = merged->Next;
        *merged = *bunch;
        Connection->LastOutBunch = merged;
        bunch = merged;
    } else {
        bunch->Next = nullptr;
        bunch->ChSequence = ++Connection->OutReliable[ChIndex];
        NumOutRec++;
        bunch = new FOutBunch(*bunch);
        FOutBunch** link = &OutRec;
        while (*link)
            link = &(*link)->Next;
        *link = bunch;
        Connection->LastOutBunch = bunch;
    }

    bunch->ReceivedAck = 0;
    const INT packetId = Connection->SendRawBunch(*bunch, 1);
    if (OpenPacketId == -1 && OpenedLocally)
        OpenPacketId = packetId;
    if (bunch->bClose)
        SetClosingFlag();

    if (bunch != &Connection->LastOut)
        Connection->LastOut = *bunch;
    Connection->LastEnd = FBitWriterMark(Connection->Out);
    return packetId;
}

FString UChannel::Describe()
{
    return FString(TEXT("State=")) + (Closing ? TEXT("closing") : TEXT("open"));
}

void UChannel::ReceivedNak(INT nakPacketId)
{
    for (FOutBunch* out = OutRec; out; out = out->Next)
        if (out->PacketId == nakPacketId && !out->ReceivedAck)
            Connection->SendRawBunch(*out, 0);
}

void UControlChannel::Init(UNetConnection* connection, INT chIndex, UBOOL bOpenedLocally)
{
    Super::Init(connection, chIndex, bOpenedLocally);
    if (!bOpenedLocally)
        bNeedsEndianInspection = 1;
}

// the first text of the other end shows its byte order
static UBOOL IsHello(const FInBunch& bunch)
{
    static const char hello[] = "HELLO P=4";
    return bunch.Buffer.Num() >= 13 && !memcmp(&bunch.Buffer(4), hello, sizeof(hello) - 1);
}

void UControlChannel::ReceivedBunch(FInBunch& bunch)
{
    if (bNeedsEndianInspection) {
        if (!IsHello(bunch)) {
            Connection->Close();
            return;
        }
        bunch.ArForceByteSwapping = 0;
        Connection->bForceByteSwapping = 0;
        bNeedsEndianInspection = 0;
    }
    // the text may close the connection
    while (Connection && Connection->State != USOCK_Closed) {
        FString text;
        bunch << text;
        if (bunch.ArIsError)
            break;
        Connection->Driver->Notify->NotifyReceivedText(Connection, *text);
    }
}

void UControlChannel::QueueMessage(const TCHAR* text)
{
    if (QueuedMessages.Num() >= 256)
        Connection->Close();
    else
        QueuedMessages.AddItem(FString(text));
}

void UControlChannel::Serialize(const TCHAR* text, DWORD event)
{
    if (QueuedMessages.Num() > 0) {
        QueueMessage(text);
        return;
    }
    FOutBunch bunch(this, 0);
    if (bunch.ArIsError) {
        QueueMessage(text);
        return;
    }
    bunch.bReliable = 1;
    FString message(text);
    bunch << message;
    if (bunch.ArIsError)
        Connection->Close();
    else
        SendBunch(&bunch, 1);
}

void UControlChannel::Tick()
{
    Super::Tick();
    while (QueuedMessages.Num() > 0 && !Closing) {
        FOutBunch bunch(this, 0);
        if (bunch.ArIsError)
            return;
        bunch.bReliable = 1;
        bunch << QueuedMessages(0);
        if (bunch.ArIsError) {
            Connection->Close();
            return;
        }
        SendBunch(&bunch, 1);
        QueuedMessages.Remove(0);
    }
}

FString UControlChannel::Describe()
{
    return FString(TEXT("Text ")) + UChannel::Describe();
}

void UActorChannel::Init(UNetConnection* connection, INT chIndex, UBOOL bOpenedLocally)
{
    Super::Init(connection, chIndex, bOpenedLocally);
    const UNetDriver* const driver = Connection->Driver;
    World = driver->Notify->NotifyGetWorld();
    RelevantTime = driver->Time;
    LastUpdateTime = driver->Time - driver->SpawnPrioritySeconds;
    LastFullUpdateTime = -1.0;
    bActorDirty = 1;
    bActorMustStayDirty = 0;
    bActorStillInitial = 0;
}

void UActorChannel::SetClosingFlag()
{
    if (Actor)
        Connection->ActorChannels.Remove(Actor);
    UChannel::SetClosingFlag();
}

void UActorChannel::Close()
{
    UChannel::Close();
    if (Actor) {
        Connection->ActorChannels.Remove(Actor);
        Actor = nullptr;
    }
}

void UActorChannel::CleanUp()
{
    SetClosingFlag();
    if (Recent.Num())
        UObject::ExitProperties(&Recent(0), ActorClass);
    if (!Connection->Driver->ServerConnection) {
        if (Actor && !OpenAcked)
            RemoveItem(Connection->SentTemporaries, Actor);
    } else if (Actor) {
        if (Actor->bTearOff) {
            Actor->Role = ROLE_Authority;
            Actor->RemoteRole = ROLE_None;
        } else if (!Actor->bNetTemporary && GWorld && !GIsRequestingExit) {
            GWorld->DestroyActor(Actor, 1);
        }
    }
    UChannel::CleanUp();
}

// what a lost packet had is sent again with the values of then
void UActorChannel::ReceivedNak(INT nakPacketId)
{
    UChannel::ReceivedNak(nakPacketId);
    if (ActorClass)
        for (INT i = Retirement.Num() - 1; i >= 0; i--)
            if (Retirement(i).OutPacketId == nakPacketId && !Retirement(i).Reliable)
                Dirty.AddUniqueItem(i);
    bActorDirty = 1;
}

void UActorChannel::SetChannelActor(AActor* actor)
{
    Actor = actor;
    ActorClass = actor->Class;
    const FClassNetCache* const classCache = Connection->PackageMap->GetClassNetCache(ActorClass);

    // fills the numbers an earlier channel with this index left open
    INT& pending = Connection->PendingOutRec[ChIndex];
    if (pending > 0) {
        INT& reliable = Connection->OutReliable[ChIndex];
        const INT last = reliable;
        reliable = pending - 1;
        while (pending <= last) {
            FOutBunch bunch(this, 0);
            if (!bunch.ArIsError) {
                bunch.bReliable = 1;
                SendBunch(&bunch, 0);
                pending++;
            }
        }
        reliable = last;
        pending = 0;
    }
    Connection->ActorChannels.Set(Actor, this);
    RepEval.AddZeroed(classCache->RepConditionCount);

    if (!actor->bNetTemporary) {
        const INT size = ActorClass->ClassDefaultObject ? ActorClass->GetPropertiesSize() : 0;
        Recent.AddZeroed(size);
        UObject::InitProperties(&Recent(0), ActorClass, nullptr, 0, nullptr, nullptr, nullptr);
        // the values of the configuration can differ on the other end
        for (UProperty* property = ActorClass->ConfigLink; property; property = property->ConfigLinkNext) {
            BYTE* const value = property->ValuePtr(&Recent(0));
            if (property->PropertyFlags & CPF_NeedCtorLink)
                property->DestroyValue(value);
            if (const UBoolProperty* const flag = Cast<UBoolProperty>(property))
                *reinterpret_cast<BITFIELD*>(value) &= ~flag->BitMask;
            else
                memset(value, 0, property->GetSize());
        }
    }

    Retirement.Empty(ActorClass->ClassReps.Num());
    while (Retirement.Num() < ActorClass->ClassReps.Num())
        Retirement.AddItem(FPropertyRetirement());
}

// whether the player at the other end owns the actor, on a client whether a player of this machine does
static UBOOL IsNetOwner(const UNetConnection* connection, AActor* actor)
{
    APlayerController* const pc = actor->GetOwningPlayerController();
    UPlayer* const owner = pc ? pc->Player : nullptr;
    if (!owner)
        return 0;
    if (connection->Driver->ServerConnection)
        return Cast<ULocalPlayer>(owner) != nullptr;
    if (owner == connection)
        return 1;
    const UChildConnection* const child = Cast<UChildConnection>(owner);
    return child && child->Parent == connection;
}

static BYTE* PushZeroed(INT size)
{
    BYTE* const memory = GMem.PushBytes(size);
    memset(memory, 0, size);
    return memory;
}

// the actor that the first bunch of a channel names. a template means it has to be made here.
UBOOL UActorChannel::ReceiveActor(FInBunch& bunch, UBOOL& bSpawned)
{
    UObject* object = nullptr;
    bunch << object;
    AActor* actor = Cast<AActor>(object);
    if (!actor) {
        Broken = 1;
        return 0;
    }
    if (actor->ObjectFlags & (RF_ClassDefaultObject | RF_ArchetypeObject)) {
        FVector location;
        FRotator rotation{ 0, 0, 0 };
        SerializeCompressed(bunch, location);
        if (actor->bNetInitialRotation)
            SerializeCompressed(bunch, rotation);
        bSpawned = 1;
        actor = GWorld->SpawnActor(actor->Class, NAME_None, location, rotation, actor, 1, 1, nullptr, nullptr, 1);
    }
    SetChannelActor(actor);

    UNetDriver* const driver = Connection->Driver;
    if (!driver || Connection != driver->ServerConnection)
        return 1;
    if (APlayerController* const pc = Actor->GetAPlayerController()) {
        if (Connection->State == USOCK_Pending)
            Connection->HandleClientPlayer(pc);
        else if (Connection->State == USOCK_Open && Actor != Connection->Actor)
            driver->CreateChild(Connection)->HandleClientPlayer(pc);
    }
    return 1;
}

static FFieldNetCache* ReadField(FInBunch& bunch, FClassNetCache* classCache)
{
    const DWORD index = bunch.ReadInt(classCache->GetMaxIndex());
    return bunch.ArIsError ? nullptr : classCache->GetFromIndex(index);
}

// values of older packets are read and thrown away. a server takes no values at all.
void UActorChannel::ReceiveProperty(FInBunch& bunch, UProperty* property)
{
    BYTE element = 0;
    if (property->ArrayDim != 1)
        bunch << element;
    BYTE* target = nullptr;
    BYTE* recent = nullptr;
    INT& newest = Retirement(property->RepIndex + element).InPacketId;
    const UBOOL bNewer = bunch.PacketId >= newest;
    if (bNewer)
        newest = bunch.PacketId;
    const INT offset = property->Offset + element * property->ElementSize;
    if (bNewer && Connection->Driver->ServerConnection) {
        target = reinterpret_cast<BYTE*>(Actor) + offset;
        recent = Recent.Num() ? &Recent(0) + offset : nullptr;
    }
    FMemMark mark(GMem);
    if (!target)
        target = PushZeroed(property->ElementSize);
    property->NetSerializeItem(bunch, Connection->PackageMap, target);
    if (recent)
        property->CopySingleValue(recent, target);
    mark.Pop();
}

void UActorChannel::ReceiveCall(FInBunch& bunch, UFunction* sent)
{
    UFunction* const function = Actor->FindFunctionChecked(sent->GetFName());
    FMemMark mark(GMem);
    BYTE* const parms = PushZeroed(function->ParmsSize);
    for (FPropertyIterator it(function); it && (it->PropertyFlags & (CPF_Parm | CPF_ReturnParm)) == CPF_Parm; ++it) {
        if (!Connection->PackageMap->SupportsObject(*it))
            continue;
        // a bit says whether the value is there, flags are always sent
        if (!Cast<UBoolProperty>(*it) && !bunch.ReadBit())
            continue;
        for (INT i = 0; i < it->ArrayDim; i++)
            it->NetSerializeItem(bunch, Connection->PackageMap, it->ValuePtr(parms) + i * it->ElementSize);
    }
    Actor->ProcessEvent(function, parms);
    for (UProperty* property = function->ConstructorLink; property; property = property->ConstructorLinkNext)
        if (property->Offset < function->ParmsSize)
            property->DestroyValue(property->ValuePtr(parms));
    mark.Pop();
}

void UActorChannel::ReceivedBunch(FInBunch& bunch)
{
    constexpr QWORD CPF_RepNotify = 0x100000000;
    if (Broken || bTornOff)
        return;
    UBOOL bSpawned = 0;
    if (!Actor && (!bunch.bOpen || !ReceiveActor(bunch, bSpawned)))
        return;

    FClassNetCache* const classCache = Connection->PackageMap->GetClassNetCache(ActorClass);
    Actor->bNetOwner = IsNetOwner(Connection, Actor);
    const UBOOL bServer = !Connection->Driver->ServerConnection;
    FFieldNetCache* field = ReadField(bunch, classCache);
    while (field || bSpawned) {
        const UBOOL bHasFields = field != nullptr;
        if (bHasFields && !bServer)
            Actor->PreNetReceive();
        TArray<UProperty*> notifies;
        while (UProperty* const property = field ? Cast<UProperty>(field->Field) : nullptr) {
            ReceiveProperty(bunch, property);
            if (property->PropertyFlags & CPF_RepNotify)
                notifies.AddItem(property);
            field = ReadField(bunch, classCache);
        }
        if (!bServer) {
            if (bHasFields) {
                Actor->PostNetReceive();
                if (!Actor)
                    return;
                for (INT i = 0; i < notifies.Num(); i++) {
                    FName name = notifies(i)->GetFName();
                    Actor->ProcessEvent(Actor->FindFunctionChecked(ENGINE_ReplicatedEvent), &name);
                    if (!Actor)
                        return;
                }
            }
            bSpawned = 0;
        }
        while (field) {
            UFunction* const function = Cast<UFunction>(field->Field);
            if (!function)
                return;
            ReceiveCall(bunch, function);
            if (!Actor)
                return;
            field = ReadField(bunch, classCache);
        }
    }

    // the server gave the actor up, from now on it lives here alone
    if (Actor && Actor->bTearOff && GWorld->GetWorldInfo()->NetMode == NM_Client) {
        Actor->Role = ROLE_Authority;
        Actor->RemoteRole = ROLE_None;
        bTornOff = 1;
        Connection->ActorChannels.Remove(Actor);
        Actor->ProcessEvent(Actor->FindFunctionChecked(ENGINE_TornOff), nullptr);
        Actor = nullptr;
    }
}

FString UActorChannel::Describe()
{
    if (Closing || !Actor)
        return FString(TEXT("Actor=None ")) + UChannel::Describe();
    return Printf(TEXT("Actor=%s (Role=%i RemoteRole=%i) "), *UObject::GetFullName(Actor), Actor->Role, Actor->RemoteRole)
        + UChannel::Describe();
}

// whether the condition in script lets the property go, worked out once for all properties that share it
UBOOL UActorChannel::EvaluateCondition(const FFieldNetCache& entry, const UProperty* property)
{
    constexpr BYTE evaluated = 2;
    BYTE& state = RepEval(entry.ConditionIndex);
    if (!(state & evaluated)) {
        UProperty* const owner = property->RepOwner;
        DWORD value = 0;
        FFrame frame;
        frame.Node = owner->GetOwnerClass();
        frame.Object = Actor;
        frame.Code = &frame.Node->Script(owner->RepOffset);
        frame.Step(Actor, &value);
        state = BYTE(value) | evaluated;
    }
    return state & 1;
}

// the properties without native replication that differ from what the other end has
INT* UActorChannel::CollectScriptProperties(FClassNetCache* classCache, const BYTE* recent, INT* lastRep)
{
    for (INT i = 0; i < classCache->RepProperties.Num(); i++) {
        const FFieldNetCache& entry = *classCache->RepProperties(i);
        UProperty* const property = static_cast<UProperty*>(entry.Field);
        if (RepEval(entry.ConditionIndex) == 2)
            continue;
        const UBOOL bObject = Cast<UObjectProperty>(property) != nullptr;
        for (INT element = 0; element < property->ArrayDim; element++) {
            const INT offset = property->Offset + element * property->ElementSize;
            const BYTE* value = reinterpret_cast<BYTE*>(Actor) + offset;
            if (bObject) {
                // the other end gets nothing for an object it cannot know yet
                UObject* const object = *reinterpret_cast<UObject* const*>(value);
                if (!Connection->PackageMap->CanSerializeObject(object)) {
                    if (!object->IsPendingKill() && EvaluateCondition(entry, property))
                        bActorMustStayDirty = 1;
                    value = nullptr;
                }
            }
            if (!property->Identical(recent + offset, value) && EvaluateCondition(entry, property))
                *lastRep++ = property->RepIndex + element;
        }
    }
    return lastRep;
}

void UActorChannel::ReplicateActor()
{
    if (bIsReplicatingActor) {
        GLog->Logf(TEXT("Attempt to replicate '%s' while already replicating that Actor!"), Actor ? *Actor->GetName() : TEXT("None"));
        return;
    }
    bIsReplicatingActor = 1;
    FOutBunch bunch(this, 0);
    // the flag stays set when the queue is full
    if (bunch.ArIsError)
        return;

    if (OpenPacketId == -1) {
        Actor->bNetInitial = 1;
        bunch.bClose = Actor->bNetTemporary;
        bunch.bReliable = !Actor->bNetTemporary;
    } else {
        Actor->bNetInitial = 0;
        // what was sent before the other end had the actor may be lost
        if (!SpawnAcked && OpenAcked) {
            SpawnAcked = 1;
            for (INT i = Retirement.Num() - 1; i >= 0; i--)
                if (Retirement(i).OutPacketId != -1 && !Retirement(i).Reliable)
                    Dirty.AddUniqueItem(i);
        }
    }

    UNetDriver* const driver = Connection->Driver;
    FClassNetCache* const classCache = Connection->PackageMap->GetClassNetCache(Actor->Class);
    Actor->bNetOwner = IsNetOwner(Connection, Actor);
    if (Actor->bNetInitial && OpenedLocally) {
        if (Actor->bStatic || Actor->bNoDelete) {
            UObject* object = Actor;
            bunch << object;
        } else {
            UObject* archetype = Actor->ObjectArchetype;
            bunch << archetype;
            SerializeSpawnPlace(bunch, Actor->Location, Actor->Rotation, Actor->bNetInitialRotation, this);
        }
    }

    // only the owner may act on its own, for the others the actor is simulated
    const BYTE remoteRole = Actor->RemoteRole;
    if (remoteRole == ROLE_AutonomousProxy && Actor->Instigator && !Actor->Instigator->bNetOwner && !Actor->bNetOwner)
        Actor->RemoteRole = ROLE_SimulatedProxy;
    Actor->bNetDirty = bActorDirty || Actor->bNetInitial;
    Actor->bNetInitial = Actor->bNetInitial || bActorStillInitial;
    bActorMustStayDirty = 0;
    bActorStillInitial = 0;

    FMemMark mark(GMem);
    if (RepEval.Num())
        memset(&RepEval(0), 0, RepEval.Num());
    INT* const reps = reinterpret_cast<INT*>(GMem.PushBytes(Retirement.Num() * sizeof(INT)));
    BYTE* const recent = Recent.Num() ? &Recent(0) : reinterpret_cast<BYTE*>(ActorClass->GetDefaultObject());
    INT* lastRep = Actor->GetOptimizedRepList(recent, Retirement.Num() ? &Retirement(0) : nullptr, reps, Connection->PackageMap, this);
    if (Actor->bNetDirty) {
        if (Actor->DelayScriptReplication(FLOAT(LastFullUpdateTime)))
            bActorMustStayDirty = 1;
        else
            lastRep = CollectScriptProperties(classCache, recent, lastRep);
    }

    if (Actor->bNetInitial)
        if (const TArray<UProperty*>* const forced = driver->ForcedInitialReplicationMap.Find(Actor))
            for (INT i = 0; i < forced->Num(); i++)
                for (INT element = 0; element < (*forced)(i)->ArrayDim; element++)
                    Dirty.AddItem((*forced)(i)->RepIndex + element);
    for (INT i = Dirty.Num() - 1; i >= 0; i--)
        if (std::find(reps, lastRep, Dirty(i)) == lastRep)
            *lastRep++ = Dirty(i);

    UBOOL bFull = 0;
    TArray<INT> unmapped;
    for (INT* rep = reps; rep < lastRep; rep++) {
        const UClass::FRepRecord& record = ActorClass->ClassReps(*rep);
        UProperty* const property = record.Property;
        BYTE* const value = reinterpret_cast<BYTE*>(Actor) + property->Offset + record.Index * property->ElementSize;
        // the role here is the remote role there
        UObject* sentAs = property;
        if (property->GetFName() == NAME_Role)
            sentAs = driver->RemoteRoleProperty;
        else if (property->GetFName() == NAME_RemoteRole)
            sentAs = driver->RoleProperty;

        const FBitWriterMark before(bunch);
        bunch.WriteInt(classCache->GetFromField(sentAs)->FieldNetIndex, classCache->GetMaxIndex());
        if (property->ArrayDim != 1) {
            BYTE element = record.Index;
            bunch << element;
        }
        const UBOOL bMapped = property->NetSerializeItem(bunch, Connection->PackageMap, value);
        if (bunch.ArIsError) {
            before.Pop(bunch);
            bFull = 1;
            lastRep = rep;
            break;
        }
        if (!Recent.Num())
            continue;
        if (bMapped)
            property->CopySingleValue(&Recent(0) + (value - reinterpret_cast<BYTE*>(Actor)), value);
        else
            unmapped.AddUniqueItem(*rep);
    }

    if (bunch.GetNumBits()) {
        const INT packetId = SendBunch(&bunch, 1);
        for (const INT* rep = reps; rep < lastRep; rep++) {
            RemoveItem(Dirty, *rep);
            Retirement(*rep).OutPacketId = packetId;
            Retirement(*rep).Reliable = bunch.bReliable;
        }
        if (Actor->bNetTemporary)
            Connection->SentTemporaries.AddItem(Actor);
    }
    for (INT i = 0; i < unmapped.Num(); i++)
        Dirty.AddUniqueItem(unmapped(i));

    if (!bFull)
        LastUpdateTime = driver->Time;
    bActorStillInitial = Actor->bNetInitial && (bFull || (!Actor->bNetTemporary && bActorMustStayDirty));
    bActorDirty = bActorMustStayDirty || bFull;
    Actor->bNetOwner = 0;
    Actor->RemoteRole = remoteRole;
    Actor->bNetDirty = 0;
    mark.Pop();
    bIsReplicatingActor = 0;
}

void UFileChannel::ReceivedBunch(FInBunch& bunch)
{
    if (OpenedLocally) {
        Download->ReceivedData(&bunch.Buffer(0), (bunch.Num + 7) >> 3);
        return;
    }
    if (Connection->Driver->AllowDownloads) {
        if (SendFileAr) {
            // the other end can do without the file
            FString command;
            bunch << command;
            if (!bunch.ArIsError && !appStricmp(*command, TEXT("SKIP"))) {
                Connection->PackageMap->List.Remove(PackageIndex);
                return;
            }
        } else if (OpenFile(bunch)) {
            return;
        }
    }
    FOutBunch refusal(this, 1);
    SendBunch(&refusal, 0);
}

// the other end asks for a package by its guid
UBOOL UFileChannel::OpenFile(FInBunch& bunch)
{
    FGuid guid;
    bunch << guid;
    if (bunch.ArIsError)
        return 0;
    const INT maxSize = Connection->Driver->MaxDownloadSize;
    TArray<FPackageInfo>& list = Connection->PackageMap->List;
    for (INT i = 0; i < list.Num(); i++) {
        if (!(list(i).Guid == guid) || list(i).PackageName == NAME_None)
            continue;
        const FString name = list(i).PackageName.ToString();
        if (maxSize > 0 && GFileManager->FileSize(*name) > maxSize)
            return 0;
        const INT length = std::min(name.Len(), 255);
        memcpy(SrcFilename, *name, length * sizeof(TCHAR));
        SrcFilename[length] = 0;
        if (Connection->Driver->Notify->NotifySendingFile(Connection, guid)) {
            SendFileAr = GFileManager->CreateFileReader(SrcFilename, 0, GNull);
            if (SendFileAr) {
                PackageIndex = i;
                return 1;
            }
        }
    }
    return 0;
}

void UFileChannel::Tick()
{
    UChannel::Tick();
    Connection->TimeSensitive = 1;
    static const UBOOL bLanPlay = ParseParam(GCmdLine, TEXT("lanplay"));
    while (!OpenedLocally && SendFileAr && NumOutRec < RELIABLE_BUFFER - 1 && Connection->IsNetReady(bLanPlay)) {
        const INT room = MaxSendBytes();
        if (!room)
            return;
        const INT left = Connection->PackageMap->List(PackageIndex).FileSize - SentData;
        FOutBunch bunch(this, left <= room);
        TArray<BYTE> data;
        data.AddZeroed(std::min(room, left));
        BYTE* const bytes = data.Num() ? &data(0) : nullptr;
        SendFileAr->Serialize(bytes, data.Num());
        SentData += data.Num();
        bunch.SerializeBits(bytes, data.Num() * 8);
        SendBunch(&bunch, 0);
        Connection->FlushNet();
        if (bunch.bClose) {
            delete SendFileAr;
            SendFileAr = nullptr;
        }
    }
}

void UFileChannel::CleanUp()
{
    delete SendFileAr;
    SendFileAr = nullptr;
    if (OpenedLocally && Download) {
        Download->DownloadDone();
        Download->CleanUp();
    }
    UChannel::CleanUp();
}

FString UFileChannel::Describe()
{
    const INT size = Connection->PackageMap->List(PackageIndex).FileSize;
    const TCHAR* const name = !OpenedLocally ? SrcFilename : Download ? Download->TempFilename : TEXT("");
    const INT done = !OpenedLocally ? SentData : Download ? Download->Transferred : 0;
    return Printf(TEXT("File='%s', %s=%i/%i "), name, OpenedLocally ? TEXT("Received") : TEXT("Sent"), done, size)
        + UChannel::Describe();
}
