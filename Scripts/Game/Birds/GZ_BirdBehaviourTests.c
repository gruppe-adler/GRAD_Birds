//! Automated in-engine behaviour tests for the wanted bird behaviours: no bird flies
//! through a building any more, and curiosity markers are actually visited. Started like
//! the benchmark: a file `gz_bird_behaviour.req` in the profile folder starts a run, its
//! first line says how many seconds to measure (30 to 600, default 120). The verdict goes
//! to the script.log, one line per test, prefixed with [GZ_BirdBehaviours].
//!
//! What it measures, while the game runs:
//!   T0 sanity:   there are flocks, and birds fly where the camera stands
//!   T1 walls:    every flying bird's travelled way is sampled with the wing-wide ball
//!                twice a second; a blocked piece is a way through a building. The verdict
//!                is blocked pieces per flying-bird-minute; takeoff hits in the first
//!                quarter of a piece count as seat contact, like the flight path trace
//!   T2 curiosity: every marker that invites a kind of the flocks within 70 m must be
//!                visited at least once in the window, in flight or landed
//!
//! The camera decides which flocks are active: stand where the birds fly, GM or on foot,
//! start the run, and read the script.log afterwards.
//!
//! Like the benchmark, the run also writes its verdict to `gz_bird_behaviour_result.json`
//! in the profile folder, one line of JSON, so Docs/birds/bird_behaviour.py can start a
//! run and wait for its result without reading any log.

class GZ_BirdTestFlock
{
	GZ_BirdFlock m_Flock;                    //!< weak pointer, an entity is never held with ref
	ref array<vector> m_aLastPos = {};       //!< where the birds stood at the last sample
	int m_iLastCount = -1;                   //!< bird count of the last sample, a change resets the ways
}

class GZ_BirdTestMarker
{
	GZ_BirdCuriosity m_Marker;               //!< weak pointer, an entity is never held with ref
	int m_iVisitsAtStart;
}

class GZ_BirdBehaviourTests
{
	protected static ref GZ_BirdBehaviourTests s_Instance;

	protected const int TICK_MS = 500;
	protected const float TICK_S = 0.5;
	protected const float MIN_PIECE = 0.2;  // shorter ways are not judged, the bird hardly moved
	protected const float PASS_WALLS = 1.0; // blocked pieces per flying-bird-minute
	protected const float WARN_WALLS = 3.0;

	protected int m_iWindow = 120;
	protected float m_fLeft;

	protected ref array<ref GZ_BirdTestFlock> m_aFlocks = {};
	protected ref array<ref GZ_BirdTestMarker> m_aMarkers = {};
	protected ref TraceSphere m_BallTrace = new TraceSphere();

	// T1: the ways through buildings
	protected float m_fBirdMinutes;
	protected int m_iBlockedFly;
	protected int m_iBlockedTakeoff;

	//------------------------------------------------------------------------------------------------
	static bool IsRunning()
	{
		return s_Instance != null;
	}

	//------------------------------------------------------------------------------------------------
	static void InitPlayHooks()
	{
		if (!GZ_BirdPlay.In(null))
			return;
		GetGame().GetCallqueue().CallLater(CheckProfileTrigger, 1500, false);
	}

	//------------------------------------------------------------------------------------------------
	static void CheckProfileTrigger()
	{
		if (!FileIO.FileExists("$profile:gz_bird_behaviour.req"))
			return;

		int window = 120;
		FileHandle rf = FileIO.OpenFile("$profile:gz_bird_behaviour.req", FileMode.READ);
		if (rf)
		{
			string line;
			if (rf.ReadLine(line) > 0)
			{
				int parsed = line.ToInt();
				if (parsed >= 30 && parsed <= 600)
					window = parsed;
			}
			rf.Close();
		}
		FileIO.DeleteFile("$profile:gz_bird_behaviour.req");
		Start(window);
	}

