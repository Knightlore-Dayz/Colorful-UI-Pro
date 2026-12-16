// WLGLS_Config.c — server list, server detection and image helpers.
//
// Everything is driven by WLG_LoadingScreen/Data/servers.json, which ships
// inside the PBO. The same mod runs on all WLG servers; the client works out
// which server it is on (or heading to) and picks that server's images.

class WLGLS_Server
{
	string Id;
	string Name;
	string Subtitle;
	string Ip;
	int    Port;
	int    QueryPort;
	string Password;
	string MainMenu;
	ref array<string> LoadingScreens;

	bool HasAddress()
	{
		return Ip != "" && Ip != "0.0.0.0" && Port > 0;
	}

	// Ports are compared against the game port and the Steam query port, since
	// different connect paths report different ones.
	bool Matches(string ip, int port)
	{
		if (!HasAddress() || ip == "") return false;

		string a = Ip;
		string b = ip;
		a.ToLower();
		b.ToLower();
		if (a != b) return false;

		return port <= 0 || port == Port || (QueryPort > 0 && port == QueryPort);
	}
}

class WLGLS_Config
{
	string Logo;
	string DefaultMainMenu;
	ref array<string> DefaultLoadingScreens;
	string DefaultServerId;
	ref array<ref WLGLS_Server> Servers;
}

class WLGLS
{
	static const string CONFIG_PATH   = "WLG_LoadingScreen/Data/servers.json";
	static const string PROFILE_KEY   = "wlg_last_server";

	// Used when a WLG image is missing, so a forgotten file never leaves a black screen.
	static const string CUI_LOGO      = "Colorful-UI/GUI/textures/Shared/Colorful UI Logo.edds";
	static const string CUI_MAINMENU  = "Colorful-UI/GUI/textures/LoadScreens/MainMenu.edds";

	protected static ref WLGLS_Config s_Config;
	protected static string s_PendingServerId;

	// CONFIG -----------------------------------------------------------------

	static WLGLS_Config Config()
	{
		if (s_Config) return s_Config;

		string error;
		if (!JsonFileLoader<WLGLS_Config>.LoadFile(CONFIG_PATH, s_Config, error) || !s_Config)
		{
			Print("[WLG] Could not read " + CONFIG_PATH + ": " + error);
			s_Config = new WLGLS_Config();
		}

		if (!s_Config.Servers)               s_Config.Servers = new array<ref WLGLS_Server>();
		if (!s_Config.DefaultLoadingScreens) s_Config.DefaultLoadingScreens = new array<string>();

		foreach (WLGLS_Server s : s_Config.Servers)
		{
			if (s && !s.LoadingScreens) s.LoadingScreens = new array<string>();
		}

		return s_Config;
	}

	static array<ref WLGLS_Server> Servers()
	{
		return Config().Servers;
	}

	static WLGLS_Server FindById(string id)
	{
		if (id == "") return null;
		foreach (WLGLS_Server s : Servers())
		{
			if (s && s.Id == id) return s;
		}
		return null;
	}

	static WLGLS_Server FindByAddress(string ip, int port)
	{
		foreach (WLGLS_Server s : Servers())
		{
			if (s && s.Matches(ip, port)) return s;
		}
		return null;
	}

	static WLGLS_Server DefaultServer()
	{
		WLGLS_Server s = FindById(Config().DefaultServerId);
		if (s) return s;
		if (Servers().Count() > 0) return Servers()[0];
		return null;
	}

	// WHICH SERVER ------------------------------------------------------------

	// Main menu: the server the player last played on, else the default.
	static WLGLS_Server MenuServer()
	{
		WLGLS_Server s;
		string ip;
		int port;

		DayZGame game = DayZGame.Cast(GetGame());
		if (game && game.GetLastVisitedServer(ip, port))
		{
			s = FindByAddress(ip, port);
			if (s) return s;
		}

		string savedId;
		if (GetGame() && GetGame().GetProfileString(PROFILE_KEY, savedId))
		{
			s = FindById(savedId);
			if (s) return s;
		}

		return DefaultServer();
	}

	// Loading and login screens: the server being joined right now.
	static WLGLS_Server LoadingServer()
	{
		WLGLS_Server s = FindById(s_PendingServerId);
		if (s) return s;

		string ip;
		int port;

		// Set by every vanilla connect path (server browser, launcher, Play, our buttons).
		DayZGame game = DayZGame.Cast(GetGame());
		if (game && game.WLGLS_GetConnectTarget(ip, port))
		{
			s = FindByAddress(ip, port);
			if (s) return s;
		}

		if (GetGame() && GetGame().GetHostAddress(ip, port))
		{
			s = FindByAddress(ip, port);
			if (s) return s;
		}

		// Launched straight into a server by the DayZ Launcher (-connect=ip -port=xxxx).
		string cliPort;
		if (GetCLIParam("connect", ip))
		{
			GetCLIParam("port", cliPort);
			s = FindByAddress(ip, cliPort.ToInt());
			if (s) return s;
		}

		return MenuServer();
	}

	static void SetPendingServer(WLGLS_Server s)
	{
		if (!s) return;
		s_PendingServerId = s.Id;
		if (GetGame())
		{
			GetGame().SetProfileString(PROFILE_KEY, s.Id);
			GetGame().SaveProfile();
		}
	}

	// IMAGES -----------------------------------------------------------------

	static string MainMenuImage(WLGLS_Server s)
	{
		if (s && s.MainMenu != "") return s.MainMenu;
		if (Config().DefaultMainMenu != "") return Config().DefaultMainMenu;
		return CUI_MAINMENU;
	}

	static array<string> LoadingImages(WLGLS_Server s)
	{
		if (s && s.LoadingScreens && s.LoadingScreens.Count() > 0) return s.LoadingScreens;
		return Config().DefaultLoadingScreens;
	}

	// index < 0 = one random pick per game session. LoadingScreen.Show() runs several
	// times during a single load, so re-rolling each time would make it flicker.
	protected static int s_RandomPick = -1;

	static string LoadingImage(WLGLS_Server s, int index)
	{
		array<string> list = LoadingImages(s);
		if (!list || list.Count() == 0) return MainMenuImage(s);
		if (index < 0)
		{
			if (s_RandomPick < 0) s_RandomPick = Math.RandomInt(0, 1000);
			index = s_RandomPick;
		}
		return list[index % list.Count()];
	}

	// Loads the first image that exists: wanted, then the WLG default, then Colorful UI's.
	static void LoadImage(ImageWidget w, string wanted)
	{
		if (!w) return;
		if (wanted != "" && w.LoadImageFile(0, wanted)) return;
		if (Config().DefaultMainMenu != "" && w.LoadImageFile(0, Config().DefaultMainMenu)) return;
		w.LoadImageFile(0, CUI_MAINMENU);
	}

	static void ApplyLogo(ImageWidget w)
	{
		if (!w) return;
		string logo = Config().Logo;
		if (logo == "" || !w.LoadImageFile(0, logo))
			w.LoadImageFile(0, CUI_LOGO);
		w.SetFlags(WidgetFlags.STRETCH);
	}
}

modded class DayZGame
{
	// m_ConnectAddress/m_ConnectPort are set by ConnectFromServerBrowser, ConnectFromJoin
	// and ConnectFromCLI before the loading screens appear.
	bool WLGLS_GetConnectTarget(out string ip, out int port)
	{
		ip = m_ConnectAddress;
		port = m_ConnectPort;
		return ip != "";
	}
}
