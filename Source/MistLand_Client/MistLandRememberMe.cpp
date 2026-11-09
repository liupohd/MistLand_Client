#include "MistLandRememberMe.h"

#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include <wincred.h>
#include <wincrypt.h>
#include <dpapi.h>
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
    // Each configured API URL has an independent login credential.
    return FString::Printf(TEXT("MistLand.Auth.Refresh.v1.%08X"),
        FCrc::StrCrc32(*AccountApiUrl));
}

#if PLATFORM_WINDOWS
/**
 * Resolve WinCred functions dynamically so Unreal Live Coding patches
 * never require a newly linked Advapi32.lib.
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

/** DPAPI is a secure fallback if Windows Credential Manager is unavailable. */
struct FWindowsDpapi
{
    using FProtect = BOOL (WINAPI *)(
        DATA_BLOB*, LPCWSTR, DATA_BLOB*, PVOID,
        CRYPTPROTECT_PROMPTSTRUCT*, DWORD, DATA_BLOB*);
    using FUnprotect = BOOL (WINAPI *)(
        DATA_BLOB*, LPWSTR*, DATA_BLOB*, PVOID,
        CRYPTPROTECT_PROMPTSTRUCT*, DWORD, DATA_BLOB*);
    using FLocalFree = HLOCAL (WINAPI *)(HLOCAL);

    void* CryptoDll = nullptr;
    void* KernelDll = nullptr;
    FProtect Protect = nullptr;
    FUnprotect Unprotect = nullptr;
    FLocalFree Free = nullptr;

    FWindowsDpapi()
    {
        CryptoDll = FPlatformProcess::GetDllHandle(TEXT("Crypt32.dll"));
        KernelDll = FPlatformProcess::GetDllHandle(TEXT("Kernel32.dll"));
        if (!CryptoDll || !KernelDll)
        {
            return;
        }
        Protect = reinterpret_cast<FProtect>(
            FPlatformProcess::GetDllExport(CryptoDll, TEXT("CryptProtectData")));
        Unprotect = reinterpret_cast<FUnprotect>(
            FPlatformProcess::GetDllExport(CryptoDll, TEXT("CryptUnprotectData")));
        Free = reinterpret_cast<FLocalFree>(
            FPlatformProcess::GetDllExport(KernelDll, TEXT("LocalFree")));
    }

    bool IsAvailable() const
    {
        return Protect && Unprotect && Free;
    }
};

const FWindowsDpapi& GetDpapi()
{
    static const FWindowsDpapi Api;
    return Api;
}

FString GetEncryptedFallbackPath(const FString& Url)
{
    return FPaths::Combine(
        FPaths::ProjectSavedDir(), TEXT("MistLand"), TEXT("Auth"),
        FString::Printf(TEXT("refresh_%08X.bin"), FCrc::StrCrc32(*Url)));
}

void ForgetEncryptedFallback(const FString& Url)
{
    IFileManager::Get().Delete(*GetEncryptedFallbackPath(Url));
}

