#include "MistLandRememberMe.h"

#include "Misc/Crc.h"
#include "HAL/PlatformProcess.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include <wincred.h>
#endif

namespace
{
#if PLATFORM_WINDOWS
/**
 * Live Coding hot-reload patches do not necessarily receive the external
 * system library list from module rules. Resolve these Win32 exports at
 * runtime so the object has no __imp_Cred* link dependencies at all.
 */
struct FWindowsCredentialApi
{
    using FWrite = BOOL (WINAPI *)(PCREDENTIALW, DWORD);
    using FRead = BOOL (WINAPI *)(LPCWSTR, DWORD, DWORD, PCREDENTIALW*);
    using FDelete = BOOL (WINAPI *)(LPCWSTR, DWORD, DWORD);
    using FFree = VOID (WINAPI *)(PVOID);

    void* DllHandle = nullptr;
    FWrite Write = nullptr;
    FRead Read = nullptr;
    FDelete Delete = nullptr;
    FFree Free = nullptr;

    FWindowsCredentialApi()
    {
        DllHandle = FPlatformProcess::GetDllHandle(TEXT("Advapi32.dll"));
        if (!DllHandle)
        {
            return;
        }

        Write = reinterpret_cast<FWrite>(
            FPlatformProcess::GetDllExport(DllHandle, TEXT("CredWriteW")));
        Read = reinterpret_cast<FRead>(
            FPlatformProcess::GetDllExport(DllHandle, TEXT("CredReadW")));
        Delete = reinterpret_cast<FDelete>(
            FPlatformProcess::GetDllExport(DllHandle, TEXT("CredDeleteW")));
        Free = reinterpret_cast<FFree>(
            FPlatformProcess::GetDllExport(DllHandle, TEXT("CredFree")));
    }

    bool IsAvailable() const
    {
        return Write && Read && Delete && Free;
    }
};

const FWindowsCredentialApi& GetCredentialApi()
{
    static const FWindowsCredentialApi Api;
    return Api;
}
#endif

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

    const FWindowsCredentialApi& Api = GetCredentialApi();
    return Api.IsAvailable() && Api.Write(&Credential, 0) != 0;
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
    const FWindowsCredentialApi& Api = GetCredentialApi();
    if (!Api.IsAvailable())
    {
        return FString();
    }

    PCREDENTIALW Credential = nullptr;
    if (Api.Read(*Key, CRED_TYPE_GENERIC, 0, &Credential) == 0 ||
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

    Api.Free(Credential);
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
        const FWindowsCredentialApi& Api = GetCredentialApi();
        if (Api.IsAvailable())
        {
            Api.Delete(*Key, CRED_TYPE_GENERIC, 0);
        }
    }
#endif
}
