//! What the server and the players tell each other about the birds.
//! The server decides: who takes fright, takes off, lands where, the waypoints, the special flights, steps on the ground, calls and hits. The players' machines
//! steer, animate and play the sounds of their own birds, so a bird in the air is at about the same place for everybody and a sitting one at exactly the same.
//! The orders themselves are RPCs of GZ_BirdFlock.

//! What a machine without decisions knows about one bird, also while its own flock is not shown
class GZ_BirdRecord
{
	int m_iId;
	bool m_bDown;			// sits, or is on its way down to its place
	int m_iPerch;
	bool m_bFeast;
	vector m_vSpot;			// of a flying bird: where it is
	vector m_vFace;			// of a flying bird: its speed
	vector m_vUp = vector.Up;
	int m_iWhen;			// tick count when that was, for flying birds
}

//! What an order puts a bird into
enum GZ_EBirdOrder
{
	GONE,
	SITS,
	FLIES,
	LANDS
}

//! From where birds are watched: the players, and cameras that are far away from their player
class GZ_BirdEyes
{
	protected static const int EVERY = 500;			// ms
	protected static const int FORGET = 9000;		// ms after which a far camera is forgotten that is not reported any more
	protected static const int TELL = 3000;			// ms between two reports of a far camera
	protected static const float FAR = 50;			// m from the player, closer cameras are not reported
	protected static ref array<vector> s_aEyes = {};
	protected static ref map<int, vector> s_mFar = new map<int, vector>();
	protected static ref map<int, int> s_mFarTime = new map<int, int>();
	protected static int s_iNext;
	protected static int s_iTold;

	//------------------------------------------------------------------------------------------------
	static void ForgetWorld()
	{
		if (s_aEyes)
			s_aEyes.Clear();
		if (s_mFar)
			s_mFar.Clear();
		if (s_mFarTime)
			s_mFarTime.Clear();
		s_iNext = 0;
		s_iTold = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a player looks from somewhere else, for example as Game Master
	static void Report(int player, vector pos)
	{
		s_mFar.Set(player, pos);
		s_mFarTime.Set(player, System.GetTickCount());
	}

	//------------------------------------------------------------------------------------------------
	//! Player: tells the server where the camera is when it is away from the body
	static void Tell(vector camera)
	{
		int now = System.GetTickCount();
		if (Replication.IsServer() || Math.AbsInt(now - s_iTold) < TELL)
			return;

		SCR_PlayerController me = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!me)
			return;

		IEntity body = me.GetControlledEntity();
		if (body && vector.DistanceSq(body.GetOrigin(), camera) < FAR * FAR)
			return;

		s_iTold = now;
		me.GZ_TellBirdEye(camera);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Refresh()
	{
		int now = System.GetTickCount();
		if (s_iNext != 0 && Math.AbsInt(now - s_iNext) < EVERY)
			return;

		s_iNext = now;
		s_aEyes.Clear();
		if (!System.IsConsoleApp() && GetGame().GetWorld())
		{
			vector camera[4];
			GetGame().GetWorld().GetCurrentCamera(camera);
			s_aEyes.Insert(camera[3]);
		}
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players)
			return;

		array<int> all = {};
		players.GetPlayers(all);
		foreach (int id : all)
		{
			IEntity body = players.GetPlayerControlledEntity(id);
			if (body)
				s_aEyes.Insert(body.GetOrigin());

			int told;
			if (s_mFarTime.Find(id, told) && Math.AbsInt(now - told) < FORGET)
				s_aEyes.Insert(s_mFar.Get(id));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] eye  the one that is nearest
	//! \return square of its distance, very large without any
	static float NearestSq(vector pos, out vector eye)
	{
		Refresh();
		float least = 1000000000;
		foreach (vector one : s_aEyes)
		{
			float dist = vector.DistanceSq(one, pos);
			if (dist < least)
			{
				least = dist;
				eye = one;
			}
		}
		return least;
	}
}

//! From a player's machine to the server: only a player's own controller may do that
modded class SCR_PlayerController
{
	protected static const float GZ_BIRD_REACH = 2500;	// m from the player, further away nobody hits birds
	protected static const int GZ_BIRD_MOST = 30;		// per second and player, more is not accepted
	protected int m_iGZ_BirdSecond;
	protected int m_iGZ_BirdNews;
	protected int m_iGZ_BirdShot;

	//------------------------------------------------------------------------------------------------
	//! This player has hit a bird
	void GZ_TellBirdHit(RplId flock, int bird, int hit, vector way)
	{
		Rpc(GZ_RpcAskBirdHit, flock, bird, hit, way);
	}

	//------------------------------------------------------------------------------------------------
	//! Something this player has fired or thrown has exploded
	void GZ_TellBirdBlast(vector pos, float radius)
	{
		Rpc(GZ_RpcAskBirdBlast, pos, radius);
	}

	//------------------------------------------------------------------------------------------------
	//! This player fires. A burst is one piece of news for the birds
	void GZ_TellBirdShot(vector pos)
	{
		int now = System.GetTickCount();
		if (Math.AbsInt(now - m_iGZ_BirdShot) < 500)
			return;

		m_iGZ_BirdShot = now;
		Rpc(GZ_RpcAskBirdShot, pos);
	}

	//------------------------------------------------------------------------------------------------
	void GZ_TellBirdEye(vector pos)
	{
		Rpc(GZ_RpcAskBirdEye, pos);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: not too much at once, and nothing from the other end of the map
	protected bool GZ_AcceptBirds(vector pos)
	{
		int second = System.GetTickCount() / 1000;
		if (second != m_iGZ_BirdSecond)
		{
			m_iGZ_BirdSecond = second;
			m_iGZ_BirdNews = 0;
		}
		m_iGZ_BirdNews++;
		if (m_iGZ_BirdNews > GZ_BIRD_MOST)
			return false;

		IEntity body = GetControlledEntity();
		return body && vector.DistanceSqXZ(body.GetOrigin(), pos) < GZ_BIRD_REACH * GZ_BIRD_REACH;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void GZ_RpcAskBirdHit(RplId flock, int bird, int hit, vector way)
	{
		GZ_BirdFlock birds = GZ_BirdFlock.FromId(flock);
		if (birds && GZ_AcceptBirds(birds.GetOrigin()))
			birds.HitByPlayer(bird, hit, way, GetControlledEntity());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void GZ_RpcAskBirdBlast(vector pos, float radius)
	{
		if (GZ_AcceptBirds(pos))
			GZ_BirdFlock.TestBlast(pos, Math.Clamp(radius, 0, 25), GetControlledEntity());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void GZ_RpcAskBirdShot(vector pos)
	{
		if (GZ_AcceptBirds(pos))
			GZ_BirdFlock.ReportShot(pos);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void GZ_RpcAskBirdEye(vector pos)
	{
		GZ_BirdEyes.Report(GetPlayerId(), pos);
	}
}
