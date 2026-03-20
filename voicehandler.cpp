//
// voicehandler.cpp
//

#include <circle/util.h>
#include <circle/logger.h>
#include "voicehandler.h"

static const char FromVoiceHandler[] = "VoiceHandler";

CVoiceHandler::CVoiceHandler(CMemorySystem *pMemorySystem, unsigned sampleRate)
: CMultiCoreSupport (pMemorySystem), 
  m_sampleRate(sampleRate),
  m_nFrames(0),
  m_activeCount(0),
  m_unison(false),
  m_unisonVoices(5),
  m_spread(0.015f),
  m_fine{ 0.5f, 0.5f },
  m_sustain(false),
  m_legato(false),
  m_chorusI(false),
  m_chorusII(false),
  m_split(false),
  m_splitNote(60),
  m_layer(false),
  m_layerCount(1)
{
	for (unsigned nCore = 0; nCore < CORES; nCore++)
	{
		m_CoreStatus[nCore] = CoreStatusInit;
		m_voicesBuffer[nCore] = 0.0f;
	}
}

CVoiceHandler::~CVoiceHandler()
{
	for (unsigned nCore = 1; nCore < CORES; nCore++)
	{
		assert (m_CoreStatus[nCore] == CoreStatusIdle);
		m_CoreStatus[nCore] = CoreStatusExit;

		while (m_CoreStatus[nCore] == CoreStatusExit)
		{
			// just wait
		}
	}
}

boolean CVoiceHandler::Initialize (void)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].InitVoice(m_sampleRate);
		m_sustainNotes[i] = -1;
	}	
	
	if (!CMultiCoreSupport::Initialize ())
	{
		return FALSE;
	}

	// wait for secondary cores to be ready
	for (unsigned nCore = 1; nCore < CORES; nCore++)
	{
		while (m_CoreStatus[nCore] != CoreStatusIdle)
		{
			// just wait
		}
	}
	
	m_pChorus[0] = new Chorus(m_sampleRate, 1.0f, 0.50f, 7.0f);
	m_pChorus[1] = new Chorus(m_sampleRate, 0.0f, 0.50f, 7.0f);
	m_pChorus[2] = new Chorus(m_sampleRate, 0.0f, 0.83f, 7.0f);
	m_pChorus[3] = new Chorus(m_sampleRate, 1.0f, 0.83f, 7.0f);
	//Chorus(float sampleRate, float phase, float rate, float delayTime)
	
	m_pDelay = new StereoDelay(m_sampleRate, 1000.0f);

	return true;
}

void CVoiceHandler::ResetVoiceHandler(void)
{
	m_unison = false;
	m_unisonVoices = 1;
	m_spread = 0.0f;
	m_fine[0] = 0.5f;	
	m_fine[1] = 0.5f;
	m_sustain = false;
	for (unsigned i = 0; i < VH_MAX_VOICES; i++)
		m_sustainNotes[i] = -1;
}

void CVoiceHandler::InitPatches(CSDLoad* pSD)
{
	m_pSD = pSD;
}

void CVoiceHandler::SetPatch(unsigned patch)
{
	if (!m_pSD)
		return;
	
	//unsigned maxPatches = 8;
	if (patch >= MAX_PATCHES)
		return;
		
	ResetVoiceHandler();
	for (unsigned i = 0; i < VH_MAX_VOICES; i++)
	{
		m_voices[i].NoteReset();
		m_voices[i].InitVoice(m_sampleRate);
	}
		
	CPatch patchLoader(this);	// link patch to voicehandler
	
	CPropertiesFatFsFile* pProps = m_pSD->GetPatchProperties(patch);
	
	if (pProps) {
		
		// Load patch from properties
		if( !patchLoader.LoadFromProperties(pProps) )
		{
			CLogger::Get()->Write(FromVoiceHandler, LogNotice, "PatchLoader FAILED");
			return;
		}
		
		//pProps->SelectSection ("info");
		//CLogger::Get()->Write(FromVoiceHandler, LogNotice, "Patch %u - %s loaded OK", 
		//	patch, pProps->GetString ("name") );
	}
}



