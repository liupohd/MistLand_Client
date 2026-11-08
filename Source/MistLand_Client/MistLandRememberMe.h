#pragma once

#include "CoreMinimal.h"

/**
 * User-scoped Windows Credential Manager storage for a 30-day web refresh
 * credential. Never writes a password or token to Config/Saved/Source.
 * For other platforms, remember-me is deliberately unavailable.
 */
namespace MistLandRememberMe
{
    bool Save(const FString& AccountApiUrl, const FString& RefreshToken);
    FString Load(const FString& AccountApiUrl);
    void Forget(const FString& AccountApiUrl);
}
