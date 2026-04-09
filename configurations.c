#include "configurations.h"
#include "md5-c/md5.h"
#include <stdio.h>

// Modified from Jack and Weather Vane, et al on Stack Overflow: https://stackoverflow.com/a/19738969
static inline int32_t gcd(int32_t a, int32_t b) {
	while (b) {
		int32_t temp = a % b;
		a = b;
		b = temp;
	}
	return a;
}

// Return the maximum iterations for a single Perlin arrangement
static inline size_t getMaxAxisIterations(int32_t scaledMinCoordinate, int32_t scaledMaxCoordinate, int32_t period, double tolerance) {
	// Invalid configuration
	if (
		!period ||
		scaledMinCoordinate > scaledMaxCoordinate ||
		tolerance < 0. || tolerance > 1.
	) return 0;
	// Fixed coordinates only require one iteration
	if (scaledMinCoordinate == scaledMaxCoordinate) return 1;

	return (int64_t)floor((double)scaledMaxCoordinate/period) - (int64_t)ceil((double)scaledMinCoordinate/period) + 1;
}

static inline size_t getMaxABCPatternsWithinTolerance(double tolerance) {
	return
	/* Due to symmetry, we only need to consider one case.
		[0.35, 0.48, 0.5 ] is isolated */
	tolerance < IDEAL_PERLIN_FRACTIONS[2] - IDEAL_PERLIN_FRACTIONS[1] ? 1 :
	/* 0.48 can bleed into 0.5
		0.5  can bleed into 0.48 and 0.51
		-> [0.35, 0.48, 0.5], [0.35, 0.5, 0.48], [0.35, 0.5, 0.51] */
	tolerance < IDEAL_PERLIN_FRACTIONS[3] - IDEAL_PERLIN_FRACTIONS[1] ? 3 :
	/* 0.48 can bleed into 0.5 and 0.51
		0.5  can bleed into 0.48 and 0.51
		-> [0.35, 0.48, 0.5], [0.35, 0.5, 0.48], [0.35, 0.5, 0.51], [0.35, 0.51, 0.5] */
	tolerance < IDEAL_PERLIN_FRACTIONS[1] - IDEAL_PERLIN_FRACTIONS[0] ? 4 :
	/* 0.35 can bleed into 0.48
		0.48 can bleed into 0.35, 0.5, and 0.51
		0.5  can bleed into 0.48 and 0.51
		-> [0.35, 0.48, 0.5], [0.35, 0.5, 0.48], [0.35, 0.5, 0.51], [0.35, 0.51, 0.5],
			[0.48, 0.35, 0.5] */
	tolerance < IDEAL_PERLIN_FRACTIONS[2] - IDEAL_PERLIN_FRACTIONS[0] ? 5 :
	/* 0.35 can bleed into 0.48 and 0.5
		0.48 can bleed into 0.35, 0.5, and 0.51
		0.5  can bleed into everything else
		-> [0.35, 0.48, 0.5], [0.35, 0.5, 0.48], [0.35, 0.5, 0.51], [0.35, 0.51, 0.5],
			[0.48, 0.35, 0.5], [0.5, 0.35, 0.48], [0.5, 0.35, 0.51], [0.5, 0.48, 0.35],
			[0.5, 0.48, 0.64], [0.5, 0.51, 0.35], [0.5, 0.48, 0.64], [0.48, 0.5, 0.35],
			[0.48, 0.5, 0.64] */
	tolerance < IDEAL_PERLIN_FRACTIONS[3] - IDEAL_PERLIN_FRACTIONS[0] ? 13 :
	/* 0.35 can bleed into 0.48, 0.5, and 0.51
		0.48 can bleed into everything else
		0.5  can bleed into everything else
		-> [0.35, 0.48, 0.5], [0.35, 0.5, 0.48], [0.35, 0.5, 0.51], [0.35, 0.51, 0.5],
			[0.48, 0.35, 0.5], [0.5, 0.35, 0.48], [0.5, 0.35, 0.51], [0.5, 0.48, 0.35],
			[0.5, 0.48, 0.64], [0.5, 0.51, 0.35], [0.5, 0.48, 0.64], [0.48, 0.5, 0.35],
			[0.48, 0.5, 0.64], [0.5, 0.64, 0.48], [0.5, 0.64, 0.51], [0.51, 0.5, 0.35],
			[0.51, 0.5, 0.64], [0.48, 0.64, 0.5], [0.51, 0.35, 0.5], [0.51, 0.64, 0.5] */
	tolerance < IDEAL_PERLIN_FRACTIONS[4] - IDEAL_PERLIN_FRACTIONS[0] ? 20 :
	/* Everything can bleed into everything else
		-> All combinations */
																		24;
}