void CVoiceHandler::NoteOn(unsigned note, unsigned velocity)
{
	if (!m_unison) // POLY MODE
	{	
		if (m_activeCount<VH_MAX_VOICES)
		{
			m_voices[m_activeCount].NoteReset();
			m_voices[m_activeCount].NoteOn(note, velocity);
			m_activeCount++;
			if (m_activeCount==VH_MAX_VOICES)
			{
				m_activeCount = 0;
			}
		}
	}
	else // UNISON MODE
	{
		if (!m_legato)
		{
			m_voices[0].SetVolume(1.0f);
			m_voices[1].SetVolume(0.6f);			
			m_voices[2].SetVolume(0.4f);
			m_voices[3].SetVolume(0.2f);
			m_voices[4].SetVolume(0.1f);
			
			if (!m_voices[0].IsActive())
			{
				for (unsigned i = 0; i < m_unisonVoices; i++)
				{
					m_voices[i].NoteReset();
					m_voices[i].NoteOn(note, velocity);
				}
			}
			else
			{
				for (unsigned i = 0; i < m_unisonVoices; i++)
				{
					m_voices[i].NoteSlowKill();
					m_voices[i].NoteReset();
					m_voices[i].NoteOn(note, velocity);
				}
			}			
		}
		else // LEGATO MODE
		{
			if (!m_voices[0].IsActive())
			{
				m_voices[0].NoteOn(note, velocity);
			}
			else
			{
				if (m_voices[0].IsReleased())
				{
					m_voices[0].NoteOn(note, velocity);
				}
				else
				{
					m_voices[0].SetNote(note, velocity);
				}
				
			}
		}
	}
}

void CVoiceHandler::NoteOff(unsigned note)
{
	if (!m_sustain)
	{
		for (unsigned i = 0; i < VH_MAX_VOICES; i++)
		{
			if (m_voices[i].HasKey(note))
				m_voices[i].NoteOff();
		}
	}
	else // sustain pedal is pressed
	{
		for (unsigned i = 0; i < VH_MAX_VOICES; i++)
		{
			if (m_sustainNotes[i] == -1) // find empty slot
			{
				m_sustainNotes[i] = note;
				return;
			}
		}
	}
}

void CVoiceHandler::SetSustainPedal(bool s)
{
	m_sustain = s;
	if (!m_sustain)
	{
		for (unsigned j = 0; j < VH_MAX_VOICES; j++)
		{
			signed note = m_sustainNotes[j];
			
			if (note != -1)
			{
				for (unsigned i = 0; i < VH_MAX_VOICES; i++)
				{
					if (m_voices[i].HasKey(note))
						m_voices[i].NoteOff();
				}
				
				m_sustainNotes[j] = -1;
			}
		}
	}
}


//////////////////////////
//	Osc parameter   	//
//////////////////////////
void CVoiceHandler::SetCoarse(unsigned osc, float coarse)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetCoarse(osc, coarse);
	}
}

void CVoiceHandler::SetFine(unsigned osc, float fine)
{
	m_fine[osc] = fine;
	
	if (!m_unison)
	{
		for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
		{
			m_voices[i].SetFine(osc, m_fine[osc]);
		}
	}
	else
	{	
		for (unsigned i = 0; i < 5; ++i)
		{
			m_voices[i].SetFine(0, m_fine[0] + m_spread * i);
			m_voices[i].SetFine(1, m_fine[1] - m_spread * i);
		}
	}
}

void CVoiceHandler::SetOscVol(unsigned osc, float vol)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetOscVol(osc, vol);
	}
}

void CVoiceHandler::SetWaveformSaw(unsigned osc, bool wave)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetWaveformSaw(osc, wave);
	}
}
void CVoiceHandler::SetWaveformSquare(unsigned osc, bool wave)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetWaveformSquare(osc, wave);
	}
}
void CVoiceHandler::SetWaveformTri(bool wave)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetWaveformTri(wave);
	}
}

void CVoiceHandler::SetPulseWidth(unsigned osc, float pw)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetPulseWidth(osc, pw);
	}
}
void CVoiceHandler::SetOsc2KbdTrk(bool kbd)
{
	unsigned val;
	val = (kbd) ? 1 : 0;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetOsc2KbdTrk(val);
	}
}
void CVoiceHandler::SetOsc2LowFreq(bool low)
{
	unsigned val;
	val = (low) ? 1 : 0;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetOsc2LowFreq(val);
	}
}

void CVoiceHandler::SetOsc1Sync(bool sync)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetOsc1Sync(sync);
	}
}

//////////////////////////
//	lfo parameter   	//
//////////////////////////
void CVoiceHandler::SetLfoFm(unsigned osc, bool fm)
{
	float val;
	val = (fm) ? 0.2f : 0.0f;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoFm(osc, val);
	}
}

void CVoiceHandler::SetLfoFilter(bool fil)
{
	float val;
	val = (fil) ? 0.5f : 0.0f;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoFilter(val);
	}
}

void CVoiceHandler::SetLfoAmp(bool amp)
{
	float val;
	val = (amp) ? 1.0f : 0.0f;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoAmp(val);
	}
}

