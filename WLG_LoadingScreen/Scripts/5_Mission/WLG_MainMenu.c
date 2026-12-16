// WLG_MainMenu.c — server list above the Play button, WLG logo, per-server backgrounds.
// Sits on top of Colorful-UI/Scripts/5_Mission/GUI/CUI/menus/MainMenu.c.

class WLGLS_ServerRow : ScriptedWidgetEventHandler
{
	protected MainMenu     m_Menu;
	protected WLGLS_Server   m_Server;
	protected bool         m_IsCurrent;

	protected ButtonWidget m_Button;
	protected ImageWidget  m_Bg, m_Bar;
	protected TextWidget   m_Label, m_Sub;

	static const string PIXEL = "Colorful-UI/GUI/textures/Shared/PixelMask_White.edds";

	void WLGLS_ServerRow(MainMenu menu, Widget root, WLGLS_Server server, bool isCurrent)
	{
		m_Menu      = menu;
		m_Server    = server;
		m_IsCurrent = isCurrent;

		m_Button = ButtonWidget.Cast(root);
		m_Bg     = ImageWidget.Cast(root.FindAnyWidget("WLGServerRow_bg"));
		m_Bar    = ImageWidget.Cast(root.FindAnyWidget("WLGServerRow_bar"));
		m_Label  = TextWidget.Cast(root.FindAnyWidget("WLGServerRow_label"));
		m_Sub    = TextWidget.Cast(root.FindAnyWidget("WLGServerRow_sub"));

		if (m_Bg)  m_Bg.LoadImageFile(0, PIXEL);
		if (m_Bar) m_Bar.LoadImageFile(0, PIXEL);

		if (m_Label) m_Label.SetText(server.Name);
		if (m_Sub)   m_Sub.SetText(SubText());

		if (m_Button) m_Button.SetHandler(this);
		ApplyStyle(false);
	}

	void Dispose()
	{
		if (m_Button) m_Button.SetHandler(null);
		m_Button = null;
		m_Menu = null;
	}

	protected string SubText()
	{
		if (!m_Server.HasAddress()) return "Address not set";

		string sub = m_Server.Subtitle;
		if (m_IsCurrent)
		{
			if (sub != "") return "Your server  |  " + sub;
			return "Your server";
		}
		return sub;
	}

	protected void ApplyStyle(bool hover)
	{
		int brand = colorScheme.BrandColor();
		int r = (brand >> 16) & 0xFF;
		int g = (brand >> 8) & 0xFF;
		int b = brand & 0xFF;

		bool usable = m_Server.HasAddress();

		if (m_Bg)
		{
			if (m_IsCurrent)  m_Bg.SetColor(ARGB(210, r, g, b));
			else if (hover)   m_Bg.SetColor(ARGB(110, r, g, b));
			else              m_Bg.SetColor(ARGB(140, 0, 0, 0));
		}

		if (m_Bar)
		{
			m_Bar.Show(m_IsCurrent || hover);
			m_Bar.SetColor(UIColor.White());
		}

		int text = colorScheme.PrimaryText();
		if (!usable) text = colorScheme.DisabledText();

		if (m_Label) m_Label.SetColor(text);
		if (m_Sub)
		{
			if (m_IsCurrent) m_Sub.SetColor(text);
			else             m_Sub.SetColor(colorScheme.SecondaryText());
		}
	}

	override bool OnMouseEnter(Widget w, int x, int y)
	{
		if (w != m_Button) return false;
		ApplyStyle(true);
		if (m_Menu) m_Menu.WLGLS_PreviewServer(m_Server);
		return true;
	}

	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		if (w != m_Button) return false;
		ApplyStyle(false);
		if (m_Menu) m_Menu.WLGLS_PreviewServer(null);
		return true;
	}

	override bool OnFocus(Widget w, int x, int y)
	{
		return OnMouseEnter(w, x, y);
	}

	override bool OnFocusLost(Widget w, int x, int y)
	{
		return OnMouseLeave(w, null, x, y);
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w != m_Button) return false;
		if (button != MouseState.LEFT) return false;
		if (m_Menu) m_Menu.WLGLS_JoinServer(m_Server);
		return true;
	}
}

