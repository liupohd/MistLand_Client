#include "MistLandWorldGameMode.h"
#include "MistLandExplorerCharacter.h"
#include "MistLandPlayerController.h"

#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

AMistLandWorldGameMode::AMistLandWorldGameMode()
{
    DefaultPawnClass = AMistLandExplorerCharacter::StaticClass();
    PlayerControllerClass = AMistLandPlayerController::StaticClass();
}

void AMistLandWorldGameMode::StartPlay()
{
    Super::StartPlay();

    if (GetNetMode() == NM_DedicatedServer)
    {
        ReportWorldStarted();
    }
}

void AMistLandWorldGameMode::ReportWorldStarted()
{
    FString InstanceId;
    FString InstanceToken;
    int32 Port = 0;

    if (!FParse::Value(FCommandLine::Get(), TEXT("-InstanceId="), InstanceId) ||
        !FParse::Value(FCommandLine::Get(), TEXT("-InstanceToken="), InstanceToken) ||
        !FParse::Value(FCommandLine::Get(), TEXT("-port="), Port))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand GameWorld iniciado sem identificacao do InstanceManager."));
        return;
    }

    if (InstanceId.IsEmpty() || InstanceId.Len() > 32 ||
        InstanceToken.Len() != 32 || Port < 1 || Port > 65535)
    {
        UE_LOG(LogTemp, Error, TEXT("MistLand: parametros de instancia invalidos."));
        return;
    }

    ISocketSubsystem* SocketSubsystem =
        ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (SocketSubsystem == nullptr)
    {
        UE_LOG(LogTemp, Error, TEXT("MistLand: sistema de sockets indisponivel."));
        return;
    }

    FSocket* Socket = SocketSubsystem->CreateSocket(
        NAME_Stream, TEXT("MistLandInstanceRegistration"), false);
    if (Socket == nullptr)
    {
        UE_LOG(LogTemp, Error, TEXT("MistLand: falha ao abrir socket interno."));
        return;
    }

    TSharedRef<FInternetAddr> Address = SocketSubsystem->CreateInternetAddr();
    bool bValidAddress = false;
    Address->SetIp(TEXT("127.0.0.1"), bValidAddress);
    Address->SetPort(42030);

    bool bConfirmed = false;
    if (bValidAddress && Socket->Connect(*Address))
    {
        const FString Message = FString::Printf(
            TEXT("READY %s %d %s\n"), *InstanceId, Port, *InstanceToken);
        FTCHARToUTF8 Encoded(*Message);
        const uint8* Data = reinterpret_cast<const uint8*>(Encoded.Get());
        int32 Offset = 0;
        bool bSent = true;

        while (Offset < Encoded.Length())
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

        if (bSent && Socket->Wait(
                ESocketWaitConditions::WaitForRead, FTimespan::FromSeconds(2.0)))
        {
            uint8 ReplyBytes[64]{};
            int32 Read = 0;
            if (Socket->Recv(ReplyBytes, sizeof(ReplyBytes) - 1, Read) && Read > 0)
            {
                const FString Reply(UTF8_TO_TCHAR(
                    reinterpret_cast<const char*>(ReplyBytes)));
                bConfirmed = Reply.StartsWith(TEXT("READY_ACK"));
            }
        }
    }

    Socket->Close();
    SocketSubsystem->DestroySocket(Socket);

    if (bConfirmed)
    {
        UE_LOG(LogTemp, Display,
            TEXT("MistLand GameWorld registrado: instancia %s na porta %d."),
            *InstanceId, Port);
    }
    else
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MistLand GameWorld nao conseguiu confirmar inicio com InstanceManager."));
    }
}
