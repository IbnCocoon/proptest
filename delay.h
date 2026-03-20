#include "math.h"

class StereoDelay {
public:
    // Delay lines
    float *delayLineStartL;
    float *delayLineEndL;
    float *writePtrL;

    float *delayLineStartR;
    float *delayLineEndR;
    float *writePtrR;

    int delayLineLength;

    float sampleRate;
    float maxDelayMs;

    // Parameters (target values)
    float delayTimeL;
    float delayTimeR;
    float feedbackL;
    float feedbackR;
    float mixL;
    float mixR;

    // Smoothed delay times (runtime)
    float delayTimeLSmooth;
    float delayTimeRSmooth;

    // Smoothing coefficient
    float smoothCoeff;

    // Runtime variables
    float offset, frac;
    float *ptr, *ptr2;

    StereoDelay(float sampleRate, float maxDelayMs) {
        
        this->sampleRate = sampleRate;
        this->maxDelayMs = maxDelayMs;

        delayTimeL = delayTimeR = maxDelayMs * 0.5f;
        delayTimeLSmooth = delayTimeRSmooth = delayTimeL;

        feedbackL = feedbackR = 0.0f;
        mixL = mixR = 0.0f;

        // smoothing: ~20ms time constant
        smoothCoeff = 0.001f;

        // Allocate delay lines
        delayLineLength = (int)floorf(maxDelayMs * sampleRate * 0.001f) + 2;

        delayLineStartL = new float[delayLineLength];
        delayLineStartR = new float[delayLineLength];

        delayLineEndL = delayLineStartL + delayLineLength;
        delayLineEndR = delayLineStartR + delayLineLength;

        writePtrL = delayLineStartL;
        writePtrR = delayLineStartR;

        // Clear buffers
        for (int i = 0; i < delayLineLength; ++i) {
            delayLineStartL[i] = 0.0f;
            delayLineStartR[i] = 0.0f;
        }
    }

    ~StereoDelay() {
        delete[] delayLineStartL;
        delete[] delayLineStartR;
    }

    // Parameter setters
    inline void SetDelayTimeL(float time) {
		delayTimeL = time * maxDelayMs;
		delayTimeL = (delayTimeL<0.0f) ? 0.0f : (delayTimeL>maxDelayMs) ? maxDelayMs : delayTimeL;
	}
	
    inline void SetDelayTimeR(float time) {
		delayTimeR = time * maxDelayMs;
		delayTimeR = (delayTimeR<0.0f) ? 0.0f : (delayTimeR>maxDelayMs) ? maxDelayMs : delayTimeR;
	}

    inline void SetFeedbackL(float fb) {
		feedbackL = fb;
		feedbackL = (feedbackL<0.0f) ? 0.0f : (feedbackL>0.95f) ? 0.95f : feedbackL;
	}
	
    inline void SetFeedbackR(float fb) {
		feedbackR = fb;
		feedbackR = (feedbackR<0.0f) ? 0.0f : (feedbackR>0.95f) ? 0.95f : feedbackR;
	}

    inline void SetMixL(float m) { mixL = m; }
    inline void SetMixR(float m) { mixR = m; }

    inline void process(float *inL, float *inR) {
        // Smooth delay time (NO zipper noise)
        delayTimeLSmooth += smoothCoeff * (delayTimeL - delayTimeLSmooth);
        delayTimeRSmooth += smoothCoeff * (delayTimeR - delayTimeRSmooth);

        // --- LEFT CHANNEL ---
        float outL = readDelay(
            delayLineStartL,
            delayLineLength,
            writePtrL,
            delayTimeLSmooth
        );

        *writePtrL = *inL + outL * feedbackL;
        if (++writePtrL >= delayLineEndL)
            writePtrL = delayLineStartL;

        *inL = (*inL * (1.0f - mixL)) + (outL * mixL);

        // --- RIGHT CHANNEL ---
        float outR = readDelay(
            delayLineStartR,
            delayLineLength,
            writePtrR,
            delayTimeRSmooth
        );

        *writePtrR = *inR + outR * feedbackR;
        if (++writePtrR >= delayLineEndR)
            writePtrR = delayLineStartR;

        *inR = (*inR * (1.0f - mixR)) + (outR * mixR);
    }

private:
    inline float readDelay(float *buffer, int length, float *writePtr, float delayMs) {
        offset = delayMs * sampleRate * 0.001f;

        ptr = writePtr - (int)floorf(offset);
        if (ptr < buffer)
            ptr += length;

        ptr2 = ptr - 1;
        if (ptr2 < buffer)
            ptr2 += length;

        frac = offset - floorf(offset);

        // Linear interpolation
        return (*ptr2 * frac) + (*ptr * (1.0f - frac));
    }
};