void CVoiceHandler::SetPulseWidthModulation(unsigned osc, bool pwm)
{
	float val;
	val = (pwm) ? 0.5f : 0.0f;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetPulseWidthModulation(osc, val);
	}
}

void CVoiceHandler::SetLfoFreq(float freq)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoFreq(freq);
	}
}

void CVoiceHandler::SetLfoWaveSaw(bool wave)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoWaveSaw(wave);
	}
}
void CVoiceHandler::SetLfoWaveSquare(bool wave)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoWaveSquare(wave);
	}
}
void CVoiceHandler::SetLfoWaveTri(bool wave)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoWaveTri(wave);
	}
}

void CVoiceHandler::SetLfoMix(float mix)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetLfoMix(mix);
	}
}


//////////////////////////
//	Filter parameter	//
//////////////////////////
void CVoiceHandler::SetCutoff(float freq)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetCutoff(freq);
	}
}

void CVoiceHandler::SetResonance(float q)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetResonance(q);
	}
}

void CVoiceHandler::SetEnvAmt(float amt)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetFilterEnvAmt(amt);
	}
}

void CVoiceHandler::SetKbdTrk(float amt)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetFilterKbdTrk(amt);
	}
}



//////////////////
//	POLY MOD	//
//////////////////
void CVoiceHandler::SetPolyModFreq(bool polyFreq)
{
	unsigned val;
	val = (polyFreq) ? 1 : 0;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetPolyModFreq(val);
	}
}

void CVoiceHandler::SetPolyModPw(bool polyPw)
{
	unsigned val;
	val = (polyPw) ? 1 : 0;
	
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetPolyModPw(val);
	}
}

void CVoiceHandler::SetPolyModFil(bool polyFil)
{
	unsigned val;
	val = (polyFil) ? 1 : 0;
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetPolyModFil(val);
	}
}

void CVoiceHandler::SetPolyModOsc2(float polyOsc2)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetPolyModOsc2(polyOsc2);
	}
}

void CVoiceHandler::SetPolyModFilEnv(float polyFilEnv)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetPolyModFilEnv(polyFilEnv);
	}
}

//////////////////
//	Envelopes	//
//////////////////
void CVoiceHandler::SetEnv(unsigned param, float value)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetEnv(param, value);
	}
}

void CVoiceHandler::SetNoiseVol(float n)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetNoiseVol(n);
	}
}


//////////////////////////
//	General Parameters	//
//////////////////////////
void CVoiceHandler::SetModWheel(float mod)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetModWheel(mod);
	}
}

void CVoiceHandler::SetGain(float gain)
{
	gain = (gain<0.0f) ? 0.0f : (gain>2.0f) ? 2.0f : gain; 

	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetGain(gain);
	}
}

void CVoiceHandler::SetGlideTime(float time)
{
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetGlideTime(time);
	}
}

void CVoiceHandler::SetLegato(bool leg)
{
	m_legato = leg;
}

void CVoiceHandler::SetUnisonSpread(float spread)
{
	m_spread = spread * 0.3685f + 0.0315f;
	
	if (m_unison)
	{
		for (unsigned i = 0; i < 5; ++i)
		{
			m_voices[i].SetFine(0, m_fine[0] + m_spread * i);
			m_voices[i].SetFine(1, m_fine[1] - m_spread * i);
		}
	}
}

void CVoiceHandler::SetUnisonVoices(unsigned v)
{
	m_unisonVoices = v;
	m_unisonVoices = (m_unisonVoices<1) ? 1 : (m_unisonVoices>5) ? 5 : m_unisonVoices; 
}

void CVoiceHandler::SetUnison(bool u)
{
	m_unison = u;
	
	if (m_unison)
	{
		for (unsigned i = 0; i < 5; ++i)
		{
			m_voices[i].SetFine(0, m_fine[0] + m_spread * i);
			m_voices[i].SetFine(1, m_fine[1] - m_spread * i);
		}
	}
	else
	{
		for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
		{
			m_voices[i].SetVolume(1.0f);
			m_voices[i].SetFine(0, m_fine[0]);
			m_voices[i].SetFine(1, m_fine[1]);
		}
	}
}

void CVoiceHandler::SetVelocityToVolume(float scale)
{
	scale = (scale<0.0f) ? 0.0f : (scale>1.0f) ? 1.0f : scale; 

	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetVelocityToVolume(scale);
	}
}

void CVoiceHandler::SetVelocityToFilter(float scale)
{
	scale = (scale<-0.5f) ? -0.5f : (scale>0.5f) ? 0.5f : scale; 

	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
	{
		m_voices[i].SetVelocityToFilter(scale);
	}
}

