// MistLand dedicated server target (Windows/Linux).
using UnrealBuildTool;
using System.Collections.Generic;

public class MistLand_ClientServerTarget : TargetRules
{
    public MistLand_ClientServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("MistLand_Client");
    }
}
