using UnrealBuildTool;

public class DreamGUI_Gallery : ModuleRules
{
	public DreamGUI_Gallery(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
		PrivateDependencyModuleNames.AddRange(new[] {
			"DreamGUI", "DreamGUIInput", "DreamGUIControls", "DreamGUIRenderer", "DreamGUIExtensions", "DreamGUIXR", "HeadMountedDisplay",
			"RHI", "RenderCore", "ProceduralMeshComponent", "Json", "ApplicationCore", "Slate", "SlateCore"
		});
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new[] { "MeshDescription", "AssetRegistry", "PhysicsCore" });
		}
	}
}
