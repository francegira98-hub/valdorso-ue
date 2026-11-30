// Valdorso - Il server dedicato (29/11/2026, scritto da Claude; v0.2.8, voce 1 "il server vero").
// Si costruisce SOLO con Unreal compilato dai sorgenti (V:\UE_5.8_Sorgenti), dalla copia V:\ValdorsoServer,
// con Tools\Costruisci il server.cmd. Con l'Unreal del Launcher questo file non serve e non da' fastidio:
// l'editor di tutti i giorni si compila come sempre (Development Editor).

using UnrealBuildTool;
using System.Collections.Generic;

public class ValdorsoServerTarget : TargetRules
{
	public ValdorsoServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Valdorso");
	}
}