///////////////////////
// chorus parameters //
///////////////////////
void CVoiceHandler::SetChorusI(bool chI)
{
	m_chorusI = chI;
}
void CVoiceHandler::SetChorusII(bool chII)
{
	m_chorusII = chII;
}

//////////////////////
// delay parameters //
//////////////////////
void CVoiceHandler::SetDelayTimeL(float time)
{
	m_pDelay->SetDelayTimeL(time);
}
void CVoiceHandler::SetDelayTimeR(float time)
{
	m_pDelay->SetDelayTimeR(time);
}
void CVoiceHandler::SetDelayFeedbackL(float feed)
{
	m_pDelay->SetFeedbackL(feed);
}
void CVoiceHandler::SetDelayFeedbackR(float feed)
{
	m_pDelay->SetFeedbackR(feed);
}
void CVoiceHandler::SetDelayMixL(float mix)
{
	m_pDelay->SetMixL(mix);
}
void CVoiceHandler::SetDelayMixR(float mix)
{
	m_pDelay->SetMixR(mix);
}




unsigned CVoiceHandler::GetActiveVoiceCount() const
{
	unsigned count = 0;
	for (unsigned i = 0; i < VH_MAX_VOICES; ++i)
		if (m_voices[i].IsActive()) ++count;
	return count;
}


//////////////////////////
//						//
//		Multi-Core		//
//						//
//////////////////////////

void CVoiceHandler::Run (unsigned nCore)	// runs on secondary cores
{
	assert (1 <= nCore && nCore < CORES);
	unsigned nFirstVoice = nCore * VOICES_PER_MULTICORE;
	unsigned nLastVoice  = nFirstVoice + VOICES_PER_MULTICORE;

	while (1)
	{
		m_CoreStatus[nCore] = CoreStatusIdle;			// ready to be kicked
		while (m_CoreStatus[nCore] == CoreStatusIdle)
		{
			// just wait
		}

		if (m_CoreStatus[nCore] == CoreStatusExit)
		{
			m_CoreStatus[nCore] = CoreStatusUnknown;

			return;
		}

		assert (m_CoreStatus[nCore] == CoreStatusBusy);

		//// render voices on core 1-3
		m_voicesBuffer[nCore] = 0.0f;
		for (unsigned v = nFirstVoice; v < nLastVoice; v++)
		{
			m_voicesBuffer[nCore] += RenderVoice(v);
		}
	}
}



float CVoiceHandler::RenderVoice(unsigned index)
{	
	//m_activeCount = GetActiveVoiceCount();
	
	float sample = m_voices[index].Render();
	
	return sample;
}

float CVoiceHandler::RenderMixedVoices(void)
{	
	// kick secondary cores
	for (unsigned nCore = 1; nCore < CORES; nCore++)
	{
		assert (m_CoreStatus[nCore] == CoreStatusIdle);
		m_CoreStatus[nCore] = CoreStatusBusy;
	}
	

	// render voices on core 0
	m_voicesBuffer[0] = 0.0f;
	for (unsigned v = 0; v < VOICES_PER_CORE_0; v++)
	{
		m_voicesBuffer[0] += RenderVoice(v);
	}
	
	// wait for secondary cores to complete their work
	for (unsigned nCore = 1; nCore < CORES; nCore++)
	{
		while (m_CoreStatus[nCore] != CoreStatusIdle)
		{
			// just wait
		}
	}
	
	float mixedVoices = m_voicesBuffer[0] + m_voicesBuffer[1] +
						m_voicesBuffer[2] + m_voicesBuffer[3]; 
						
	return mixedVoices;
}

void CVoiceHandler::GetMixedVoices(float *pOutBuffer, unsigned nFrames, unsigned nChannels)
{
	for (unsigned i = 0; i < nFrames; ++i)
	{	
		float dry = RenderMixedVoices();
		
		float chorus1L = m_pChorus[0]->process(&dry);
		float chorus1R = m_pChorus[1]->process(&dry);
		float chorus2L = m_pChorus[2]->process(&dry);
		float chorus2R = m_pChorus[3]->process(&dry);

		float outL = dry + (float)m_chorusI * chorus1L + (float)m_chorusII * chorus2L;
		float outR = dry + (float)m_chorusI * chorus1R + (float)m_chorusII * chorus2R;
		
		m_pDelay->process(&outL, &outR);
		
		pOutBuffer[i * 2] 	  = outL; //pOutBuffer stereo buffer
		pOutBuffer[i * 2 + 1] = outR; //pOutBuffer stereo buffer
	}
}




