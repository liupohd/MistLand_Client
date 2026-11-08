#include "MistLandRememberMe.h"

#include "Misc/Crc.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include <wincred.h>
#endif

namespace
{
bool IsToken(const FString& Token)
{
    if (Token.Len() != 64)
    {
        return false;
    }
    for (const TCHAR Ch : Token)
    {
        if (!((Ch >= TEXT('0') && Ch <= TEXT('9')) ||
              (Ch >= TEXT('a') && Ch <= TEXT('f'))))
        {
            return false;
        }
    }
    return true;
}

FString MakeCredentialTarget(const FString& AccountApiUrl)
{
    // Local and live API URLs resolve to separate credential entries.
    return FString::Printf(TEXT("MistLand.Auth.Refresh.v1.%08X"),
        FCrc::StrCrc32(*AccountApiUrl));
}
}

bool MistLandRememberMe::Save(
    const FString& AccountApiUrl, const FString& RefreshToken)
{
#if PLATFORM_WINDOWS
    if (AccountApiUrl.IsEmpty() || !IsToken(RefreshToken))
    {
        return false;
    }

    TArray<uint8> Value;
    Value.Reserve(64);
    for (const TCHAR Ch : RefreshToken)
    {
        Value.Add(static_cast<uint8>(Ch));
    }

    const FString Key = MakeCredentialTarget(AccountApiUrl);
    CREDENTIALW Credential = {};
    Credential.Type = CRED_TYPE_GENERIC;
    Credential.TargetName = const_cast<LPWSTR>(*Key);
    Credential.CredentialBlobSize = static_cast<DWORD>(Value.Num());
    Credential.CredentialBlob = Value.GetData();
    Credential.Persist = CRED_PERSIST_LOCAL_MACHINE;

    return CredWriteW(&Credential, 0) != 0;
#else
    return false;
#endif
}

FString MistLandRememberMe::Load(const FString& AccountApiUrl)
{
#if PLATFORM_WINDOWS
    if (AccountApiUrl.IsEmpty())
    {
        return FString();
    }

    const FString Key = MakeCredentialTarget(AccountApiUrl);
    PCREDENTIALW Credential = nullptr;
    if (CredReadW(*Key, CRED_TYPE_GENERIC, 0, &Credential) == 0 ||
        Credential == nullptr)
    {
        return FString();
    }

    FString Token;
    if (Credential->CredentialBlob &&
        Credential->CredentialBlobSize == 64)
    {
        for (DWORD Index = 0; Index < Credential->CredentialBlobSize; ++Index)
        {
            Token.AppendChar(
                static_cast<TCHAR>(Credential->CredentialBlob[Index]));
        }
    }

    CredFree(Credential);
    return IsToken(Token) ? Token : FString();
#else
    return FString();
#endif
}

void MistLandRememberMe::Forget(const FString& AccountApiUrl)
{
#if PLATFORM_WINDOWS
    if (!AccountApiUrl.IsEmpty())
    {
        const FString Key = MakeCredentialTarget(AccountApiUrl);
        CredDeleteW(*Key, CRED_TYPE_GENERIC, 0);
    }
#endif
}
