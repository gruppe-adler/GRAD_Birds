//! How far a bird has opened its bill: it follows the recording that is played, or opens for food, a threat or a yawn.
//! The curves of the recordings are made by Docs/birds/generator/voicepack.py: digits from 0 (closed) to 9 (wide open), 25 of them per second.
class GZ_BirdBeak
{
	protected static const float STEPS = 25;
	protected static const float LEAD = 0.04;       // s, the bill opens a little before the tone

	float m_fOpen;                                  // degrees
	float m_fFood;                                  // degrees wanted by what the bird does with its food at the moment
	protected string m_sCurve;
	protected float m_fVoice = -1;                  // s since the recording began, -1 = silent
	protected float m_fLength;
	protected float m_fWide;                        // degrees at the loudest tone
	protected float m_fLoud;
	protected float m_fGape;                        // degrees of a single wide opening
	protected float m_fGapeTime;
	protected float m_fGapeLength;

	//------------------------------------------------------------------------------------------------
	//! \return length of the recording (s)
	float Speak(string curve, float wide)
	{
		m_sCurve = curve;
		m_fWide = wide;
		m_fVoice = 0;
		m_fLength = curve.Length() / STEPS;
		return m_fLength;
	}

	//------------------------------------------------------------------------------------------------
	//! Opens once and closes again: a yawn, a threat, a snap at an insect
	void Gape(float wide, float seconds)
	{
		m_fGape = wide;
		m_fGapeTime = 0;
		m_fGapeLength = seconds;
	}

	//------------------------------------------------------------------------------------------------
	bool IsSpeaking()
	{
		return m_fVoice >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! 0..1, how loud the voice is at the moment
	float GetLoudness()
	{
		return m_fLoud;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		m_fVoice = -1;
		m_fLoud = 0;
		m_fOpen = 0;
		m_fFood = 0;
		m_fGapeLength = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Update(float dt)
	{
		float want = m_fFood;
		m_fLoud = 0;
		if (m_fVoice >= 0)
		{
			m_fVoice += dt;
			float step = (m_fVoice + LEAD) * STEPS;
			int number = Math.Floor(step);
			if (m_fVoice > m_fLength)
				m_fVoice = -1;
			else
				m_fLoud = Math.Lerp(Digit(number), Digit(number + 1), step - number);
			want = Math.Max(want, m_fLoud * m_fWide);
		}
		if (m_fGapeLength > 0)
		{
			m_fGapeTime += dt;
			if (m_fGapeTime >= m_fGapeLength)
				m_fGapeLength = 0;
			else
				want = Math.Max(want, m_fGape * Math.Sqrt(Math.Sin(m_fGapeTime / m_fGapeLength * Math.PI)));
		}
		m_fOpen += (want - m_fOpen) * (1 - Math.Pow(Math.E, -45 * dt));
		if (want == 0 && m_fOpen < 0.3)
			m_fOpen = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected float Digit(int number)
	{
		if (number < 0 || number >= m_sCurve.Length())
			return 0;
		return (m_sCurve.ToAscii(number) - 48) / 9.0;
	}
}
