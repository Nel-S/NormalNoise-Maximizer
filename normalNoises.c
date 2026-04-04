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

void initializeOctaveCardinalConfiguration(OctaveCardinalConfiguration *const octaveCardinal, int32_t samplingNumerator, int32_t samplingDenominator, int32_t octaveNumber, bool isSecond) {
    samplingDenominator *= (INT32_C(1) << -octaveNumber);
    // Multiply the b-octave fraction by offset
    if (isSecond) {
        samplingNumerator *= 337;
        samplingDenominator *= 331;
    }
    // Simplify the samplingNumerator/period fraction
    int32_t fractionGCD = gcd(samplingNumerator, samplingDenominator);
    octaveCardinal->numerator = (double)(samplingNumerator/fractionGCD); //NOLINT(bugprone-integer-division)
    octaveCardinal->period = samplingDenominator/fractionGCD;
    octaveCardinal->numeratorInverseModPeriod = mulInv((uint64_t)octaveCardinal->numerator, (uint64_t)octaveCardinal->period);
}

bool initializeConfiguration(NormalNoiseConfiguration *const configuration, char *name, int32_t initialOctave, const double *const amplitudes, size_t amplitudesCount, int32_t xSamplingNumerator, int32_t xSamplingDenominator, int32_t xScale, int32_t ySamplingNumerator, int32_t ySamplingDenominator, int32_t yScale, int32_t zSamplingNumerator, int32_t zSamplingDenominator, int32_t zScale) {
    if (!configuration || !name || !amplitudes || !amplitudesCount || (!xSamplingNumerator && !ySamplingNumerator && !zSamplingNumerator) || !xSamplingDenominator || !ySamplingDenominator || !zSamplingDenominator || (!xScale && !yScale && !zScale) || initialOctave > 0 || (int32_t)amplitudesCount > 1 - initialOctave) return false;

    // Calculate MD5 hash of name, store as noiseHash
    uint8_t md5Result[16];
    md5String(name, md5Result);
    // Convert from 16 uint8_ts to 2 uint64_ts
    configuration->noiseHash.lo = 0;
    for (size_t i = 0; i < 8; ++i) configuration->noiseHash.lo |= ((uint64_t)md5Result[i]) << (56 - 8*i);
    configuration->noiseHash.hi = 0;
    for (size_t i = 0; i < 8; ++i) configuration->noiseHash.hi |= ((uint64_t)md5Result[i + 8]) << (56 - 8*i);

    configuration->xScale = xScale;
    configuration->yScale = yScale;
    configuration->zScale = zScale;

    configuration->octavesCount = 0;
    for (size_t i = 0; i < amplitudesCount; ++i) {
        // Skip if amplitude is 0
        if (!amplitudes[i]) continue;

        // Repeat twice, for corresponding a-octave and b-octave
        for (size_t octaveSet = 0; octaveSet < 2; ++octaveSet) {
            OctaveConfiguration *const currentOctave = &configuration->octaves[configuration->octavesCount];
            ++configuration->octavesCount;

            initializeOctaveCardinalConfiguration(&currentOctave->x, xSamplingNumerator, xSamplingDenominator, initialOctave + i, octaveSet);
            initializeOctaveCardinalConfiguration(&currentOctave->y, ySamplingNumerator, ySamplingDenominator, initialOctave + i, octaveSet);
            initializeOctaveCardinalConfiguration(&currentOctave->z, zSamplingNumerator, zSamplingDenominator, initialOctave + i, octaveSet);

            currentOctave->hash.lo = OCTAVE_HASHES[-initialOctave - i].lo;
            currentOctave->hash.hi = OCTAVE_HASHES[-initialOctave - i].hi;
            // Temporary
            currentOctave->_hashIndex = -initialOctave - i;
        }
    }

    const OctaveConfiguration *const octave0b = &configuration->octaves[1];
    configuration->maxPossibleCoordinates = getMaxAxisIterations(WORLD_HALF_LENGTH, octave0b->x.period, xScale)*getMaxAxisIterations(WORLD_HALF_LENGTH, octave0b->y.period, yScale)*getMaxAxisIterations(WORLD_HALF_LENGTH, octave0b->z.period, zScale);
    configuration->shouldReverseCoordinates = configuration->maxPossibleCoordinates > UINT64_C(1) << (8*((int32_t)!!xScale + !!yScale + !!zScale));

    return true;
}