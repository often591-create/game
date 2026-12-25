using UnrealBuildTool;
public class NeonDrive : ModuleRules
{
    public NeonDrive(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {"Core","CoreUObject","Engine","InputCore","RHI","RenderCore"});
        PrivateDependencyModuleNames.Add("ProceduralMeshComponent");
        if (Target.Platform == UnrealTargetPlatform.Android && Target.Configuration != UnrealTargetConfiguration.Shipping)
        {
            AdditionalPropertiesForReceipt.Add("AndroidPlugin",
                System.IO.Path.Combine(ModuleDirectory, "Android", "Launch_UPL.xml"));
        }
    }
}
