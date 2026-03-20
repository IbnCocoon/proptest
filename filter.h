//
// Filter.h
//

#ifndef _filter_h
#define _filter_h

#include "VAOnePoleFilter.h"

class CFilter
{
public:
    CFilter(float sampleRate);
	
	void SetCutoff(float cut);
	void SetResonance(float res);
    
    void Reset();
	
	float Process(float sample);
	
	float fast_tanf(float x);
	
	enum class FILTERTYPE {
    LP4 = 0,
    LP2 = 1,
    BP4 = 2,
    BP2 = 3,
    HP4 = 4,
    HP2 = 5
	};
    
private:
	float m_sampleRate;
	float m_oneOverSampleRate;

	float m_cutoff;
    
	VAOnePoleFilter m_LPF1;
	VAOnePoleFilter m_LPF2;
	VAOnePoleFilter m_LPF3;
	VAOnePoleFilter m_LPF4;

	FILTERTYPE m_filter_type = FILTERTYPE::LP4;

	float m_last_freq_modded = -1;

	// variables
	float m_k; // K, set with Q
	float m_gamma;   // see block diagram
	float m_alpha_0; // see block diagram

	// Oberheim Xpander variations
	float m_a;
	float m_b;
	float m_c;
	float m_d;
	float m_e;
};
#endif
