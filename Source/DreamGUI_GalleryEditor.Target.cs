using UnrealBuildTool;

public class DreamGUI_GalleryEditorTarget : TargetRules
{
	public DreamGUI_GalleryEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("DreamGUI_Gallery");
	}
}
