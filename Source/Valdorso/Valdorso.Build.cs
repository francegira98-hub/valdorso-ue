// Copyright Epic Games, Inc. All Rights Reserved.
// Modificato per Valdorso: aggiunto il Gameplay Ability System (GameplayAbilities, GameplayTags, GameplayTasks),
// il Motion Warping e SlateCore (per il menu scritto in C++); Json, JsonUtilities e OpenSSL per l'archivista degli account.

using UnrealBuildTool;

public class Valdorso : ModuleRules
{
    public Valdorso(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "AIModule",
            "StateTreeModule",
            "GameplayStateTreeModule",
            "UMG",
            "Slate",
            "SlateCore",
            "GameplayAbilities",
            "GameplayTags",
            "GameplayTasks",
            "MotionWarping"
        });

        // Archivista degli account (v0.1.2): file JSON e OpenSSL per le impronte delle password.
        PrivateDependencyModuleNames.AddRange(new string[] { "Json", "JsonUtilities", "NetCore", "ApplicationCore" });

        // (29/12, v0.2.11 voce 2) i pavimenti delle case tolgono l'erba del paesaggio sotto di se' (ALandscapeProxy::AddExclusionBox).
        PrivateDependencyModuleNames.Add("Landscape");

        // (28/10) I capelli dei MetaHuman (GroomComponent), per il ritratto del Registro.
        PrivateDependencyModuleNames.Add("HairStrandsCore");

        // (13/11) La tavolozza degli occhi (ValdorsoAspettoComponent.cpp) si legge da un file .csv: nel gioco pacchettizzato
        // non c'era ("non trovo la tavolozza degli occhi" nel registro del launcher). Così il pacchetto lo porta con sé,
        // accanto al gioco, nello stesso posto (Valdorso/Plugins/VoltoValdorso/Dati).
        RuntimeDependencies.Add("$(ProjectDir)/Plugins/VoltoValdorso/Dati/ColoriOcchi.csv", StagedFileType.NonUFS);

        // (07/11) Lo stato del mondo: il server lo dà a una pagina (HTTPServer), il menu la legge (HTTP).
        PrivateDependencyModuleNames.AddRange(new string[] { "HTTP", "HTTPServer" });
        AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenSSL");

        PublicIncludePaths.AddRange(new string[] {
            "Valdorso",
            "Valdorso/Variant_Platforming",
            "Valdorso/Variant_Platforming/Animation",
            "Valdorso/Variant_Combat",
            "Valdorso/Variant_Combat/AI",
            "Valdorso/Variant_Combat/Animation",
            "Valdorso/Variant_Combat/Gameplay",
            "Valdorso/Variant_Combat/Interfaces",
            "Valdorso/Variant_Combat/UI",
            "Valdorso/Variant_SideScrolling",
            "Valdorso/Variant_SideScrolling/AI",
            "Valdorso/Variant_SideScrolling/Gameplay",
            "Valdorso/Variant_SideScrolling/Interfaces",
            "Valdorso/Variant_SideScrolling/UI"
        });

        // Uncomment if you are using Slate UI
        // PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

        // Uncomment if you are using online features
        // PrivateDependencyModuleNames.Add("OnlineSubsystem");

        // To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
    }
}
