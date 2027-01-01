//! Play-world guard & teardown hook for standalone GRAD Birds.
//! In Workbench, GetGame().InPlayMode() stays true after Play stops and play-world entities can be freed
//! without OnBeforeWorldCleanup / OnGameEnd. Check() detects world teardown and clears all Bird statics
//! without touching freed entities.
class GZ_BirdPlay
{
	protected static BaseWorld s_World;
	protected static ArmaReforgerScripted s_WatchGame;

	//------------------------------------------------------------------------------------------------
	static bool In(IEntity owner)
	{
		ArmaReforgerScripted game = GetGame();
		if (!game || !game.InPlayMode())
			return false;

		if (!owner)
			return true;

		BaseWorld world = owner.GetWorld();
		if (!world || world.IsEditMode())
			return false;

		BaseWorld gameWorld = game.GetWorld();
		if (gameWorld && gameWorld != world)
			return false;

		Watch(game, world);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! True when static Bird lists belong to a play world that is no longer active
	static bool Gone()
	{
		if (!s_World)
			return false;

		ArmaReforgerScripted game = GetGame();
		return !game || !game.InPlayMode() || game.GetWorld() != s_World;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Watch(ArmaReforgerScripted game, BaseWorld world)
	{
		if (world != s_World)
		{
			if (s_World)
				Forget("a new play world started");

			s_World = world;
		}

		if (game == s_WatchGame)
			return;

		s_WatchGame = game;
		game.GetCallqueue().CallLater(Check, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Check()
	{
		if (Gone())
			Forget("play world stopped");
	}

	//------------------------------------------------------------------------------------------------
	//! Clears all static Bird caches without dereferencing freed play-world entities
	static void Forget(string why)
	{
		Print("GZ_BirdPlay: " + why + ": bird lists emptied");
		s_World = null;
		GZ_BirdBenchmark.CleanupPlayHooks(true);
		GZ_BirdBehaviourTests.CleanupPlayHooks(true);
		GZ_BirdFlock.ForgetWorld();
		GZ_BirdVignette.Forget();
	}
}

modded class ArmaReforgerScripted
{
	override bool OnGameStart()
	{
		bool ok = super.OnGameStart();
		GZ_BirdBenchmark.InitPlayHooks();
		GZ_BirdBehaviourTests.InitPlayHooks();
		return ok;
	}

	override protected void OnBeforeWorldCleanup()
	{
		GZ_BirdBenchmark.CleanupPlayHooks(false);
		GZ_BirdBehaviourTests.CleanupPlayHooks(false);
		GZ_BirdFlock.ForgetWorld();
		super.OnBeforeWorldCleanup();
	}

	override void OnGameEnd()
	{
		GZ_BirdBenchmark.CleanupPlayHooks(false);
		GZ_BirdBehaviourTests.CleanupPlayHooks(false);
		GZ_BirdFlock.ForgetWorld();
		super.OnGameEnd();
	}
}
