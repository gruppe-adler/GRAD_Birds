//! Red vignette on the screen of a player whom a mobbing bird has struck.
//! The picture is the game's own suppression vignette, tinted red; the widget
//! comes from GZ_BirdHitVignette.layout and fades out on a callqueue timer,
//! so no frame hook is needed. Nothing is shown on machines without a screen.
class GZ_BirdVignette
{
	protected static Widget s_wRoot;
	protected static ImageWidget s_wImage;
	protected static float s_fStrength = 0;	// 1 right after the hit, 0 when it is gone
	protected static bool s_bFading = false;

	protected static const string LAYOUT = "{B0FD2C80E2785AA2}UI/layouts/HUD/GZ_BirdHitVignette.layout";
	protected static const float PEAK = 0.85;	// opacity right after the hit
	protected static const float FADE = 1.2;	// s from the hit until it is gone
	protected static const int STEP_MS = 30;	// ms between two steps of the fade

	//------------------------------------------------------------------------------------------------
	//! A bird has struck the player at this machine: flash and fade out
	static void Flash()
	{
		ArmaReforgerScripted game = GetGame();
		if (!game)
			return;

		if (!s_wImage)
			Create();
		if (!s_wImage)
			return;

		s_fStrength = 1;
		s_wImage.SetEnabled(true);
		s_wImage.SetVisible(true);
		Apply();
		if (!s_bFading)
		{
			s_bFading = true;
			game.GetCallqueue().CallLater(Step, STEP_MS, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The play world is gone and the widget with it: nothing may be touched any more
	static void Forget()
	{
		ArmaReforgerScripted game = GetGame();
		if (game && game.GetCallqueue())
			game.GetCallqueue().Remove(Step);

		s_wRoot = null;
		s_wImage = null;
		s_fStrength = 0;
		s_bFading = false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Create()
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return;

		s_wRoot = workspace.CreateWidgets(LAYOUT);
		if (!s_wRoot)
			return;

		s_wImage = ImageWidget.Cast(s_wRoot.FindAnyWidget("Vignette"));
	}

	//------------------------------------------------------------------------------------------------
	protected static void Apply()
	{
		if (s_wImage)
			s_wImage.SetOpacity(PEAK * s_fStrength);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Step()
	{
		s_fStrength -= STEP_MS * 0.001 / FADE;
		if (s_fStrength > 0)
		{
			Apply();
			return;
		}

		s_fStrength = 0;
		s_bFading = false;
		if (s_wImage)
		{
			s_wImage.SetVisible(false);
			s_wImage.SetEnabled(false);
		}

		ArmaReforgerScripted game = GetGame();
		if (game && game.GetCallqueue())
			game.GetCallqueue().Remove(Step);
	}
}