	//------------------------------------------------------------------------------------------------
	static bool Start(int window)
	{
		if (!GZ_BirdPlay.In(null))
		{
			Print("[GZ_BirdBehaviours] ERROR: must be run in play mode", LogLevel.ERROR);
			return false;
		}
		if (s_Instance)
		{
			Print("[GZ_BirdBehaviours] ERROR: a run is already going", LogLevel.ERROR);
			return false;
		}

		s_Instance = new GZ_BirdBehaviourTests();
		return s_Instance.Begin(window);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Begin(int window)
	{
		m_iWindow = window;
		m_fLeft = window;
		m_fBirdMinutes = 0;
		m_iBlockedFly = 0;
		m_iBlockedTakeoff = 0;

		// a result from an earlier run must not be mistaken for this one's
		if (FileIO.FileExists("$profile:gz_bird_behaviour_result.json"))
			FileIO.DeleteFile("$profile:gz_bird_behaviour_result.json");

		m_aFlocks.Clear();
		int count = GZ_BirdFlock.GetFlockCount();
		for (int f = 0; f < count; f++)
		{
			GZ_BirdFlock flock = GZ_BirdFlock.GetFlock(f);
			if (!flock)
				continue;
			GZ_BirdTestFlock held = new GZ_BirdTestFlock();
			held.m_Flock = flock;
			m_aFlocks.Insert(held);
		}

		m_aMarkers.Clear();
		if (GZ_BirdCuriosity.s_aAll)
		{
			foreach (GZ_BirdCuriosity marker : GZ_BirdCuriosity.s_aAll)
			{
				if (!marker)
					continue;
				GZ_BirdTestMarker held = new GZ_BirdTestMarker();
				held.m_Marker = marker;
				held.m_iVisitsAtStart = marker.GetVisitCount();
				m_aMarkers.Insert(held);
			}
		}

		Print(string.Format("[GZ_BirdBehaviours] run starts: %1 flocks, %2 markers, window %3 s, stand where the birds fly",
			m_aFlocks.Count(), m_aMarkers.Count(), m_iWindow), LogLevel.NORMAL);
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fLeft = m_fLeft - TICK_S;
		if (m_fLeft <= 0)
		{
			Verdict();
			return;
		}

		foreach (GZ_BirdTestFlock held : m_aFlocks)
		{
			GZ_BirdFlock flock = held.m_Flock;
			if (!flock)
				continue;

			int count = flock.FillFlyingSample();
			if (count == 0)
			{
				held.m_iLastCount = 0;
				continue;
			}
			m_fBirdMinutes = m_fBirdMinutes + count * TICK_S / 60.0;

			// a changed bird list says nothing about the ways: keep this round out
			if (held.m_iLastCount != count)
			{
				held.m_iLastCount = count;
				held.m_aLastPos.Clear();
				for (int i = 0; i < count; i++)
					held.m_aLastPos.Insert(GZ_BirdFlock.s_aSamplePos[i]);
				continue;
			}

			for (int i = 0; i < count; i++)
			{
				vector from = held.m_aLastPos[i];
				vector to = GZ_BirdFlock.s_aSamplePos[i];
				held.m_aLastPos[i] = to;

				if (vector.DistanceSq(from, to) < MIN_PIECE * MIN_PIECE)
					continue;

				m_BallTrace.Start = from;
				m_BallTrace.End = to;
				m_BallTrace.Radius = 0.15 * GZ_BirdFlock.s_aSampleScale[i];
				m_BallTrace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
				m_BallTrace.LayerMask = EPhysicsLayerDefs.Projectile;
				float hit = GetGame().GetWorld().TraceMove(m_BallTrace, null);

				// the first quarter of a takeoff piece may be the seat itself, like the trace paints it
				if (hit >= 1)
					continue;
				if (GZ_BirdFlock.s_aSampleState[i] == GZ_EBirdState.TAKEOFF && hit < 0.25)
					continue;

				if (GZ_BirdFlock.s_aSampleState[i] == GZ_EBirdState.TAKEOFF)
					m_iBlockedTakeoff++;
				else
					m_iBlockedFly++;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void WriteResult(int passed, int failed, int skipped, float rate)
	{
		// one line of JSON, like the benchmark writes its result, so the Python driver can wait for it
		string j = string.Format("{\"passed\":%1,\"failed\":%2,\"skipped\":%3,\"birdMinutes\":%4,\"blockedFly\":%5,\"blockedTakeoff\":%6,\"rate\":%7,\"window\":%8}",
			passed, failed, skipped,
			m_fBirdMinutes.ToString(-1, 1), m_iBlockedFly, m_iBlockedTakeoff,
			rate.ToString(-1, 2), m_iWindow);

		FileHandle f = FileIO.OpenFile("$profile:gz_bird_behaviour_result.json", FileMode.WRITE);
		if (f)
		{
			f.WriteLine(j);
			f.Close();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Verdict()
	{
		GetGame().GetCallqueue().Remove(Tick);

		int passed = 0;
		int failed = 0;
		int skipped = 0;

		// T0: birds fly where the camera stands
		if (m_fBirdMinutes < 0.5)
		{
			Print("[GZ_BirdBehaviours] T0 flying birds: SKIP, the camera stands where no flock is active", LogLevel.NORMAL);
			Print("[GZ_BirdBehaviours] SUMMARY: 0 PASS, 0 FAIL, 3 SKIP (no flying birds measured)", LogLevel.NORMAL);
			WriteResult(0, 0, 3, 0);
			s_Instance = null;
			return;
		}
		passed++;
		Print(string.Format("[GZ_BirdBehaviours] T0 flying birds: PASS, %1 flying-bird-minutes measured",
			Math.Round(m_fBirdMinutes)), LogLevel.NORMAL);

		// T1: nothing flies through a building
		float rate = 0;
		if (m_fBirdMinutes > 0)
			rate = (m_iBlockedFly + m_iBlockedTakeoff) / m_fBirdMinutes;
		string verdict = "FAIL";
		if (rate < PASS_WALLS)
		{
			verdict = "PASS";
			passed++;
		}
		else
		{
			if (rate < WARN_WALLS)
			{
				verdict = "WARN";
				passed++;
			}
			else
				failed++;
		}
		Print(string.Format("[GZ_BirdBehaviours] T1 no way through a building: %1, %2 blocked pieces (%3 flight, %4 takeoff) in %5 flying-bird-minutes, rate %6 against the limit %7",
			verdict, m_iBlockedFly + m_iBlockedTakeoff, m_iBlockedFly, m_iBlockedTakeoff,
			Math.Round(m_fBirdMinutes), Math.Round(rate * 10) / 10.0, PASS_WALLS), LogLevel.NORMAL);

		// T2: curiosity markers are visited
		if (m_aMarkers.IsEmpty())
		{
			Print("[GZ_BirdBehaviours] T2 curiosity visits: SKIP, no marker in the world", LogLevel.NORMAL);
			skipped++;
		}
		else
		{
			foreach (GZ_BirdTestMarker held : m_aMarkers)
			{
				GZ_BirdCuriosity marker = held.m_Marker;
				if (!marker)
					continue;

				int mode = marker.GetMode();
				if (mode < 0)
				{
					Print("[GZ_BirdBehaviours] T2 curiosity visits: SKIP, marker has no check style ticked", LogLevel.NORMAL);
					skipped++;
					continue;
				}

				// a flock of an invited kind within 70 m is the marker's chance
				GZ_BirdFlock invitee = null;
				float nearest = 0;
				for (int f = 0; f < GZ_BirdFlock.GetFlockCount(); f++)
				{
					GZ_BirdFlock flock = GZ_BirdFlock.GetFlock(f);
					if (!flock || !marker.Invites(flock.GetSpecies()))
						continue;
					float dist = vector.DistanceXZ(flock.GetOrigin(), marker.GetSpot().m_vPos);
					if (dist > 70)
						continue;
					if (!invitee || dist < nearest)
					{
						invitee = flock;
						nearest = dist;
					}
				}

				int visits = marker.GetVisitCount() - held.m_iVisitsAtStart;
				if (visits > 0)
				{
					Print(string.Format("[GZ_BirdBehaviours] T2 curiosity visits: PASS, marker at %1 was visited %2 times",
						marker.GetSpot().m_vPos, visits), LogLevel.NORMAL);
					passed++;
					continue;
				}
				if (!invitee)
				{
					Print(string.Format("[GZ_BirdBehaviours] T2 curiosity visits: SKIP, marker at %1 invites no flock within 70 m",
						marker.GetSpot().m_vPos), LogLevel.NORMAL);
					skipped++;
					continue;
				}
				Print(string.Format("[GZ_BirdBehaviours] T2 curiosity visits: FAIL, marker at %1 invites a flock %2 m away, but no visit in %3 s",
					marker.GetSpot().m_vPos, Math.Round(nearest), m_iWindow), LogLevel.NORMAL);
				failed++;
			}
		}

		Print(string.Format("[GZ_BirdBehaviours] SUMMARY: %1 PASS, %2 FAIL, %3 SKIP, window %4 s",
			passed, failed, skipped, m_iWindow), LogLevel.NORMAL);
		WriteResult(passed, failed, skipped, rate);
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	static void CleanupPlayHooks(bool worldGone = false)
	{
		ArmaReforgerScripted game = GetGame();
		if (game && game.GetCallqueue())
		{
			game.GetCallqueue().Remove(CheckProfileTrigger);
			if (s_Instance)
				game.GetCallqueue().Remove(s_Instance.Tick);
		}
		s_Instance = null;
	}
}
