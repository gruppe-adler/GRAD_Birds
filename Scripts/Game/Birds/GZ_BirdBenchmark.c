//! Automated 4-phase in-engine performance benchmark for GZ_BirdFlock + GZ_BirdNests + GM Bird Modules.
//! Phases (at village hotspot camera where 10+ pre-placed flocks overlap):
//!   1. BASELINE: Birds & nests suppressed (0 active birds/nests) -> reference frame time & FPS
//!   2. BURST:    Re-enable all flocks -> measures nest search raycasts + initial bird/nest spawn cost
//!   3. STEADY:   All normal map flocks & nests active after settling -> real-world gameplay cost delta
//!   4. STRESS:   Spawn +5 GM bird modules (+90 birds, +30 nests) around camera, measure, then delete & verify cleanup

class GZ_BirdPhaseStats
{
	string m_sName;
	int m_iFrames;
	int m_iElapsedMs;
	float m_fAvgMs;
	float m_fAvgFps;
	float m_fP50Ms;
	float m_fP95Ms;
	int m_iMaxMs;
	int m_iTotalFlocks;
	int m_iActiveFlocks;
	int m_iActiveBirds;
	int m_iActiveNests;
	int m_iSearchingNests;
	int m_iFlyingBirds;
	int m_iSittingBirds;
	int m_iNestedBirds;
	float m_fFlockScriptMsPerFrame;
	float m_fNestScriptMsPerFrame;
}

class GZ_BirdBenchmarkResult
{
	int m_iRunId;
	string m_sState = "idle"; // idle, running, done, error
	string m_sPhase = "idle";
	vector m_vCamPos;
	vector m_vCamAng;
	ref GZ_BirdPhaseStats m_Baseline = new GZ_BirdPhaseStats();
	ref GZ_BirdPhaseStats m_Burst = new GZ_BirdPhaseStats();
	ref GZ_BirdPhaseStats m_Steady = new GZ_BirdPhaseStats();
	ref GZ_BirdPhaseStats m_Stress = new GZ_BirdPhaseStats();
	int m_iLeakedBirdsAfterCleanup;
	int m_iLeakedNestsAfterCleanup;
	string m_sSummary;
	string m_sError;
}

class GZ_BirdBenchmark
{
	// Zero default auto-centers on the densest placed bird-flock cluster (or current active camera on any map)
	static const vector DEFAULT_CAM_POS = "0 0 0";
	static const vector DEFAULT_CAM_ANG = "-12.0 0.0 0.0";
	static const int DEFAULT_FRAMES = 180;

	protected static const int STATE_IDLE = 0;
	protected static const int STATE_WARMUP_BASE = 1;
	protected static const int STATE_SAMPLE_BASE = 2;
	protected static const int STATE_SAMPLE_BURST = 3;
	protected static const int STATE_WARMUP_STEADY = 4;
	protected static const int STATE_SAMPLE_STEADY = 5;
	protected static const int STATE_WARMUP_STRESS = 6;
	protected static const int STATE_SAMPLE_STRESS = 7;
	protected static const int STATE_CLEANUP_VERIFY = 8;

	protected static ref GZ_BirdBenchmark s_Instance;
	protected static ref GZ_BirdBenchmarkResult s_LastResult;
	protected static int s_iNextRunId = 1;

	protected int m_iRunId;
	protected int m_iState = STATE_IDLE;
	protected vector m_vCamPos = DEFAULT_CAM_POS;
	protected vector m_vCamAng = DEFAULT_CAM_ANG;
	protected int m_iTargetFrames = DEFAULT_FRAMES;

	protected CameraBase m_BenchCam;
	protected CameraBase m_PrevCam;
	protected int m_iPhaseStartTick;
	protected int m_iLastTick;
	protected ref array<int> m_aFrameDeltas = {};
	protected ref array<IEntity> m_aStressEntities = {};
	protected int m_iSteadyBirdsBeforeStress;
	protected int m_iSteadyNestsBeforeStress;

	//------------------------------------------------------------------------------------------------
	static bool IsRunning()
	{
		return s_Instance && s_Instance.m_iState != STATE_IDLE;
	}

	//------------------------------------------------------------------------------------------------
	static string GetStateString()
	{
		if (IsRunning())
			return "running";
		if (s_LastResult)
			return s_LastResult.m_sState;
		return "idle";
	}

