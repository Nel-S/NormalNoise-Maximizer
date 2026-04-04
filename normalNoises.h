#ifndef NORMALNOISES_H
#define NORMALNOISES_H

#include <math.h>
#include <stdbool.h>
#include "cubiomes\rng.h"

static const size_t MAX_NORMAL_NOISE_OCTAVES = 32; // Blame Jagged noise.
static const int32_t WORLD_HALF_LENGTH = 30000000;

// From Cubiomes
static const Xoroshiro OCTAVE_HASHES[] = {
    {0xd50708086cef4d7c, 0x6e1651ecc7f43309}, // MD5 "octave_0"
    {0xdffa22b534c5f608, 0xb9b67517d3665ca9}, // MD5 "octave_-1"
    {0xb4a24d7a84e7677b, 0x023ff9668e89b5c4}, // MD5 "octave_-2"
    {0x53d39c6752dac858, 0xbcd1c5a80ab65b3e}, // MD5 "octave_-3"
    {0xbd90d5377ba1b762, 0xc07317d419a7548d}, // MD5 "octave_-4"
    {0x6d7b49e7e429850a, 0x2e3063c622a24777}, // MD5 "octave_-5"
    {0xe51c98ce7d1de664, 0x5f9478a733040c45}, // MD5 "octave_-6"
    {0xf11268128982754f, 0x257a1d670430b0aa}, // MD5 "octave_-7"
    {0x0ef68ec68504005e, 0x48b6bf93a2789640}, // MD5 "octave_-8"
    {0x082fe255f8be6631, 0x4e96119e22dedc81}, // MD5 "octave_-9"
    {0x36d326eed40efeb2, 0x5be9ce18223c636a}, // MD5 "octave_-10"
    {0x0fd787bfbc403ec3, 0x74a4a31ca21b48b8}, // MD5 "octave_-11"
    {0xb198de63a8012672, 0x7b84cad43ef7b5a8}, // MD5 "octave_-12"
    {0xd1fc8a05be565eca, 0xdc2a3915cbdda25b}, // MD5 "octave_-13"
    {0xfc0027cef9683114, 0xb758d3954dcbfdd3}, // MD5 "octave_-14"
    {0x7eee475a921c6cf5, 0xf2bd39426f8da413}, // MD5 "octave_-15"
    {0xc613bf766619f992, 0x954753f86691b86a}, // MD5 "octave_-16"
};

STRUCT(OctaveCardinalConfiguration) {
	double numerator;
    // NOTE: Is int32_t too small?
    int32_t numeratorInverseModPeriod;
	int32_t period;
};

STRUCT(OctaveConfiguration) {
    OctaveCardinalConfiguration x, y, z;
    Xoroshiro hash;
    size_t _hashIndex; // Temporary
};

STRUCT(NormalNoiseConfiguration) {
    OctaveConfiguration octaves[32]; // MAX_NORMAL_NOISE_OCTAVES
	size_t octavesCount;
    int32_t xScale, yScale, zScale;
	Xoroshiro noiseHash;
    uint64_t maxPossibleCoordinates;
    bool shouldReverseCoordinates;
};

static inline size_t getMaxAxisIterations(int32_t halfLength, int32_t period, int32_t scale) {
    if (!scale || !period) return 1;
	return (size_t)(
		(int64_t)floor(
            (floor((halfLength - 1.)/scale))/period
        ) - (int64_t)ceil(
            floor((double)-halfLength/scale)/period
        ) + 1
	);
}

bool initializeConfiguration(NormalNoiseConfiguration *const configuration, char *name, int32_t initialOctave, const double *const amplitudes, size_t amplitudesCount, int32_t xSamplingNumerator, int32_t xSamplingDenominator, int32_t xScale, int32_t ySamplingNumerator, int32_t ySamplingDenominator, int32_t yScale, int32_t zSamplingNumerator, int32_t zSamplingDenominator, int32_t zScale);

// Convienence function for noises only sampled on X and Z
static inline bool initializeConfiguration_2D(NormalNoiseConfiguration *const configuration, char *name, int32_t initialOctave, const double *const amplitudes, size_t amplitudesCount, int32_t xSamplingNumerator, int32_t xSamplingDenominator, int32_t xScale, int32_t zSamplingNumerator, int32_t zSamplingDenominator, int32_t zScale) {
    return initializeConfiguration(configuration, name, initialOctave, amplitudes, amplitudesCount, xSamplingNumerator, xSamplingDenominator, xScale, 0, 1, 0, zSamplingNumerator, zSamplingDenominator, zScale);
}

// Convienence function for noises only sampled on X and Z with the identical sampling fraction and scale
static inline bool initializeConfiguration_2DUniformScale(NormalNoiseConfiguration *const configuration, char *name, int32_t initialOctave, const double *const amplitudes, size_t amplitudesCount, int32_t samplingNumerator, int32_t samplingDenominator, int32_t scale) {
    return initializeConfiguration(configuration, name, initialOctave, amplitudes, amplitudesCount, samplingNumerator, samplingDenominator, scale, 0, 1, 0, samplingNumerator, samplingDenominator, scale);
}

#endif