void getMD5(char *string, Xoroshiro *const output) {
	// Print MD% hash to buffer
	uint8_t buffer[16];
	md5String(string, buffer);
	// Convert from 16 uint8_ts to 2 uint64_ts
	output->lo = 0;
	for (size_t i = 0; i < 8; ++i) output->lo |= ((uint64_t)buffer[i]) << (56 - 8*i);
	output->hi = 0;
	for (size_t i = 0; i < 8; ++i) output->hi |= ((uint64_t)buffer[i + 8]) << (56 - 8*i);
}

void initializeOctaveCardinalConfiguration(OctaveCardinalConfiguration *const octaveCardinal, int32_t samplingNumerator, int32_t samplingDenominator, double samplingAddend, int32_t octaveNumber, bool isSecond) {
	// Multiply by lacunarity
	int32_t lacunarity = (INT32_C(1) << -octaveNumber);
	samplingDenominator *= lacunarity;
	octaveCardinal->addend = samplingAddend/lacunarity;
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

bool initializeNormalNoiseConfiguration(
	NormalNoiseConfiguration *const configuration,
	char *name,
	int32_t initialOctave,
	const double *const amplitudes, size_t amplitudesCount,
	int32_t xSamplingNumerator, int32_t xSamplingDenominator, double xSamplingAddend, int32_t xScale,
	int32_t ySamplingNumerator, int32_t ySamplingDenominator, double ySamplingAddend, int32_t yScale,
	int32_t zSamplingNumerator, int32_t zSamplingDenominator, double zSamplingAddend, int32_t zScale
) {
	if (
		!configuration ||
		!name ||
		!amplitudes || !amplitudesCount ||
		!xSamplingDenominator || !ySamplingDenominator || !zSamplingDenominator
	) return false;

	// Calculate MD5 hash of name, store as noiseHash
	getMD5(name, &configuration->noiseHash);

	// Set scales unless sampling numerator is 0, in which case the coordinate is fixed and the scale is 0
	configuration->xScale = xScale*!!xSamplingNumerator;
	configuration->yScale = yScale*!!ySamplingNumerator;
	configuration->zScale = zScale*!!zSamplingNumerator;
	// If all scales are 0, the noise is completely static and coordinate-independent
	if (!configuration->xScale && !configuration->yScale && !configuration->zScale) return false;

	// For each amplitude in the amplitude array:
	configuration->octavesCount = 0;
	for (size_t i = 0; i < amplitudesCount; ++i) {
		// Skip if amplitude is 0
		if (!amplitudes[i]) continue;

		int32_t currentOctaveNumber = initialOctave + (int32_t)i;
		// Calculate octave hash name
		char octaveString[12];
		snprintf(octaveString, sizeof(octaveString)/sizeof(*octaveString), "octave_%" PRId32 "\n", currentOctaveNumber);

		// Repeat twice, for corresponding a-octave and b-octave
		for (size_t octaveSet = 0; octaveSet < 2; ++octaveSet) {
			if (configuration->octavesCount >= sizeof(configuration->octaves)/sizeof(*configuration->octaves)) return false;
			OctaveConfiguration *const currentOctave = &configuration->octaves[configuration->octavesCount];
			++configuration->octavesCount;

			// Initialize x, y, and z-octave configurations
			initializeOctaveCardinalConfiguration(&currentOctave->x, xSamplingNumerator, xSamplingDenominator, xSamplingAddend, currentOctaveNumber, octaveSet);
			initializeOctaveCardinalConfiguration(&currentOctave->y, ySamplingNumerator, ySamplingDenominator, ySamplingAddend, currentOctaveNumber, octaveSet);
			initializeOctaveCardinalConfiguration(&currentOctave->z, zSamplingNumerator, zSamplingDenominator, zSamplingAddend, currentOctaveNumber, octaveSet);

			// Set octave hash
			getMD5(octaveString, &currentOctave->hash);
			// Temporary
			currentOctave->_hashIndex = -currentOctaveNumber;
		}
	}
	// Return whether any octaves were initialized
	return !!configuration->octavesCount;
}

bool initializeSearchConfiguration(
	SearchConfiguration *const configuration,
	const NormalNoiseConfiguration *const normalNoise,
	bool searchForPositive,
	int32_t xMinCoordinate, int32_t xMaxCoordinate,
	int32_t yMinCoordinate, int32_t yMaxCoordinate,
	int32_t zMinCoordinate, int32_t zMaxCoordinate,
	double tolerance
) {
	if (
		!configuration ||
		!normalNoise ||
		xMinCoordinate > xMaxCoordinate ||
		yMinCoordinate > yMaxCoordinate ||
		yMinCoordinate > yMaxCoordinate ||
		(xMinCoordinate == xMaxCoordinate && yMinCoordinate == yMaxCoordinate && zMinCoordinate == zMaxCoordinate) ||
		tolerance < 0. || tolerance > 1.
	) return false;

	// Set search mode
	configuration->searchForPositive = searchForPositive;
	// Set coordinate bounds
	configuration->x.minCoordinate = normalNoise->xScale ? floor((double)xMinCoordinate/normalNoise->xScale) : 0;
	configuration->x.maxCoordinate = normalNoise->xScale ? floor((double)xMaxCoordinate/normalNoise->xScale) : 0;
	configuration->y.minCoordinate = normalNoise->yScale ? floor((double)yMinCoordinate/normalNoise->yScale) : 0;
	configuration->y.maxCoordinate = normalNoise->yScale ? floor((double)yMaxCoordinate/normalNoise->yScale) : 0;
	configuration->z.minCoordinate = normalNoise->zScale ? floor((double)zMinCoordinate/normalNoise->zScale) : 0;
	configuration->z.maxCoordinate = normalNoise->zScale ? floor((double)zMaxCoordinate/normalNoise->zScale) : 0;
	// Set tolerances
	// TODO: Separate tolerances to allow different ones per axis?
	configuration->x.tolerance = configuration->y.tolerance = configuration->z.tolerance = tolerance;

	// Maximum number of iterations per coordinate depends on 0b octave, which all noises are guaranteed to have
	const OctaveConfiguration *const octave0b = &normalNoise->octaves[1];
	size_t maxIterationsPerABCPattern = getMaxAxisIterations(
		configuration->x.minCoordinate, configuration->x.maxCoordinate, octave0b->x.period, configuration->x.tolerance
	)*getMaxAxisIterations(
		configuration->y.minCoordinate, configuration->y.maxCoordinate, octave0b->y.period, configuration->y.tolerance
	)*getMaxAxisIterations(
		configuration->z.minCoordinate, configuration->z.maxCoordinate, octave0b->z.period, configuration->z.tolerance
	);
	double maxTolerance = MAX(configuration->x.tolerance, configuration->y.tolerance);
	maxTolerance = MAX(maxTolerance, configuration->z.tolerance);
	configuration->maxPossibleCoordinates = maxIterationsPerABCPattern*getMaxABCPatternsWithinTolerance(maxTolerance);
	// Reversing coordinates will require 256 iterations for each nonzero-scaled axis.
	configuration->shouldReverseCoordinates = maxIterationsPerABCPattern > UINT64_C(1) << (8*((int32_t)!!normalNoise->xScale + !!normalNoise->yScale + !!normalNoise->zScale));
	return true;
}