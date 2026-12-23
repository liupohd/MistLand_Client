#include "MistLandWorldGameMode.h"
#include "MistLandTestTarget.h"
#include "MistLandExplorerCharacter.h"
#include "MistLandPlayerController.h"

#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "TimerManager.h"

namespace
{
constexpr int32 InstanceManagerPort = 42030;
constexpr float InstanceHeartbeatIntervalSeconds = 3.0f;

bool ValidInstanceId(const FString& Value)
{
    if (Value.IsEmpty() || Value.Len() > 32)
    {
        return false;
    }
    for (int32 Index = 0; Index < Value.Len(); ++Index)
    {
        const TCHAR C = Value[Index];
        if (!((C >= TEXT('A') && C <= TEXT('Z')) ||
              (C >= TEXT('a') && C <= TEXT('z')) ||
              (C >= TEXT('0') && C <= TEXT('9')) ||
              C == TEXT('-') || C == TEXT('_')))
        {
            return false;
        }
    }
    return true;
}

bool ValidLaunchToken(const FString& Value)
{
    if (Value.Len() != 32)
    {
        return false;
    }
    for (int32 Index = 0; Index < Value.Len(); ++Index)
    {
        const TCHAR C = Value[Index];
        if (!((C >= TEXT('a') && C <= TEXT('f')) ||
              (C >= TEXT('A') && C <= TEXT('F')) ||
              (C >= TEXT('0') && C <= TEXT('9'))))
        {
            return false;
        }
    }
    return true;
}
}

AMistLandWorldGameMode::AMistLandWorldGameMode()
{
    DefaultPawnClass = AMistLandExplorerCharacter::StaticClass();
    PlayerControllerClass = AMistLandPlayerController::StaticClass();
}

void AMistLandWorldGameMode::StartPlay()
{
    Super::StartPlay();

    // Spawn 3 test targets for combat lock testing (editor/PIE only).
    if (GetNetMode() != NM_DedicatedServer)
    {
        const FVector Locations[] = {
            FVector(300.0f, 0.0f, 50.0f),
            FVector(200.0f, 250.0f, 50.0f),
            FVector(200.0f, -250.0f, 50.0f)
        };
        for (const FVector& Loc : Locations)
        {
            GetWorld()->SpawnActor<AMistLandTestTarget>(AMistLandTestTarget::StaticClass(), Loc, FRotator::ZeroRotator);
        }
    }

    if (GetNetMode() != NM_DedicatedServer)
    {
        // Standalone/PIE without a dedicated server is never registered.
        return;
    }

    if (!ReadInstanceLaunchParameters())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand: instancia Unreal sem argumentos validos do InstanceManager."));
        return;
    }

    // First READY follows StartPlay. Retries + HEARTBEAT use this same
    // game-thread timer, with no extra thread, service or duplicated socket.
    MaintainWorldRegistration();
    GetWorldTimerManager().SetTimer(
        InstanceHeartbeatTimer, this,
        &AMistLandWorldGameMode::MaintainWorldRegistration,
        InstanceHeartbeatIntervalSeconds, true);
}

void AMistLandWorldGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GetWorldTimerManager().ClearTimer(InstanceHeartbeatTimer);
    Super::EndPlay(EndPlayReason);
}

bool AMistLandWorldGameMode::ReadInstanceLaunchParameters()
{
    FString ParsedId;
    FString ParsedToken;
    int32 ParsedPort = 0;
    if (!FParse::Value(FCommandLine::Get(), TEXT("-InstanceId="), ParsedId) ||
        !FParse::Value(FCommandLine::Get(), TEXT("-InstanceToken="), ParsedToken) ||
        !FParse::Value(FCommandLine::Get(), TEXT("-port="), ParsedPort) ||
        !ValidInstanceId(ParsedId) || !ValidLaunchToken(ParsedToken) ||
        ParsedPort < 1 || ParsedPort > 65535)
    {
        return false;
    }
    InstanceId = MoveTemp(ParsedId);
    InstanceToken = MoveTemp(ParsedToken);
    InstancePort = ParsedPort;
    return true;
}

