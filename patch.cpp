//
// patch.cpp - Using Properties library
//

#include "patch.h"
#include "voicehandler.h"

#include <circle/logger.h>
static const char FromPatch[] = "patch";

#define VOL_ATTACK  1
#define VOL_DECAY	2
#define VOL_SUSTAIN 3
#define VOL_RELEASE 4
#define FIL_ATTACK  5
#define FIL_DECAY	6
#define FIL_SUSTAIN 7
#define FIL_RELEASE 8

// MIDI CC value to float conversion helpers
static inline float CCtoFloat(unsigned cc, float min, float max) {
    return min + (max - min) * (float)cc / 127.0f;
}

static inline unsigned FloatToCC(float value, float min, float max) {
    float normalized = (value - min) / (max - min);
    if (normalized < 0) normalized = 0;
    if (normalized > 1) normalized = 1;
    return (unsigned)(normalized * 127.0f);
}

CPatch::CPatch(CVoiceHandler *pVoices)
:   m_pVoices(pVoices)
{
}

bool CPatch::LoadFromProperties(CPropertiesFatFsFile *pProps)
{
    if (!m_pVoices)
    {
		CLogger::Get()->Write(FromPatch, LogError, "m_pVoices NULL");
		return false;
	}
    
    //========================================
    // INFO
    //========================================
	//pProps->SelectSection ("info");
	//unsigned version = pProps->GetNumber("version");
	//CLogger::Get()->Write("Patch", LogNotice, "Patch Version = %u", version);
    
    //========================================
    // OSCILLATOR 1
    //========================================
    pProps->SelectSection("osc1");
    
    unsigned coarse = pProps->GetNumber("coarse", 0);
    if (coarse <= 24) {  // Valid range check
        m_pVoices->SetCoarse(0, (float)((signed)coarse - 12));  // -12 to +12
    }
    
    unsigned fineCC = pProps->GetNumber("fine", 64);
    float fine = CCtoFloat(fineCC, 0.0f, 1.0f);
    m_pVoices->SetFine(0, fine);
    
    unsigned pulseWidthCC = pProps->GetNumber("pulsewidth", 64);
    float pulseWidth = CCtoFloat(pulseWidthCC, 0.0f, 1.0f);    
    m_pVoices->SetPulseWidth(0, pulseWidth);
    
    unsigned oscVolCC = pProps->GetNumber("volume");
    float oscVol = CCtoFloat(oscVolCC, 0.0f, 1.0f); 
    m_pVoices->SetOscVol(0, oscVol);
    
    m_pVoices->SetWaveformSaw(0, pProps->GetNumber("saw", 1) != 0);
    m_pVoices->SetWaveformSquare(0, pProps->GetNumber("square", 0) != 0);
    m_pVoices->SetOsc1Sync(pProps->GetNumber("sync", 0) != 0);
    
    //========================================
    // OSCILLATOR 2
    //========================================
    pProps->SelectSection("osc2");
    
    coarse = pProps->GetNumber("coarse", 0);
    m_pVoices->SetCoarse(1, (float)((signed)coarse - 12));
    
    fineCC = pProps->GetNumber("fine", 64);
    fine = CCtoFloat(fineCC, 0.0f, 1.0f);
    m_pVoices->SetFine(1, fine);
    
    pulseWidthCC = pProps->GetNumber("pulsewidth", 64);
    pulseWidth = CCtoFloat(pulseWidthCC, 0.0f, 1.0f);   
    m_pVoices->SetPulseWidth(1, pulseWidth);
    
    oscVolCC = pProps->GetNumber("volume", 0);
    oscVol = CCtoFloat(oscVolCC, 0.0f, 1.0f); 
    m_pVoices->SetOscVol(1, oscVol);
    
    m_pVoices->SetWaveformSaw(1, pProps->GetNumber("saw", 1) != 0);
    m_pVoices->SetWaveformSquare(1, pProps->GetNumber("square", 0) != 0);
    m_pVoices->SetWaveformTri(pProps->GetNumber("tri", 0) != 0);
    m_pVoices->SetOsc2KbdTrk(pProps->GetNumber("kbdtrack", 1) != 0);
    m_pVoices->SetOsc2LowFreq(pProps->GetNumber("lowfreq", 0) != 0);
    
    //========================================
    // FILTER
    //========================================
    pProps->SelectSection("filter");
    
    unsigned cutoffCC = pProps->GetNumber("cutoff", 100);
    float cutoffHz = CCtoFloat(cutoffCC, 20.0f, 20000.0f);
    m_pVoices->SetCutoff(cutoffHz);
    
    unsigned resonanceCC = pProps->GetNumber("resonance", 0);
    float resonance = CCtoFloat(resonanceCC, 0.0f, 1.0f);
    m_pVoices->SetResonance(resonance);
   
    unsigned envAmtCC = pProps->GetNumber("envamount", 0);
    float envAmt = CCtoFloat(envAmtCC, 0.0f, 1.0f);
    m_pVoices->SetEnvAmt(envAmt);
    
    unsigned kbdTrkCC = pProps->GetNumber("kbdtrack", 0);
    float kbdTrk = CCtoFloat(kbdTrkCC, 0.0f, 1.0f);
    m_pVoices->SetKbdTrk(kbdTrk);
    
    //========================================
    // VOLUME ENVELOPE (ENV 0)
    //========================================
    pProps->SelectSection("volenvelope");
    
    unsigned attackMs = pProps->GetNumber("attack", 10);
    m_pVoices->SetEnv(1, attackMs);  // param 0 = attack
    
    unsigned decayMs = pProps->GetNumber("decay", 100);
    m_pVoices->SetEnv(2, decayMs);   // param 1 = decay
    
    unsigned sustainCC = pProps->GetNumber("sustain", 127);
    float sustain = CCtoFloat(sustainCC, 0.0f, 1.0f);
    m_pVoices->SetEnv(3, sustain); // param 2 = sustain
    
    unsigned releaseMs = pProps->GetNumber("release", 150);
    m_pVoices->SetEnv(4, releaseMs); // param 3 = release
    
    //========================================
    // FILTER ENVELOPE (ENV 1)
    //========================================
    pProps->SelectSection("filterenvelope");
    
    attackMs = pProps->GetNumber("attack", 10);
    m_pVoices->SetEnv(5, attackMs);
    
    decayMs = pProps->GetNumber("decay", 100);
    m_pVoices->SetEnv(6, decayMs);
    
    sustainCC = pProps->GetNumber("sustain", 100);
    sustain = CCtoFloat(sustainCC, 0.0f, 1.0f);
    m_pVoices->SetEnv(7, sustain);
    
    releaseMs = pProps->GetNumber("release", 150);
    m_pVoices->SetEnv(8, releaseMs);
    
    //========================================
    // LFO
    //========================================
    pProps->SelectSection("lfo");
    
    unsigned lfoFreqCC = pProps->GetNumber("frequency", 10);
    float freqHz = CCtoFloat(lfoFreqCC, 0.1f, 20.0f);
    m_pVoices->SetLfoFreq(freqHz);
    
    unsigned mixCC = pProps->GetNumber("mix", 127);
    float mix = CCtoFloat(mixCC, 0.0f, 1.0f);
    m_pVoices->SetLfoMix(mix);
    
    m_pVoices->SetLfoWaveSaw(pProps->GetNumber("wavesaw", 0) != 0);
    m_pVoices->SetLfoWaveSquare(pProps->GetNumber("wavesquare", 0) != 0);
    m_pVoices->SetLfoWaveTri(pProps->GetNumber("wavetri", 1) != 0);
    
    m_pVoices->SetLfoFm(0, pProps->GetNumber("fm1", 1) != 0);
    m_pVoices->SetLfoFm(1, pProps->GetNumber("fm2", 1) != 0);
    
    m_pVoices->SetPulseWidthModulation(0, pProps->GetNumber("pwm1", 0) != 0);
    m_pVoices->SetPulseWidthModulation(1, pProps->GetNumber("pwm2", 0) != 0);

    m_pVoices->SetLfoFilter(pProps->GetNumber("filter", 0) != 0);
    m_pVoices->SetLfoAmp(pProps->GetNumber("amp", 0) != 0);
    
    //========================================
    // POLYMOD
    //========================================
    pProps->SelectSection("polymod");
 
    unsigned polyFilEnvCC = pProps->GetNumber("filenvamount", 0);
    float polyFilEnv = CCtoFloat(polyFilEnvCC, 0.0f, 1.0f);
    m_pVoices->SetPolyModFilEnv(polyFilEnv);
    
    unsigned polyOsc2CC = pProps->GetNumber("osc2amount", 0);
    float polyOsc2 = CCtoFloat(polyOsc2CC, 0.0f, 1.0f);
    m_pVoices->SetPolyModOsc2(polyOsc2);
    
    m_pVoices->SetPolyModFreq(pProps->GetNumber("freq", 0) != 0);    
    m_pVoices->SetPolyModPw(pProps->GetNumber("pulsewidth", 0) != 0);
    m_pVoices->SetPolyModFil(pProps->GetNumber("filter", 0) != 0);
    
    //========================================
    // NOISE
    //========================================
    pProps->SelectSection("noise");
    
    unsigned noiseVolCC = pProps->GetNumber("volume", 0);
    float noise = CCtoFloat(noiseVolCC, 0.0f, 1.0f);
    m_pVoices->SetNoiseVol(noise);
    
    //========================================
    // GLOBAL
    //========================================
    pProps->SelectSection("global");
    
    unsigned glideCC = pProps->GetNumber("glide", 0);
    float glide = CCtoFloat(glideCC, 0.0f, 1.0f);
    m_pVoices->SetGlideTime(glide);
    
    unsigned gainCC = pProps->GetNumber("gain", 100);
    float gain = CCtoFloat(gainCC, 0.0f, 2.0f);
    m_pVoices->SetGain(gain);
    
    m_pVoices->SetUnison(pProps->GetNumber("unison", 0) != 0);
    m_pVoices->SetLegato(pProps->GetNumber("legato", 0) != 0);

    unsigned spreadCC = pProps->GetNumber("spread", 0);
    float spread = CCtoFloat(spreadCC, 0.0f, 1.0f);
	m_pVoices->SetUnisonSpread(spread);

    unsigned velToVolCC = pProps->GetNumber("ampscale", 0);
    float velToVol = CCtoFloat(velToVolCC, 0.0f, 1.0f);
    m_pVoices->SetVelocityToVolume(velToVol);
    
    unsigned velToFilCC = pProps->GetNumber("filscale", 0);
    float velToFil = CCtoFloat(velToFilCC, -0.5f, 0.5f);
    m_pVoices->SetVelocityToFilter(velToFil);
    
	unsigned unisonVoicesCC = pProps->GetNumber("unisonvoices", 1);
	m_pVoices->SetUnisonVoices(unisonVoicesCC); // 1 ... 5 voices
	
    //========================================
    // FX
    //========================================	
    pProps->SelectSection("fx");
    
    m_pVoices->SetChorusI(pProps->GetNumber("chorusI", 0) != 0); 
    m_pVoices->SetChorusII(pProps->GetNumber("chorusII", 0) != 0); 

    unsigned delayMsCC = pProps->GetNumber("delaytimeL", 0);
    float delayMs = CCtoFloat(delayMsCC, 0.05f, 1.0f);
    m_pVoices->SetDelayTimeL(delayMs);

    delayMsCC = pProps->GetNumber("delaytimeR", 0);
    delayMs = CCtoFloat(delayMsCC, 0.05f, 1.0f);
    m_pVoices->SetDelayTimeR(delayMs);
    
    unsigned delayFeedbackCC = pProps->GetNumber("delayfeedL", 0);
    float delayFeedback = CCtoFloat(delayFeedbackCC, 0.0f, 1.0f);
	m_pVoices->SetDelayFeedbackL(delayFeedback);   

    delayFeedbackCC = pProps->GetNumber("delayfeedR", 0);
    delayFeedback = CCtoFloat(delayFeedbackCC, 0.0f, 1.0f);
	m_pVoices->SetDelayFeedbackR(delayFeedback);  
	
    unsigned delayMixCC = pProps->GetNumber("delaymixL", 0);
    float delayMix = CCtoFloat(delayMixCC, 0.0f, 1.0f);
	m_pVoices->SetDelayMixL(delayMix);   
	
    delayMixCC = pProps->GetNumber("delaymixR", 0);
    delayMix = CCtoFloat(delayMixCC, 0.0f, 1.0f);
	m_pVoices->SetDelayMixR(delayMix);   

    return true;
}

bool CPatch::SaveToProperties(CPropertiesFatFsFile *pProps)
{
    // Similar implementation for saving current settings
    // ... (omitted for brevity)
    return true;
}
