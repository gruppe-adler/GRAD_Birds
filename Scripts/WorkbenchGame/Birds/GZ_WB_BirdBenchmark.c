//! Workbench NET API handler for automated Bird & Nest performance benchmarking (APIFunc = "GZ_WB_BirdBenchmark").

class GZ_WB_BirdBenchmarkRequest : JsonApiStruct
{
	string action;
	string camPos;
	string camAng;
	int frames;

	void GZ_WB_BirdBenchmarkRequest()
	{
		RegV("action");
		RegV("camPos");
		RegV("camAng");
		RegV("frames");
	}
}

class GZ_WB_BirdBenchmarkResponse : JsonApiStruct
{
	string status;
	string message;
	bool inPlayMode;
	string benchState;
	string phase;
	int runId;
	float baseAvgMs;
	float baseFps;
	float baseP95Ms;
	int baseMaxMs;
	float burstAvgMs;
	float burstFps;
	float burstP95Ms;
	int burstMaxMs;
	float burstScriptMs;
	float burstNestMs;
	int burstBirds;
	int burstNests;
	float steadyAvgMs;
	float steadyFps;
	float steadyP95Ms;
	int steadyMaxMs;
	float steadyScriptMs;
	float steadyNestMs;
	int steadyFlocks;
	int steadyTotalFlocks;
	int steadyBirds;
	int steadyFlying;
	int steadySitting;
	int steadyNested;
	int steadyNests;
	float stressAvgMs;
	float stressFps;
	float stressP95Ms;
	int stressMaxMs;
	float stressScriptMs;
	float stressNestMs;
	int stressFlocks;
	int stressBirds;
	int stressNests;
	int leakedBirds;
	int leakedNests;
	string summary;

	void GZ_WB_BirdBenchmarkResponse()
	{
		RegV("status");
		RegV("message");
		RegV("inPlayMode");
		RegV("benchState");
		RegV("phase");
		RegV("runId");
		RegV("baseAvgMs");
		RegV("baseFps");
		RegV("baseP95Ms");
		RegV("baseMaxMs");
		RegV("burstAvgMs");
		RegV("burstFps");
		RegV("burstP95Ms");
		RegV("burstMaxMs");
		RegV("burstScriptMs");
		RegV("burstNestMs");
		RegV("burstBirds");
		RegV("burstNests");
		RegV("steadyAvgMs");
		RegV("steadyFps");
		RegV("steadyP95Ms");
		RegV("steadyMaxMs");
		RegV("steadyScriptMs");
		RegV("steadyNestMs");
		RegV("steadyFlocks");
		RegV("steadyTotalFlocks");
		RegV("steadyBirds");
		RegV("steadyFlying");
		RegV("steadySitting");
		RegV("steadyNested");
		RegV("steadyNests");
		RegV("stressAvgMs");
		RegV("stressFps");
		RegV("stressP95Ms");
		RegV("stressMaxMs");
		RegV("stressScriptMs");
		RegV("stressNestMs");
		RegV("stressFlocks");
		RegV("stressBirds");
		RegV("stressNests");
		RegV("leakedBirds");
		RegV("leakedNests");
		RegV("summary");
	}
}

class GZ_WB_BirdBenchmark : NetApiHandler
{
	override JsonApiStruct GetRequest()
	{
		return new GZ_WB_BirdBenchmarkRequest();
	}

	override JsonApiStruct GetResponse(JsonApiStruct request)
	{
		GZ_WB_BirdBenchmarkRequest req = GZ_WB_BirdBenchmarkRequest.Cast(request);
		GZ_WB_BirdBenchmarkResponse resp = new GZ_WB_BirdBenchmarkResponse();

		bool inPlay = GZ_BirdPlay.In(null);
		resp.inPlayMode = inPlay;
		resp.benchState = GZ_BirdBenchmark.GetStateString();

		string action = req.action;
		if (action == "")
			action = "status";

		if (action == "start")
		{
			if (!inPlay)
			{
				resp.status = "not_in_play";
				resp.message = "Workbench is not in Play Mode.";
				return resp;
			}
			if (GZ_BirdBenchmark.IsRunning())
			{
				resp.status = "busy";
				resp.message = "Benchmark is already running.";
				Fill(resp);
				return resp;
			}

			vector camPos = GZ_BirdBenchmark.DEFAULT_CAM_POS;
			if (req.camPos != "")
				camPos = req.camPos.ToVector();
			vector camAng = GZ_BirdBenchmark.DEFAULT_CAM_ANG;
			if (req.camAng != "")
				camAng = req.camAng.ToVector();
			int frames = GZ_BirdBenchmark.DEFAULT_FRAMES;
			if (req.frames > 0)
				frames = req.frames;

			bool started = GZ_BirdBenchmark.StartCustom(camPos, camAng, frames);
			Fill(resp);
			resp.benchState = GZ_BirdBenchmark.GetStateString();
			if (started)
			{
				resp.status = "started";
				resp.message = "Bird benchmark started.";
			}
			else
			{
				resp.status = "error";
				resp.message = "Failed to start bird benchmark.";
			}
			return resp;
		}
		else if (action == "status")
		{
			resp.status = "ok";
			Fill(resp);
			resp.benchState = GZ_BirdBenchmark.GetStateString();
			resp.message = resp.benchState;
			return resp;
		}

		resp.status = "error";
		resp.message = "Unknown action: " + action;
		return resp;
	}