bool AMistLandWorldGameMode::SendInstanceManagerCommand(
    const FString& Command, const FString& ExpectedReply) const
{
    ISocketSubsystem* SocketSubsystem =
        ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (!SocketSubsystem)
    {
        return false;
    }

    FSocket* Socket = SocketSubsystem->CreateSocket(
        NAME_Stream, TEXT("MistLandInstanceLifecycle"), false);
    if (!Socket)
    {
        return false;
    }

    TSharedRef<FInternetAddr> Address = SocketSubsystem->CreateInternetAddr();
    bool bValidAddress = false;
    Address->SetIp(TEXT("127.0.0.1"), bValidAddress);
    Address->SetPort(InstanceManagerPort);

    bool bConfirmed = false;
    if (bValidAddress && Socket->Connect(*Address))
    {
        // ASCII-only validated identity and token, bounded to one text line.
        const FString Message = Command + TEXT("\n");
        FTCHARToUTF8 Encoded(*Message);
        const uint8* Data = reinterpret_cast<const uint8*>(Encoded.Get());
        int32 Offset = 0;
        bool bSent = Encoded.Length() <= 256;

        while (bSent && Offset < Encoded.Length())
        {
            int32 Sent = 0;
            if (!Socket->Send(Data + Offset, Encoded.Length() - Offset, Sent) ||
                Sent <= 0)
            {
                bSent = false;
                break;
            }
            Offset += Sent;
        }

        // Small loopback acknowledgment, bounded to avoid hanging the game
        // thread when the manager is absent or unresponsive.
        if (bSent && Socket->Wait(
                ESocketWaitConditions::WaitForRead,
                FTimespan::FromMilliseconds(350)))
        {
            uint8 ReplyBytes[96]{};
            int32 Read = 0;
            if (Socket->Recv(ReplyBytes, sizeof(ReplyBytes) - 1, Read) &&
                Read > 0)
            {
                const FString Reply(UTF8_TO_TCHAR(
                    reinterpret_cast<const char*>(ReplyBytes)));
                bConfirmed = Reply.TrimStartAndEnd().Equals(ExpectedReply,
                    ESearchCase::CaseSensitive);
            }
        }
    }

    Socket->Close();
    SocketSubsystem->DestroySocket(Socket);
    return bConfirmed;
}

void AMistLandWorldGameMode::MaintainWorldRegistration()
{
    if (GetNetMode() != NM_DedicatedServer ||
        InstanceId.IsEmpty() || InstanceToken.IsEmpty())
    {
        return;
    }

    const FString Command = bWorldRegistered
        ? FString::Printf(TEXT("HEARTBEAT %s %d %s"),
            *InstanceId, InstancePort, *InstanceToken)
        : FString::Printf(TEXT("READY %s %d %s"),
            *InstanceId, InstancePort, *InstanceToken);

    const bool bConfirmed = SendInstanceManagerCommand(
        Command, bWorldRegistered ? TEXT("HEARTBEAT_ACK") : TEXT("READY_ACK"));

    if (bConfirmed)
    {
        if (!bWorldRegistered)
        {
            UE_LOG(LogTemp, Display,
                TEXT("MistLand GameWorld registrado: %s, porta %d."),
                *InstanceId, InstancePort);
        }
        bWorldRegistered = true;
    }
    else
    {
        if (bWorldRegistered)
        {
            UE_LOG(LogTemp, Warning,
                TEXT("MistLand: comunicacao com InstanceManager perdida para %s; novo READY pendente."),
                *InstanceId);
        }
        bWorldRegistered = false;
    }
}

void AMistLandWorldGameMode::RestartPlayer(AController* NewPlayer)
{
    if (!NewPlayer)
    {
        return;
    }

    // If the map already has a PlayerStart, use the normal path.
    if (AActor* StartSpot = FindPlayerStart(NewPlayer))
    {
        Super::RestartPlayer(NewPlayer);
        return;
    }

    // No PlayerStart found: spawn via code at a fixed location.
    if (!DefaultPawnClass)
    {
        return;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    const FVector SpawnLocation = GetFallbackSpawnLocation();
    const FRotator SpawnRotation = FRotator::ZeroRotator;

    APawn* NewPawn = GetWorld()->SpawnActor<APawn>(DefaultPawnClass, SpawnLocation, SpawnRotation, SpawnParams);
    if (NewPawn)
    {
        NewPlayer->Possess(NewPawn);
        UE_LOG(LogTemp, Display, TEXT("MistLand: personagem spawnado via codigo em %s"), *SpawnLocation.ToString());
    }
}

FVector AMistLandWorldGameMode::GetFallbackSpawnLocation() const
{
    // Slightly above the origin so the capsule doesn't clip into the floor.
    return FVector(0.0f, 0.0f, 120.0f);
}