FString ReadWindowsCredential(const FString& Url)
{
    const FWindowsCredentialApi& Api = GetCredentialApi();
    if (!Api.IsAvailable())
    {
        return FString();
    }

    const FString Target = MakeCredentialTarget(Url);
    PCREDENTIALW Credential = nullptr;
    if (!Api.Read(*Target, CRED_TYPE_GENERIC, 0, &Credential) ||
        Credential == nullptr)
    {
        return FString();
    }

    FString Token;
    if (Credential->CredentialBlob != nullptr &&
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
}

bool SaveWindowsCredential(const FString& Url, const FString& Token)
{
    const FWindowsCredentialApi& Api = GetCredentialApi();
    if (!Api.IsAvailable())
    {
        return false;
    }

    TArray<uint8> Bytes;
    Bytes.Reserve(64);
    for (const TCHAR Char : Token)
    {
        Bytes.Add(static_cast<uint8>(Char));
    }

    const FString Target = MakeCredentialTarget(Url);
    CREDENTIALW Credential = {};
    Credential.Type = CRED_TYPE_GENERIC;
    Credential.TargetName = const_cast<LPWSTR>(*Target);
    Credential.CredentialBlobSize = static_cast<DWORD>(Bytes.Num());
    Credential.CredentialBlob = Bytes.GetData();
    Credential.Persist = CRED_PERSIST_LOCAL_MACHINE;

    // Verify that this token can actually be recovered after the write.
    return Api.Write(&Credential, 0) != 0 &&
        ReadWindowsCredential(Url) == Token;
}

bool SaveEncryptedFallback(const FString& Url, const FString& Token)
{
    const FWindowsDpapi& Api = GetDpapi();
    if (!Api.IsAvailable())
    {
        return false;
    }

    TArray<uint8> Bytes;
    Bytes.Reserve(64);
    for (const TCHAR Char : Token)
    {
        Bytes.Add(static_cast<uint8>(Char));
    }

    DATA_BLOB Input = {
        static_cast<DWORD>(Bytes.Num()), Bytes.GetData()
    };
    DATA_BLOB Protected = {};
    const BOOL bEncrypted = Api.Protect(
        &Input, L"MistLand automatic login", nullptr, nullptr, nullptr,
        CRYPTPROTECT_UI_FORBIDDEN, &Protected);

    if (!bEncrypted || Protected.pbData == nullptr ||
        Protected.cbData == 0 || Protected.cbData > 4096)
    {
        if (Protected.pbData)
        {
            Api.Free(reinterpret_cast<HLOCAL>(Protected.pbData));
        }
        return false;
    }

    TArray<uint8> Encrypted;
    Encrypted.Append(Protected.pbData, Protected.cbData);
    Api.Free(reinterpret_cast<HLOCAL>(Protected.pbData));

    const FString Path = GetEncryptedFallbackPath(Url);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
    return FFileHelper::SaveArrayToFile(
        TArrayView64<const uint8>(Encrypted.GetData(), Encrypted.Num()),
        *Path, &IFileManager::Get(), 0);
}

FString ReadEncryptedFallback(const FString& Url)
{
    const FWindowsDpapi& Api = GetDpapi();
    if (!Api.IsAvailable())
    {
        return FString();
    }

    TArray<uint8> Encrypted;
    if (!FFileHelper::LoadFileToArray(
            Encrypted, *GetEncryptedFallbackPath(Url), 0) ||
        Encrypted.IsEmpty() || Encrypted.Num() > 4096)
    {
        return FString();
    }

    DATA_BLOB Input = {
        static_cast<DWORD>(Encrypted.Num()), Encrypted.GetData()
    };
    DATA_BLOB Plain = {};
    const BOOL bDecrypted = Api.Unprotect(
        &Input, nullptr, nullptr, nullptr, nullptr,
        CRYPTPROTECT_UI_FORBIDDEN, &Plain);

    FString Token;
    if (bDecrypted && Plain.pbData != nullptr && Plain.cbData == 64)
    {
        for (DWORD Index = 0; Index < Plain.cbData; ++Index)
        {
            Token.AppendChar(static_cast<TCHAR>(Plain.pbData[Index]));
        }
    }

    if (Plain.pbData)
    {
        // Decrypted bytes must never remain in a persistent file or log.
        FMemory::Memzero(Plain.pbData, Plain.cbData);
        Api.Free(reinterpret_cast<HLOCAL>(Plain.pbData));
    }

    return IsToken(Token) ? Token : FString();
}
#endif
}

bool MistLandRememberMe::Save(
    const FString& AccountApiUrl, const FString& RefreshToken)
{
#if PLATFORM_WINDOWS
    if (AccountApiUrl.IsEmpty() || !IsToken(RefreshToken))
    {
        return false;
    }

    if (SaveWindowsCredential(AccountApiUrl, RefreshToken))
    {
        // Never keep a stale fallback token after rotation.
        ForgetEncryptedFallback(AccountApiUrl);
        return true;
    }

    // Fallback is Windows-user-bound DPAPI ciphertext, not a password or
    // a plaintext session in .ini, logs, Project Config or Source.
    if (!SaveEncryptedFallback(AccountApiUrl, RefreshToken) ||
        ReadEncryptedFallback(AccountApiUrl) != RefreshToken)
    {
        return false;
    }

    // An older credential in Credential Manager must never shadow the
    // newly rotated DPAPI fallback on the next start.
    const FWindowsCredentialApi& Api = GetCredentialApi();
    if (Api.IsAvailable())
    {
        const FString Target = MakeCredentialTarget(AccountApiUrl);
        Api.Delete(*Target, CRED_TYPE_GENERIC, 0);
    }
    return true;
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

    // Prefer a DPAPI fallback if present: a failed WinCred replacement
    // can leave a stale record for a token already rotated by the site.
    const FString ProtectedToken = ReadEncryptedFallback(AccountApiUrl);
    return !ProtectedToken.IsEmpty()
        ? ProtectedToken : ReadWindowsCredential(AccountApiUrl);
#else
    return FString();
#endif
}

void MistLandRememberMe::Forget(const FString& AccountApiUrl)
{
#if PLATFORM_WINDOWS
    if (AccountApiUrl.IsEmpty())
    {
        return;
    }

    const FWindowsCredentialApi& Api = GetCredentialApi();
    if (Api.IsAvailable())
    {
        const FString Target = MakeCredentialTarget(AccountApiUrl);
        Api.Delete(*Target, CRED_TYPE_GENERIC, 0);
    }
    ForgetEncryptedFallback(AccountApiUrl);
#endif
}