	protected void Fill(GZ_WB_BirdBenchmarkResponse resp)
	{
		GZ_BirdBenchmarkResult r = GZ_BirdBenchmark.GetLastResult();
		if (!r)
			return;

		resp.runId = r.m_iRunId;
		resp.phase = r.m_sPhase;
		resp.summary = r.m_sSummary;
		resp.leakedBirds = r.m_iLeakedBirdsAfterCleanup;
		resp.leakedNests = r.m_iLeakedNestsAfterCleanup;

		if (r.m_Baseline)
		{
			resp.baseAvgMs = r.m_Baseline.m_fAvgMs;
			resp.baseFps = r.m_Baseline.m_fAvgFps;
			resp.baseP95Ms = r.m_Baseline.m_fP95Ms;
			resp.baseMaxMs = r.m_Baseline.m_iMaxMs;
		}
		if (r.m_Burst)
		{
			resp.burstAvgMs = r.m_Burst.m_fAvgMs;
			resp.burstFps = r.m_Burst.m_fAvgFps;
			resp.burstP95Ms = r.m_Burst.m_fP95Ms;
			resp.burstMaxMs = r.m_Burst.m_iMaxMs;
			resp.burstScriptMs = r.m_Burst.m_fFlockScriptMsPerFrame;
			resp.burstNestMs = r.m_Burst.m_fNestScriptMsPerFrame;
			resp.burstBirds = r.m_Burst.m_iActiveBirds;
			resp.burstNests = r.m_Burst.m_iActiveNests;
		}
		if (r.m_Steady)
		{
			resp.steadyAvgMs = r.m_Steady.m_fAvgMs;
			resp.steadyFps = r.m_Steady.m_fAvgFps;
			resp.steadyP95Ms = r.m_Steady.m_fP95Ms;
			resp.steadyMaxMs = r.m_Steady.m_iMaxMs;
			resp.steadyScriptMs = r.m_Steady.m_fFlockScriptMsPerFrame;
			resp.steadyNestMs = r.m_Steady.m_fNestScriptMsPerFrame;
			resp.steadyFlocks = r.m_Steady.m_iActiveFlocks;
			resp.steadyTotalFlocks = r.m_Steady.m_iTotalFlocks;
			resp.steadyBirds = r.m_Steady.m_iActiveBirds;
			resp.steadyFlying = r.m_Steady.m_iFlyingBirds;
			resp.steadySitting = r.m_Steady.m_iSittingBirds;
			resp.steadyNested = r.m_Steady.m_iNestedBirds;
			resp.steadyNests = r.m_Steady.m_iActiveNests;
		}
		if (r.m_Stress)
		{
			resp.stressAvgMs = r.m_Stress.m_fAvgMs;
			resp.stressFps = r.m_Stress.m_fAvgFps;
			resp.stressP95Ms = r.m_Stress.m_fP95Ms;
			resp.stressMaxMs = r.m_Stress.m_iMaxMs;
			resp.stressScriptMs = r.m_Stress.m_fFlockScriptMsPerFrame;
			resp.stressNestMs = r.m_Stress.m_fNestScriptMsPerFrame;
			resp.stressFlocks = r.m_Stress.m_iActiveFlocks;
			resp.stressBirds = r.m_Stress.m_iActiveBirds;
			resp.stressNests = r.m_Stress.m_iActiveNests;
		}
	}
}
