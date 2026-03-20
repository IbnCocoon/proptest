

#ifndef _VAOnePoleFilter_h
#define _VAOnePoleFilter_h

class VAOnePoleFilter 
{
public:
	VAOnePoleFilter();
	~VAOnePoleFilter();
	
	void setSampleRate(float sr);

	void reset();
	
	void setCutoff(float cut);

	void setResonance(float res);
	float getFeedbackOutput();

	float process(float xn);
	
	float fast_tanf(float x);

	inline void setLP() { m_is_lowpass = true;  }
	inline void setHP() { m_is_lowpass = false; }

	//these are public for easy access
	float m_alpha; // Feed Forward coeff
	float m_beta;
	float m_gamma;    // Pre-Gain
	float m_delta;    // FB_IN Coeff
	float m_epsilon;  // FB_OUT scalar
	float m_a_0;      // input gain
	float m_resonance; // our own feedback coeff from S
	float m_cutoff;
	
protected:
	bool m_is_lowpass = true; //else highpass
	float m_z_1;             // our z-1 storage location
	
	float m_sampleRate;
	float m_oneOverSampleRate;
};

#endif
