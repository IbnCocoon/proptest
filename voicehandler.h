//
// voicehandler.h
//
#ifndef _VOICEHANDLER_H_
#define _VOICEHANDLER_H_

#include <circle/types.h>
#include <circle/string.h>
#include <circle/multicore.h>
#include <circle/memory.h>
#include <Properties/propertiesfatfsfile.h>

#include "voice.h"
#include "patch.h"
#include "sdload.h"
#include "chorus.h"
#include "delay.h"

#define VH_MAX_VOICES     	 16
#define VOICES_PER_CORE_0 	 4
#define VOICES_PER_MULTICORE 4

enum TCoreStatus
{
	CoreStatusInit,
	CoreStatusIdle,
	CoreStatusBusy,
	CoreStatusExit,
	CoreStatusUnknown
};

class CVoiceHandler : public CMultiCoreSupport
{
public:
	// sampleRate needed for voices when NoteOn occurs
	CVoiceHandler(CMemorySystem *pMemorySystem, unsigned sampleRate);
	~CVoiceHandler();

	// MIDI events: these are the public API your existing MidiHandler/SerialMIDI can call
	void NoteOn(unsigned note, unsigned velocity);
	void NoteOff(unsigned note);
	
	// Oscillator parameters
	void SetCoarse(unsigned osc, float coarse);
	void SetFine(unsigned osc, float fine);
	void SetWaveformSaw(unsigned osc, bool wave);
	void SetWaveformSquare(unsigned osc, bool wave);
	void SetWaveformTri(bool wave);
	void SetPulseWidth(unsigned osc, float pw);
	void SetOscVol(unsigned osc, float fine);
	void SetOsc2KbdTrk(bool kbd);
	void SetOsc2LowFreq(bool low);
	void SetOsc1Sync(bool sync);
	
	// Filter Parameters
	void SetCutoff(float freq);
	void SetResonance(float res);
	void SetEnvAmt(float amt);
	void SetKbdTrk(float amt);
	
	// Lfo Parameters
	void SetLfoFreq(float freq);
	void SetLfoWaveSaw(bool wave);
	void SetLfoWaveSquare(bool wave);
	void SetLfoWaveTri(bool wave);
	void SetLfoFm(unsigned osc, bool fm);
	void SetPulseWidthModulation(unsigned osc, bool pwm);
	void SetLfoFilter(bool fil);
	void SetLfoAmp(bool amp);
	void SetLfoMix(float mix);
	
	// PolyMod Parameters
	void SetPolyModFreq(bool polyFreq);
	void SetPolyModPw(bool polyPw);
	void SetPolyModFil(bool polyFil);
	void SetPolyModOsc2(float polyOsc2);
	void SetPolyModFilEnv(float polyFilEnv);
	
	// Envelope Parameters
	void SetEnv(unsigned param, float value);
	
	// Noise Parameters
	void SetNoiseVol(float n);
	
	// General Parameters
	void SetModWheel(float mod);
	void SetUnisonVoices(unsigned v);
	void SetUnison(bool u);
	void SetUnisonSpread(float spread);
	void SetGlideTime(float time);
	void SetLegato(bool leg);
	void SetGain(float gain);
	void SetVelocityToVolume(float scale);
	void SetVelocityToFilter(float scale);
	void SetSustainPedal(bool s);
	
	// Fx Parameters
	void SetChorusI(bool chI);
	void SetChorusII(bool chII);
    void SetDelayTimeL(float time);
    void SetDelayTimeR(float time);
    void SetDelayFeedbackL(float feed);
    void SetDelayFeedbackR(float feed);
    void SetDelayMixL(float mix);
    void SetDelayMixR(float mix);
    
    // Getter methods for all parameters
    
    // Oscillator parameters
    float GetCoarse(unsigned osc) const;
    float GetFine(unsigned osc) const;
    bool GetWaveformSaw(unsigned osc) const;
    bool GetWaveformSquare(unsigned osc) const;
    bool GetWaveformTri() const;
    float GetPulseWidth(unsigned osc) const;
    float GetOscVol(unsigned osc) const;
    bool GetOsc2KbdTrk() const;
    bool GetOsc2LowFreq() const;
    bool GetOsc1Sync() const;
    
    // Filter Parameters
    float GetCutoff() const;
    float GetResonance() const;
    float GetEnvAmt() const;
    float GetKbdTrk() const;
    
    // Lfo Parameters
    float GetLfoFreq() const;
    bool GetLfoWaveSaw() const;
    bool GetLfoWaveSquare() const;
    bool GetLfoWaveTri() const;
    bool GetLfoFm(unsigned osc) const;
    bool GetPulseWidthModulation(unsigned osc) const;
    bool GetLfoFilter() const;
    bool GetLfoAmp() const;
    float GetLfoMix() const;
    
    // PolyMod Parameters
    bool GetPolyModFreq() const;
    bool GetPolyModPw() const;
    bool GetPolyModFil() const;
    float GetPolyModOsc2() const;
    float GetPolyModFilEnv() const;
    
    // Envelope Parameters - returns value for specified param
    float GetEnv(unsigned param) const;
    
    // Noise Parameters
    float GetNoiseVol() const;
    
    // General Parameters
    float GetModWheel() const;
    unsigned GetUnisonVoices() const;
    bool GetUnison() const;
    float GetUnisonSpread() const;
    float GetGlideTime() const;
    bool GetLegato() const;
    float GetGain() const;
    float GetVelocityToVolume() const;
    float GetVelocityToFilter() const;
    bool GetSustainPedal() const;
    
    // Fx Parameters
    bool GetChorusI() const;
    bool GetChorusII() const;
    float GetDelayTimeL() const;
    float GetDelayTimeR() const;
    float GetDelayFeedbackL() const;
    float GetDelayFeedbackR() const;
    float GetDelayMixL() const;
    float GetDelayMixR() const;
    
	// Voice access for Synth:
	// RenderVoice writes the specified voice's mono samples into pBuffer
	float RenderVoice(unsigned index);
	float RenderMixedVoices(void);
	void GetMixedVoices(float *pOutBuffer, unsigned nFrames, unsigned nChannels);
	
	// Return number of voices
	unsigned GetVoiceCount() const { return VH_MAX_VOICES; }

	// Return number of active voices (helper)
	unsigned GetActiveVoiceCount() const;
	
	bool IsVoiceActive(unsigned index) const { return m_voices[index].IsActive(); }

	boolean Initialize (void);
	void Run (unsigned nCore);			// secondary core entry
	
	void ResetVoiceHandler(void);
	void InitPatches(CSDLoad* pSD);
	void SetPatch(unsigned patch);
	
private:
	CVoice 			 m_voices[VH_MAX_VOICES];
	unsigned 		 m_sampleRate;
	CPatch			 m_patch;
	CSDLoad*		 m_pSD;
	Chorus*			 m_pChorus[4];
	StereoDelay*	 m_pDelay;
	
	unsigned		m_nFrames;
	
	unsigned		m_activeCount;
	bool			m_unison;
	unsigned		m_unisonVoices;
	float			m_spread;
	float			m_fine[2];
	bool			m_sustain;
	signed			m_sustainNotes[VH_MAX_VOICES];
	bool			m_legato;
	
	bool			m_chorusI;
	bool			m_chorusII;
	
	bool			m_split;
	unsigned		m_splitNote;
	bool			m_layer;
	unsigned		m_layerCount;
	
	unsigned		m_currentPatch;
	
	volatile TCoreStatus m_CoreStatus[CORES];
	volatile float m_voicesBuffer[CORES];
};

#endif