modded class MainMenu
{
	protected Widget m_WLGLSPanel;
	protected ref array<ref WLGLS_ServerRow> m_WLGLSRows;
	protected WLGLS_Server m_WLGLSCurrent;
	protected int m_WLGLSPlaceRetries;

	static const float WLGLS_ROW_H   = 50;
	static const float WLGLS_ROW_GAP = 6;
	static const float WLGLS_HEAD_H  = 34;

	override Widget Init()
	{
		Widget root = super.Init();
		if (!root || ErrorTestScreen) return root;

		m_WLGLSCurrent = WLGLS.MenuServer();

		WLGLS.ApplyLogo(m_Logo);
		WLGLS_ShowBackground(m_WLGLSCurrent);

		// Big Play button joins the current server. With no usable WLG server
		// configured it keeps Colorful UI's normal Play behaviour.
		if (m_WLGLSCurrent && m_WLGLSCurrent.HasAddress())
			cuiElmnt.proBtnCB(this, ButtonWidget.Cast(m_Play), "#main_menu_play", colorScheme.PrimaryText(), colorScheme.ButtonHover(), this, "WLGLS_PlayCurrent");

		WLGLS_BuildServerList();
		return root;
	}

	override void OnShow()
	{
		super.OnShow();
		WLGLS_SchedulePlace();
	}

	// SERVER LIST --------------------------------------------------------------

	protected void WLGLS_BuildServerList()
	{
		WLGLS_ClearRows();
		if (WLGLS.Servers().Count() == 0) return;

		m_WLGLSPanel = GetGame().GetWorkspace().CreateWidgets("WLG_LoadingScreen/GUI/layouts/wlg.serverlist.layout", layoutRoot);
		if (!m_WLGLSPanel) return;

		TextWidget header = TextWidget.Cast(m_WLGLSPanel.FindAnyWidget("WLGServerHeader"));
		if (header) header.SetColor(colorScheme.BrandColor());

		Widget rowsRoot = m_WLGLSPanel.FindAnyWidget("WLGServerRows");
		if (!rowsRoot) return;

		m_WLGLSRows = new array<ref WLGLS_ServerRow>();
		float y = 0;

		foreach (WLGLS_Server server : WLGLS.Servers())
		{
			if (!server) continue;

			Widget rowRoot = GetGame().GetWorkspace().CreateWidgets("WLG_LoadingScreen/GUI/layouts/wlg.serverrow.layout", rowsRoot);
			if (!rowRoot) continue;

			rowRoot.SetPos(0, y);
			y += WLGLS_ROW_H + WLGLS_ROW_GAP;

			m_WLGLSRows.Insert(new WLGLS_ServerRow(this, rowRoot, server, server == m_WLGLSCurrent));
		}

		float w, h;
		rowsRoot.GetSize(w, h);
		rowsRoot.SetSize(w, y);
		m_WLGLSPanel.GetSize(w, h);
		m_WLGLSPanel.SetSize(w, WLGLS_HEAD_H + y);

		WLGLS_SchedulePlace();
	}

	protected void WLGLS_ClearRows()
	{
		if (m_WLGLSRows)
		{
			foreach (WLGLS_ServerRow row : m_WLGLSRows)
			{
				if (row) row.Dispose();
			}
			m_WLGLSRows.Clear();
		}
		if (m_WLGLSPanel)
		{
			m_WLGLSPanel.Unlink();
			m_WLGLSPanel = null;
		}
	}

	// The panel sits just above Colorful UI's Play button, right-aligned with it,
	// so it follows the button wherever the layout and safe zone put it.
	protected void WLGLS_SchedulePlace()
	{
		m_WLGLSPlaceRetries = 0;
		if (!GetGame()) return;
		GetGame().GetCallQueue(CALL_CATEGORY_GUI).Remove(this.WLGLS_Place);
		GetGame().GetCallQueue(CALL_CATEGORY_GUI).CallLater(this.WLGLS_Place, 0, false);
	}

	protected void WLGLS_Place()
	{
		if (!m_WLGLSPanel || !m_Play || !layoutRoot) return;

		layoutRoot.Update();

		float px, py, pw, ph;
		m_Play.GetScreenPos(px, py);
		m_Play.GetScreenSize(pw, ph);

		if (pw <= 0 && m_WLGLSPlaceRetries < 20)
		{
			m_WLGLSPlaceRetries++;
			GetGame().GetCallQueue(CALL_CATEGORY_GUI).CallLater(this.WLGLS_Place, 50, false);
			return;
		}

		float rx, ry;
		layoutRoot.GetScreenPos(rx, ry);

		float w, h;
		m_WLGLSPanel.GetSize(w, h);
		m_WLGLSPanel.SetPos(px + pw - w - rx, py - h - 12 - ry);
	}

	// ACTIONS ------------------------------------------------------------------

	void WLGLS_PlayCurrent()
	{
		WLGLS_JoinServer(m_WLGLSCurrent);
	}

	void WLGLS_JoinServer(WLGLS_Server server)
	{
		if (!server) return;

		if (!server.HasAddress())
		{
			Print("[WLG] Server '" + server.Id + "' has no IP/port in servers.json yet.");
			return;
		}

		WLGLS.SetPendingServer(server);

		if (server.QueryPort > 0)
			g_Game.ConnectFromServerBrowserEx(server.Ip, server.Port, server.QueryPort, server.Password);
		else
			g_Game.ConnectFromServerBrowser(server.Ip, server.Port, server.Password);
	}

	// Hovering a server shows its background; leaving restores the current one.
	void WLGLS_PreviewServer(WLGLS_Server server)
	{
		if (server) WLGLS_ShowBackground(server);
		else        WLGLS_ShowBackground(m_WLGLSCurrent);
	}

	protected void WLGLS_ShowBackground(WLGLS_Server server)
	{
		if (!m_Background || EnableMenuVideo) return;
		WLGLS.LoadImage(m_Background, WLGLS.MainMenuImage(server));
	}

	void ~MainMenu()
	{
		if (GetGame()) GetGame().GetCallQueue(CALL_CATEGORY_GUI).Remove(this.WLGLS_Place);
		WLGLS_ClearRows();
	}
}

// Same WLG logo and background on the credits screen.
modded class CreditsMenu
{
	override Widget Init()
	{
		Widget root = super.Init();
		if (m_CuiBackground && !EnableMenuVideo)
			WLGLS.LoadImage(m_CuiBackground, WLGLS.MainMenuImage(WLGLS.MenuServer()));
		return root;
	}
}

modded class InGameMenu
{
	override Widget Init()
	{
		Widget root = super.Init();
		WLGLS.ApplyLogo(m_Logo);
		return root;
	}
}

modded class LogoutMenu
{
	override Widget Init()
	{
		Widget root = super.Init();
		WLGLS.ApplyLogo(m_Logo);
		return root;
	}
}

modded class RespawnDialogue
{
	override Widget Init()
	{
		Widget root = super.Init();
		WLGLS.ApplyLogo(m_Logo);
		return root;
	}
}
