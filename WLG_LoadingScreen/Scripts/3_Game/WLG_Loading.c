// WLG_Loading.c — per-server images on the loading, login and queue screens.
// Sits on top of Colorful-UI/Scripts/3_Game/Systems/Loading.c and Hints.c.

// Game/world loading screen.
modded class LoadingScreen
{
	override void Show()
	{
		super.Show();
		if (!CustomLoadingScreens) return;

		WLGLS_Server server = WLGLS.LoadingServer();
		WLGLS.LoadImage(m_Background, WLGLS.LoadingImage(server, -1));
		WLGLS.ApplyLogo(m_Logo);
	}
}

// "Connecting in X" login timer.
modded class LoginTimeBase
{
	override Widget Init()
	{
		Widget root = super.Init();
		if (!CustomLoadingScreens || !root) return root;

		WLGLS_Server server = WLGLS.LoadingServer();
		WLGLS.LoadImage(m_Background, WLGLS.MainMenuImage(server));
		WLGLS.ApplyLogo(m_Logo);
		return root;
	}
}

// The rotating full-screen hint images on the login/queue screens become the
// current server's loading screens. Hint text is left as Colorful UI has it.
modded class UiHintPanelLoading
{
	override protected void SetHintImage()
	{
		super.SetHintImage();
		if (!CustomLoadingScreens || !m_UiHintImage) return;
		if (s_HintImageHidden) return;

		WLGLS_Server server = WLGLS.LoadingServer();
		array<string> images = WLGLS.LoadingImages(server);
		if (!images || images.Count() == 0) return;

		int index = m_PageIndex;
		if (index < 0) index = 0;

		m_UiHintImage.Show(true);
		WLGLS.LoadImage(m_UiHintImage, WLGLS.LoadingImage(server, index));
	}
}
