using UnrealBuildTool;

public class DreamGUI_GalleryTarget : TargetRules
{
	public DreamGUI_GalleryTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("DreamGUI_Gallery");
	}
}
