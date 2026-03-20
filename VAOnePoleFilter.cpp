

#include "VAOnePoleFilter.h"

#ifndef M_PI
#define M_PI 3.1415926535897932384626433832795f
#endif

VAOnePoleFilter::VAOnePoleFilter() {
	// init
	m_alpha   = 1.0f;
	m_beta    = 0.0f;
	m_gamma   = 1.0f;
	m_delta   = 0.0f;
	m_epsilon = 0.0f;

	m_z_1 = 0.0f;
	m_a_0 = 1.0f;

	m_resonance = 0.0f;
	m_cutoff = 0.0f;
	
	// always set the default!
	m_is_lowpass = true;

	// flush
	reset();
}

VAOnePoleFilter::~VAOnePoleFilter() {
}

void VAOnePoleFilter::reset() {
	m_z_1      = 0;
	m_resonance = 0;
	m_cutoff = 0;
}

// recalc coeffs
void VAOnePoleFilter::setCutoff(float cut) {
	
	m_cutoff = cut;
	
	float wd = 2 * M_PI * m_cutoff;
	float T  = m_oneOverSampleRate;
	float wa = (2 / T) * fast_tanf(wd * T / 2);
	float g  = wa * T / 2;

	m_alpha = g / (1.0 + g);
}

void VAOnePoleFilter::setResonance(float res) {
	
	m_resonance = res;
}

float VAOnePoleFilter::getFeedbackOutput() {
	return m_beta * (m_z_1 + m_resonance * m_delta);
}

// do the filter
float VAOnePoleFilter::process(float xn) {

	// for diode filter support
	xn = xn * m_gamma + m_resonance + m_epsilon * getFeedbackOutput();
	// calculate v(n)
	float vn = (m_a_0 * xn - m_z_1) * m_alpha;
	// form LP output
	float lpf = vn + m_z_1;
	// update memory
	m_z_1 = vn + lpf;
	if (m_is_lowpass) {
		return lpf;
	}
	return xn - lpf;
}

float VAOnePoleFilter::fast_tanf(float x)
{
	float x2 = x*x;
	
	return x * (1.0f + 0.333333333f * x2) / (1.0f - 0.333333333f * x2);
}

void VAOnePoleFilter::setSampleRate(float sr)
{
	m_sampleRate = sr;
	m_oneOverSampleRate = 1/ sr;
}
