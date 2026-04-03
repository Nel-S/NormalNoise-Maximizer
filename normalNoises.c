#include "normalNoises.h"
#include "md5-c/md5.h"

// Modified from Jack and Weather Vane, et al on Stack Overflow: https://stackoverflow.com/a/19738969
int32_t gcd(int32_t a, int32_t b) {
    while (b) {
        int32_t temp = a % b;
        a = b;
        b = temp;
    }
    return a;
}

bool initializeConfiguration(NormalNoiseConfiguration *const configuration, char *name, int32_t initialOctave, const double *const amplitudes, size_t amplitudesCount, bool has2DSamples, int32_t samplingNumerator, int32_t samplingDenominator) {
    if (!configuration || !amplitudesCount || !name || !samplingNumerator || !samplingDenominator || initialOctave > 0 || (int32_t)amplitudesCount > 1 - initialOctave) return false;

    // Calculate MD5 hash of name, store as noiseHash
    uint8_t md5Result[16];
    md5String(name, md5Result);
    // Convert from 16 uint8_ts to 2 uint64_ts
    configuration->noiseHash.lo = 0;
    for (size_t i = 0; i < 8; ++i) configuration->noiseHash.lo |= ((uint64_t)md5Result[i]) << (56 - 8*i);
    configuration->noiseHash.hi = 0;
    for (size_t i = 0; i < 8; ++i) configuration->noiseHash.hi |= ((uint64_t)md5Result[i + 8]) << (56 - 8*i);

    configuration->has2DSamples = has2DSamples;

    configuration->octavesCount = 0;
    for (size_t i = 0; i < amplitudesCount; ++i) {
        // Skip if amplitude is 0
        if (!amplitudes[i]) continue;

        // Repeat twice, for corresponding a-octave and b-octave
        for (size_t j = 0; j < 2; ++j) {
            OctaveConfiguration *const currentOctave = &configuration->octaves[configuration->octavesCount];
            ++configuration->octavesCount;

            int32_t numerator = samplingNumerator;
            int32_t period = (INT32_C(1) << (-initialOctave - i))*samplingDenominator;
            // Multiply the b-octave fraction by offset
            if (j) {
                numerator *= 337;
                period *= 331;
            }
            // Simplify the samplingNumerator/period fraction
            int32_t fractionGCD = gcd(samplingNumerator, period);
            currentOctave->numerator = (double)(samplingNumerator/fractionGCD); //NOLINT(bugprone-integer-division)
            currentOctave->period = period/fractionGCD;
            currentOctave->numeratorInverseModPeriod = mulInv((uint64_t)currentOctave->numerator, currentOctave->period);

            currentOctave->hash.lo = OCTAVE_HASHES[-initialOctave - i].lo;
            currentOctave->hash.hi = OCTAVE_HASHES[-initialOctave - i].hi;
            // Temporary
            currentOctave->_hashIndex = -initialOctave - i;
        }
    }
    return true;
}