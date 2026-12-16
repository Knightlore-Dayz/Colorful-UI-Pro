// WLG Loading Screen — We Like Gaming branding on top of Colorful UI Pro.
//
// This addon never edits the Colorful-UI folder. Everything WLG-specific lives
// here and uses modded classes, so "Sync fork" on GitHub can pull Colorful UI
// updates without conflicts.
//
// Ship both PBOs in one mod folder:
//   @WLG_LoadingScreen\Addons\Colorful-UI.pbo
//   @WLG_LoadingScreen\Addons\WLG_LoadingScreen.pbo

class CfgPatches
{
	class WLG_LoadingScreen
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		// ColorfulUI must compile first so our modded classes sit on top of its.
		requiredAddons[] = {"ColorfulUI"};
	};
};

class CfgMods
{
	class WLG_LoadingScreen
	{
		name = "WLG Loading Screen";
		dir = "WLG_LoadingScreen";
		author = "We Like Gaming";
		credits = "Colorful UI by DayZ n' Chill (CC BY-NC 4.0)";
		creditsJson = "WLG_LoadingScreen/Data/Credits.json";
		type = "mod";

		dependencies[] = {"Game", "Mission"};
		class defs
		{
			class gameScriptModule    { files[] = {"WLG_LoadingScreen/Scripts/3_Game"}; };
			class missionScriptModule { files[] = {"WLG_LoadingScreen/Scripts/5_Mission"}; };
		};
	};
};