	//------------------------------------------------------------------------------------------------
	static GZ_BirdBenchmarkResult GetLastResult()
	{
		return s_LastResult;
	}

	//------------------------------------------------------------------------------------------------
	static bool StartCustom(vector camPos, vector camAng, int sampleFrames)
	{
		if (!GZ_BirdPlay.In(null))
		{
			RecordError("Must be run in Play Mode.");
			return false;
		}
		if (!s_Instance)
			s_Instance = new GZ_BirdBenchmark();
		if (s_Instance.m_iState != STATE_IDLE)
			return false;

		s_Instance.m_iRunId = s_iNextRunId++;
		s_Instance.m_vCamPos = camPos;
		s_Instance.m_vCamAng = camAng;
		s_Instance.m_iTargetFrames = Math.ClampInt(sampleFrames, 30, 600);
		return s_Instance.Begin();
	}

	//------------------------------------------------------------------------------------------------
	protected static void RecordError(string msg)
	{
		Print("[GZ_BirdBenchmark] ERROR: " + msg, LogLevel.ERROR);
		GZ_BirdBenchmarkResult res = new GZ_BirdBenchmarkResult();
		res.m_iRunId = s_iNextRunId - 1;
		res.m_sState = "error";
		res.m_sError = msg;
		res.m_sSummary = msg;
		s_LastResult = res;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Begin()
	{
		ArmaReforgerScripted game = GetGame();
		if (!game)
			return false;
		BaseWorld world = game.GetWorld();
		CameraManager camMgr = game.GetCameraManager();
		if (!world || !camMgr)
		{
			RecordError("World or CameraManager unavailable.");
			return false;
		}

		if (m_vCamPos == vector.Zero)
		{
			vector autoPos;
			if (GZ_BirdFlock.TryGetBenchmarkFocus(autoPos))
			{
				m_vCamPos = autoPos;
			}
			else
			{
				vector curCam[4];
				world.GetCurrentCamera(curCam);
				m_vCamPos = curCam[3];
			}
		}

		EntitySpawnParams sp = new EntitySpawnParams();
		sp.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(sp.Transform);
		sp.Transform[3] = m_vCamPos;
		m_BenchCam = CameraBase.Cast(game.SpawnEntity(CameraBase, world, sp));
		if (!m_BenchCam)
		{
			RecordError("Failed to spawn benchmark CameraBase.");
			return false;
		}
		m_BenchCam.SetOrigin(m_vCamPos);
		m_BenchCam.SetAngles(m_vCamAng);
		m_PrevCam = camMgr.CurrentCamera();
		camMgr.SetCamera(m_BenchCam);

		GZ_BirdBenchmarkResult res = new GZ_BirdBenchmarkResult();
		res.m_iRunId = m_iRunId;
		res.m_sState = "running";
		res.m_sPhase = "warmup_baseline";
		res.m_vCamPos = m_vCamPos;
		res.m_vCamAng = m_vCamAng;
		s_LastResult = res;

		// Phase 1: suppress all birds & nests for clean baseline
		GZ_BirdFlock.s_bPerfSuppress = true;
		GZ_BirdFlock.s_bPerfMeasure = false;
		GZ_BirdFlock.ForceCameraCheckAll();
		m_iState = STATE_WARMUP_BASE;
		m_iPhaseStartTick = System.GetTickCount();
		m_iLastTick = m_iPhaseStartTick;
		m_aFrameDeltas.Clear();
		m_aStressEntities.Clear();

		game.GetCallqueue().CallLater(Tick, 0, true);
		Print(string.Format("[GZ_BirdBenchmark #%1] Started at %2 (%3 frames/phase)", m_iRunId, m_vCamPos, m_iTargetFrames), LogLevel.NORMAL);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginSample(int nextState, string phaseName)
	{
		m_iState = nextState;
		if (s_LastResult)
			s_LastResult.m_sPhase = phaseName;
		m_aFrameDeltas.Clear();
		GZ_BirdFlock.ResetPerfCounters();
		GZ_BirdFlock.s_bPerfMeasure = true;
		m_iPhaseStartTick = System.GetTickCount();
		m_iLastTick = m_iPhaseStartTick;
	}

	//------------------------------------------------------------------------------------------------
	protected void FinalizePhase(GZ_BirdPhaseStats st, string name, int now)
	{
		GZ_BirdFlock.s_bPerfMeasure = false;
		st.m_sName = name;
		st.m_iFrames = m_aFrameDeltas.Count();
		st.m_iElapsedMs = Math.Max(now - m_iPhaseStartTick, 1);
		if (st.m_iFrames > 0)
		{
			st.m_fAvgMs = st.m_iElapsedMs / (float)st.m_iFrames;
			st.m_fAvgFps = 1000.0 / Math.Max(st.m_fAvgMs, 0.01);
			st.m_fFlockScriptMsPerFrame = GZ_BirdFlock.s_iPerfFlockMs / (float)st.m_iFrames;
			st.m_fNestScriptMsPerFrame = GZ_BirdFlock.s_iPerfNestMs / (float)st.m_iFrames;

			m_aFrameDeltas.Sort();
			int n = m_aFrameDeltas.Count();
			st.m_fP50Ms = m_aFrameDeltas[Math.ClampInt(n / 2, 0, n - 1)];
			st.m_fP95Ms = m_aFrameDeltas[Math.ClampInt((int)(n * 0.95), 0, n - 1)];
			st.m_iMaxMs = m_aFrameDeltas[n - 1];
		}

		GZ_BirdFlock.GetPerfSnapshot(
			st.m_iTotalFlocks, st.m_iActiveFlocks, st.m_iActiveBirds, st.m_iActiveNests,
			st.m_iSearchingNests, st.m_iFlyingBirds, st.m_iSittingBirds, st.m_iNestedBirds
		);

		string logLine = string.Format("[GZ_BirdBenchmark] %1 | avg=%2ms (%3 FPS) p50=%4 p95=%5 max=%6ms",
			name, st.m_fAvgMs.ToString(-1, 2), st.m_fAvgFps.ToString(-1, 1),
			st.m_fP50Ms.ToString(-1, 1), st.m_fP95Ms.ToString(-1, 1), st.m_iMaxMs);
		logLine += string.Format(" | script=%1ms (nests=%2ms) | flocks=%3/%4 birds=%5 (fly=%6 sit=%7 nest=%8) nests=%9",
			st.m_fFlockScriptMsPerFrame.ToString(-1, 3), st.m_fNestScriptMsPerFrame.ToString(-1, 3),
			st.m_iActiveFlocks, st.m_iTotalFlocks, st.m_iActiveBirds,
			st.m_iFlyingBirds, st.m_iSittingBirds, st.m_iNestedBirds, st.m_iActiveNests);
		Print(logLine, LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnStressModules()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		// Spawn 5 real GM editable bird flock modules right around the camera (+90 birds, +30 nests)
		array<ResourceName> prefabs = {
			"{6B301F4DCD5156E2}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Pigeon.et",
			"{6B30C03982B08DC4}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Crow.et",
			"{6B3006614E9506AD}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Magpie.et",
			"{6B3043E5E083E668}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Eagle.et",
			"{6B301E2970CB2856}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Vulture.et"
		};
		array<int> counts = { 35, 15, 15, 10, 15 };
		array<int> nests = { 10, 6, 6, 4, 4 };
		array<vector> offsets = {
			"12 0 18",
			"-18 0 22",
			"24 0 -10",
			"-22 0 -18",
			"0 0 32"
		};

		for (int i = 0; i < prefabs.Count(); i++)
		{
			Resource res = Resource.Load(prefabs[i]);
			if (!res || !res.IsValid())
				continue;

			EntitySpawnParams sp = new EntitySpawnParams();
			sp.TransformMode = ETransformMode.WORLD;
			Math3D.MatrixIdentity4(sp.Transform);
			vector pos = m_vCamPos + offsets[i];
			pos[1] = world.GetSurfaceY(pos[0], pos[2]);
			sp.Transform[3] = pos;

			IEntity ent = GetGame().SpawnEntityPrefab(res, world, sp);
			if (!ent)
				continue;

			GZ_BirdFlock flock = GZ_BirdFlock.Cast(ent);
			if (flock)
			{
				flock.SetBirdCount(counts[i]);
				flock.SetNestCount(nests[i]);
			}
			m_aStressEntities.Insert(ent);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DeleteStressModules()
	{
		foreach (IEntity ent : m_aStressEntities)
		{
			if (ent)
				SCR_EntityHelper.DeleteEntityAndChildren(ent);
		}
		m_aStressEntities.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		if (GZ_BirdPlay.Gone() || !GZ_BirdPlay.In(null))
		{
			FinishError("Play Mode ended before benchmark finished.");
			return;
		}

		int now = System.GetTickCount();
		int dtMs = Math.Max(now - m_iLastTick, 0);
		m_iLastTick = now;

		switch (m_iState)
		{
			case STATE_WARMUP_BASE:
			{
				if (now - m_iPhaseStartTick >= 1200)
					BeginSample(STATE_SAMPLE_BASE, "sample_baseline");
				break;
			}
			case STATE_SAMPLE_BASE:
			{
				m_aFrameDeltas.Insert(dtMs);
				if (m_aFrameDeltas.Count() >= m_iTargetFrames)
				{
					FinalizePhase(s_LastResult.m_Baseline, "BASELINE", now);
					// Phase 2: un-suppress immediately and measure cold nest-search + bird-spawn burst
					GZ_BirdFlock.s_bPerfSuppress = false;
					GZ_BirdFlock.ForceCameraCheckAll();
					BeginSample(STATE_SAMPLE_BURST, "sample_burst");
				}
				break;
			}
			case STATE_SAMPLE_BURST:
			{
				m_aFrameDeltas.Insert(dtMs);
				if (m_aFrameDeltas.Count() >= m_iTargetFrames)
				{
					FinalizePhase(s_LastResult.m_Burst, "BURST", now);
					m_iState = STATE_WARMUP_STEADY;
					s_LastResult.m_sPhase = "warmup_steady";
					m_iPhaseStartTick = now;
				}
				break;
			}
			case STATE_WARMUP_STEADY:
			{
				// Wait until nest searches finish or 3.5s max
				int tf, af, ab, an, sn, fb, sb, nb;
				GZ_BirdFlock.GetPerfSnapshot(tf, af, ab, an, sn, fb, sb, nb);
				if ((sn == 0 && now - m_iPhaseStartTick >= 1800) || (now - m_iPhaseStartTick >= 3500))
					BeginSample(STATE_SAMPLE_STEADY, "sample_steady");
				break;
			}
			case STATE_SAMPLE_STEADY:
			{
				m_aFrameDeltas.Insert(dtMs);
				if (m_aFrameDeltas.Count() >= m_iTargetFrames)
				{
					FinalizePhase(s_LastResult.m_Steady, "STEADY", now);
					m_iSteadyBirdsBeforeStress = s_LastResult.m_Steady.m_iActiveBirds;
					m_iSteadyNestsBeforeStress = s_LastResult.m_Steady.m_iActiveNests;
					// Phase 4: spawn +5 GM stress modules (+90 birds, +30 nests)
					SpawnStressModules();
					m_iState = STATE_WARMUP_STRESS;
					s_LastResult.m_sPhase = "warmup_stress";
					m_iPhaseStartTick = now;
				}
				break;
			}
			case STATE_WARMUP_STRESS:
			{
				if (now - m_iPhaseStartTick >= 2800)
					BeginSample(STATE_SAMPLE_STRESS, "sample_stress");
				break;
			}
			case STATE_SAMPLE_STRESS:
			{
				m_aFrameDeltas.Insert(dtMs);
				if (m_aFrameDeltas.Count() >= m_iTargetFrames)
				{
					FinalizePhase(s_LastResult.m_Stress, "STRESS", now);
					DeleteStressModules();
					m_iState = STATE_CLEANUP_VERIFY;
					s_LastResult.m_sPhase = "cleanup_verify";
					m_iPhaseStartTick = now;
				}
				break;
			}
			case STATE_CLEANUP_VERIFY:
			{
				if (now - m_iPhaseStartTick >= 400)
				{
					int tf, af, ab, an, sn, fb, sb, nb;
					GZ_BirdFlock.GetPerfSnapshot(tf, af, ab, an, sn, fb, sb, nb);
					s_LastResult.m_iLeakedBirdsAfterCleanup = Math.Max(0, ab - m_iSteadyBirdsBeforeStress);
					s_LastResult.m_iLeakedNestsAfterCleanup = Math.Max(0, an - m_iSteadyNestsBeforeStress);
					FinishSuccess();
				}
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreCameraAndStop()
	{
		GZ_BirdFlock.s_bPerfSuppress = false;
		GZ_BirdFlock.s_bPerfMeasure = false;
		DeleteStressModules();

		ArmaReforgerScripted game = GetGame();
		if (game)
		{
			game.GetCallqueue().Remove(Tick);
			CameraManager camMgr = game.GetCameraManager();
			if (camMgr && m_PrevCam)
				camMgr.SetCamera(m_PrevCam);
		}
		if (m_BenchCam)
			SCR_EntityHelper.DeleteEntityAndChildren(m_BenchCam);
		m_BenchCam = null;
		m_PrevCam = null;
		m_iState = STATE_IDLE;
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishError(string msg)
	{
		RestoreCameraAndStop();
		RecordError(msg);
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishSuccess()
	{
		RestoreCameraAndStop();
		if (!s_LastResult)
			return;

		s_LastResult.m_sState = "done";
		s_LastResult.m_sPhase = "done";
		float deltaSteady = s_LastResult.m_Steady.m_fAvgMs - s_LastResult.m_Baseline.m_fAvgMs;
		float deltaStress = s_LastResult.m_Stress.m_fAvgMs - s_LastResult.m_Baseline.m_fAvgMs;
		string sum = string.Format("BASE=%1ms(%2fps) BURST=%3ms(%4fps,max=%5ms)",
			s_LastResult.m_Baseline.m_fAvgMs.ToString(-1, 2),
			s_LastResult.m_Baseline.m_fAvgFps.ToString(-1, 1),
			s_LastResult.m_Burst.m_fAvgMs.ToString(-1, 2),
			s_LastResult.m_Burst.m_fAvgFps.ToString(-1, 1),
			s_LastResult.m_Burst.m_iMaxMs);
		sum += string.Format(" STEADY=%1ms(%2fps,+%3ms,%4b,%5n)",
			s_LastResult.m_Steady.m_fAvgMs.ToString(-1, 2),
			s_LastResult.m_Steady.m_fAvgFps.ToString(-1, 1),
			deltaSteady.ToString(-1, 2),
			s_LastResult.m_Steady.m_iActiveBirds,
			s_LastResult.m_Steady.m_iActiveNests);
		sum += string.Format(" STRESS=%1ms(%2fps,+%3ms,%4b,%5n) LEAK=%6b/%7n",
			s_LastResult.m_Stress.m_fAvgMs.ToString(-1, 2),
			s_LastResult.m_Stress.m_fAvgFps.ToString(-1, 1),
			deltaStress.ToString(-1, 2),
			s_LastResult.m_Stress.m_iActiveBirds,
			s_LastResult.m_Stress.m_iActiveNests,
			s_LastResult.m_iLeakedBirdsAfterCleanup,
			s_LastResult.m_iLeakedNestsAfterCleanup);
		s_LastResult.m_sSummary = sum;

		Print("[GZ_BirdBenchmark] DONE: " + s_LastResult.m_sSummary, LogLevel.NORMAL);
		WriteResultJson(s_LastResult);
	}

	//------------------------------------------------------------------------------------------------
	protected static void WriteResultJson(GZ_BirdBenchmarkResult r)
	{
		if (!r)
			return;

		string j = string.Format(
			"{\"benchState\":\"%1\",\"phase\":\"%2\",\"runId\":%3,\"baseAvgMs\":%4,\"baseFps\":%5,\"baseP95Ms\":%6,\"baseMaxMs\":%7",
			r.m_sState, r.m_sPhase, r.m_iRunId,
			r.m_Baseline.m_fAvgMs.ToString(-1, 3), r.m_Baseline.m_fAvgFps.ToString(-1, 2),
			r.m_Baseline.m_fP95Ms.ToString(-1, 1), r.m_Baseline.m_iMaxMs);
		j += string.Format(
			",\"burstAvgMs\":%1,\"burstFps\":%2,\"burstP95Ms\":%3,\"burstMaxMs\":%4,\"burstScriptMs\":%5,\"burstNestMs\":%6,\"burstBirds\":%7,\"burstNests\":%8",
			r.m_Burst.m_fAvgMs.ToString(-1, 3), r.m_Burst.m_fAvgFps.ToString(-1, 2),
			r.m_Burst.m_fP95Ms.ToString(-1, 1), r.m_Burst.m_iMaxMs,
			r.m_Burst.m_fFlockScriptMsPerFrame.ToString(-1, 3), r.m_Burst.m_fNestScriptMsPerFrame.ToString(-1, 3),
			r.m_Burst.m_iActiveBirds, r.m_Burst.m_iActiveNests);
		j += string.Format(
			",\"steadyAvgMs\":%1,\"steadyFps\":%2,\"steadyP95Ms\":%3,\"steadyMaxMs\":%4,\"steadyScriptMs\":%5,\"steadyNestMs\":%6,\"steadyFlocks\":%7,\"steadyTotalFlocks\":%8",
			r.m_Steady.m_fAvgMs.ToString(-1, 3), r.m_Steady.m_fAvgFps.ToString(-1, 2),
			r.m_Steady.m_fP95Ms.ToString(-1, 1), r.m_Steady.m_iMaxMs,
			r.m_Steady.m_fFlockScriptMsPerFrame.ToString(-1, 3), r.m_Steady.m_fNestScriptMsPerFrame.ToString(-1, 3),
			r.m_Steady.m_iActiveFlocks, r.m_Steady.m_iTotalFlocks);
		j += string.Format(
			",\"steadyBirds\":%1,\"steadyFlying\":%2,\"steadySitting\":%3,\"steadyNested\":%4,\"steadyNests\":%5",
			r.m_Steady.m_iActiveBirds, r.m_Steady.m_iFlyingBirds, r.m_Steady.m_iSittingBirds,
			r.m_Steady.m_iNestedBirds, r.m_Steady.m_iActiveNests);
		j += string.Format(
			",\"stressAvgMs\":%1,\"stressFps\":%2,\"stressP95Ms\":%3,\"stressMaxMs\":%4,\"stressScriptMs\":%5,\"stressNestMs\":%6,\"stressFlocks\":%7,\"stressBirds\":%8",
			r.m_Stress.m_fAvgMs.ToString(-1, 3), r.m_Stress.m_fAvgFps.ToString(-1, 2),
			r.m_Stress.m_fP95Ms.ToString(-1, 1), r.m_Stress.m_iMaxMs,
			r.m_Stress.m_fFlockScriptMsPerFrame.ToString(-1, 3), r.m_Stress.m_fNestScriptMsPerFrame.ToString(-1, 3),
			r.m_Stress.m_iActiveFlocks, r.m_Stress.m_iActiveBirds);
		j += string.Format(
			",\"stressNests\":%1,\"leakedBirds\":%2,\"leakedNests\":%3,\"summary\":\"%4\"}",
			r.m_Stress.m_iActiveNests, r.m_iLeakedBirdsAfterCleanup, r.m_iLeakedNestsAfterCleanup, r.m_sSummary);

		FileHandle f = FileIO.OpenFile("$profile:gz_bird_bench_result.json", FileMode.WRITE);
		if (f)
		{
			f.WriteLine(j);
			f.Close();
		}
	}

	//------------------------------------------------------------------------------------------------
	static void InitPlayHooks()
	{
		if (!GZ_BirdPlay.In(null))
			return;

		GetGame().GetCallqueue().CallLater(CheckProfileTrigger, 1200, false);
	}

	//------------------------------------------------------------------------------------------------
	static void CheckProfileTrigger()
	{
		if (!FileIO.FileExists("$profile:gz_bird_bench.req"))
			return;

		int frames = DEFAULT_FRAMES;
		FileHandle rf = FileIO.OpenFile("$profile:gz_bird_bench.req", FileMode.READ);
		if (rf)
		{
			string line;
			if (rf.ReadLine(line) > 0)
			{
				int parsed = line.ToInt();
				if (parsed >= 30 && parsed <= 600)
					frames = parsed;
			}
			rf.Close();
		}
		FileIO.DeleteFile("$profile:gz_bird_bench.req");
		StartCustom(DEFAULT_CAM_POS, DEFAULT_CAM_ANG, frames);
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
		if (s_Instance)
		{
			if (!worldGone && s_Instance.m_iState != STATE_IDLE)
				s_Instance.RestoreCameraAndStop();
			else
			{
				s_Instance.m_aStressEntities.Clear();
				s_Instance.m_BenchCam = null;
				s_Instance.m_PrevCam = null;
				s_Instance.m_iState = STATE_IDLE;
			}
			s_Instance = null;
		}
		GZ_BirdFlock.s_bPerfSuppress = false;
		GZ_BirdFlock.s_bPerfMeasure = false;
	}
}
